# DIND ChatGPT Motion Media Bridge v1

**Status:** Reaper-native prompt, bundle-validation and export-admission contract; ChatGPT generation remains a manual UI handoff.

## Purpose and ownership

DIND owns the production brief, shot identity, continuity review, frame-bundle contract, export request and quality gates. Reaper owns prompt compilation and validation policy. ChatGPT is the optional creative generation surface. A trusted native media host owns filesystem hashing and actual GIF/MP4 encoding.

This bridge does not claim private ChatGPT API access. It never reports generation, dispatch or encoding as complete until the corresponding artifact and host evidence are returned.

## End-to-end workflow

1. Prepare a brief using `config/chatgpt-motion-brief.v1.schema.json`. Keep one primary action, an exact subject description, a stable continuity anchor, a camera description and explicit positive/negative constraints.
2. Validate the brief and compile the prompt through the public DIND AI Video facade:
   - `validate_chatgpt_motion_brief(brief)`
   - `build_chatgpt_motion_prompt(brief)`
   - `prepare_chatgpt_motion_prompt_save(brief, request_id, "motion/chatgpt-prompt.md", provider, confirmed)`
   - `build_chatgpt_motion_prompt_save_request(plan)`
3. Copy the generated prompt into ChatGPT and attach only authorized references. Ask for one coherent motion, stable scene geometry, stable identity and exact timing.
4. For GIF output, request an actual animated GIF or a uniform sprite sheet with equal-sized cells and no gutters, borders, labels or numbers. For a video, request the actual clip or a numbered frame sequence. When ChatGPT returns a sprite sheet, split it into individual frame files before building the manifest.
5. Save frames under the project media directory. Use zero-based contiguous indices and PNG/JPG/JPEG/WebP files.
6. Build a bundle manifest matching `ivhs.chatgpt-motion-bundle.v1` and validate it with `validate_chatgpt_motion_bundle(bundle)`.
7. Request an export plan with `prepare_chatgpt_motion_export(bundle, "gif" or "mp4", output_path, provider, confirmed)`.
8. Dispatch only after the host has the required capabilities, the user explicitly confirms, and the returned plan is `READY_TO_SUBMIT`. Validate the final host response through `validate_chatgpt_motion_export_result(plan, response)`.

## Brief contract

Required fields: `schema`, `project`, `target` (`gif` or `video`), `duration_seconds`, `aspect_ratio`, `subject`, `action`, `scene`, `camera`, `visual_style`, `palette`, `continuity_anchor`, `preserve` and `avoid`.

Example:

```json
{
  "schema": "ivhs.chatgpt-motion-brief.v1",
  "project": "DIND product ident",
  "target": "gif",
  "duration_seconds": 3,
  "aspect_ratio": "1:1",
  "subject": "A geometric product mark",
  "action": "three panels align and return to their starting position",
  "scene": "a clean dark studio",
  "camera": "locked frontal camera",
  "visual_style": "precise motion design",
  "palette": "black, white and signal yellow",
  "continuity_anchor": "same geometry, spacing and background",
  "preserve": ["same mark geometry", "smooth easing"],
  "avoid": ["unrequested text", "watermarks"]
}
```

## Frame bundle contract

The canonical bundle schema is `config/chatgpt-motion-bundle.v1.schema.json`. The Reaper-native validator requires the exact fields:

- `schema`, `project_id`, `sequence_id`
- `fps_num`, `fps_den` (rational FPS; do not round fractional rates)
- `width`, `height`, `loop`
- `frames` — ordered entries with `index`, relative `path` and a 64-character SHA-256 field

Frame indices must be zero-based, contiguous and ordered. Paths are project-relative and may not contain parent traversal. Each frame must be PNG, JPG, JPEG or WebP. The Reaper layer checks manifest shape, digest length and safe relative paths; the native host must safely resolve each frame beneath the project root, reject missing files and symlink escapes, calculate and compare every actual file hash before encoding. A user-supplied hash string alone is not integrity proof. Prompt file saving is also a host action and requires `filesystem.write` plus explicit confirmation; Reaper does not bypass the host boundary.

## Export capability and state model

Both prompt-save and export plans bind the exact provider ID and provider generation observed during admission. Immediately before creating a host request, the adapter validates the provider record again, confirms that the ID and generation have not changed, and re-evaluates the complete capability set. The user must explicitly confirm both planning and submission. A stale host generation, missing capability or absent confirmation fails closed.\n\nThe Reaper plan requires all of these trusted host capabilities:

- `filesystem.read`
- `filesystem.write`
- `filesystem.sha256`
- `media.frame.read`
- `media.encode`
- `media.encode.gif` for GIF or `media.encode.mp4` for MP4

The corresponding capabilities are added to the DIND host catalogue. Their presence in the catalogue does not mean a provider implements them. A provider that does not advertise every required capability remains `BLOCKED`. A plan never starts dispatch: `plan_only=true` and `dispatch_started=false`. The host must return a matching completed response, output path, byte length, frame count and output SHA-256 before DIND accepts the export.

## Production quality gates

- **Identity:** faces, proportions, costume, typography and product marks remain stable.
- **Temporal coherence:** no accidental morphs, flicker, duplicated details, lighting drift or unexplained background movement.
- **Motion:** anticipation, key pose, follow-through and settle are legible; camera movement has a declared path.
- **Loop:** first/last pose and motion phase connect without a visible seam.
- **Technical:** exact canvas, rational FPS, contiguous frame order, safe paths and verified hashes.
- **Editorial:** no invented interface states, benchmark values, engine features or unsupported product claims.
- **Provenance:** retain the source prompt, approved references, generation notes, output hashes and human review.

## Security and non-claims

The bridge does not call ChatGPT, store credentials, upload references, train models, execute inference or perform media encoding itself. Prompt file writes are represented as explicit host requests; Reaper does not write around the host boundary. Media hashing and encoding remain explicit native host capabilities.

A valid Reaper brief or frame bundle is not proof of visual quality, temporal consistency, licensing or authorship. `READY_TO_SUBMIT` is an admitted request plan, not a completed render. Only a matching, verified host result can be accepted as an exported GIF or MP4. The capability catalogue describes what a provider may declare; it does not implement that provider or make it available automatically.
