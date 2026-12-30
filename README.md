# DIND AI Production Studio 5.1

**Current release: 0.1.1 — Mora Noir / White / Signal Yellow**

DIND Studio is a local-first video-editing and animation-workbench foundation. This release refreshes the studio shell with a high-contrast charcoal / warm-white / signal-yellow visual system while preserving the editing workflow.

## Included in v0.1.1

- Local video, audio and image import.
- Multi-track timeline with clip placement, move and split operations.
- Playback preview and transform inspector.
- Keyframes for position, scale, rotation and opacity, with linear and hold interpolation.
- Local project persistence and the `.dind` project format.
- Browser-based WebM export via Canvas and MediaRecorder.
- Updated Mora-inspired visual system, responsive layout and design-system notes.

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

## Validation


Reaper-native still-image orchestration is exposed in \`src/ai_image_v1/dind_imageforge.rpr\` and from both DIND Studio APIs. Its contract fixture is \`tests/test_dind_imageforge.rpr\`:

~~~sh
python -m reaper tests/test_dind_imageforge.rpr
~~~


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

## Reaper-only federated MP4 production (5.1)

The stable DIND entry point remains Reaper .rpr. Reaper owns all DIND application logic, production policy, work-order construction and evidence validation. The connected repositories remain independently owned production subsystems behind explicit adapters; repository names or source presence do not grant runtime capabilities.

### New Reaper modules

- src/dind_federation.rpr — ownership-, maturity- and boundary-aware registry for Reaper, DAK, Pytyliki, Potreby, Kungen, Kaskad, VentuSample, OPlague and SAM.
- src/dind_execution.rpr — MP4 delivery profile, complete dind.job.v1 collection, provider/capability/approval gates, idempotency keys, host receipts and final master release gate.
- examples/short_anime_mp4.rpr — an original two-scene anime production request (“The Paper Lantern”) with a locked character, shot direction, keyframes, controlled motion, VFX, grade, sound prompts and MP4 delivery.
- tests/test_dind_federation.rpr and extended tests/test_dind_studio.rpr — registry, dispatch, approval, receipt and release-gate fixtures.
- The stable dind_studio.rpr facade also exposes the existing Reaper AI Video Engine 4.1 prompt-to-video, provider upload/poll/fetch/cancel, NLE edit-plan, delivery-plan and rendered-clip validation APIs.

### Subsystem roles and maturity

| Repository | Production responsibility | Verified boundary |
|---|---|---|
| Reaper | Sole DIND application/control language, ImageForge and workflow orchestration | General network/async effects still require explicit host adapters |
| DAK | Duck OS host boundary, read-only inventory and future process/artifact integration | Existing Reaper bridge is a read-only hardware snapshot audit, not a GPU job executor |
| Pytyliki | Bounded processor/resource diagnostics and checked native math | CPU measurements are not GPU inference capability |
| Potreby | Optional fighter sprite, atlas and combat-pose references | Not a general-purpose video renderer; authored clip coverage is incomplete |
| Kungen | Optional authored movement/choreography references | Reference material only; no motion-capture claim |
| Kaskad | Exact finite calculations and reproducible evidence | Computation is not a mathematical proof |
| VentuSample | Offline audio generation, DSP, mixing and PCM export | Requires a qualified Reaper-facing host adapter for DIND use |
| OPlague | Read-only inspection of installed tools/packages and provenance | No package/device installation or mutation |
| SAM | CI/PR admission and auditable release policy | Not a frame scheduler or media renderer |

The registry reports capability maturity explicitly. Proposed std.* names remain contract identifiers until actual Reaper resolver/runtime adapters are implemented and tested.

### Delivery and dispatch

The default master profile is MP4 with H.264 High, yuv420p, CRF 18/slow, AAC stereo at 48 kHz/320 kbps, and fast-start metadata. The requested profile is passed to the host; the actual encoded stream must be independently inspected.

The short-anime example routes still-image model sheets/keyframes through Reaper ImageForge (reaper.imageforge.local.v1), motion/video chunks through local ComfyUI (comfyui.local.server.v1), audio asset/mix jobs through the VentuSample adapter contract, and timeline assembly/encode/mux through the DIND media host. The existing AI Video Engine 4.1 NLE planner supplies ordered clip placements and the H.264 delivery-plan metadata to the assembly/encode work orders.


The Reaper execution manifest requires:
- a dind.host_adapter_manifest.v1 adapter using protocol dind.host.v1;
- explicit provider IDs and exact capabilities for every work order;
- matching human approval keys for every job marked as requiring approval;
- deterministic idempotency keys and explicit chunk/inbetween dependencies.

A successful dind.job_receipt.v1 must identify the exact job/capability, adapter and executor versions, evidence URI, artifact URI/media type, positive size and SHA-256 digest. Final dind.master_evidence.v1 must prove the actual MP4 metadata, exact storyboard frame count, QC report, encoder provenance, decode/audio-sync/continuity, temporal identity, watermark, loudness and true-peak checks, with zero missing or black frames. Publication remains manual.

### Run the Reaper acceptance fixtures

From the DIND repository root, with the Reaper runtime installed:

~~~sh
python -m reaper --check dind_studio.rpr
python -m reaper --check src/dind_federation.rpr
python -m reaper --check src/dind_execution.rpr
python -m reaper tests/test_dind_studio.rpr
python -m reaper tests/test_dind_federation.rpr
python -m reaper examples/short_anime_mp4.rpr
~~~

The short-anime example intentionally has no approved job keys and therefore stays blocked before submission. It creates a production plan, not a fake MP4.

### Required deployment components

This source release does not include foundation-model weights, a production ComfyUI workflow graph, GPU drivers, a running inference service, a DAK GPU/process executor or a qualified VentuSample host adapter. The Reaper modules do not perform network calls, GPU inference, filesystem writes, compositing, audio DSP or MP4 encoding. Those real mechanisms must be installed, configured, permissioned and pinned by the DIND Host Adapter. Until it returns byte-verified media and passing QC evidence, the project is not a completed film.
