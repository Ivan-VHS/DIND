#include "dind/project.hpp"
#include "ivhs_dind_zig.h"

#include <QCoreApplication>
#include <limits>

int main(int argc, char** argv)
{
    QCoreApplication application(argc, argv);
    uint64_t frames = 0u;
    if (ivhs_dind_zig_abi_version() != 1u) return 1;
    if (ivhs_dind_frames_from_millis(1000u, 24u, 1u, &frames) != 0u || frames != 24u) return 2;
    if (ivhs_dind_frames_from_millis(1001u, 30u, 1u, &frames) != 0u || frames != 31u) return 3;

    dind::Project project = dind::ProjectDocument::createDefault();
    dind::MediaAsset asset;
    asset.id = QStringLiteral("asset-1");
    asset.path = QStringLiteral("/media/shot.mp4");
    asset.kind = dind::MediaKind::Video;
    asset.durationMs = 12000;
    project.assets.append(asset);

    dind::Clip clip;
    clip.id = QStringLiteral("clip-1");
    clip.assetId = asset.id;
    clip.trackId = project.tracks.front().id;
    clip.positionMs = 0;
    clip.durationMs = 1000;
    project.clips.append(clip);

    QString error;
    if (!dind::ProjectDocument::validate(project, &error)) return 4;

    project.frameRate = 240;
    project.clips[0].positionMs = std::numeric_limits<qint64>::max();
    if (dind::ProjectDocument::validate(project, &error)) return 5;
    return 0;
}
