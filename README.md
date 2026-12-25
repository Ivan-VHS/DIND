# DIND — Digital Image & Narrative Director

DIND is a Reaper-native workspace for animation, editorial, VFX and film delivery. All DIND application logic is written in **Reaper .rpr**. No JavaScript, Python, C or C++ application implementation is included.

## Source map

| Module | Responsibility |
|---|---|
| `main.rpr`, `src/app.rpr` | CLI entry and command dispatcher |
| `src/core.rpr`, `src/dind.rpr` | Shared contracts, public facade and capability matrix |
| `src/project.rpr`, `src/project_io.rpr` | Projects, scenes, tracks, assets, validated .dind persistence |
| `src/timeline.rpr` | Frame timebase, clips, keyframes, easing, timeline gate |
| `src/animation.rpr` | Exposure sheets, inbetweens, onion-skin profile, pose and identity checks |
| `src/camera.rpr` | Virtual camera, move curves, Helios/Industar lens descriptors |
| `src/compositing.rpr` | Layer/effect graph and dependency-cycle validation |
| `src/color.rpr` | ACES/Rec.709/Rec.2020/HDR and film-look descriptors |
| `src/pipeline.rpr`, `src/delivery.rpr` | Production approvals, mastering profiles and delivery admission |
| `src/render.rpr` | Render-job plan and required host capability checks |
| `src/native_ui_scene_v1.rpr`, `src/studio.rpr`, `ui/workspace.rpr` | Semantic Studio and UI design models |
| `tests/dind_conformance.rpr` | Reaper source regression checks |

## Run and verify

Install the Reaper reference runtime from [Ivan-VHS/Reaper](https://github.com/Ivan-VHS/Reaper), then run from the DIND repository root:

    python -m reaper --check main.rpr
    python -m reaper --check src/app.rpr
    python -m reaper tests/dind_conformance.rpr

The Python command launches Reaper's current reference runtime. It is not DIND application source code. GitHub Actions repeats the source checks and conformance program.

## Capability boundary

This branch implements validated application/domain contracts and a command-line project workflow. It is **not yet a production-ready NLE or a Hollywood renderer**.

The semantic UI scene is not a live native window. Video/audio decoding, real-time playback, frame rendering, GPU command submission, ACES pixel transforms, path tracing, physical fluid/cloth/particle solvers, codec encoding/muxing, render-farm workers and visual QC are not connected. A render plan is not a rendered file; a mastering profile is not an encoded master. DIND keeps audio ownership with **VentuSample**.

The project model accepts UHD/8K dimensions and HDR delivery profiles, but no 4K/8K or HDR render is claimed until real rendering, color-management and encoder backends are implemented and verified.
