# DIND ChatGPT Motion Media Bridge v1

**Status:** local prompt/ingest/export helper; ChatGPT generation remains a user-driven step in the ChatGPT interface.

## Purpose

This bridge makes ChatGPT-generated motion assets usable in DIND without pretending that DIND has private access to the ChatGPT interface or an undocumented generation API. It standardizes the brief, continuity instructions, frame manifest, integrity checks and local GIF/MP4 assembly.

DIND remains the production authority for shot IDs, rational frame rate, timeline placement, continuity review, visual QC and final delivery. Reaper remains the owner of the existing provider-neutral generation and host-dispatch contracts. ChatGPT is an optional creative handoff, not a replacement for either layer.

## End-to-end workflow

1. Describe the target in a brief that follows `ivhs.chatgpt-motion-brief.v1`.
2. Compile a copy-ready prompt:
   ```sh
   python scripts/tools/chatgpt_motion_bundle.py prompt --brief motion/brief.json --output motion/chatgpt-prompt.md
   ```
3. Copy the prompt into ChatGPT. Attach only reference images that you are allowed to use. Ask for one coherent action, stable identity, stable scene geometry and explicit timing. For a GIF, ask for a seamless loop or a uniform sprite sheet with equally sized cells and no gutters/labels. For a video, prefer a single shot unless the shot list explicitly calls for cuts.
4. Save returned frames under the bundle folder. Number them in display order; do not silently drop, duplicate or reorder frames.
5. Create `bundle.json` using `ivhs.chatgpt-motion-bundle.v1`. Each frame path is relative to the manifest and every SHA-256 digest must match the saved bytes.
6. Validate before using or sharing the package:
   ```sh
   python scripts/tools/chatgpt_motion_bundle.py validate --bundle motion/sequence/bundle.json
   ```
7. Assemble a GIF or MP4:
   ```sh
   python scripts/tools/chatgpt_motion_bundle.py gif --bundle motion/sequence/bundle.json --output dist/preview.gif
   python scripts/tools/chatgpt_motion_bundle.py mp4 --bundle motion/sequence/bundle.json --output dist/preview.mp4
   ```

GIF assembly requires Pillow. MP4 assembly requires FFmpeg on PATH. The validation and prompt commands use the Python standard library only.

## Brief contract

Required fields: `schema`, `project`, `target` (`gif` or `video`), `duration_seconds`, `subject`, `action`, `scene`, `camera`, `visual_style`, `palette` and `continuity_anchor`. Optional `preserve` and `avoid` arrays are compiled into separate positive and negative sections.

Example:

```json
{
  "schema": "ivhs.chatgpt-motion-brief.v1",
  "project": "DIND product ident",
  "target": "gif",
  "duration_seconds": 3,
  "aspect_ratio": "1:1",
  "subject": "A minimal geometric DIND mark",
  "action": "three panels align, settle, and return to their starting position",
  "scene": "a clean dark studio with generous negative space",
  "camera": "locked frontal camera",
  "visual_style": "precise motion-design, crisp edges, restrained glow",
  "palette": "black, white and signal yellow",
  "continuity_anchor": "same mark geometry, spacing, stroke weight and background",
  "preserve": ["no geometry warping", "smooth easing", "readable silhouette"],
  "avoid": ["unrequested text", "watermarks", "extra logos", "flicker"]
}
```

## Frame bundle contract

The manifest schema is `config/chatgpt-motion-bundle.v1.schema.json`. A minimal manifest contains a project ID, sequence ID, rational FPS, canvas dimensions, loop flag and an ordered array of frames. Every frame has an integer index, a relative image path and a lowercase SHA-256 digest.

The validator fails closed on an unknown schema, missing files, absolute paths, parent-directory traversal, symlink escapes, unsupported extensions, unordered/non-contiguous indices, invalid dimensions/rates or mismatched hashes. A valid manifest proves package integrity only; it does not prove visual quality, temporal coherence, ownership rights or model provenance.

## Production quality gates

- **Identity:** faces, body proportions, costume, typography and marks remain stable.
- **Temporal coherence:** no accidental morphs, flicker, duplicated limbs, abrupt lighting changes or unexplained background movement.
- **Motion:** anticipation, key pose, follow-through and settle are legible; camera movement has an intentional path.
- **Loop:** first/last pose and motion phase connect without a visible seam.
- **Technical:** all frames use the declared canvas; frame order and hashes verify; FPS is rational rather than rounded.
- **Editorial:** no invented interface states, benchmark values, engine features or unsupported product claims.
- **Provenance:** retain the source prompt, references, generation notes, timestamps and output hashes in the project record.

## Boundaries and security

The tool does not call ChatGPT, store credentials, upload references, train models or run inference. It does not install or download model weights. Generated files are untrusted inputs: keep paths inside the bundle, review content before publishing and do not place secrets or private source media in prompt text. The helper uses argument arrays rather than a shell for FFmpeg execution.

A `PASS` from the validator means the manifest and referenced bytes satisfy the local checks. It is not a claim that ChatGPT successfully generated or exported a GIF/video, or that DIND has rendered a final master.
