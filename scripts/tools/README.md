# tools — DIND

> Developer utilities and Reaper-native tools for validation, auditing, building, packaging, release preparation, and repository maintenance.

**Project:** DIND cinematic and AI-video production pipeline.

## How this area is used

This is one of the five standard entry areas for **DIND**: `docs/`, `src/`, `tests/`, `examples/`, and `tools/`. Existing nested folders and established project-specific paths remain authoritative.

## ChatGPT motion media bridge

The Reaper-native implementation is registered through the DIND AI Video facade:

- Source: `src/ai_video_v4/dind_chatgpt_motion.rpr`
- Public API: `src/ai_video_v4/dind_main.rpr`
- Brief schema: `config/chatgpt-motion-brief.v1.schema.json`
- Frame bundle schema: `config/chatgpt-motion-bundle.v1.schema.json`
- Operator workflow: `docs/CHATGPT_MOTION_MEDIA_BRIDGE_V1.md`
- Prompt pack: `prompts/CHATGPT_GIF_VIDEO_PROMPTS.md`

The `.github/workflows/dind-rpr.yml` workflow parse-checks the new module and runs the fixture with the pinned Reaper reference runtime. For a local run, use the same runtime command as CI from the Reaper checkout:

```sh
python -m src/reaper --check ../DIND/src/ai_video_v4/dind_chatgpt_motion.rpr
python -m src/reaper ../DIND/tests/dind_chatgpt_motion_bridge.rpr
```

Replace `../DIND` with the path to your DIND checkout if your workspace differs.

The bridge compiles prompts and validates bundles in Reaper. Prompt writes, per-frame SHA-256 calculation and GIF/MP4 encoding are explicit native host actions; providers must advertise the declared capabilities. ChatGPT generation remains a manual UI handoff.

## Working rules

- Use explicit arguments and actionable error messages.
- Destructive operations should default to safe behavior and provide a dry-run mode when practical.
- Do not embed credentials, tokens, or machine-specific paths.
- Do not claim a media export is complete until the native host returns matching artifact evidence.

## Navigation

- Start with the [repository overview](../README.md).
- Follow existing module-level READMEs and contracts for component-specific guidance.
- Keep this index current when the area gains a new major component.
