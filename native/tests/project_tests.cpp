#include "dind/project.hpp"

#include <QCoreApplication>
#include <QTemporaryDir>

#include <cstdlib>
#include <iostream>


namespace {

void require(bool condition, const char* expression)
{
    if (!condition) {
        std::cerr << "DIND_PROJECT_MODEL:FAIL: " << expression << '\\n';
        std::exit(EXIT_FAILURE);
    }
}

} // namespace

#define REQUIRE(condition) require(static_cast<bool>(condition), #condition)

int main(int argc, char** argv)
{
    QCoreApplication application(argc, argv);

    dind::Project project = dind::ProjectDocument::createDefault();
    REQUIRE(project.tracks.size() == 3);
    REQUIRE(dind::ProjectDocument::mediaKindForPath(QStringLiteral("shot.MP4")) == dind::MediaKind::Video);
    REQUIRE(dind::ProjectDocument::mediaKindForPath(QStringLiteral("voice.wav")) == dind::MediaKind::Audio);
    REQUIRE(dind::ProjectDocument::mediaKindForPath(QStringLiteral("poster.png")) == dind::MediaKind::Image);
    REQUIRE(dind::ProjectDocument::mediaKindForPath(QStringLiteral("notes.txt")) == dind::MediaKind::Unknown);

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
    REQUIRE(dind::ProjectDocument::validate(project, &error));

    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("roundtrip.dind.json"));
    REQUIRE(dind::ProjectDocument::save(project, path, &error));

    dind::Project restored;
    REQUIRE(dind::ProjectDocument::load(path, &restored, &error));
    REQUIRE(restored.name == project.name);
    REQUIRE(restored.assets.size() == 1);
    REQUIRE(restored.tracks.size() == 3);
    REQUIRE(restored.clips.size() == 1);
    REQUIRE(restored.clips.front().positionMs == 250);

    dind::Project invalid = restored;
    invalid.clips.front().assetId = QStringLiteral("missing-asset");
    REQUIRE(!dind::ProjectDocument::validate(invalid, &error));
    REQUIRE(!error.isEmpty());

    std::cout << "DIND_PROJECT_MODEL:PASS\n";
    return 0;
}
