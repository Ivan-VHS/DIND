#pragma once

#include <QString>
#include <QVector>

namespace dind {

enum class MediaKind {
    Video,
    Audio,
    Image,
    Unknown
};

struct MediaAsset {
    QString id;
    QString path;
    MediaKind kind{MediaKind::Unknown};
    qint64 durationMs{0};
};

struct Track {
    QString id;
    QString name;
    QString kind;
    bool muted{false};
    bool locked{false};
};

struct Clip {
    QString id;
    QString assetId;
    QString trackId;
    qint64 positionMs{0};
    qint64 durationMs{0};
};

struct Project {
    QString name{QStringLiteral("Untitled film")};
    int width{1920};
    int height{1080};
    int frameRate{24};
    QVector<MediaAsset> assets;
    QVector<Track> tracks;
    QVector<Clip> clips;
};

class ProjectDocument final {
public:
    static constexpr int SchemaVersion = 1;

    [[nodiscard]] static Project createDefault();
    [[nodiscard]] static MediaKind mediaKindForPath(const QString& path);
    [[nodiscard]] static QString mediaKindName(MediaKind kind);
    [[nodiscard]] static bool validate(const Project& project, QString* error = nullptr);
    [[nodiscard]] static bool save(const Project& project, const QString& path, QString* error = nullptr);
    [[nodiscard]] static bool load(const QString& path, Project* project, QString* error = nullptr);
};

} // namespace dind
