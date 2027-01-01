# DIND production gates

## Current source-level delivery

The .rpr implementation establishes the application's data and policy core: project contracts, exact frame-time calculations, media references, timeline integrity, animation exposure/keyframe validation, acyclic compositing dependencies, export-profile checks, task lifecycle and delivery preflight.

A successful source check means that the Reaper program and its modeled data pass the implemented rules. It does not mean that source media has been decoded, a frame has been drawn, a GPU kernel has run, audio has been mixed, or a master file has been written.

## Required host capabilities

| Area | Host capability still required | Evidence required before marking complete |
|---|---|---|
| Interactive studio | Window/event/input/render backend | Launchable application, keyboard/focus/accessibility tests and real screenshots |
| Media ingest | Filesystem permission, demuxer and decoders | Real media fixtures, metadata probing and decode tests |
| Timeline playback | Clock, audio/video scheduling and frame cache | Measured playback stability, seek accuracy and A/V sync |
| 2D animation | Drawing surface, tablet input, cels and exposure storage | Pencil test, onion skin, frame stepping and saved project round-trip |
| 3D/CGI | Scene representation, geometry, materials, renderer and asset IO | Known-scene reference renders and numerical comparisons |
| Compositing/VFX | Pixel buffers, masks, tracking, keying and node evaluator | Image-difference tests for each operator and graph execution |
| Color/DI | Color transforms, LUT parser, HDR display path and scopes | ACES/Rec.709 reference charts and calibrated-display review |
| Audio | Decode, DSP, mixer, loudness and sample-accurate export | EBU R128/true-peak and sync fixtures |
| Mastering | ProRes/DNxHR/H.264/H.265/EXR encoders | Reopenable masters, metadata validation and playback on independent decoders |
| Render farm | Worker transport, persistent queue and artifact storage | Retry, resume, checksum, failure-isolation and throughput tests |

## Release acceptance

A production release must not be declared until all of the following are evidenced:

1. Reaper source checks and the DIND .rpr conformance fixture pass on the supported Reaper runtime.
2. Project, clip, exposure, keyframe and graph fixtures include positive, negative, boundary and malformed cases.
3. A real host renderer executes a render job and writes a verifiable output artifact.
4. Exported video/audio masters reopen successfully in at least two independent readers.
5. 4K and 8K workloads have recorded memory, frame-time, thermal and crash-recovery measurements.
6. Color and audio outputs pass independent reference checks.
7. The interactive application passes accessibility, DPI, keyboard, recovery and long-session tests.
8. The exact release commit and its CI evidence are recorded.

Until those gates pass, capabilities that depend on absent host services remain planned/integration-required, not implemented.


## AI anime and video generation

The Reaper source layer now validates prompt blueprints, diffusion/flow-matching jobs, ControlNet/LoRA/reference conditioning, locked anchor seeds, phase tracks, temporal windows, frame-sequence manifests and sprite-atlas layouts. It also exposes capability-gated compositing and export plans.

Additional release evidence is required before this area can be described as an operational generator:

1. A model host must load real diffusion or flow-matching weights and return a complete frame sequence for a submitted job.
2. Pose/depth/canny ControlNet and LoRA/reference-atlas conditioning must be verified against real fixtures.
3. Long shots must pass anchor-identity, pose-drift, flicker and cross-window seam checks.
4. Optical-flow and morph interpolation must pass frame-difference and motion-continuity checks.
5. PNG/EXR/WebP sequence, alpha channel, JSON manifest and sprite atlas must be written and reopened from disk.
6. GPU memory, throughput, thermal behavior, cancellation and interrupted-window resume must be measured on supported hardware.

The planner's `ready_for_model_dispatch` and `ready_for_export_dispatch` statuses mean only that contracts and advertised host capabilities passed preflight. They do not mean inference or export has run.
