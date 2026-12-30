# DIND

DIND is an integrated video, animation and cinematic production workspace. Its application logic is being consolidated around Reaper .rpr modules and versioned host contracts.

## AI video generation source extension

This branch adds a Reaper-native AI video planning and validation module:

- Versioned project-document contract with frame rate, dimensions, duration and color-space fields.
- Frame-based timeline validation, unique clip IDs, overlap analysis and timecode conversion.
- Scalar keyframe channels with hold, linear, ease-in, ease-out and smoothstep interpolation.
- Anime exposure sheets with genga, douga, breakdowns, holds, cel layers and frame lookup.
- Structured five-part positive prompt compilation with a separate negative prompt.
- Diffusion/flow-matching job contracts, bounded sampling, ControlNet/LoRA/reference conditioning and locked anchors.
- Ordered action phases, deterministic seed policies and overlapping temporal-window planning.
- Configurable identity/silhouette/pose/flicker/seam quality reports and strict host-result validation.
- Frame-sequence manifests, alpha/bit-depth checks, sprite-atlas geometry and verified export-package contracts.
- Per-character rig constraints for bone lengths, pose geometry and frame-to-frame joint displacement checks.
- Storyboard shot records, virtual-camera movement vocabulary and Helios/Industar lens metadata.
- Numeric optical preset records for Helios-44-2, Helios-40, Industar-50-2 and Industar-61 L/Z.
- Editorial audio-cue records for dialogue, foley, score, ambience and effects.
- Deterministic 2D point-particle motion under constant acceleration.
- Acyclic compositor graph validation with anime line-art, cel-shading, optical-flow, warp, roto/keying and finishing operators.
- Render-profile checks for image/video formats, bit depth, color-space and HDR combinations.
- Fail-closed render preflight that enumerates missing host capabilities.
- Semantic studio-shell model using black, white and signal yellow.
- Conformance suite and a sample hybrid 2D/3D anime short.

Main entry points in src/dind_ai_video.rpr:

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
  animation/prompt.rpr
  animation/generation.rpr
  animation/optical_profiles.rpr
  audio/cues.rpr
  vfx/point_particles.rpr
  render/compositor.rpr
  render/pipeline.rpr
  render/sequence.rpr
  ui/shell.rpr
  quality/gates.rpr
tests/conformance.rpr
tests/ai_generation.rpr
examples/anime_short.rpr
examples/anime_generation.rpr
docs/AI_GENERATION_PIPELINE.md
~~~

## Important runtime boundary

The module prepares validated provider job envelopes. It does not bundle model weights, call a provider, execute GPU inference, render pixels or encode a movie. Jobs remain in awaiting_provider_host until an external host adapter implements the declared capabilities. This branch is not a claim of a complete production AI video backend.

Required external host capabilities are network.provider_inference, gpu.tensor_compute, media.frame_store and media.video_encode. Optional host services include optical flow, temporal denoising, compositing, upscale and audio synchronization.

The source imports shared Reaper modules from a sibling Reaper checkout:

- ../../Reaper/stdlib/ai_primitives.rpr
- ../../Reaper/stdlib/gpu_render_compute.rpr

Expected workspace layout: workspace/DIND and workspace/Reaper.

## Validation fixture

The reference-runtime test is tests/dind_ai_video.rpr. Run it from an environment with Reaper installed:

~~~sh
python -m reaper --check main.rpr
python -m reaper --check tests/conformance.rpr
python -m reaper --check tests/ai_generation.rpr
python -m reaper --check src/animation/prompt.rpr
python -m reaper --check src/animation/generation.rpr
python -m reaper --check src/render/sequence.rpr
python -m reaper tests/conformance.rpr
python -m reaper tests/ai_generation.rpr
python -m reaper main.rpr
python -m reaper examples/anime_short.rpr
python -m reaper examples/anime_generation.rpr
~~~

The current build environment did not include the Reaper runtime, so the fixture is authored but has not been executed here. Structural checks and ZIP integrity are separate from runtime conformance.

## Project integration

This foundation validates project, timeline, animation, storyboard, optics metadata, editorial audio cues, bounded point-particle kinematics, structured prompts, AI generation jobs, temporal quality policies, anime compositor graphs, frame-sequence manifests and export plans. It does **not** currently run diffusion/flow-matching inference, load ControlNet/LoRA weights, estimate optical flow, composite pixel buffers, write PNG/EXR/WebP files, decode media, play back in real time, open a GPU device, execute ACES transforms, encode video or render the native desktop UI.

dind_render_plan, dind_generation_plan and dind_export_plan create deterministic plans and compare required services with explicit host grants. Missing services return BLOCKED; all dispatches require confirmation. READY_TO_SUBMIT is admission only: model inference, compositing, file writing and video encoding are not claimed to have executed. Completion validators require full frame counts, matching FPS/resolution, artifact references and host round-trip/integrity attestations.

Required host capabilities include diffusion/flow-matching inference, deterministic seed control, temporal reference caching, ControlNet pose/depth/canny, LoRA/reference-atlas loading, optical flow and interpolation, PNG/EXR/WebP and alpha writers, JSON manifest and sprite-atlas packers, pixel-buffer compositing, media demux/decode and video/audio encode, frame scheduling, audio/video sync, GPU rendering, VFX solvers, ACES/HDR, cancellation, artifact verification and crash recovery.

## Status

The import review is documented in docs/IMPORTED_ARCHIVE_REVIEW.md. The opaque 66 MiB LUT-like table and companion binary are not included as runtime assets because they have no canonical Reaper syntax or documented LUT encoding. The AI anime/video generation contracts and remaining model-host gates are documented in docs/AI_GENERATION_PIPELINE.md.

**Foundation stage — not production-ready.** The Reaper source layer contains validated AI-generation and export contracts, not an operational diffusion engine or production renderer. A capability name, graph node, quality report schema or export plan does not count as a working model, codec, compositor or GUI.
