#include "dind/project.hpp"

#ifdef DIND_USE_ZIG_TIMEBASE_ABI
#include "ivhs_dind_zig.h"
#endif

#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSaveFile>
#include <QSet>
#include <QUuid>

#include <algorithm>
#include <cmath>
#include <limits>

namespace dind {
namespace {

QString newId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

void setError(QString* target, const QString& message)
{
    if (target != nullptr) {
        *target = message;
    }
}

constexpr qint64 MaxProjectDocumentBytes = 16 * 1024 * 1024;

bool readJsonInteger(const QJsonValue& value, qint64* output)
{
    if (output == nullptr || !value.isDouble()) return false;
    const double number = value.toDouble();
    const long double widened = static_cast<long double>(number);
    /* QJsonValue stores JSON numbers as IEEE-754 doubles. Above 2^53-1,
       adjacent integers are not all exactly representable. Reject them rather
       than silently rounding a project timestamp or video setting. */
    constexpr double MaxExactJsonInteger = 9007199254740991.0;
    if (!std::isfinite(number) || std::trunc(number) != number ||
        number < -MaxExactJsonInteger || number > MaxExactJsonInteger ||
        widened < static_cast<long double>(std::numeric_limits<qint64>::min()) ||
        widened >= -static_cast<long double>(std::numeric_limits<qint64>::min())) {
        return false;
    }
    *output = static_cast<qint64>(number);
    return true;
}

bool readJsonInt(const QJsonValue& value, int* output)
{
    qint64 number = 0;
    if (output == nullptr || !readJsonInteger(value, &number) ||
        number < std::numeric_limits<int>::min() ||
        number > std::numeric_limits<int>::max()) {
        return false;
    }
    *output = static_cast<int>(number);
    return true;
}

QJsonObject toJson(const Project& project)
{
    QJsonArray assets;
    for (const MediaAsset& asset : project.assets) {
        assets.append(QJsonObject{
            {QStringLiteral("id"), asset.id},
            {QStringLiteral("path"), asset.path},
            {QStringLiteral("kind"), ProjectDocument::mediaKindName(asset.kind)},
            {QStringLiteral("durationMs"), static_cast<double>(asset.durationMs)}
        });
    }

    QJsonArray tracks;
    for (const Track& track : project.tracks) {
        tracks.append(QJsonObject{
            {QStringLiteral("id"), track.id},
            {QStringLiteral("name"), track.name},
            {QStringLiteral("kind"), track.kind},
            {QStringLiteral("muted"), track.muted},
            {QStringLiteral("locked"), track.locked}
        });
    }

    QJsonArray clips;
    for (const Clip& clip : project.clips) {
        clips.append(QJsonObject{
            {QStringLiteral("id"), clip.id},
            {QStringLiteral("assetId"), clip.assetId},
            {QStringLiteral("trackId"), clip.trackId},
            {QStringLiteral("positionMs"), static_cast<double>(clip.positionMs)},
            {QStringLiteral("durationMs"), static_cast<double>(clip.durationMs)}
        });
    }

    return QJsonObject{
        {QStringLiteral("schemaVersion"), ProjectDocument::SchemaVersion},
        {QStringLiteral("name"), project.name},
        {QStringLiteral("width"), project.width},
        {QStringLiteral("height"), project.height},
        {QStringLiteral("frameRate"), project.frameRate},
        {QStringLiteral("assets"), assets},
        {QStringLiteral("tracks"), tracks},
        {QStringLiteral("clips"), clips}
    };
}


constexpr qint64 kMaxExactJsonInteger = INT64_C(9007199254740991);
constexpr qint64 kMaxProjectDocumentBytes = 32 * 1024 * 1024;


bool onlyKeys(
    const QJsonObject& object,
    std::initializer_list<const char*> allowed,
    const QString& field,
    QString* error)
{
    QSet<QString> accepted;
    for (const char* key : allowed) accepted.insert(QString::fromLatin1(key));
    for (auto it = object.constBegin(); it != object.constEnd(); ++it) {
        if (!accepted.contains(it.key())) {
            setError(error, QStringLiteral("Field '%1.%2' is not supported by this schema version.")
                .arg(field, it.key()));
            return false;
        }
    }
    return true;
}

bool requiredString(
    const QJsonObject& object,
    const QString& key,
    QString* output,
    QString* error)
{
    const QJsonValue value = object.value(key);
    if (!value.isString()) {
        setError(error, QStringLiteral("Field '%1' must be a string.").arg(key));
        return false;
    }
    *output = value.toString();
    return true;
}

bool requiredInteger(
    const QJsonObject& object,
    const QString& key,
    qint64 minimum,
    qint64 maximum,
    qint64* output,
    QString* error)
{
    const QJsonValue value = object.value(key);
    if (!value.isDouble()) {
        setError(error, QStringLiteral("Field '%1' must be an integer.").arg(key));
        return false;
    }
    const double number = value.toDouble();
    if (!std::isfinite(number) || std::trunc(number) != number ||
        number < static_cast<double>(minimum) ||
        number > static_cast<double>(maximum)) {
        setError(error, QStringLiteral("Field '%1' is outside its integer bounds.").arg(key));
        return false;
    }
    *output = static_cast<qint64>(number);
    return true;
}

bool requiredBoolean(
    const QJsonObject& object,
    const QString& key,
    bool* output,
    QString* error)
{
    const QJsonValue value = object.value(key);
    if (!value.isBool()) {
        setError(error, QStringLiteral("Field '%1' must be a boolean.").arg(key));
        return false;
    }
    *output = value.toBool();
    return true;
}

bool requiredArray(
    const QJsonObject& object,
    const QString& key,
    QJsonArray* output,
    QString* error)
{
    const QJsonValue value = object.value(key);
    if (!value.isArray()) {
        setError(error, QStringLiteral("Field '%1' must be an array.").arg(key));
        return false;
    }
    *output = value.toArray();
    return true;
}

bool requiredObject(
    const QJsonValue& value,
    const QString& field,
    QJsonObject* output,
    QString* error)
{
    if (!value.isObject()) {
        setError(error, QStringLiteral("Entry '%1' must be an object.").arg(field));
        return false;
    }
    *output = value.toObject();
    return true;
}

bool mediaKindFromNameStrict(const QString& name, MediaKind* output)
{
    if (name == QStringLiteral("video")) *output = MediaKind::Video;
    else if (name == QStringLiteral("audio")) *output = MediaKind::Audio;
    else if (name == QStringLiteral("image")) *output = MediaKind::Image;
    else if (name == QStringLiteral("unknown")) *output = MediaKind::Unknown;
    else return false;
    return true;
}

} // namespace

Project ProjectDocument::createDefault()
{
    Project project;
    project.tracks = {
        Track{newId(), QStringLiteral("Video 1"), QStringLiteral("video"), false, false},
        Track{newId(), QStringLiteral("Audio 1"), QStringLiteral("audio"), false, false},
        Track{newId(), QStringLiteral("Animation 1"), QStringLiteral("animation"), false, false}
    };
    return project;
}

MediaKind ProjectDocument::mediaKindForPath(const QString& path)
{
    const QString suffix = QFileInfo(path).suffix().toLower();
    static const QSet<QString> videoExtensions{
        QStringLiteral("mp4"), QStringLiteral("mov"), QStringLiteral("mkv"),
        QStringLiteral("webm"), QStringLiteral("avi"), QStringLiteral("m4v")
    };
    static const QSet<QString> audioExtensions{
        QStringLiteral("wav"), QStringLiteral("mp3"), QStringLiteral("flac"),
        QStringLiteral("aac"), QStringLiteral("ogg"), QStringLiteral("m4a")
    };
    static const QSet<QString> imageExtensions{
        QStringLiteral("png"), QStringLiteral("jpg"), QStringLiteral("jpeg"),
        QStringLiteral("bmp"), QStringLiteral("webp"), QStringLiteral("tif"),
        QStringLiteral("tiff")
    };

    if (videoExtensions.contains(suffix)) return MediaKind::Video;
    if (audioExtensions.contains(suffix)) return MediaKind::Audio;
    if (imageExtensions.contains(suffix)) return MediaKind::Image;
    return MediaKind::Unknown;
}

QString ProjectDocument::mediaKindName(MediaKind kind)
{
    switch (kind) {
    case MediaKind::Video: return QStringLiteral("video");
    case MediaKind::Audio: return QStringLiteral("audio");
    case MediaKind::Image: return QStringLiteral("image");
    case MediaKind::Unknown: return QStringLiteral("unknown");
    }
    return QStringLiteral("unknown");
}

bool ProjectDocument::validate(const Project& project, QString* error)
{
    if (project.name.trimmed().isEmpty()) {
        setError(error, QStringLiteral("Project name cannot be empty."));
        return false;
    }
    if (project.width < 1 || project.width > 16384 ||
        project.height < 1 || project.height > 16384 ||
        project.frameRate < 1 || project.frameRate > 240) {
        setError(error, QStringLiteral("Project video settings are outside supported bounds."));
        return false;
    }

    QSet<QString> assetIds;
    QHash<QString, qint64> assetDurations;
    for (const MediaAsset& asset : project.assets) {
        if (asset.id.isEmpty() || assetIds.contains(asset.id) || asset.path.trimmed().isEmpty()) {
            setError(error, QStringLiteral("Every media asset needs a unique ID and a path."));
            return false;
        }
        if (asset.durationMs < 0 || asset.durationMs > kMaxExactJsonInteger) {
            setError(error, QStringLiteral("Media duration must be a non-negative exact JSON integer."));
            return false;
        }
        assetIds.insert(asset.id);
        assetDurations.insert(asset.id, asset.durationMs);
    }

    QSet<QString> trackIds;
    for (const Track& track : project.tracks) {
        if (track.id.isEmpty() || trackIds.contains(track.id) ||
            track.name.trimmed().isEmpty() || track.kind.trimmed().isEmpty()) {
            setError(error, QStringLiteral("Every track needs a unique ID, name and kind."));
            return false;
        }
        trackIds.insert(track.id);
    }

    QSet<QString> clipIds;
    for (const Clip& clip : project.clips) {
        if (clip.id.isEmpty() || clipIds.contains(clip.id) ||
            !assetIds.contains(clip.assetId) || !trackIds.contains(clip.trackId) ||
            clip.positionMs < 0 || clip.durationMs <= 0 ||
            clip.positionMs > std::numeric_limits<qint64>::max() - clip.durationMs) {
            setError(error, QStringLiteral("A clip has an invalid ID, reference or time range."));
            return false;
        }
        const qint64 mediaDuration = assetDurations.value(clip.assetId);
        if (mediaDuration > 0 && clip.positionMs + clip.durationMs > mediaDuration) {
            setError(error, QStringLiteral("A clip exceeds its known source-media duration."));
            return false;
        }
        clipIds.insert(clip.id);
    }

    setError(error, QString());
    return true;
}

bool ProjectDocument::save(const Project& project, const QString& path, QString* error)
{
    if (!validate(project, error)) {
        return false;
    }
    if (path.trimmed().isEmpty()) {
        setError(error, QStringLiteral("A destination path is required."));
        return false;
    }

    const QByteArray bytes = QJsonDocument(toJson(project)).toJson(QJsonDocument::Indented);
    if (bytes.size() > kMaxProjectDocumentBytes) {
        setError(error, QStringLiteral("Project document exceeds the 32 MiB storage limit."));
        return false;
    }

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        setError(error, file.errorString());
        return false;
    }

