# DIND: Reaper-Native AI Video and Animation Studio

DIND is a Reaper-native project for animation, editorial and production workflow design. All application source in this repository is written in canonical Reaper .rpr.

The first implementation increment establishes an executable reference-runtime domain model:

- Versioned project, sequence, track, asset and clip records.
- Frame-based timebase with rational frame rates, including 24000/1001.
- Multitrack clip validation, lane collision checks, clip movement and source trimming.
- Storyboard shots, exposure sheets, animation keyframes and timing validation.
- Production dependency graph, bounded job lifecycle and compositor graph validation.
- Master-profile validation for ProRes, DNxHR, H.264/H.265, AV1 and OpenEXR.
- A black / white / signal-yellow studio interface contract and department catalogue.

## Source layout

- dind.rpr — application facade, starter project and release-readiness report.
- dind/core.rpr — studio catalogues, capability boundaries and UI contract.
- dind/timeline.rpr — sequence, track, asset and editorial timeline model.
- dind/animation.rpr — shots, storyboard panels, exposure sheets and keyframes.
- dind/pipeline.rpr — production DAG, job lifecycle, compositor graph and render-profile contracts.
- tests/dind_smoke.rpr — reference-runtime smoke and boundary checks.

## Run with Reaper

Install Reaper from its source checkout using the instructions in that repository, then run from the DIND checkout:

~~~sh
python -m reaper --check dind.rpr
python -m reaper --check tests/dind_smoke.rpr
python -m reaper tests/dind_smoke.rpr
~~~

The Python command starts Reaper's existing reference interpreter; it is not application source. DIND's application and domain logic remain .rpr.

## Engine boundaries

A project record or render profile is not a media engine. The capability catalogue deliberately marks the following services unavailable or adapter-required:

- Real video/audio decoding and encoding.
- GPU frame rendering, 3D path tracing and VFX pixel execution.
- ACES colour transforms and HDR mastering.
- A live native GUI renderer, media viewer and interactive timeline.
- Crash-safe asset storage, autosave and render-farm scheduling.
- Audio DSP and sound rendering, which remain delegated to VentuSample through a future versioned adapter.

A render profile can be validated before submission, but render admission fails closed unless a real frame renderer, encoder and explicit confirmation are supplied by the host. The release-readiness report lists missing services instead of advertising them as complete.

## Current maturity

This is an initial Reaper reference-runtime foundation, not yet a production NLE, animation renderer, VFX compositor or 8K mastering system. A production claim requires real media engines, deterministic pixel processing, persistent project and asset storage, interactive UI workflows, undo/redo, crash recovery, format-specific acceptance tests and supported-platform evidence.

The next implementation stages are:
1. Add a host-rendered interactive editor surface and a persistent, crash-safe project store.
2. Implement real media probing, decode, proxy generation and frame-accurate playback.
3. Add deterministic frame composition, masks, keying, roto and tracking engines.
4. Add 2D drawing/cel workflows, exposure-sheet editing, rigging and 3D scene integration.
5. Add tested colour transforms, HDR scopes and delivery-grade mastering.
6. Connect VentuSample for dialogue, Foley, sound design and audio mastering.
7. Add job scheduling, checkpoints, cancellation, review/approval, localization and render-farm adapters.
