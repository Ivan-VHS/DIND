# DIND — Digital Image & Narrative Director

DIND is a Reaper-native animation, editorial and post-production application core. Product rules, domain models, workflow contracts and the semantic workspace are authored in Reaper source with the .rpr extension. This repository does not ship a JavaScript, Python, C or C++ application implementation.

## Source map

- main.rpr — interactive Reaper-hosted request entry point.
- src/app.rpr — application dispatcher and action API.
- src/core.rpr — shared result and bounded validation helpers.
- src/project.rpr / src/project_io.rpr — project, scene, shot, track, asset and .dind persistence contracts.
- src/timeline.rpr — frame timebase, clips, keyframes, interpolation and track validation.
- src/animation.rpr — exposure sheets, pose consistency, inbetween planning and onion-skin descriptors.
- src/animation_generation.rpr — diffusion request contracts, deterministic per-frame seeds, temporal windows, SVG frame/sequence generation and temporal QC gates.
- src/rig.rpr — skeleton hierarchy, IK chain and animation-principles contracts.
- src/spritesheet.rpr — sprite atlas layout, cell addressing, palette and dithering contracts.
- src/camera.rpr — virtual camera moves and Helios/Industar optical profiles.
- src/compositing.rpr — dependency-checked compositor graph contracts.
- src/color.rpr — grade controls, film-look metadata and ACES/HDR compatibility checks.
- src/render.rpr / src/delivery.rpr — render planning, mastering profiles and export admission; neither module is a codec or renderer.
- src/pipeline.rpr — production stages, evidence requirements and approval transitions.
- src/studio.rpr / src/native_ui_scene_v1.rpr — semantic studio workspace and UI scene contracts.
- src/dind.rpr — compact public application facade.
- ui/workspace.rpr — editable Reaper UI Builder design model.
- tests/dind_conformance.rpr — executable Reaper conformance suite.

## Run

Install the Reaper reference runtime from the Reaper repository, then run from the DIND checkout:

    python -m reaper --check main.rpr
    python -m reaper --check src/app.rpr
    python -m reaper tests/dind_conformance.rpr

The Python command starts Reaper's reference runtime. It is not DIND application source code. The main entry point accepts a JSON request path and writes a JSON response through Reaper's bounded host file API.

## Implemented in this source slice

- Validated project, scene, shot, track and asset records.
- Project save/load through the Reaper host file API.
- Frame-based sequence time, clip validation and deterministic scalar keyframe evaluation.
- 2D/3D/hybrid animation descriptors, pose checks, exposure-sheet coverage and inbetween planning.
- Deterministic diffusion job planning, prompt/sampler/ControlNet/LoRA descriptors, repeatable per-frame seeds and overlapped temporal windows.
- Executable vector SVG rendering for individual animation frames and short frame sequences, driven by keyframe channels.
- Skeleton/IK validation, squash-and-stretch/anticipation/inertia motion profiles, sprite atlas cell addressing and palette/dithering profiles.
- External temporal QC gates for CLIP similarity, LPIPS, SSIM, PSNR, flicker and identity drift evidence.
- Virtual-camera move data and Soviet-lens optical profiles.
- Compositor dependency graph validation.
- Color grade and mastering compatibility descriptors.
- Production-stage lifecycle, review evidence and handoff gates.
- Render planning, backend capability declarations and mastering/delivery profile validation.
- A semantic studio layout and editable UI design model.

## Production boundaries

This is an executable Reaper application core, not yet a production-ready NLE or Hollywood renderer. The semantic UI scene and UI Builder canvas are not a live native window/input loop.

Not yet connected: diffusion/ControlNet model execution, native timeline manipulation and drawing tools, live rig/IK solving, raster image-sequence writing, video demux/decode and playback, GPU compositor execution, 3D frame rendering/path tracing, physical cloth/fluid/particle solvers, actual ACES transforms and calibrated HDR scopes, recording/dubbing/mixing, ProRes/DNxHR/H.264/H.265 encoding, muxing, distributed render workers and cloud storage. Audio/DSP remains owned by VentuSample.

A diffusion plan is not a generated model frame. The SVG frame generator is a real vector renderer, but SVG output is not rasterized video. A profile that passes validation is not an encoded video. A render plan is not a rendered frame. A pipeline approval only records human-reviewed production evidence. These distinctions are preserved in the action results and capability ledger.
