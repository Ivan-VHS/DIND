# Repository integration matrix

All providers below were inspected on their public `main` branches on 2026-12-25. The integration matrix is a boundary map, not proof that remote runtimes are already connected to DIND.

| Provider | Reusable contribution | DIND use | Boundary / limitation |
|---|---|---|---|
| [Reaper](https://github.com/Ivan-VHS/Reaper) | Source language, module contracts, generative studios (Glyphloom, Markforge, Surfacecraft, Diagramica, Kinetica), GPU request contracts, sprite-forge policy | Sole application language; shared validation/orchestration; vector/texture/diagram/motion generator package integration | Generator package resources must be installed and resolved by a trusted Reaper host. The GPU contract does not call a GPU. |
| [DAK / Duck](https://github.com/Ivan-VHS/DAK) | OS services, filesystem/process boundaries, compositor and GPU policy contracts, Mora desktop shell | Future native desktop/OS host, media storage, GPU queues, present/surface lifecycle | Current platform inventory labels hardware execution/codegen as unqualified; the Reaper compositor contract explicitly requires native backends. |
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | Bounded C11 inspection/measurement paths, diagnostics, workbench shell patterns, host performance reports | Optional host diagnostics, CPU/RAM/ISA profiling and benchmark evidence | Its README describes the core frontend as a bounded bootstrap parser/type checker, not a native compiler/runtime. DIND does not embed a second native implementation language. |
| [Potreby](https://github.com/Ivan-VHS/Potreby) | Deterministic frame-driven motion model, clip/frame manifests, stable identities, side-aware pose conventions, sprite validation | Animation/clip data model, frame timing, stable IDs and motion quality gates | Potreby is a fighting-game project. DIND adopts the motion-data concepts, not the game engine or its character art. Its docs explicitly distinguish generated skeletal tracks from fully authored raster sheets. |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | Offline multitrack renderer, sample generation, audio routing, DSP and export contracts | Sole audio/DSP provider for soundtrack, dialogue, foley, stems and final mix | DSP and realtime callback ownership stays in VentuSample. DIND's bridge dispatches offline work only. |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | Bounded read-only GPU sensor snapshots and provenance rules | Optional render telemetry: temperature, utilization, VRAM, power and clocks when supplied | Current documented provider is NVIDIA `nvidia-smi`; unknown sensors stay unknown. Telemetry never grants hardware-control authority. |
| [Kaskad](https://github.com/Ivan-VHS/Kaskad) | Mathematical research discipline: explicit assumptions, finite checks, reproducible evidence and counterexamples | Test methodology for interpolation, timing and numerical routines | No runtime dependency is added; Kaskad remains a mathematics/research project. Finite tests are not proofs of visual quality. |
| [Kungen](https://github.com/Ivan-VHS/Kungen) | Editorial layout references and reusable video-oriented SVG assets such as lower-thirds and covers | Optional titling, lower-third and editorial template library | Templates are visual assets, not a title compositor or a full motion-graphics engine. |
| [SAM](https://github.com/Ivan-VHS/SAM) | Policy-first CI eligibility, merge queue planning and auditable merge decisions | DIND CI quality gates and safe delivery discipline | SAM may request GitHub auto-merge only after required checks; it does not bypass branch protection. DIND does not gain GitHub actuator permissions. |

## Integration status

- **Implemented in this repository:** Reaper-native project/timeline/media/animation/camera/color/compositor/render contracts and DIND-side audio/GPU/performance boundaries.
- **Referenced, not yet runtime-connected:** DAK host services, Reaper generative package, VentuSample native DSP, OPlague sensor exporter and Pytyliki measurements.
- **Design/test practices adopted without runtime coupling:** Kaskad, Kungen and SAM.
- **Not implemented yet:** actual codec execution, interactive desktop shell, real-time playback, GPU drawing/compute, 3D/physics simulation, camera tracking, stabilization, ACES transforms and film mastering.

## Provider invariants

1. DIND owns video-project and editorial truth.
2. Reaper owns language semantics and shared orchestration.
3. Duck owns OS lifecycle, IPC, filesystem and device boundary.
4. VentuSample owns audio and DSP behavior.
5. OPlague telemetry is read-only evidence.
6. A `.rpr` contract is not an installed backend.
7. No unsupported capability is silently downgraded or represented as completed.