    if (file.write(bytes) != bytes.size()) {
        setError(error, file.errorString());
        file.cancelWriting();
        return false;
    }
    if (!file.commit()) {
        setError(error, file.errorString());
        return false;
    }

    setError(error, QString());
    return true;
}

bool ProjectDocument::load(const QString& path, Project* project, QString* error)
{
    if (project == nullptr) {
        setError(error, QStringLiteral("Project output pointer is null."));
        return false;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        setError(error, file.errorString());
        return false;
    }
    if (file.size() < 0 || file.size() > MaxProjectDocumentBytes) {
        setError(error, QStringLiteral("Project document exceeds the 16 MiB import limit."));
        return false;
    }
    const QByteArray encoded = file.read(MaxProjectDocumentBytes + 1);
    if (encoded.size() > MaxProjectDocumentBytes || file.error() != QFileDevice::NoError) {
        setError(error, QStringLiteral("Project document could not be read within the import limit."));
        return false;
    }

    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(encoded, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        setError(error, parseError.errorString().isEmpty()
            ? QStringLiteral("Project document must contain a JSON object.")
            : parseError.errorString());
        return false;
    }

    const QJsonObject root = document.object();
    if (!onlyKeys(root,
            {"schemaVersion", "name", "width", "height", "frameRate",
             "assets", "tracks", "clips"},
            QStringLiteral("project"), error)) {
        return false;
    }
    qint64 schemaVersion = 0;
    if (!requiredInteger(root, QStringLiteral("schemaVersion"),
                         SchemaVersion, SchemaVersion, &schemaVersion, error) ||
        schemaVersion != SchemaVersion) {
        return false;
    }

    Project candidate;
    candidate.name = root.value(QStringLiteral("name")).toString();
    if (!readJsonInt(root.value(QStringLiteral("width")), &candidate.width) ||
        !readJsonInt(root.value(QStringLiteral("height")), &candidate.height) ||
        !readJsonInt(root.value(QStringLiteral("frameRate")), &candidate.frameRate)) {
        setError(error, QStringLiteral("Project video settings must be exact integers."));
        return false;
    }

    for (const QJsonValue& value : root.value(QStringLiteral("assets")).toArray()) {
        const QJsonObject object = value.toObject();
        qint64 durationMs = 0;
        if (!readJsonInteger(object.value(QStringLiteral("durationMs")), &durationMs)) {
            setError(error, QStringLiteral("Media duration must be an exact 64-bit integer."));
            return false;
        }
        candidate.assets.append(MediaAsset{
            object.value(QStringLiteral("id")).toString(),
            object.value(QStringLiteral("path")).toString(),
            mediaKindFromName(object.value(QStringLiteral("kind")).toString()),
            durationMs
        });
    }
    candidate.width = static_cast<int>(width);
    candidate.height = static_cast<int>(height);
    candidate.frameRate = static_cast<int>(frameRate);

    for (const QJsonValue& value : root.value(QStringLiteral("tracks")).toArray()) {
        const QJsonObject object = value.toObject();
        candidate.tracks.append(Track{
            object.value(QStringLiteral("id")).toString(),
            object.value(QStringLiteral("name")).toString(),
            object.value(QStringLiteral("kind")).toString(),
            object.value(QStringLiteral("muted")).toBool(false),
            object.value(QStringLiteral("locked")).toBool(false)
        });
    }

    for (const QJsonValue& value : root.value(QStringLiteral("clips")).toArray()) {
        const QJsonObject object = value.toObject();
        qint64 positionMs = 0;
        qint64 durationMs = 0;
        if (!readJsonInteger(object.value(QStringLiteral("positionMs")), &positionMs) ||
            !readJsonInteger(object.value(QStringLiteral("durationMs")), &durationMs)) {
            setError(error, QStringLiteral("Clip time values must be exact 64-bit integers."));
            return false;
        }
        candidate.clips.append(Clip{
            object.value(QStringLiteral("id")).toString(),
            object.value(QStringLiteral("assetId")).toString(),
            object.value(QStringLiteral("trackId")).toString(),
            positionMs,
            durationMs
        });
    }

    if (!validate(candidate, error)) {
        return false;
    }

    for (qsizetype index = 0; index < assetValues.size(); ++index) {
        QJsonObject object;
        const QString field = QStringLiteral("assets[%1]").arg(index);
        if (!requiredObject(assetValues.at(index), field, &object, error) ||
            !onlyKeys(object, {"id", "path", "kind", "durationMs"}, field, error)) return false;

        QString id;
        QString mediaPath;
        QString kindName;
        qint64 durationMs = 0;
        MediaKind kind = MediaKind::Unknown;
        if (!requiredString(object, QStringLiteral("id"), &id, error) ||
            !requiredString(object, QStringLiteral("path"), &mediaPath, error) ||
            !requiredString(object, QStringLiteral("kind"), &kindName, error) ||
            !requiredInteger(object, QStringLiteral("durationMs"), 0,
                             kMaxExactJsonInteger, &durationMs, error)) {
            return false;
        }
        if (!mediaKindFromNameStrict(kindName, &kind)) {
            setError(error, QStringLiteral("Field '%1.kind' has an unsupported media kind.").arg(field));
            return false;
        }
        candidate.assets.append(MediaAsset{id, mediaPath, kind, durationMs});
    }

    for (qsizetype index = 0; index < trackValues.size(); ++index) {
        QJsonObject object;
        const QString field = QStringLiteral("tracks[%1]").arg(index);
        if (!requiredObject(trackValues.at(index), field, &object, error) ||
            !onlyKeys(object, {"id", "name", "kind", "muted", "locked"}, field, error)) return false;

        QString id;
        QString name;
        QString kind;
        bool muted = false;
        bool locked = false;
        if (!requiredString(object, QStringLiteral("id"), &id, error) ||
            !requiredString(object, QStringLiteral("name"), &name, error) ||
            !requiredString(object, QStringLiteral("kind"), &kind, error) ||
            !requiredBoolean(object, QStringLiteral("muted"), &muted, error) ||
            !requiredBoolean(object, QStringLiteral("locked"), &locked, error)) {
            return false;
        }
        candidate.tracks.append(Track{id, name, kind, muted, locked});
    }

    for (qsizetype index = 0; index < clipValues.size(); ++index) {
        QJsonObject object;
        const QString field = QStringLiteral("clips[%1]").arg(index);
        if (!requiredObject(clipValues.at(index), field, &object, error) ||
            !onlyKeys(object, {"id", "assetId", "trackId", "positionMs", "durationMs"}, field, error)) return false;

        QString id;
        QString assetId;
        QString trackId;
        qint64 positionMs = 0;
        qint64 durationMs = 0;
        if (!requiredString(object, QStringLiteral("id"), &id, error) ||
            !requiredString(object, QStringLiteral("assetId"), &assetId, error) ||
            !requiredString(object, QStringLiteral("trackId"), &trackId, error) ||
            !requiredInteger(object, QStringLiteral("positionMs"), 0,
                             kMaxExactJsonInteger, &positionMs, error) ||
            !requiredInteger(object, QStringLiteral("durationMs"), 1,
                             kMaxExactJsonInteger, &durationMs, error)) {
            return false;
        }
        if (positionMs > kMaxExactJsonInteger - durationMs) {
            setError(error, QStringLiteral("Clip time range exceeds the exact JSON integer limit."));
            return false;
        }
        candidate.clips.append(Clip{id, assetId, trackId, positionMs, durationMs});
    }

    if (!validate(candidate, error)) return false;

    /* Commit only after the complete document has passed structural and semantic validation. */
    *project = candidate;
    setError(error, QString());
    return true;
}

} // namespace dind
