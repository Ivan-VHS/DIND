# DIND AI Video Generation v1

**Status:** Reaper source module and reference-runtime fixture; external inference adapter required.

## Purpose

The module adds a provider-independent planning and validation layer for generative video and frame-by-frame animation. It covers:

- text-to-video, image-to-video, video-to-video, keyframe-to-video and storyboard-to-video request contracts;
- video diffusion, video-transformer, flow-matching, autoregressive and hybrid model descriptors;
- checkpoint/model hashes, precision declarations, LoRA references, prompts and dataset/license provenance;
- identity/consent gates for fictional characters, self-owned likenesses and licensed performers;
- 24/60fps and other declared frame rates, dimension limits, color-space and HDR profile validation;
- deterministic per-frame seeds, overlapping temporal windows, anchor frames, temporal context and identity/motion weights;
- image, pose, depth, canny, optical-flow, segmentation, camera, mask and reference-clip conditioning declarations;
- keyframe interpolation curves and bounded temporal attention using Reaper AI primitives;
- GPU tensor/render-target capability descriptors using the Reaper GPU contract;
- quality gates for flicker, identity drift, motion residual, LPIPS, SSIM and prompt/frame alignment;
- checksummed frame-result validation and a delivery manifest for later mux/encode stages.

## Reaper integration

The source is canonical Reaper .rpr syntax. It imports shared Reaper contracts from the sibling source checkout:

- ../../Reaper/stdlib/ai_primitives.rpr
- ../../Reaper/stdlib/gpu_render_compute.rpr

Expected workspace layout: workspace/DIND and workspace/Reaper. Do not duplicate these standard-library modules inside DIND.

Run the fixture from a checkout with the Reaper reference runtime available:

~~~sh
python -m reaper --check tests/dind_ai_video.rpr
python -m reaper tests/dind_ai_video.rpr
~~~

The fixture prints DIND_AI_VIDEO_V1:PASS only when the reference runtime executes all assertions.

## Execution boundary

This module validates requests and produces deterministic job envelopes. It does not ship video foundation-model weights, train a diffusion/transformer model, download checkpoints, call a provider, run GPU inference, synthesize optical flow, execute ControlNet, render pixels, simulate physics, mix audio, or encode a movie. The generated job state is awaiting_provider_host; it is deliberately not running or complete.

A host adapter must implement and advertise the following capabilities before dispatch is enabled:

- network.provider_inference — authenticated provider calls with secret references resolved outside .rpr source;
- gpu.tensor_compute — validated device selection, memory budgeting, model loading, batched inference and device-loss recovery;
- media.frame_store — atomic frame writes, hashes, resumable frame/window state and cache eviction;
- media.video_encode — container/codec mux and metadata/provenance output;
- optional media.audio_sync, vfx.optical_flow, vfx.temporal_denoise, vfx.compositor and media.upscale services.

Provider adapters must map a provider's own model/API schema to this versioned DIND contract. Do not store API keys in source, projects, logs, prompt manifests or delivery manifests. Credentials are represented by credential_ref only.

## Temporal production policy

Generate in overlapping temporal windows, preserve anchor frames at declared intervals, and carry reference/identity context across window boundaries. Reconcile overlaps before final frame acceptance. Optical-flow warping and temporal attention are declared controls; this module does not fabricate those outputs. Quality metrics are supplied by the host's measured evaluator and are compared with project-owned limits. Metric values in tests are synthetic fixtures, not measured model performance.

## Delivery and provenance

Every accepted frame must include a stable frame index, deterministic seed, asset reference, SHA-256 checksum and exact model hash. The delivery manifest preserves project/sequence/shot IDs, profile, frame references, checkpoint, dataset provenance, license and watermark policy. The manifest state remains frames_verified_manifest_pending_host_encode until a host encoder completes and verifies the final file.

## Maturity and non-claims

The included Reaper module is executable planning/validation logic, not a standalone AI video model. A successful source/runtime fixture proves only the tested contract behavior. It does not prove cinematic quality, 8K performance, temporal consistency on real footage, model availability, GPU support, codec licensing or production readiness. Full production requires a concrete inference provider/host implementation, hardware benchmarks, end-to-end render tests, model/license review and codec/export conformance.
