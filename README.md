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

The 71-node native scene is declared in 'native_gui/scene.rpr'. Actions, event routing and keyboard shortcuts live in 'native_gui/actions.rpr', 'native_gui/events.rpr' and 'studio/shortcuts.rpr'.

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
- 'native_gui/' — native window, 71-node scene, theme, event protocol, FFI and adapter requirements.
- 'timeline/', 'animation/', 'compositing/', 'render/', 'generation/' — production-domain contracts and planning.
- 'tests/test_frame_workstation.rpr' — frame workstation acceptance checks.
- 'project-atlas/atlas.json' — machine-readable repository map.

## Repository checks

~~~sh
python tools/assemble_source_bundle.py --extract
python -m compileall -q tools tests
python -m unittest discover -s tests -v
python tools/validate.py
python -m reaper --check main.rpr
python -m reaper tests/test_frame_workstation.rpr
~~~

A Reaper syntax pass is not evidence of a native window opening or a completed media render. Those release gates require the platform host and verified output artifacts.
