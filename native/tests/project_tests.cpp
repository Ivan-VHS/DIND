#include "dind/project.hpp"

#include <QCoreApplication>
#include <QTemporaryDir>

#include <cassert>
#include <iostream>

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

    std::cout << "DIND_PROJECT_MODEL:PASS\n";
    return 0;
}
