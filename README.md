# DIND

**Reaper-native video, animation and compositing studio.**

DIND is a frame-based editing and production workspace for live-action, anime, hybrid 2D/3D, motion design, VFX and finishing. All authored application and domain logic in this repository is Reaper (.rpr). Declarative project manifests, schemas, assets and documentation are data/content rather than executable application code.

## Included in this foundation

- Versioned project-document contract with frame rate, dimensions, duration and color-space fields.
- Frame-based timeline validation, unique clip IDs, overlap analysis and timecode conversion.
- Scalar keyframe channels with hold, linear, ease-in, ease-out and smoothstep interpolation.
- Anime exposure sheets with genga, douga, breakdowns, holds, cel layers and frame lookup.\n- Structured positive/negative prompt compilation with an explicit five-section anime prompt blueprint.\n- Diffusion and flow-matching job contracts, bounded step budgets, locked seeds, controlled jitter and ControlNet/LoRA/reference-atlas inputs.\n- Sorted action-phase tracks and overlapping temporal-window plans for shot-level continuity.\n- Frame-sequence manifests, alpha/bit-depth validation, sprite-atlas geometry and multi-artifact export preflight.
- Per-character rig constraints for bone lengths, pose geometry and frame-to-frame joint displacement checks.
- Storyboard shot records, virtual-camera movement vocabulary and Helios/Industar lens metadata.
- Acyclic compositor graph validation and deterministic topological ordering, including line-art, cel-shading, optical-flow, warp, roto and finishing operator types.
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
python -m reaper examples/anime_short.rpr\npython -m reaper examples/anime_generation.rpr
~~~

These commands invoke the current Reaper reference toolchain. They are not DIND application source; DIND's authored application logic remains .rpr.

## Honest rendering boundary

This foundation validates project, timeline, animation, storyboard, structured prompts, AI generation jobs, temporal windows, compositor graphs, frame-sequence manifests and export plans. It does **not** currently run diffusion/flow-matching inference, load ControlNet or LoRA weights, generate pixels, perform optical-flow estimation, composite image buffers, write PNG/EXR/WebP files, decode media, provide real-time playback, open a GPU device, execute ACES transforms, encode video, or render the native desktop UI.

dind_render_plan, dind_generation_plan and dind_export_plan create deterministic plans and compare required capabilities with an explicit host grant list. Missing services return BLOCKED; available services still require explicit confirmation. READY_TO_SUBMIT is only admission to a host. Plans remain plan-only and never report that inference, compositing, file writing or rendering has happened. An actual model/media/render host still has to be implemented and tested.

Required host capabilities include diffusion and flow-matching inference, deterministic seed control, temporal reference/window caching, pose/depth/canny ControlNet, LoRA/reference-atlas loading, optical flow and interpolation, PNG/EXR/WebP writers, alpha support, JSON manifests, sprite-atlas packing, pixel-buffer compositing, media demux/decode and encode, frame scheduling, audio/video sync, native windowing, GPU raster/path tracing, VFX solvers, camera tracking/stabilization, ACES/HDR, render queue, cancellation, artifact verification and crash recovery.

## Status

**Foundation stage — not production-ready.** The Reaper application layer now contains test fixtures and machine-readable admission contracts for AI anime/video generation and delivery. It is not yet an operational generator: a capability name, graph node or schema does not count as a working model, codec, pixel compositor, simulator, renderer or GUI. See docs/AI_GENERATION_PIPELINE.md and src/quality/gates.rpr.
