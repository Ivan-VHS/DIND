# DIND AI Production Studio 5.2

Reaper-native production control plane for AI anime, animation, cartoons and films.

DIND Studio is a local-first video-editing and animation-workbench foundation. This release refreshes the studio shell with a high-contrast charcoal / warm-white / signal-yellow visual system while preserving the editing workflow.

## Included in v0.1.1

## Visual intelligence v1

DIND now exposes a director-aware Reaper module for structured art direction, character-locked keyframe prompts, deterministic frame seeds, visual quality gates, bounded repair plans and curated feedback events. See [Visual Intelligence v1](docs/VISUAL_INTELLIGENCE_V1.md). Quality reports still require a configured vision-QC provider or human review; feedback does not silently retrain model weights.

## Production pipeline

## Honest capability boundary

This is an early browser-first studio release, not a finished Hollywood/VFX/CGI pipeline. True ACES/DI mastering, HDR/EXR/DPX/ProRes delivery, 8K production qualification, full cel-animation exposure sheets, rigging, camera tracking, path tracing and physical simulations are not implemented in this release. The browser exporter is WebM, and output quality depends on the browser and device.

## Reconstruct the source archive

The XZ release archive is stored as ordered binary parts under `releases/`.

### Linux / macOS

```sh
cat releases/DIND-Studio-0.1.1.tar.xz.part* > DIND-Studio-0.1.1.tar.xz
sha256sum DIND-Studio-0.1.1.tar.xz
tar -xJf DIND-Studio-0.1.1.tar.xz
cd dind-app
npm install
npm run dev
```

Expected SHA-256 for the reconstructed `tar.xz`:

```
d0e3bd93bd28e6628980e5143d4968f4ca644d697bfe8d4634c941dc7c2e145e
```

### Windows PowerShell

```powershell
$parts = Get-ChildItem .\releases\DIND-Studio-0.1.1.tar.xz.part* | Sort-Object Name
$out = [IO.File]::Create(".\DIND-Studio-0.1.1.tar.xz")
try {
  foreach ($part in $parts) {
    $bytes = [IO.File]::ReadAllBytes($part.FullName)
    $out.Write($bytes, 0, $bytes.Length)
  }
} finally {
  $out.Dispose()
}
Get-FileHash .\DIND-Studio-0.1.1.tar.xz -Algorithm SHA256
tar -xJf .\DIND-Studio-0.1.1.tar.xz
Set-Location .\dind-app
npm install
npm run dev
```

## Repository structure inside the archive

```text
dind-app/
  src/                  application and editor modules
  tests/                timeline tests
  docs/                 capabilities, integrations and design system
  integrations/         versioned Reaper and VentuSample contracts
  .architecture/        module and pipeline contracts
  .ecosystem/            ecosystem component manifest
  .github/workflows/     CI workflow
  README.md
  ARCHITECTURE.md
  package.json
```

## Integration ownership

- **Reaper** — language/compiler and typed automation contracts; runtime integration is not claimed by this release.
- **VentuSample** — offline audio/DSP ownership; runtime integration is not claimed by this release.
- **Duck** — future native packaging and desktop integration.

See `docs/CAPABILITIES.md`, `docs/INTEGRATIONS.md` and `docs/DESIGN_SYSTEM.md` in the archive for the implementation boundary and design details.

DIND owns the creative context and review workflow; Reaper owns model loading and inference. The service does not bundle foundation-model weights. Generated stills are candidate assets, not finished animated shots. See [ImageForge integration v1](docs/IMAGEFORGE_INTEGRATION_V1.md) and [Visual Creator v1](docs/VISUAL_CREATOR_V1.md).


