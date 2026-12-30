# DIND Studio 2027

**DIND — Digital Image & Narrative Director** is a Reaper-native production workspace for frame animation, anime, motion design, compositing, AI-assisted video production and delivery planning.

The application and its workflow logic are written in **Reaper** (.rpr). No browser editor is shipped. The native application entry point is 'main.rpr'; the stable production API is 'dind_studio.rpr'. The [Project Atlas](PROJECT_ATLAS.md) is a readable source map backed by [atlas.json](project-atlas/atlas.json).

## Start

Install the Reaper runtime pinned by '.github/workflows/ci.yml', then run from the repository root:

~~~sh
python -m reaper main.rpr
~~~

Check the application and run the workstation acceptance tests:

~~~sh
python -m reaper --check main.rpr
python -m reaper tests/test_frame_workstation.rpr
python -m reaper tests/native_gui_smoke.rpr
~~~

The optional convenience launcher is:

~~~sh
python tools/launch.py
python tools/launch.py --check
~~~

## Frame Workstation

'studio/frame_workstation.rpr' is the canonical editor-state module. It provides:

- A 120-frame, 24/1 fps integer timeline with rational nanosecond accumulation.
- Five named tracks: Genga keys, AI inbetween, foil rim, stem/MPC and cue markers.
- Seven-point crown geometry, nine-step extrusion specification, A/B diff split, onion reference and wireframe state.
- Five layer switches, four color themes, prompt anchor, bounded depth/foil/diff/coherence controls and three stem buses.
- A 64-entry undo/redo history covering track edits, versioned in-session snapshots and snapshot restore.
- A validated five-stage render DAG and bounded EXR / ProRes 4444 export request manifests.
- Host-fed scope contracts for PQ luma, Rec.2020 vectorscope, RGB histogram, LUFS and frame jitter.
- Reaper-only registered hook contracts; no embedded Lua/Python hook runtime.

The 72-node native scene is declared in 'native_gui/scene.rpr'. Actions, event routing and keyboard shortcuts live in 'native_gui/actions.rpr', 'native_gui/events.rpr' and 'studio/shortcuts.rpr'.

## Native desktop editor

DIND includes a native desktop editor built with Python Tk/ttk and direct Canvas drawing — no HTML, CSS, browser runtime or WebView. Launch it from the repository root:

```sh
python -m native_gui.desktop
python -m native_gui.desktop --demo
```

The Edit, Animate, Generate, Composite and Deliver workspaces read and write the canonical `dind.project.v1` project format. The graphite/champagne skin uses faceted control bevels, contact shadows, embossed labels and eased interaction states. See [Native Desktop UI](docs/NATIVE_DESKTOP_UI.md).

Video decoding, audio playback, GPU compositing, AI inference, encoding and muxing remain explicit host capabilities; the desktop surface does not mark these as complete without a configured backend.

## Production pipeline

The existing production planner remains in 'src/dind_studio.rpr' and includes director/storyboard planning, revision-locked character references, pose-to-pose keyframes, inbetween planning, temporal consistency, VFX, color, dialogue, Foley, music, mastering and QC work orders.

The frame workstation is exposed through 'dind_studio.rpr' without replacing the production planner.

## Native and media execution boundary

The Reaper sources implement editor state, validation, the native scene contract, graph plans and export requests. They do not by themselves create operating-system pixels, decode arbitrary media, run GPU nodes, call AI models or encode EXR / ProRes files.

Those effects require an explicitly installed and qualified **DIND Host Adapter** implementing the native RGUI and media/provider capabilities. The repository currently contains the adapter protocol and qualification gates, not a compiled platform adapter. The app reports host-required states rather than presenting plans as completed work.

Snapshots created by the workstation are versioned in-session records. Durable project storage requires the approved persistence host. Export jobs remain plan-only until a qualified encoder returns output files, checksums, media-probe results and decode evidence. Scope visualizations must be populated from host measurements; synthetic placeholder readings are rejected.

## Source map

- 'main.rpr' — application entry point and optional explicit native-window launch.
- 'dind_studio.rpr' — stable public production and workstation API.
- 'studio/' — semantic screens, layouts, workspaces, actions, command map and frame workstation.
- 'native_gui/' — native window, 72-node scene, theme, event protocol, FFI and adapter requirements.
- 'timeline/', 'animation/', 'compositing/', 'render/', 'generation/' — production-domain contracts and planning.
- 'tests/test_frame_workstation.rpr' — frame workstation acceptance checks.
- 'project-atlas/atlas.json' — machine-readable repository map.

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

## Local AI image generation

DIND uses Reaper ImageForge as its local image-generation provider for style frames, character and environment concepts, props, and approved still-image references. Start the provider from the Reaper repository with:

~~~sh
python tools/assemble_source_bundle.py --extract
python -m compileall -q tools tests
python -m unittest discover -s tests -v
python tools/validate.py
python -m reaper --check main.rpr
python -m reaper tests/test_frame_workstation.rpr
~~~

DIND owns the creative context and review workflow; Reaper owns model loading and inference. The service does not bundle foundation-model weights. Generated stills are candidate assets, not finished animated shots. See [ImageForge integration v1](docs/IMAGEFORGE_INTEGRATION_V1.md).

Reaper-native still-image orchestration is exposed in `src/ai_image_v1/dind_imageforge.rpr` and from both DIND Studio APIs. Its contract fixture is `tests/test_dind_imageforge.rpr`:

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

## Licensing and collaboration

See [LICENSING_AND_COLLABORATION.md](LICENSING_AND_COLLABORATION.md) for the project's licensing status, distribution models, partnership options, and contribution guidance.

## Reaper delivery-integrity integration

[reaper-ops/delivery_integrity.rpr](reaper-ops/delivery_integrity.rpr) · [Integration contract](reaper-ops/README.md)

Checks timeline handoffs and host artifact receipts; audio DSP remains delegated to VentuSample.

## Studio experience

[Focused Viewer & Production Workbench v1](docs/FOCUSED_VIEWER_EXPERIENCE_V1.md) — viewer-first layout, contextual timeline/inspector behavior, truthful render/QC states and concrete interface copy.

## Visual help and quick reference

Open the [Visual Help Atlas](VISUAL_HELP_ATLAS.md) for a compact project overview, the relevant visual reference or screenshot, a workflow diagram, first steps, and troubleshooting links.


## Product visibility and growth

See the [DIND SEO, Google visibility, SERM, SMM, CRM and ROI playbook](docs/GROWTH_VISIBILITY_PLAYBOOK_2026.md), the [offline HTML visibility audit](growth/search_visibility_audit.py) and the [Google Sheets measurement workbook](growth/google_sheets_dashboard.gs). The native editor surface is explicitly not positioned as a browser application.
