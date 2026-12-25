# DIND

**Reaper-native video, animation and compositing studio.**

DIND is a frame-based editing and production workspace for live-action, anime, hybrid 2D/3D, motion design, VFX and finishing. All authored application and domain logic in this repository is Reaper (.rpr). Declarative project manifests, schemas, assets and documentation are data/content rather than executable application code.

## Included in this foundation

- Versioned project-document contract with frame rate, dimensions, duration and color-space fields.
- Frame-based timeline validation, unique clip IDs, overlap analysis and timecode conversion.
- Scalar keyframe channels with hold, linear, ease-in, ease-out and smoothstep interpolation.
- Anime exposure sheets with genga, douga, breakdowns, holds, cel layers and frame lookup.
- Per-character rig constraints for bone lengths, pose geometry and frame-to-frame joint displacement checks.
- Storyboard shot records, virtual-camera movement vocabulary and Helios/Industar lens metadata.
- Numeric optical preset records for Helios-44-2, Helios-40, Industar-50-2 and Industar-61 L/Z.
- Editorial audio-cue records for dialogue, foley, score, ambience and effects.
- Deterministic 2D point-particle motion under constant acceleration.
- Acyclic compositor graph validation and deterministic topological ordering.
- Render-profile checks for image/video formats, bit depth, color-space and HDR combinations.
- Fail-closed render preflight that enumerates missing host capabilities.
- Semantic studio-shell model using black, white and signal yellow.
- Conformance suite and a sample hybrid 2D/3D anime short.

## Source layout

~~~text
main.rpr
src/
  core/contracts.rpr
  domain/project.rpr
  timeline/timeline.rpr
  animation/keyframes.rpr
  animation/storyboard.rpr
  animation/exposure.rpr
  animation/rig.rpr
  animation/optical_profiles.rpr
  audio/cues.rpr
  vfx/point_particles.rpr
  render/compositor.rpr
  render/pipeline.rpr
  ui/shell.rpr
  quality/gates.rpr
tests/conformance.rpr
examples/anime_short.rpr
~~~

## Run

From a checkout where the Reaper toolchain is available:

~~~sh
python -m reaper --check main.rpr
python -m reaper --check tests/conformance.rpr
python -m reaper tests/conformance.rpr
python -m reaper main.rpr
python -m reaper examples/anime_short.rpr
~~~

These commands invoke the current Reaper reference toolchain. They are not DIND application source; DIND's authored application logic remains .rpr.

## Honest rendering boundary

This foundation validates project, timeline, animation, storyboard, optics metadata, editorial audio cues, bounded point-particle kinematics, compositor graphs and render-plan data. It does **not** currently decode media, provide real-time playback, open a GPU device, run path tracing or physical VFX simulations, execute ACES transforms, master HDR, mix PCM audio, encode video, or render the native desktop UI.

dind_render_plan creates a deterministic plan and compares required capabilities with an explicit host grant list. Without the grants it returns BLOCKED; with them it returns READY_TO_SUBMIT. A plan is never reported as a completed render. An actual native media/render host still has to be implemented and tested.

Required host capabilities include media demux/decode and encode, frame scheduling, audio/video sync, native windowing, GPU raster and path tracing, particle/fluid/cloth/destruction solvers, camera tracking/stabilization, ACES/HDR, render queue, cancellation, artifact verification and crash recovery.

## Status

The import review is documented in docs/IMPORTED_ARCHIVE_REVIEW.md. The opaque 66 MiB LUT-like table and companion binary are not included as runtime assets because they have no canonical Reaper syntax or documented LUT encoding.

**Foundation stage — not production-ready.** src/quality/gates.rpr keeps native host integration and release-evidence requirements visible. A capability name, graph node or schema does not count as a working codec, simulator, renderer or GUI.
