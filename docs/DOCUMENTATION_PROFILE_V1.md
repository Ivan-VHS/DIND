# DIND Studio — Documentation Profile v1

> **Purpose:** make every DIND production and engineering document independently understandable while preserving the Reaper application contracts, native editor behavior, frame timing and host-provided execution boundaries.
>
> **Role:** repository-specific editorial profile. The shared normative rules live in [Ivan-VHS Unified Documentation and Semantics Standard v1.3](https://github.com/Ivan-VHS/DAK/blob/docs/standalone-visual-documentation-v1/docs/UNIFIED_DOCUMENTATION_STANDARD.md).

## Reader context

DIND — Digital Image & Narrative Director — is a Reaper-native production workspace for frame animation, anime, motion design, compositing, AI-assisted video production and delivery planning. The application/workflow logic is authored in Reaper; the native desktop editor uses Python Tk/ttk and Canvas. No browser editor is shipped.

## Facts every relevant page must keep explicit

- Identify whether the page describes the Reaper application API, project model, Frame Workstation, native desktop presentation, render planning, media backend or delivery workflow.
- Preserve the canonical entry point and stable API names: main.rpr and dind_studio.rpr.
- For timeline documents, state the exact frame count, frame rate, timebase, rounding/accumulation rules and supported ranges. The documented Frame Workstation baseline is 120 frames at 24/1 fps.
- Preserve track names, action semantics, undo/history limits, snapshot behavior and project-format versions where applicable.
- Separate scene declarations, actions, event routing and shortcut mappings; do not collapse distinct source ownership into one vague module.
- Distinguish an export request/manifest and render DAG from actual rendering. Video decoding, audio playback, GPU compositing, AI inference, encoding and muxing are host capabilities unless a configured backend and evidence show otherwise.
- Label reference artwork, concept visuals and current application captures accurately.

## Recommended visual treatment

| Document subject | Useful visual |
|---|---|
| Production pipeline | Brief → storyboard → animation → composite → review → delivery, with external backend boundaries. |
| Frame Workstation | Time ruler, track/layer table and exact timebase note. |
| Render planning | DAG with validation and unavailable-provider branches. |
| Native editor | Workspace map linked to project state and Reaper modules. |
| Export format | Manifest field table with units, ranges and validation rules. |

## Self-contained page pattern

1. At a glance: workflow, layer, current implementation status and intended reader.
2. Inputs and prerequisites: project version, media assets, host capabilities and tools.
3. Contract: state transitions, timebase, tracks, parameters and output schema.
4. Procedure: ordered editing, review or export steps with expected visible state.
5. Boundaries: planned operations versus host-executed operations.
6. Verification: Reaper checks, desktop smoke tests, render evidence and failure recovery.

## Acceptance

- [ ] A reader can tell what runs in Reaper and what belongs to the native desktop host.
- [ ] Frame counts, rational frame rates, track identifiers and project schemas are exact.
- [ ] A render plan is not described as rendered media.
- [ ] External host capabilities and missing providers are named at the point they affect the workflow.
- [ ] Examples are reproducible and reference visuals are not mislabeled as live captures.
