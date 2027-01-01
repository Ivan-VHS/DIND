# tools — DIND

> Developer utilities for validation, auditing, building, packaging, release preparation, and repository maintenance.

**Project:** DIND cinematic and AI-video production pipeline.

## How this area is used

This is one of the five standard entry areas for **DIND**: `docs/`, `src/`, `tests/`, `examples/`, and `tools/`. Existing nested folders and established project-specific paths remain authoritative.

## Working rules

- Use explicit arguments and actionable error messages.
- Destructive operations should default to safe behavior and provide a dry-run mode when practical.
- Do not embed credentials, tokens, or machine-specific paths.

## Navigation

- Start with the [repository overview](../README.md).
- Follow existing module-level READMEs and contracts for component-specific guidance.
- Keep this index current when the area gains a new major component.

## ChatGPT motion media bridge

- [Prompt, bundle validation and GIF/MP4 assembly](chatgpt_motion_bundle.py)
- [Workflow and safety contract](../../docs/CHATGPT_MOTION_MEDIA_BRIDGE_V1.md)
- [Reusable prompt pack](../../prompts/CHATGPT_GIF_VIDEO_PROMPTS.md)

Commands:

```sh
python scripts/tools/chatgpt_motion_bundle.py prompt --brief motion/brief.json --output motion/prompt.md
python scripts/tools/chatgpt_motion_bundle.py validate --bundle motion/sequence/bundle.json
python scripts/tools/chatgpt_motion_bundle.py gif --bundle motion/sequence/bundle.json --output dist/preview.gif
python scripts/tools/chatgpt_motion_bundle.py mp4 --bundle motion/sequence/bundle.json --output dist/preview.mp4
```

Prompt compilation and validation use the Python standard library. GIF export requires Pillow; MP4 export requires FFmpeg. ChatGPT generation itself is a manual step in the ChatGPT interface.
