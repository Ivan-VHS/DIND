# Visual Pipeline Adoption — DIND

**Role:** cinematic production planning, shot design, animation, compositing and delivery.

## Adopted work

- Extend the typed scene/shot model with camera path, lens/FOV, aperture, focal distance, shutter/motion-blur intent, lighting rig, atmosphere, color grade, subtitle/caption and delivery settings.
- Give every shot a deterministic render seed, input asset hashes, frame range, resolution, frame rate, color space, LUT identity and renderer version.
- Model compositing as an explicit dependency graph: source media, transforms, masks, particles, lighting accents, grade, titles and final output.
- Support draft/preview/final render profiles with frame sampling, quality caps, render estimates and resumable job state.
- Add a trailer renderer plan with camera paths, controlled slow motion, transitions, music markers, safe-area guides and legal asset attribution.
- Keep generated media and project sources separate; no destructive overwrite of source clips.

## Acceptance gates

1. Every shot has validated dependencies and a renderable camera/output contract.
2. Render manifests are reproducible and identify missing media.
3. LUTs and output transforms declare color space and transfer function.
4. Preview and final jobs produce auditable output receipts.
5. Subtitle-safe framing and reduced-motion alternatives are available.
