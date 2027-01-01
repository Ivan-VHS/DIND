#include "dind/project.hpp"

#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <cstdlib>
#include <iostream>
#include <limits>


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


namespace {

bool writeJson(const QString& path, const QJsonObject& object)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
    const QByteArray bytes = QJsonDocument(object).toJson(QJsonDocument::Compact);
    return file.write(bytes) == bytes.size();
}

bool unchanged(const dind::Project& actual, const dind::Project& expected)
{
    return actual.name == expected.name &&
        actual.width == expected.width &&
        actual.height == expected.height &&
        actual.frameRate == expected.frameRate &&
        actual.assets.size() == expected.assets.size() &&
        actual.tracks.size() == expected.tracks.size() &&
        actual.clips.size() == expected.clips.size() &&
        (!actual.clips.isEmpty() &&
         actual.clips.front().positionMs == expected.clips.front().positionMs);
}

} // namespace


namespace {

bool writeJson(const QString& path, const QJsonObject& object)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
    const QByteArray bytes = QJsonDocument(object).toJson(QJsonDocument::Compact);
    return file.write(bytes) == bytes.size();
}

bool unchanged(const dind::Project& actual, const dind::Project& expected)
{
    return actual.name == expected.name &&
        actual.width == expected.width &&
        actual.height == expected.height &&
        actual.frameRate == expected.frameRate &&
        actual.assets.size() == expected.assets.size() &&
        actual.tracks.size() == expected.tracks.size() &&
        actual.clips.size() == expected.clips.size() &&
        (!actual.clips.isEmpty() &&
         actual.clips.front().positionMs == expected.clips.front().positionMs);
}

} // namespace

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

    const dind::Project preserved = restored;
    QFile validFile(path);
    assert(validFile.open(QIODevice::ReadOnly));
    const QJsonDocument validDocument = QJsonDocument::fromJson(validFile.readAll());
    validFile.close();
    assert(validDocument.isObject());
    const QJsonObject validRoot = validDocument.object();

    QJsonObject malformed = validRoot;
    malformed.insert(QStringLiteral("width"), QStringLiteral("1920"));
    assert(writeJson(path, malformed));
    assert(!dind::ProjectDocument::load(path, &restored, &error));
    assert(!error.isEmpty());
    assert(unchanged(restored, preserved));

    malformed = validRoot;
    QJsonArray malformedAssets = malformed.value(QStringLiteral("assets")).toArray();
    QJsonObject malformedAsset = malformedAssets.at(0).toObject();
    malformedAsset.insert(QStringLiteral("durationMs"), 12.5);
    malformedAssets.replace(0, malformedAsset);
    malformed.insert(QStringLiteral("assets"), malformedAssets);
    assert(writeJson(path, malformed));
    assert(!dind::ProjectDocument::load(path, &restored, &error));
    assert(unchanged(restored, preserved));

    malformed = validRoot;
    QJsonArray malformedTracks = malformed.value(QStringLiteral("tracks")).toArray();
    QJsonObject malformedTrack = malformedTracks.at(0).toObject();
    malformedTrack.insert(QStringLiteral("muted"), QStringLiteral("false"));
    malformedTracks.replace(0, malformedTrack);
    malformed.insert(QStringLiteral("tracks"), malformedTracks);
    assert(writeJson(path, malformed));
    assert(!dind::ProjectDocument::load(path, &restored, &error));
    assert(unchanged(restored, preserved));

    malformed = validRoot;
    malformed.insert(QStringLiteral("unexpected"), true);
    assert(writeJson(path, malformed));
    assert(!dind::ProjectDocument::load(path, &restored, &error));
    assert(unchanged(restored, preserved));

    malformed = validRoot;
    QJsonArray malformedClips = malformed.value(QStringLiteral("clips")).toArray();
    QJsonObject malformedClip = malformedClips.at(0).toObject();
    malformedClip.insert(QStringLiteral("positionMs"), 9007199254740992.0);
    malformedClips.replace(0, malformedClip);
    malformed.insert(QStringLiteral("clips"), malformedClips);
    assert(writeJson(path, malformed));
    assert(!dind::ProjectDocument::load(path, &restored, &error));
    assert(unchanged(restored, preserved));

    assert(writeJson(path, validRoot));
    assert(dind::ProjectDocument::load(path, &restored, &error));

    dind::Project oversized = restored;
    oversized.name = QString(32 * 1024 * 1024, QLatin1Char('x'));
    const QString oversizedPath = directory.filePath(QStringLiteral("oversized.dindproj"));
    assert(!dind::ProjectDocument::save(oversized, oversizedPath, &error));
    assert(!QFile::exists(oversizedPath));

    const dind::Project preserved = restored;
    QFile validFile(path);
    assert(validFile.open(QIODevice::ReadOnly));
    const QJsonDocument validDocument = QJsonDocument::fromJson(validFile.readAll());
    validFile.close();
    assert(validDocument.isObject());
    const QJsonObject validRoot = validDocument.object();

    QJsonObject malformed = validRoot;
    malformed.insert(QStringLiteral("width"), QStringLiteral("1920"));
    assert(writeJson(path, malformed));
    assert(!dind::ProjectDocument::load(path, &restored, &error));
    assert(!error.isEmpty());
    assert(unchanged(restored, preserved));

    malformed = validRoot;
    QJsonArray malformedAssets = malformed.value(QStringLiteral("assets")).toArray();
    QJsonObject malformedAsset = malformedAssets.at(0).toObject();
    malformedAsset.insert(QStringLiteral("durationMs"), 12.5);
    malformedAssets.replace(0, malformedAsset);
    malformed.insert(QStringLiteral("assets"), malformedAssets);
    assert(writeJson(path, malformed));
    assert(!dind::ProjectDocument::load(path, &restored, &error));
    assert(unchanged(restored, preserved));

    malformed = validRoot;
    QJsonArray malformedTracks = malformed.value(QStringLiteral("tracks")).toArray();
    QJsonObject malformedTrack = malformedTracks.at(0).toObject();
    malformedTrack.insert(QStringLiteral("muted"), QStringLiteral("false"));
    malformedTracks.replace(0, malformedTrack);
    malformed.insert(QStringLiteral("tracks"), malformedTracks);
    assert(writeJson(path, malformed));
    assert(!dind::ProjectDocument::load(path, &restored, &error));
    assert(unchanged(restored, preserved));

    malformed = validRoot;
    malformed.insert(QStringLiteral("unexpected"), true);
    assert(writeJson(path, malformed));
    assert(!dind::ProjectDocument::load(path, &restored, &error));
    assert(unchanged(restored, preserved));

    malformed = validRoot;
    QJsonArray malformedClips = malformed.value(QStringLiteral("clips")).toArray();
    QJsonObject malformedClip = malformedClips.at(0).toObject();
    malformedClip.insert(QStringLiteral("positionMs"), 9007199254740992.0);
    malformedClips.replace(0, malformedClip);
    malformed.insert(QStringLiteral("clips"), malformedClips);
    assert(writeJson(path, malformed));
    assert(!dind::ProjectDocument::load(path, &restored, &error));
    assert(unchanged(restored, preserved));

    assert(writeJson(path, validRoot));
    assert(dind::ProjectDocument::load(path, &restored, &error));

    dind::Project invalid = restored;
    invalid.clips.front().assetId = QStringLiteral("missing-asset");
    REQUIRE(!dind::ProjectDocument::validate(invalid, &error));
    REQUIRE(!error.isEmpty());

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
