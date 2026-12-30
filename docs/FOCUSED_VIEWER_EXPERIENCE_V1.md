# DIND Studio — Focused Viewer & Production Workbench v1

**Status:** experience specification / proposed UI behavior.  
**Scope:** DIND Studio viewer, timeline, shot inspector, render queue and delivery review.  
**Revision:** 2026-12-28.  
**Authority:** complements ARCHITECTURE.md, docs/PRODUCTION_ACCEPTANCE.md and the existing project/host-adapter contracts. It does not promote planned engine capabilities to implemented status.

## 1. Product translation

The Noir Player manifesto contributes one central rule to DIND: **the visual work is the primary surface; controls exist to serve the current production task.** DIND is not redesigned as a media player. Its viewer, timeline and shot context form one editorial workspace.

The viewer must dominate while reviewing a shot. Secondary controls should recede during playback and return when the user pauses, scrubs, selects a clip or opens a review task. Density comes from context and clear hierarchy, not from shrinking every control.

## 2. Workspace anatomy

| Region | Responsibility | Visibility rule |
|---|---|---|
| Viewer | Current frame, shot preview and comparison | Largest stable region; never covered by persistent decorative chrome |
| Transport strip | Play/pause, frame step, timecode, range and zoom | Visible on interaction or when transport state needs attention |
| Timeline | Tracks, clips, keyframes, markers and audio references | Persistent but compact; resizable without obscuring the viewer |
| Shot inspector | Framing, camera, character, motion, VFX and grade references | Opens for the selected shot/clip; groups fields by production responsibility |
| Render queue | Job state, progress, cancellation, retry and output evidence | Collapsed until a job is selected or needs attention |
| Delivery review | Artifact, checksum, QC evidence and approval | Separate from the render-plan view; never inferred from a green progress bar |

The viewer should keep a stable image area when panels open or close. Panel changes must not cause avoidable frame rescaling or timeline jumps.

## 3. Contextual interaction

- **Playing:** controls fade to transport essentials. The picture remains unobstructed. Do not animate over the video or create a competing focal point.
- **Paused:** expose frame stepping, safe-area guides, viewer zoom, comparison and available inspection tools.
- **Scrubbing:** show the exact time/frame under the pointer and a preview only when a valid preview frame exists. Do not invent thumbnails for missing media.
- **Selecting a shot:** open the inspector at the relevant section and focus the first actionable field. Preserve the user's viewer zoom and timeline scroll.
- **Selecting a keyframe:** reveal its value and interpolation context while keeping the surrounding track visible.
- **Rendering:** place progress, current stage, elapsed time and Cancel in the queue. Keep the viewer interactive when the backend permits it.
- **Reviewing output:** distinguish a preview export, an encoded candidate and a QC-verified master.

Every control must describe a real action. Disabled controls state the missing prerequisite instead of silently doing nothing.

## 4. Truthful production states

Use explicit, non-interchangeable labels:

1. **Draft** — editable creative data.
2. **Plan validated** — the DIND work order passed local contract validation.
3. **Approval required** — a host-side action is awaiting explicit approval.
4. **Submitted** — the configured host adapter acknowledged submission.
5. **Processing** — the host reports active work.
6. **Output received** — an artifact was retrieved and its identity recorded.
7. **QC passed** — the configured checks passed for that artifact.
8. **Master verified** — delivery evidence and required review are complete.
9. **Failed / Interrupted** — include the failing stage and safe next action.

A valid plan is not a render. A submitted job is not an output. A retrieved output is not a verified master. Keep these distinctions visible in labels, buttons, receipts and exports.

## 5. Visual language

- Retain DIND's current product identity and token source. Do not blindly transplant Noir Player's gold palette.
- Use one semantic accent for the current selection or primary action; use neutral surfaces for timeline lanes, inspectors and metadata.
- Separate image content from controls with stable contrast and restrained panel depth.
- Use tabular numerals for frame numbers, timecode, dimensions and progress.
- Use color plus text/icon for state; color alone must never communicate approval, failure or verification.
- Avoid glow, grain and animated decoration over the viewer. Motion is reserved for state transitions and direct-manipulation feedback.

## 6. Responsiveness and runtime behavior

- Prefer state-change events from the editor/renderer over high-frequency UI polling.
- Keep playback, frame evaluation and audio timing independent from optional panel animation.
- Cancel, pause and retry controls must reflect host capabilities; never show an enabled control that cannot reach the host.
- On smaller windows, collapse the inspector into a drawer before compressing the viewer below a usable size.
- Honor reduced-motion preferences. No transition may delay input or conceal the current state.
- Show last-update time and source for asynchronous render or QC information.

## 7. Microcopy

| Situation | Preferred text |
|---|---|
| No project | “Open a project to view its timeline and media.” |
| Missing media | “Media is offline. Relink the source before rendering.” |
| Plan ready | “Plan validated. No render has been submitted.” |
| Approval pending | “Waiting for approval on the selected host action.” |
| Render running | “Rendering frame range 120–248 · Cancel available.” |
| Output retrieved | “Output received. QC has not run yet.” |
| QC failure | “QC failed: {reason}. Review evidence before retrying.” |
| Verified | “Master verified · {artifact} · {checksum status}.” |

Do not use “Done” for a completed plan, preview or partial artifact.

## 8. Acceptance checklist

- [ ] Viewer remains the dominant region during playback and review.
- [ ] Context panels appear for the selected task and preserve workspace position.
- [ ] Timecode/frame values are unambiguous and use tabular numerals.
- [ ] Missing media, unavailable preview and failed render have distinct states.
- [ ] Plan, submission, output, QC and verified-master states cannot be confused.
- [ ] Keyboard transport and visible focus are available for implemented controls.
- [ ] Reduced motion works and never blocks input.
- [ ] Screenshots cover playing, paused, scrubbing, selected shot, render and failure states.
- [ ] The current production acceptance matrix remains the authority for implementation maturity.

**Implementation rule:** this document defines the intended experience. A behavior becomes implemented only when the corresponding DIND UI/engine path and regression evidence exist.
