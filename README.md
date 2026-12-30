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

- `project`: project id/title, kind, style, fps, dimensions and color space.
- `scenes`: ordered scene records with slugline/story beat, location/time and sound prompts.
- `shots`: shot ids, scene references, framing, staging, blocking, camera direction, keyframes, motion, VFX and lighting.
- `characters`: canonical designs with revision, face/body/silhouette/costume/palette, signature features, references and invariants.
- `director`, `grade`, `audio`, `provider`, `workflow`, `delivery`: explicit production profiles.

See `tests/test_dind_studio.rpr` for an executable example fixture.

## Execution contract

The Reaper module creates deterministic `dind.job.v1` work orders. It does not claim that a plan is a rendered film.

A separately installed and permissioned **DIND Host Adapter** must:
- validate provider workflow graphs and required model capabilities;
- require approval for generation, motion, VFX, grade, sound and encode actions;
- submit, poll, cancel and resume provider jobs with idempotency keys;
- resolve dependent video chunks by passing the preceding chunk's final frame;
- retrieve media and QC evidence, verify checksums and persist artifact manifests;
- run media processing, compositing, audio DSP, encoding and muxing.

A job stays host-required until the adapter returns an artifact and evidence. Failed or incomplete jobs must not be represented as completed masters.

## Runtime

With the Reaper runtime installed:

```sh
python -m reaper --check dind_studio.rpr
python -m reaper tests/test_dind_studio.rpr
```

The compiler/runtime must be present to execute the acceptance test. Structural inspection alone is not a substitute for compiler validation or a real provider render.

## Advanced prompt-to-video engine

The advanced Reaper-native prompt-to-video extension is available at
`src/ai_video_v4/dind_main.rpr` (engine 4.1.0), with compatibility entry
points exposed from `src/dind_main.rpr`.

The prompt-first path turns a free-form prompt into an approved storyboard
request, validates model-produced shot plans, then builds provider-neutral
generation, continuity, animation, VFX/compositing, NLE and delivery plans.
Provider contracts include local ComfyUI, Comfy API v2 and generic asynchronous
HTTP adapters.

See [AI Video Engine 4.1 integration](docs/AI_VIDEO_ENGINE_4_1.md) for the
source map, examples, test entry point and execution boundaries. The engine
plans and validates jobs; actual inference, media transfer, compositing and
encoding remain responsibilities of an explicitly configured and approved
DIND Host Adapter.
