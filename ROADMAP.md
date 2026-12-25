# DIND production roadmap

DIND keeps authored product logic in Reaper (.rpr). Declarative project manifests, schemas, assets and documentation remain data/content. Every production feature requires an end-to-end executable host and regression evidence.

## 1. Reaper foundation
- Project, timeline, storyboard, keyframe and compositor contracts.
- Frame-accurate timebase and deterministic graph ordering.
- Render-profile validation and fail-closed capability preflight.
- Semantic UI model and explicit host action policy.

## 2. Native editor and media host
- Native window, viewer surface, media browser and timeline controls.
- File-backed project persistence, atomic save, recovery journal and autosave.
- Media metadata probe, demux/decode, proxies and frame cache.
- Playback scheduler with audio/video synchronization and scrubbing.

## 3. Animation and camera
- Exposure sheets, genga/douga timing, onion skinning and cel management.
- Multi-channel keyframes, Bezier/Hermite curves, rigs, IK and retiming.
- Virtual camera, calibrated lens models, distortion, focus, tracking and stabilization.
- Character consistency, pose validation and temporal continuity checks.

## 4. 2D/3D, VFX and compositing
- Hybrid 2D/3D scene renderer, materials, lights, shadows and PBR assets.
- GPU rasterization and path-tracing engines with deterministic sampling.
- Particle, fluid, cloth and rigid-body/destruction solvers.
- Keying, roto, masks, denoise, motion blur and deep compositing.

## 5. Color and finishing
- ACES input/output transforms and calibrated display transforms.
- HDR mastering, metadata and monitor validation.
- ProRes, DNxHR, EXR, PNG, TIFF, H.264, HEVC and AV1 delivery.
- Audio mastering, loudness, captions, subtitles and delivery packages.

## 6. Production qualification
- Crash-safe render queue, resumable frames, cancellation and artifact integrity.
- Benchmarks for 1080p, 4K and 8K on documented hardware.
- Security, resource budgets, codec/color conformance and reproducible builds.
- Install, recovery, performance and release acceptance tests.

A schema, graph node, capability identifier or UI view model is not counted as a working codec, renderer, simulation or GUI. A release cannot pass while required evidence is missing.
