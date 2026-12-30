# src — DIND

> Production implementation code and the modules that make up the project.

**Project:** DIND cinematic and AI-video production pipeline.

## How this area is used

This is one of the five standard entry areas for **DIND**: `docs/`, `src/`, `tests/`, `examples/`, and `tools/`. Existing nested folders and established project-specific paths remain authoritative.

## Working rules

- Prefer existing component and module subdirectories over parallel implementations.
- Keep public interfaces and internal implementation details clearly separated.
- Do not place placeholder or unverified code here; implementation claims must match working code.

## Navigation

- Start with the [repository overview](../README.md).
- Follow existing module-level READMEs and contracts for component-specific guidance.
- Keep this index current when the area gains a new major component.


## Offline inference

- `generation/offline_inference.rpr` — strict-offline policy, implemented local backend catalogue and deterministic per-frame request compiler.
- `ai_image_v1/dind_imageforge.rpr` — Reaper ImageForge task and artifact contracts.
- Host execution lives in `tools/dind_offline_inference.py`; it uses the installed Reaper runtime directly and does not call an HTTP service.
