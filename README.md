# DIND

**DIND is a Reaper-native video, animation and film-production studio.** Product behavior and application policy are authored in Reaper `.rpr` files. The first increment establishes the project, timeline, animation, camera, media, compositing, color, render and external-engine contracts.

> **Current status: foundation / contract implementation. Not production-ready.** The repository currently contains the Reaper application layer and conformance fixtures. It does not yet contain a native video decoder/encoder, GPU renderer, 2D/3D scene renderer, physics solver, camera-tracking engine, ACES transform implementation or finished desktop host. A validated render request is not a rendered movie.

## Product rules

- Reaper `.rpr` is the only application implementation language in this repository.
- External repositories retain ownership of their domains. DIND consumes versioned contracts and host capabilities; it does not silently duplicate their engines.
- Host operations are deny-by-default. Import, render, export and persistent changes require the appropriate capability and explicit approval.
- Frame timing uses integer frame indices and rational frame rates to avoid accumulated floating-point drift.
- Missing GPU sensors remain unknown. Telemetry is read-only and never grants device-control authority.

## Run the contract layer

Install the Reaper toolchain from the sibling repository, then run from the DIND root:

~~~sh
python -m pip install -e ../Reaper
python -m reaper src/dind/main.rpr
python -m reaper tests/contracts.rpr
~~~

The conformance file checks pure Reaper contracts only. It does not certify codec support, GPU execution, desktop rendering, realtime playback or master export.

## Current modules

- `src/dind/app_shell.rpr` — page/action model and host permission gate.
- `src/dind/domain/project.rpr` — project, canvas, frame-rate and audio-profile contract.
- `src/dind/domain/media.rpr` — imported-media descriptors and ingest plan.
- `src/dind/domain/timeline.rpr` — tracks, clips, time ranges and rational playback speed.
- `src/dind/domain/animation.rpr` — deterministic frame/keyframe contracts.
- `src/dind/domain/camera.rpr` — camera/lens metadata, including Soviet lens profiles.
- `src/dind/domain/color.rpr` — ACES/HDR configuration contract.
- `src/dind/domain/compositor.rpr` — node graph validation and deterministic topological ordering.
- `src/dind/domain/render.rpr` — bounded export request admission.
- `src/dind/integrations/audio_bridge.rpr` — offline-only VentuSample bridge contract.
- `src/dind/integrations/gpu_bridge.rpr` — DAK GPU capability and OPlague read-only telemetry boundary.
- `src/dind/integrations/performance.rpr` — bounded host observation and resource-budget planning.

## Build maturity gates

Before calling DIND production-ready, the project must add and execute: a native media ingest/decode path; frame cache and proxy manager; timeline playback host; GPU/CPU compositor; 2D drawing and vector/paint engine; 3D scene, shading and path-tracing backend; tracking/stabilization; animation rig and interpolation tools; simulation backends; color transforms and HDR output; audio synchronization; export/encode adapters; crash recovery; project interchange; UI accessibility; and automated golden-frame/audio/video tests.

Every capability must be backed by an implementation, tests and a host execution receipt. A feature name or contract alone is not evidence that the feature works.
