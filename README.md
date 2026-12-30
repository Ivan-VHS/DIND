# DIND

DIND is the integrated video-editing, animation and production workspace. Its motion subsystem is **DIND Motion Studio**, a local-first frame animation and finishing toolchain with a versioned project contract.

## Motion Studio source package

The source package is stored in seven integrity-checked chunks so the complete source can be restored directly from this repository:

```sh
python tools/restore_motion_studio.py
cd motion-studio/source/dind-motion-studio
python -m pip install -e '.[test]'
dind-motion new my-shot.motion.json --name "My Shot"
dind-motion-studio
```

Requirements for rendering: Python 3.10+, Blender 4.x, FFmpeg with `libx265` (or `prores_ks` for ProRes), and FFprobe. GPU rendering requires a supported Blender backend and compatible driver. The starter profile targets 7680×4320 (8K UHD), 16-bit PNG intermediates and 10-bit HEVC delivery.

The project format supports frame-based timelines, deterministic transform keyframes, Blender scene/rig/action binding, skeletal landmark diagnostics, PNG sequence checks, local encode and final stream verification. Anatomy QA checks supplied rig metadata; it does not certify every rendered pixel, mesh, finger or pose. Rendering depends on the supplied scene, rig, weights, animation and local hardware.

## Architecture and integration

DIND owns the project format, Motion Studio UI, validation, keyframe evaluation, render orchestration and delivery receipts. Domain ownership remains with the peer projects:

- **Reaper** — bounded project validation and declarative render planning through its existing app registry.
- **Duck / Mora** — external-workbench discovery and project-scoped OS capabilities.
- **Blender** — actual 3D scene evaluation and rendering.
- **FFmpeg / FFprobe** — media encoding and verification.
- **VentuSample** — audio creation and mixing; DIND only muxes an approved final audio export.
- **Pytyliki / OPlague** — read-only host, GPU and driver readiness evidence.
- **Potreby** — deterministic fighter-motion hand-off.
- **Kaskad / Kungen** — optional camera calibration and authored movement references.
- **SAM** — fail-closed CI and release evidence.

These are versioned integration contracts. A contract is not a claim that a bidirectional live adapter already exists. See [Motion Studio integration](docs/MOTION_STUDIO_INTEGRATION.md).

## Neural, audio and visual integration foundation

The ecosystem inventory and initial routing layer are maintained in:

- `integrations/neural/registry.v1.json` — neural runtimes, model interfaces, contracts and readiness boundaries.
- `integrations/audio/capability-map.v1.json` — VentuSample, audio-domain adapters and system audio ownership.
- `integrations/visual/capability-map.v1.json` — procedural graphics, sprite animation, vision utilities and frame contracts.
- `integrations/video/pipeline-map.v1.json` — DIND timeline/render boundaries and missing native video backends.
- `integrations/dind_media_hub.rpr` — Reaper-language admission and routing policy.
- `tests/dind_media_hub.rpr` — executable policy fixtures.

These files catalog peer capabilities; they do not imply that external engines, model weights, device drivers or codecs have been copied into DIND or are already executable inside the studio. Neural execution is local/offline by default, and unverified or contract-only backends are rejected.

See [the ecosystem integration matrix](docs/INTEGRATION_MATRIX.md) for source ownership, status and remaining work.

## Repository

The subsystem extends DIND's goal of an integrated editor, animation timeline, versioned interchange and explicit repository adapters. It does not replace the wider video-editing roadmap or claim a full VFX compositor, neural video model, path tracer or ACES pipeline.

## Development checks

The Motion Studio workflow restores the pinned source package, verifies SHA-256, runs Python tests, builds the C11 contract library and runs CTest. Blender rendering is deliberately not run on shared CI runners.
