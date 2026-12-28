# DIND Strict Offline Inference

## Real backend in this release

DIND can execute image/frame inference directly in-process through the installed Reaper ImageForge runtime. The implemented backend is PyTorch + Diffusers, using a local Diffusers model directory with Safetensors weights. Model loading is local-only. The executor does not call a local HTTP API, cloud provider, remote model downloader or external host.

Supported ImageForge tasks are text-to-image, image-to-image, inpainting, outpainting, diffusion upscaling and ControlNet, subject to the task list declared by the installed local model. It can create deterministic per-frame PNG outputs from a Reaper-authored frame manifest, use the previous generated frame as an image-to-image source, and persist SHA-256 frame provenance. CUDA, Apple MPS and CPU selection, plus the runtime's optional CUDA CPU-offload path, are used as provided by Reaper ImageForge.

## Offline policy

- HF Hub, Transformers and Diffusers offline flags are forced before runtime import.
- HF Hub, W&B, Comet and common update telemetry are disabled.
- TCP connect and DNS resolution are blocked for the duration of inference.
- Model ID must resolve to a directory under the configured local model store.
- Model index, ImageForge manifest and every Safetensors weight are SHA-256 locked before inference.
- Only local input references are accepted. `@previous` refers only to the immediately preceding generated frame.
- Seeds follow the explicit unsigned 64-bit formula `base_seed + frame_index * seed_stride`.
- Each output frame is validated as a PNG and recorded with dimensions, seed, byte count and SHA-256.
- No API key, captcha, remote URL or cloud provider field is accepted in the manifest.

## Install the local inference dependencies

Use the Reaper checkout/runtime that matches the DIND CI pin. Install its optional image inference extra using a PyTorch wheel compatible with the target machine:

```sh
python -m pip install -e 'path/to/Reaper[imageforge]'
```

Install or copy your own licensed Diffusers/Safetensors model into the local model store. DIND does not download, bundle or redistribute model weights.

## Lock and execute

First hash the installed local model files:

```sh
python tools/dind_offline_inference.py lock-models --models-dir /path/to/models/image
```

Have Reaper emit a `dind.offline_inference_request.v1` JSON manifest using `compile_offline_inference`. Validate without using the GPU:

```sh
python tools/dind_offline_inference.py run --manifest offline_request.json --dry-run
```

Only after reviewing the selected model, frame prompts, seed plan and local project paths:

```sh
python tools/dind_offline_inference.py run --manifest offline_request.json --approve
```

Frames and `run_manifest.json` are written under the manifest's project-local output directory. Existing run folders are never overwritten.

## Honest backend limits

The implemented DIND path is local Diffusers/Safetensors. It does not claim GGUF, ONNX Runtime, TensorRT, DirectML, dedicated ROCm, Vulkan-compute or Apple MLX execution. FP8 and INT4 quantized loading are not enabled by this path. ImageForge performs still-image diffusion, not optical-flow interpolation or video diffusion; a PNG sequence is not automatically a finished video. Those engines require separate adapters, compatibility tests, model-specific memory validation and target-hardware evidence before they can be marked supported.
