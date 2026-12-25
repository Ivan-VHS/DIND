# DIND — Digital Image & Narrative Director

**DIND** is a Reaper .rpr-authored production workspace for animation, video and post-production projects.

The application logic is written in .rpr. Reaper is the language runtime; there is no Python, JavaScript, C, C++ or Rust application implementation in this repository.

## Run

Requirements: Python 3.10+ and the Reaper language runtime.

~~~sh
python -m reaper DIND.rpr
~~~

Create a project, choose an exact frame rate and resolution, then use the command prompt:

- scene, shot — scene and shot breakdown.
- track, asset, clip — multitrack timeline metadata and media references.
- task, task-status — department workflow and state transitions.
- review, review-status — revision review and approval.
- check, show, summary — project validation and production overview.
- render-plan — deterministic half-open frame-range chunk planning.
- delivery — project delivery manifest.
- save, help, quit — session commands.

Project files are versioned JSON data written by the Reaper host's explicit write_json service. Timeline positions are integer frame indices. Frame-rate declarations are rational (including 24000/1001, 30000/1001 and 60000/1001). Timecode helpers use nominal integer frame rates; SMPTE drop-frame notation is not implemented.

## Implemented in this repository

- Versioned project, scene, shot, track, clip and asset records.
- Rational frame-rate validation, frame/timecode conversion and rate rescaling.
- Multitrack clip metadata with source in-points, half-open frame ranges and layer order.
- Department tasks with validated transitions and event/revision increments.
- Shot readiness gates, approval records and structural project validation.
- Deterministic render chunk manifests and project delivery manifests.
- An explicit capability catalogue that distinguishes implementation from host/backend requirements.

## Not represented as completed

The .rpr application currently provides a local command-driven project and pipeline manager, **not** a finished nonlinear video editor or a pixel renderer. The following require separately implemented and qualified host backends and are reported as unavailable/backend-required:

- Native desktop windows, tablet input, drawing surface, light table and real-time media playback.
- Video/audio decoding, editing preview, audio DSP, dubbing, foley and final mixing.
- Frame drawing, tween generation, 2D/3D rigs, modeling, simulation, motion capture and virtual production.
- Node-based VFX, chroma key, tracking, rotoscoping, optical flow and frame interpolation.
- Executed ACES/HDR transforms, LUT processing, GPU path tracing and 8K image rendering.
- ProRes/DNxHR encoding, final audio/video master export, cloud rendering and render-farm execution.

A selected profile such as master_8k is a delivery target declaration; it does not create an 8K master. A render job is persisted with blocked_backend until a real renderer/encoder adapter exists. Likewise, acescg and hdr10 are project metadata labels until a conformant color-management engine is connected.

## Verification

~~~sh
python -m reaper tests/dind_conformance.rpr
~~~

The conformance program verifies project construction, frame arithmetic, scene/shot linkage, track and asset references, legal task transitions, shot readiness, review approval, render chunk boundaries and truthful backend status.

## Repository layout

- DIND.rpr — executable application entry point.
- src/dind_app.rpr — interactive command workflow.
- src/dind_core.rpr — project model, timeline contracts and production gates.
- tests/dind_conformance.rpr — executable conformance fixture.
- .github/workflows/dind-rpr.yml — Reaper runtime conformance check.

The product is intentionally explicit about maturity: project/pipeline management is implemented; creative rendering and media I/O are gated by real backend evidence.
