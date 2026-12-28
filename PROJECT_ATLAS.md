# DIND — Project Atlas

**Brief · Storyboard · Shots · Continuity · QC · Delivery**

DIND converts creative intent into validated, provider-neutral production plans and auditable media work orders. The atlas distinguishes a ready plan from an actual render, which requires an approved host adapter and returned artifacts.

## Production flow

1. **Creative brief** — Capture project, director, characters, scenes, delivery and style context.
2. **Storyboard** — Build and validate the storyboard result against project and timeline contracts.
3. **Shot planning** — Compile shots, keyframes, chunking, prompts and provider envelopes.
4. **Continuity** — Carry identity, anatomy, camera, temporal and frame hand-off constraints.
5. **Host execution** — An explicitly installed and approved adapter submits provider jobs and retrieves outputs.
6. **QC and delivery** — Validate media evidence, assemble timeline, composite, encode and publish a verified master.

## Modules

### Reaper production entry

*Application* — Stable public DIND Studio entry and typed work-order planning.

[Source: README.md](https://github.com/Ivan-VHS/DIND/blob/main/README.md)

### Prompt and storyboard compiler

*Pre-production* — Turn a creative brief into a validated storyboard request/result.

[Source: docs/AI_VIDEO_ENGINE_4_1.md](https://github.com/Ivan-VHS/DIND/blob/main/docs/AI_VIDEO_ENGINE_4_1.md)

### Shot, frame and chunk planner

*Production planning* — Compile shots, keyframes, easing and long-shot chunk plans.

[Source: docs/AI_VIDEO_ENGINE_4_1.md](https://github.com/Ivan-VHS/DIND/blob/main/docs/AI_VIDEO_ENGINE_4_1.md)

### Temporal continuity

*Consistency* — Track identity, frame hand-offs and shot-to-shot constraints.

[Source: docs/AI_VIDEO_ENGINE_4_1.md](https://github.com/Ivan-VHS/DIND/blob/main/docs/AI_VIDEO_ENGINE_4_1.md)

### Provider contracts

*External adapters* — Local ComfyUI, Comfy API v2 and generic asynchronous HTTP contracts.

[Source: docs/AI_VIDEO_ENGINE_4_1.md](https://github.com/Ivan-VHS/DIND/blob/main/docs/AI_VIDEO_ENGINE_4_1.md)

### Review and quality gates

*Evidence* — Keep anatomy, keying, optics, VFX and quality checks explicit.

[Source: docs/AI_VIDEO_ENGINE_4_1.md](https://github.com/Ivan-VHS/DIND/blob/main/docs/AI_VIDEO_ENGINE_4_1.md)

### Timeline and delivery

*Post-production* — Describe NLE, compositing, encode, mux and artifact-manifest handoff.

[Source: docs/AI_VIDEO_ENGINE_4_1.md](https://github.com/Ivan-VHS/DIND/blob/main/docs/AI_VIDEO_ENGINE_4_1.md)

### Reaper frame workstation

*editor and timeline* — 120-frame rational clock, five tracks, cel layers, crown-stage specification, A/B diff, snapshots, history and export job manifests.

[Source: studio/frame_workstation.rpr](https://github.com/Ivan-VHS/DIND/blob/main/studio/frame_workstation.rpr)

### Native workstation scene

*native user interface* — Validated 71-node native scene with controls, event actions and Reaper keyboard bindings.

[Source: native_gui/scene.rpr](https://github.com/Ivan-VHS/DIND/blob/main/native_gui/scene.rpr)

### Frame workstation acceptance

*quality and verification* — Reaper assertions for timeline, history, snapshots, graph validation, scope provenance and export safety.

[Source: tests/test_frame_workstation.rpr](https://github.com/Ivan-VHS/DIND/blob/main/tests/test_frame_workstation.rpr)

## Source inventory

| Kind | Source | Note |
|---|---|---|
| overview | [Studio overview](https://github.com/Ivan-VHS/DIND/blob/main/README.md) | Public entry point, full production pipeline and execution boundary. |
| architecture | [AI Video Engine 4.1](https://github.com/Ivan-VHS/DIND/blob/main/docs/AI_VIDEO_ENGINE_4_1.md) | Prompt-first workflow, included modules, providers and runtime verification. |
| integration | [Short Anime Host Adapter](https://github.com/Ivan-VHS/DIND/blob/main/docs/SHORT_ANIME_HOST_ADAPTER.md) | Local GPU execution setup and explicit approval path. |
| entrypoint | [Stable Reaper entry point](https://github.com/Ivan-VHS/DIND/blob/main/dind_studio.rpr) | Public .rpr module entry point. |
| test | [Production acceptance fixture](https://github.com/Ivan-VHS/DIND/blob/main/tests/test_dind_studio.rpr) | Executable acceptance fixture for the production plan. |
| source | [Reaper frame workstation](https://github.com/Ivan-VHS/DIND/blob/main/studio/frame_workstation.rpr) | Canonical Reaper state and editing operations |
| source | [Native workstation scene](https://github.com/Ivan-VHS/DIND/blob/main/native_gui/scene.rpr) | 71-node native scene and interaction contract |
| test | [Frame workstation acceptance](https://github.com/Ivan-VHS/DIND/blob/main/tests/test_frame_workstation.rpr) | Executable Reaper acceptance suite |

## Verification

- **Check the stable entry**
  - `python -m reaper --check dind_studio.rpr`
  - Validates the public Reaper module.
- **Run the production fixture**
  - `python -m reaper tests/test_dind_studio.rpr`
  - Runs the documented production-plan acceptance fixture.
- **Run the AI video fixture**
  - `python -m reaper tests/test_dind_ai_video_v4.rpr`
  - Runs the AI Video Engine acceptance suite when the Reaper runtime is installed.
- **Check DIND application entry**
  - `python -m reaper --check main.rpr`
  - Compiles the application entry and imported Reaper modules.
- **Run frame workstation acceptance**
  - `python -m reaper tests/test_frame_workstation.rpr`
  - Checks clock, tracks, history, snapshots, DAG, scopes and exports.
- **Run native scene smoke test**
  - `python -m reaper tests/native_gui_smoke.rpr`
  - Validates all 71 native scene nodes and host protocol contracts.

## Execution boundaries

- **A plan is not a rendered film** — PLAN_READY and HOST_ACTION_REQUIRED are planning states, not proof of completed media.
- **Host owns real execution** — Provider submission, GPU inference, transfer, media processing, compositing, encoding and muxing require a trusted, explicitly approved host adapter.
- **Evidence before completion** — A job remains host-required until artifacts, checksums and QC evidence are returned and validated.
- **Audio DSP is not duplicated** — DIND owns creative audio planning; VentuSample remains the audio-production and DSP engine.

## Repository ecosystem

| Repository | Role |
|---|---|---|
| [Reaper](https://github.com/Ivan-VHS/Reaper) | Owns the language/runtime; DIND application and pipeline logic is written in .rpr. |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | Supplies the mastered WAV path; DSP ownership stays in the audio workstation. |
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | Optional bounded evidence/conditioning metadata source. |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | Optional bounded evidence/conditioning metadata source. |
| [Potreby](https://github.com/Ivan-VHS/Potreby) | Optional bounded game-data evidence/conditioning metadata source. |
| [Kaskad](https://github.com/Ivan-VHS/Kaskad) | Can record computational observations; research proof status remains independent. |
| [DAK](https://github.com/Ivan-VHS/DAK) | Retains platform and release roles; does not execute DIND provider jobs implicitly. |
| [SAM](https://github.com/Ivan-VHS/SAM) | Retains repository delivery and merge-policy roles. |

