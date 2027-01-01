#include "dind/project.hpp"

#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <cassert>
#include <iostream>
#include <limits>

int main(int argc, char** argv)
{
    QCoreApplication application(argc, argv);

    dind::Project project = dind::ProjectDocument::createDefault();
    assert(project.tracks.size() == 3);
    assert(dind::ProjectDocument::mediaKindForPath(QStringLiteral("shot.MP4")) == dind::MediaKind::Video);
    assert(dind::ProjectDocument::mediaKindForPath(QStringLiteral("voice.wav")) == dind::MediaKind::Audio);
    assert(dind::ProjectDocument::mediaKindForPath(QStringLiteral("poster.png")) == dind::MediaKind::Image);
    assert(dind::ProjectDocument::mediaKindForPath(QStringLiteral("notes.txt")) == dind::MediaKind::Unknown);

    dind::MediaAsset asset{
        QStringLiteral("asset-1"),
        QStringLiteral("/media/shot.mp4"),
        dind::MediaKind::Video,
        12000
    };
    project.assets.append(asset);
    project.clips.append(dind::Clip{
        QStringLiteral("clip-1"),
        asset.id,
        project.tracks.front().id,
        250,
        5000
    });

    QString error;
    assert(dind::ProjectDocument::validate(project, &error));

    QTemporaryDir directory;
    assert(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("roundtrip.dind.json"));
    assert(dind::ProjectDocument::save(project, path, &error));

    dind::Project restored;
    assert(dind::ProjectDocument::load(path, &restored, &error));
    assert(restored.name == project.name);
    assert(restored.assets.size() == 1);
    assert(restored.tracks.size() == 3);
    assert(restored.clips.size() == 1);
    assert(restored.clips.front().positionMs == 250);

    dind::Project invalid = restored;
    invalid.clips.front().assetId = QStringLiteral("missing-asset");
    assert(!dind::ProjectDocument::validate(invalid, &error));
    assert(!error.isEmpty());

    dind::Project overflowing = restored;
    overflowing.clips.front().positionMs = std::numeric_limits<qint64>::max() - 1;
    overflowing.clips.front().durationMs = 8;
    assert(!dind::ProjectDocument::validate(overflowing, &error));

    const QString malformedPath = directory.filePath(QStringLiteral("fractional-time.dind.json"));
    QJsonObject malformedClip{
        {QStringLiteral("id"), QStringLiteral("clip-1")},
        {QStringLiteral("assetId"), QStringLiteral("asset-1")},
        {QStringLiteral("trackId"), restored.tracks.front().id},
        {QStringLiteral("positionMs"), 1.5},
        {QStringLiteral("durationMs"), 1000}
    };
    QJsonObject malformedAsset{
        {QStringLiteral("id"), QStringLiteral("asset-1")},
        {QStringLiteral("path"), QStringLiteral("/media/shot.mp4")},
        {QStringLiteral("kind"), QStringLiteral("video")},
        {QStringLiteral("durationMs"), 12000}
    };
    QJsonObject malformedRoot{
        {QStringLiteral("schemaVersion"), dind::ProjectDocument::SchemaVersion},
        {QStringLiteral("name"), QStringLiteral("Malformed")},
        {QStringLiteral("width"), 1920},
        {QStringLiteral("height"), 1080},
        {QStringLiteral("frameRate"), 24},
        {QStringLiteral("assets"), QJsonArray{malformedAsset}},
        {QStringLiteral("tracks"), QJsonArray{QJsonObject{
            {QStringLiteral("id"), restored.tracks.front().id},
            {QStringLiteral("name"), QStringLiteral("Video")},
            {QStringLiteral("kind"), QStringLiteral("video")},
            {QStringLiteral("muted"), false},
            {QStringLiteral("locked"), false}
        }}},
        {QStringLiteral("clips"), QJsonArray{malformedClip}}
    };
    QFile malformedFile(malformedPath);
    assert(malformedFile.open(QIODevice::WriteOnly));
    malformedFile.write(QJsonDocument(malformedRoot).toJson());
    malformedFile.close();
    dind::Project unchanged = dind::ProjectDocument::createDefault();
    const QString previousName = unchanged.name;
    assert(!dind::ProjectDocument::load(malformedPath, &unchanged, &error));
    assert(unchanged.name == previousName);

    malformedClip.insert(QStringLiteral("positionMs"), 9007199254740992.0);
    QFile impreciseFile(malformedPath);
    assert(impreciseFile.open(QIODevice::WriteOnly | QIODevice::Truncate));
    impreciseFile.write(QJsonDocument(malformedRoot).toJson());
    impreciseFile.close();
    assert(!dind::ProjectDocument::load(malformedPath, &unchanged, &error));
    assert(unchanged.name == previousName);

    std::cout << "DIND_PROJECT_MODEL:PASS\n";
    return 0;
}
