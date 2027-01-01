# docs — DIND

> Architecture notes, specifications, decisions, developer and user guides, release notes, and evidence records.

**Project:** DIND cinematic and AI-video production pipeline.

## How this area is used

This is one of the five standard entry areas for **DIND**: \`docs/\`, \`src/\`, \`tests/\`, \`examples/\`, and \`tools/\`. Existing nested folders and established project-specific paths remain authoritative.

## Working rules

- Keep one authoritative document for each contract or decision and link to it instead of copying it.
- State scope, status, and revision date in documents that define behavior.
- Link implementation and tests when documenting a feature.

## Navigation

- Start with the [repository overview](../README.md).
- [Focused Viewer & Production Workbench v1](FOCUSED_VIEWER_EXPERIENCE_V1.md) — viewer-first hierarchy, contextual timeline/inspector behavior and truthful render/QC states.
- Follow existing module-level READMEs and contracts for component-specific guidance.
- Keep this index current when the area gains a new major component.


## Local inference

- [Offline inference](OFFLINE_INFERENCE.md) — local model catalogue, runtime detection, ONNX/GGUF/MLX execution, loopback-only ComfyUI, hashes, cache and telemetry/network policy.


## Documentation quality profile

- [Repository documentation profile](DOCUMENTATION_PROFILE_V1.md) — this project's minimum context, technical details, evidence and useful-visual rules for independently readable pages.
- [Shared documentation standard v1.3](https://github.com/Ivan-VHS/DAK/blob/docs/standalone-visual-documentation-v1/docs/UNIFIED_DOCUMENTATION_STANDARD.md) — common document roles, self-containment, technical preservation and visual-information acceptance.


## Native project persistence

- [Native project store v1](NATIVE_PROJECT_STORE_V1.md) — strict Qt JSON load/save, exact millisecond bounds, reference checks and transactional load behavior; distinct from the production planner's frame-based dind.project.v1 contract.
