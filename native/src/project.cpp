#include "dind/project.hpp"

#ifdef DIND_USE_ZIG_TIMEBASE_ABI
#include "ivhs_dind_zig.h"
#endif

#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSaveFile>
#include <QSet>
#include <QUuid>

#include <algorithm>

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
            clip.positionMs < 0 || clip.durationMs <= 0) {
            setError(error, QStringLiteral("A clip has an invalid ID, reference or time range."));
            return false;
        }
#ifdef DIND_USE_ZIG_TIMEBASE_ABI
        uint64_t positionFrames = 0;
        uint64_t durationFrames = 0;
        const uint32_t fps = static_cast<uint32_t>(project.frameRate);
        if (ivhs_dind_frames_from_millis(
                static_cast<uint64_t>(clip.positionMs), fps, 1u, &positionFrames
            ) != 0u ||
            ivhs_dind_frames_from_millis(
                static_cast<uint64_t>(clip.durationMs), fps, 1u, &durationFrames
            ) != 0u ||
            durationFrames == 0u ||
            positionFrames > UINT64_MAX - durationFrames) {
            setError(error, QStringLiteral("A clip time range cannot be represented at the project frame rate."));
            return false;
        }
#endif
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

    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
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
    candidate.width = root.value(QStringLiteral("width")).toInt(1920);
    candidate.height = root.value(QStringLiteral("height")).toInt(1080);
    candidate.frameRate = root.value(QStringLiteral("frameRate")).toInt(24);

    for (const QJsonValue& value : root.value(QStringLiteral("assets")).toArray()) {
        const QJsonObject object = value.toObject();
        candidate.assets.append(MediaAsset{
            object.value(QStringLiteral("id")).toString(),
            object.value(QStringLiteral("path")).toString(),
            mediaKindFromName(object.value(QStringLiteral("kind")).toString()),
            static_cast<qint64>(object.value(QStringLiteral("durationMs")).toDouble())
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
        candidate.clips.append(Clip{
            object.value(QStringLiteral("id")).toString(),
            object.value(QStringLiteral("assetId")).toString(),
            object.value(QStringLiteral("trackId")).toString(),
            static_cast<qint64>(object.value(QStringLiteral("positionMs")).toDouble()),
            static_cast<qint64>(object.value(QStringLiteral("durationMs")).toDouble())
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