Reaper-native still-image orchestration is exposed in \`src/ai_image_v1/dind_imageforge.rpr\` and from both DIND Studio APIs. Its contract fixture is \`tests/test_dind_imageforge.rpr\`:

~~~sh
python -m reaper tests/test_dind_imageforge.rpr
~~~


## Reaper-native Image-First Hybrid Anime Pipeline

- `src/dind_hybrid_anime.rpr` is the canonical project/character/shot request.
- `src/dind_hybrid_production.rpr` compiles the identity bible, four-layer prompts, ImageForge keyframe jobs, Wan I2V/pose-animation routes, temporal contracts, QC gates, edit plan and delivery plan. Reaper remains the application-logic source of truth.
- `examples/hybrid_anime.rpr` emits the Reaper-compiled host request; `tests/test_dind_hybrid_production.rpr` exercises the pipeline compiler.
- `tools/dind_hybrid_pipeline.py` is infrastructure only. It consumes the Reaper-generated prompts, seeds and shot routes, calls approved ComfyUI workflows, and performs FFmpeg media operations.
- Run `python -m reaper --check examples/hybrid_anime.rpr`, then `python -m reaper examples/hybrid_anime.rpr > hybrid_request.json`. Use `--dry-run` first; actual inference requires a configured local GPU host and explicit `--approve`.

See [Image-First Hybrid Pipeline](docs/IMAGE_FIRST_HYBRID_PIPELINE.md) for model workflow exports, local setup, QC limits and delivery instructions.

## Reaper-only short-anime execution path

- `src/dind_short_anime.rpr` contains the creative brief, consistent courier design, three shots, frame ranges and deterministic seeds.
- `examples/short_anime.rpr` calls the DIND API and emits its dispatch manifest; Reaper remains the only application-logic language.
- The infrastructure-only host adapter and its tests are distributed as `tools/source_bundle.part-00` through `part-04`. Install with `python tools/assemble_source_bundle.py --extract`.
- ComfyUI performs GPU inference; FFmpeg assembles and muxes the MP4; VentuSample supplies the mastered WAV. Optional Pytyliki/OPlague/Potreby data is imported only as bounded evidence or conditioning metadata; Kaskad records computational observations; DAK/Mora and SAM retain their platform/release roles.
- Start with `--dry-run`. Real rendering requires a local ComfyUI API workflow and model weights, FFmpeg/ffprobe, the VentuSample WAV and explicit `--approve`. Models and a completed MP4 are not bundled. Perceptual continuity remains a human review unless a vision-QC workflow is separately installed.

See [Short Anime Host Adapter](docs/SHORT_ANIME_HOST_ADAPTER.md) for setup and commands.


## One-click local GPU delivery (MP4 + MP3)

`.github/workflows/render-short-anime.yml` provides a manually triggered self-hosted GPU workflow. Configure ComfyUI/Wan 2.2, FFmpeg/ffprobe with libmp3lame, the Reaper runtime, `/etc/dind/host.local.json`, and the VentuSample mastered WAV under `/var/lib/dind/projects/short-anime`. Register the runner with the `gpu` label. The workflow dry-runs by default; set `approve_generation` to true to generate the H.264/AAC MP4 and a 320 kbit/s MP3 sidecar. Both are uploaded as a GitHub Actions artifact. See [Short Anime Host Adapter](docs/SHORT_ANIME_HOST_ADAPTER.md).


A Windows self-hosted GPU runner is supported by `.github/workflows/render-short-anime-windows.yml` (ComfyUI + FFmpeg + VentuSample WAV). See the setup guide for Windows paths and runner labels.
## Repository Atlas

A generated map of the product surfaces, module roots, architecture registries, entry points, tests and CI delivery paths.

See [LICENSING_AND_COLLABORATION.md](LICENSING_AND_COLLABORATION.md) for the project's licensing status, distribution models, partnership options, and contribution guidance.


## Reaper Animation Core 5.1

The public `dind_studio.rpr` API now exposes deterministic, executable frame-domain operations:

- Rational frame-rate aware exposure sheets with exclusive end frames, exposure cadence (including 2s/3s), per-frame layer lookup and overlap/order validation.
- Numeric keyframe sampling, linear/hold/ease/smoothstep/smootherstep/cubic curves and generated in-between samples.
- Onion-skin frame/exposure references with deterministic neighbor selection and opacity weights.
- 2D camera pan, zoom and rotation sampled from independent keyframe tracks.
- Supplied phoneme-timecode to viseme exposure conversion for lip-sync sheets.
- Storyboard shot records to an animatic edit timeline, including dissolve/flash/whip-pan overlap windows and J/L-cut audio ranges.
- Layer-stack validation, reordering, visibility and opacity changes.
- Straight-alpha RGBA pixel compositing for normal, add, multiply, screen, overlay and difference blending.

Run the executable Reaper acceptance fixture with:

```sh
python -m reaper tests/test_dind_animation.rpr
```

These Reaper functions perform the listed numeric, frame, timeline and single-pixel operations locally. They do not claim to provide a tablet brush engine, full-frame raster canvas, optical-flow drawing generation, neural inference, GPU renderer, PSD/ORA/EXR serializer or finished video encoder. Those are separate executable subsystems and are not marked as implemented by this change.


## Strict offline frame inference

DIND has a direct, no-HTTP execution path through the installed Reaper ImageForge runtime. It accepts local Diffusers/Safetensors models only, requires a SHA-256 model lock, validates every frame and source path, derives a deterministic unsigned 64-bit seed per frame, blocks TCP and DNS during execution, and writes a reviewable PNG sequence with per-frame SHA-256 provenance.

The Reaper API is `compile_offline_inference`; the local host executor is `tools/dind_offline_inference.py`. Start with:

```sh
python tools/dind_offline_inference.py lock-models --models-dir /path/to/models/image
python tools/dind_offline_inference.py run --manifest offline_request.json --dry-run
python tools/dind_offline_inference.py run --manifest offline_request.json --approve
```

See [Strict Offline Inference](docs/OFFLINE_INFERENCE.md) for the installed runtime requirement and exact execution boundary.
