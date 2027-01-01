# ChatGPT Motion Media Bridge Implementation Plan

> **For agentic workers:** this plan records the Reaper-native contract delivery on `feat/chatgpt-motion-media-v1`.

**Goal:** Add a reliable ChatGPT-to-DIND workflow for compiling visual prompts, validating returned frame bundles and requesting verified GIF/MP4 exports.

**Architecture:** Reaper owns prompt compilation, manifest validation and host admission. ChatGPT is a manual creative handoff. A trusted native media host must compute file hashes and encode GIF/MP4; no unimplemented provider is represented as available.

**Tech Stack:** Reaper (.rpr), DIND host ABI, versioned JSON Schemas, native stdlib I/O.

**Spec:** `docs/CHATGPT_MOTION_MEDIA_BRIDGE_V1.md`

## Global Constraints

- No claim of private ChatGPT API access; generation is performed in the ChatGPT interface.
- Reaper remains the source of truth for first-party DIND tools and media workflow policy.
- User media and credentials remain local; no secrets are embedded in prompts or manifests.
- Frame paths must be relative and traversal-safe; indices must be contiguous and ordered.
- The native host must verify actual SHA-256 values and complete the requested codec operation.
- Export plans remain plans until explicit dispatch and matching host response.

## Review Focus

- A path containing parent traversal must fail bundle validation.
- A frame index gap or duplicate must fail bundle validation.
- A provider without SHA-256 or the selected encoder capability must remain blocked.
- A host response for a different request or artifact path must be rejected.
- A generated prompt must keep negative constraints separate and ask for a seamless loop for GIF output.

---

### Task 1: Reaper-native contract fixture

**Files:** `tests/dind_chatgpt_motion_bridge.rpr`

- [x] Add brief validation and prompt separation tests.
- [x] Add bundle path/order/hash-shape validation tests.
- [x] Add capability-blocked, plan-only and host-result verification tests.
- [ ] Execute the Reaper fixture in GitHub CI; no local Reaper runtime was available in the authoring environment.

### Task 2: Reaper-native implementation and public API

**Files:** `src/ai_video_v4/dind_chatgpt_motion.rpr`, `src/ai_video_v4/dind_main.rpr`, `src/ai_video_v4/dind_manifest.rpr`, `src/engines/host_abi.rpr`

- [x] Compile copy-ready ChatGPT prompts and prepare a host-gated prompt-save action.
- [x] Validate the versioned brief and frame-bundle contract.
- [x] Require explicit file-hash and GIF/MP4 encoding host capabilities.
- [x] Expose the contract through the DIND AI Video facade and package manifest.
- [x] Keep host dispatch and export completion evidence separate.

### Task 3: Schemas and operator guidance

**Files:** `config/chatgpt-motion-brief.v1.schema.json`, `config/chatgpt-motion-bundle.v1.schema.json`, `config/chatgpt-motion-profile.v1.json`, `docs/CHATGPT_MOTION_MEDIA_BRIDGE_V1.md`, `prompts/CHATGPT_GIF_VIDEO_PROMPTS.md`

- [x] Publish schemas aligned with the Reaper-native field names and bounds.
- [x] Document manual ChatGPT handoff, bundle integrity, capability gates and quality review.
- [x] Add cinematic, seamless-loop, character-continuity and review prompts.

### Verification

- [x] JSON syntax for both schemas checked after retrieval from the feature branch.
- [ ] Reaper syntax/fixture and full DIND CI pending GitHub Actions on this PR.
- [ ] Native media provider implementation for `filesystem.sha256`, `media.encode.gif` and `media.encode.mp4` remains a required adapter capability; this PR intentionally fails closed until provided.
