# DIND — Digital Image & Narrative Director

DIND is an integrated video, animation and cinematic production workspace. Its application logic is being consolidated around Reaper .rpr modules and versioned host contracts.

## AI video generation source extension

This branch adds a Reaper-native AI video planning and validation module:

- text-to-video, image-to-video, video-to-video, keyframe-to-video and storyboard-to-video request modes;
- video diffusion, transformer, flow-matching, autoregressive and hybrid model descriptors;
- overlapping temporal windows, anchor frames, deterministic frame seeds and frame-rate-locked timestamps;
- identity/consent and model/dataset/license provenance contracts;
- image, pose, depth, canny, optical-flow, segmentation, camera and mask conditioning references;
- keyframe interpolation, temporal attention and embedding similarity using Reaper AI primitives;
- GPU tensor/render-target descriptor validation and FP16/FP8/INT8/INT4 precision declarations;
- per-frame checksum/model-hash verification, quality gates and delivery manifest preparation.

Main entry points in src/dind_ai_video.rpr:

- build_generation_job(request, provider)
- build_film_plan(project_id, provider, shot_requests)
- build_temporal_windows(frame_count, window_frames, overlap_frames)
- plan_window_frames(request, window)
- interpolate_keyframe(left, right, frame_index, curve)
- build_delivery_manifest(job, frame_results, quality_limits)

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
python -m reaper --check tests/dind_ai_video.rpr
python -m reaper tests/dind_ai_video.rpr
~~~

The current build environment did not include the Reaper runtime, so the fixture is authored but has not been executed here. Structural checks and ZIP integrity are separate from runtime conformance.

## Project integration

DIND consumes versioned public contracts and artifacts rather than importing private implementation files from peer repositories. See docs/AI_VIDEO_GENERATION_V1.md for the module's schemas, security boundary, temporal policy, provenance requirements and production acceptance gates.

The visual design follows Duck/Mora's restrained black, white and signal-yellow palette.
