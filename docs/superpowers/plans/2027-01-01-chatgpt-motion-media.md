# ChatGPT Motion Media Bridge Implementation Plan

> **For agentic workers:** this plan was executed on `feat/chatgpt-motion-media-v1`; use it as the implementation record, not as permission to rewrite unrelated pipelines.

**Goal:** Add a reliable ChatGPT-to-DIND workflow for preparing motion prompts, validating generated frame bundles and assembling GIF/MP4 previews.

**Architecture:** DIND owns shot/storyboard intent, continuity review and delivery. ChatGPT is a manual creative handoff; a local standard-library tool compiles prompts and validates frame bundles, while Pillow and FFmpeg remain optional export dependencies.

**Tech Stack:** Python 3.11+, JSON Schema 2020-12, unittest, optional Pillow and FFmpeg.

**Spec:** `docs/CHATGPT_MOTION_MEDIA_BRIDGE_V1.md`

## Global Constraints

- Do not claim direct ChatGPT API access; generation is initiated in the ChatGPT interface.
- Keep user media and credentials local; never embed secrets or private references in prompts or manifests.
- Reject path traversal, symlink escapes, malformed digests and non-contiguous frame indices.
- Preserve exact rational FPS and declared canvas dimensions.
- Keep generated output in candidate review until human approval.

## Review Focus

- A symlink that resolves outside the manifest directory must be rejected.
- A boolean must not be accepted as an integer frame index or dimension.
- A frame whose bytes change after manifest creation must fail SHA-256 validation.
- A negative prompt constraint must not be merged into the positive subject description.
- Missing optional Pillow/FFmpeg must produce an actionable error without breaking validation.

---

### Task 1: Bundle validation tests

**Files:** `tests/test_chatgpt_motion_bundle.py`

- [x] Add tests for valid bundles, path traversal, digest mismatch, frame ordering and prompt exclusion handling.
- [x] Verify the test fails before the implementation exists.
- [x] Verify the suite after implementation.

### Task 2: Prompt compiler and local export helper

**Files:** `scripts/tools/chatgpt_motion_bundle.py`

- [x] Implement brief validation and copy-ready GIF/video prompts.
- [x] Validate relative frame paths, file presence, contiguous ordering, canvas/FPS bounds and SHA-256.
- [x] Add optional GIF assembly with Pillow and MP4 assembly with FFmpeg.
- [x] Keep subprocess calls argument-based; do not invoke a shell.

### Task 3: Contracts and operator guidance

**Files:** `config/chatgpt-motion-bundle.v1.schema.json`, `config/chatgpt-motion-profile.v1.json`, `docs/CHATGPT_MOTION_MEDIA_BRIDGE_V1.md`, `prompts/CHATGPT_GIF_VIDEO_PROMPTS.md`

- [x] Publish the versioned bundle schema and DIND profile.
- [x] Document manual ChatGPT handoff, integrity checks, assembly and quality gates.
- [x] Add cinematic, loop, continuity and review prompts.

### Verification

- [x] `python -m unittest discover -s tests -v` — local implementation fixture: 5 tests passed.
- [x] `python -m py_compile scripts/tools/chatgpt_motion_bundle.py` — passed.
- [ ] Full DIND CI and Reaper conformance — pending execution by GitHub Actions after the branch is pushed.
