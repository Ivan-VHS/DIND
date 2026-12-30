# DIND

**DIND** is a Reaper-first video, animation and anime-studio project. All product and domain logic in this repository is authored in canonical .rpr.

## Reaper source modules

| Module | Scope |
|---|---|
| project.rpr | project v2, tracks, assets, shots |
| timeline.rpr | frame-accurate clips and edit operations |
| animation.rpr | keyframes and interpolation |
| exposure_sheet.rpr | genga, douga, cleanup and paint exposures |
| camera.rpr | virtual-camera data and path sampling |
| optics.rpr | Helios/Industar preset metadata |
| anatomy.rpr | numeric rig and joint-limit validation |
| composite.rpr | compositing-layer descriptors |
| vfx.rpr | basic 2D point-particle kinematics |
| audio.rpr | editorial audio-cue metadata |
| render.rpr | output-profile validation (metadata only) |
| pipeline.rpr | capability and production-gate registry |

## Honest current state

The authoring model and metadata contracts are Reaper source. They do not yet constitute a full nonlinear editor or a rendered-media pipeline. The repository does not currently ship a media decoder, playback engine, desktop editing UI, pixel compositor, ACES/HDR transform, audio DSP engine, cloth/fluid/rigid-body solver, 3D path tracer or video encoder.

The supplied pseudo-.rpr LUT table and opaque binary bank were reviewed but not imported: they contain no documented pixel/LUT encoding and the pseudo-source is not valid canonical Reaper syntax. See docs/IMPORT_NOTES.md.

## Verify

Install the pinned Reaper reference runtime and run:

    python -m reaper --check src/dind/main.rpr
    python -m reaper tests/core_smoke.rpr

The current Reaper reference runtime is Python-hosted. This is a validation/runtime dependency, not DIND application source. The native C17 AOT backend remains a bounded subset and is not yet sufficient to ship this whole application as a native standalone binary.

See docs/ARCHITECTURE.md and docs/PRODUCTION_GATES.md.
