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

MediaKind mediaKindFromName(const QString& name)
{
    if (name == QStringLiteral("video")) return MediaKind::Video;
    if (name == QStringLiteral("audio")) return MediaKind::Audio;
    if (name == QStringLiteral("image")) return MediaKind::Image;
    return MediaKind::Unknown;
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
        if (asset.durationMs < 0) {
            setError(error, QStringLiteral("Media duration cannot be negative."));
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

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        setError(error, file.errorString());
        return false;
    }

    const QByteArray bytes = QJsonDocument(toJson(project)).toJson(QJsonDocument::Indented);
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
    if (root.value(QStringLiteral("schemaVersion")).toInt(-1) != SchemaVersion) {
        setError(error, QStringLiteral("Unsupported DIND project schema version."));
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

    *project = candidate;
    setError(error, QString());
    return true;
}

} // namespace dind
