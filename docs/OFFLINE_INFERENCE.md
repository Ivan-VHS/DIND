# DIND Local / Offline Inference 1.0

## Guarantees and boundary

The DIND offline host is a local inference path. It does not register cloud providers, request API keys, solve captchas, download model weights, or call remote model endpoints. Its Python process sets common Hugging Face, W&B, Comet and OpenTelemetry opt-out variables and rejects non-loopback socket connections and DNS lookups during inference. The optional ComfyUI transport accepts only an HTTP loopback URL (`localhost`, `127.0.0.1` or `::1`); model checkpoints referenced by a workflow must exist under the configured local ComfyUI `models/` directory.

The DIND host cannot turn off telemetry or network activity inside an independently launched ComfyUI process or arbitrary third-party custom node. For a strict machine-wide offline guarantee, run that process under an OS firewall/network namespace that denies outbound traffic. DIND itself does not install firewall rules or silently change system networking.

No weights or optional ML runtimes are included in the repository. Runtime support is discovered at launch. A backend is selected only when its actual local execution provider is present. CPU fallback is off by default and is never silently selected after a requested GPU backend fails.

## Install and register local weights

Create a local-only configuration and model catalog:

```sh
cp config/offline_inference.example.json config/offline.local.json
cp models/catalog.example.json models/catalog.json
mkdir -p projects/offline models cache/dind-offline
```

Edit `config/offline.local.json` with local paths. The example config points `model_catalog` at `catalog.json`, matching the copied catalogue. Model paths in `models/catalog.json` are relative to `paths.model_root`. Each model record must pin the exact SHA-256 digest:

```json
{
  "schema": "dind.local_model_catalog.v1",
  "models": [
    {
      "id": "local-llm-q4",
      "format": "gguf",
      "path": "llm/local-model-q4_k_m.gguf",
      "sha256": "<64-character-sha256-of-the-local-file>",
      "quantization": "q4_k",
      "backend": "auto",
      "metadata": {"max_tokens": 512}
    }
  ]
}
```

For an MLX model, `path` names a local directory containing `config.json` and its local weight shards; the digest is computed over the sorted relative filenames and their file hashes. Do not put URLs, absolute paths or paths that escape the model root into the catalog.

Verify runtime packages without installing or downloading anything:

```sh
python tools/dind_offline_inference.py --config config/offline.local.json doctor
python tools/dind_offline_inference.py --config config/offline.local.json inventory
```

Optional packages can be installed from an operator-provided offline wheelhouse, for example `python -m pip install --no-index --find-links ./wheelhouse onnxruntime numpy llama-cpp-python`. Choose the correct package build for the machine; the example does not fetch packages.

## Executable inference routes

**ONNX Runtime** — feed a local `.npz` containing arrays whose names match the ONNX graph inputs. The result is another `.npz` archive:

```sh
python tools/dind_offline_inference.py --config config/offline.local.json run-onnx \
  --model local-image-model --inputs inputs/frame_0001.npz \
  --output outputs/frame_0001.npz --seed 721
```

**GGUF / llama.cpp** — local GGUF completion. `use_mmap` is enabled so the OS pages weights from local storage/NVMe into RAM on demand; `--gpu-layers` controls the number of layers to offload when the installed llama.cpp build supports that device:

```sh
python tools/dind_offline_inference.py --config config/offline.local.json run-gguf \
  --model local-llm-q4 --prompt "Describe the next animation key pose." \
  --output outputs/pose.json --seed 721 --context 4096 --gpu-layers 24
```

**Apple MLX** — local MLX model directory on macOS:

```sh
python tools/dind_offline_inference.py --config config/offline.local.json run-mlx \
  --model local-mlx-model --prompt "Describe the next animation key pose." \
  --output outputs/pose.json --seed 721 --max-tokens 512
```

**ComfyUI / diffusion and animation workflows** — this is an optional local loopback adapter, not a cloud provider. Set `comfyui.enabled=true`, use the local API endpoint, set `models_root` to the local ComfyUI `models/` folder, and export a real API-format workflow into the DIND project root. A companion `bindings` object maps only declared graph-node inputs to local context fields:

```json
{
  "bindings": {
    "prompt": {"node": "6", "input": "text", "context": "prompt", "type": "text"},
    "seed": {"node": "3", "input": "seed", "context": "seed", "type": "int"}
  }
}
```

The runner validates checkpoint, diffusion-model, CLIP, VAE, LoRA, ControlNet and upscale-model filenames against existing local model files before it submits the graph. All sampler inputs named `seed`, `noise_seed` or `random_seed` receive the supplied deterministic seed. Input images must be local project-relative paths.

```sh
python tools/dind_offline_inference.py --config config/offline.local.json run-comfyui \
  --workflow workflows/local_animation_api.json \
  --context-file requests/shot_001.json \
  --output-dir runs/shot_001
```

## Formats, quantization and device providers

- **GGUF** — the GGUF header and metadata are read locally; execution uses llama.cpp when installed. Existing Q4/Q5/Q8 model quantization is supported by compatible llama.cpp builds.
- **SafeTensors** — the header, tensor index and metadata are parsed without loading unsafe pickle data. Safetensors weights are used by a configured local model/runtime such as ComfyUI; the format alone is not a generic architecture/inference engine.
- **ONNX** — actual inference is performed through the installed ONNX Runtime provider.
- **FP8 / INT4** — the catalog records the quantization of weights already prepared by the operator. The host does not pretend to quantize arbitrary models or convert FP16 weights to FP8/INT4. Execution still requires a graph, model layout and installed provider that support that representation.
- **TensorRT, CUDA, DirectML, ROCm, Vulkan and CPU** — availability is detected from ONNX Runtime execution providers. The configured backend must be present. `auto` selects the highest-priority installed provider; set an explicit backend for reproducible deployment.
- **Apple MLX** — detected and used only on macOS with the local `mlx-lm` package and a valid local MLX model directory.

The runtime report distinguishes detected packages/providers from actual support of a particular model. A provider being installed does not prove that a given graph or quantization is executable on it.

## Cache, memory and determinism

- ONNX sessions use sequential execution, a bounded LRU and a configurable estimated resident-weight budget. Session eviction releases the session reference; a vendor runtime may retain internal allocator pools until its own cleanup.
- Content-addressed disk result cache keys include the model digest, inputs/prompt, selected runtime and seed. Its total size is capped by `runtime.disk_cache_mb` and old entries are evicted LRU-style.
- GGUF uses file-backed memory mapping; the OS manages local NVMe-to-RAM page caching. GPU layer offload is explicitly requested, not inferred.
- RAM and CUDA VRAM numbers are reported only when the corresponding local inspection package exposes them. DIND does not fabricate universal VRAM telemetry or claim to control ComfyUI's separate allocator.
- Seeds are passed explicitly to supported local engines and ComfyUI sampler nodes. Bit-identical output is not promised across different GPUs, drivers, kernels or runtime versions.

## Reaper API

`src/dind_offline.rpr` defines the immutable offline policy, local-model record validation and deterministic `dind.offline_inference_job.v1` work-order builder. `src/dind_main.rpr` exports these calls. The Reaper module prepares and validates local work; `tools/dind_offline_inference.py` is the host executor.

Run the acceptance tests:

```sh
python -m unittest tests.test_dind_offline_inference -v
python -m reaper --check tests/test_dind_offline.rpr
python -m reaper tests/test_dind_offline.rpr
```

No model files, workflow exports, audio, images, generated frames or third-party weights are bundled.
