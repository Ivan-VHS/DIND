# DIND adapter — HopeYouRise VFX shot cues v1

DIND owns scene, shot, timing and render-job policy. HopeYouRise owns bounded particle simulation and CPU reference drawing. The bridge is a data-only shot cue; it does not give the engine control of DIND's timeline or media files.

## Cue shape

A shot cue consists of:

- `shot_id`: stable DIND shot identifier.
- `frame_start` / `frame_end`: inclusive shot-local frame range.
- `event_id`: stable editorial cue ID.
- `preset_id`: validated local HYR VFX preset.
- `origin`: shot-local Q16.16 position after camera/layout conversion.
- `enabled`: author-controlled editorial toggle.

## Rules

- Resolve the shot frame rate and camera transform in DIND before converting a cue to HYR ticks.
- Convert frame positions to ticks with integer rational arithmetic; do not use floating-point wall-clock time.
- Clamp nothing silently. Reject negative or out-of-range duration/position values.
- Missing preset assets produce a visible validation issue and do not fail the entire shot plan.
- VFX is a presentation/render input only. The engine cannot rewrite scene timing, shot ordering, character locks, delivery status or audio jobs.
- All preset references are local project references; the engine does not fetch them over the network.

## Quality evidence

A render receipt should record the shot ID, cue IDs, preset hashes, engine revision, tick rate, frame range, active-particle maximum and dropped-particle count. An absent cue or a zero-particle render is not evidence that media rendering succeeded.
