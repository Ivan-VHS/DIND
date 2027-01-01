# DIND frame handoff for HYR runtime v2

**Task:** `2027-01-01-hyr-reaper-runtime-expansion-v2`  
**Owner:** DIND — animation and video timeline orchestration.

## Producer/consumer split

Reaper defines animation graph states, clip identity, rational playback rate and semantic frame events. HYR owns the authoritative native tick and emits its presentation snapshot. DIND owns timeline assembly, shot sequencing and render job orchestration.

## Frame receipt

A frame-job receipt must identify:

- source commit and scene/snapshot digest;
- simulation tick and presentation frame index;
- rational animation rate numerator/denominator and carried remainder;
- logical dimensions, pixel format, stride and color interpretation;
- clip/state ID and ordered semantic events;
- render provider and output artifact digest.

## Ordering and safety

Frame indices are monotonic per shot. Tick-to-frame conversion is explicit and rational; timestamps are not used to infer simulation order. A presentation event must not be converted into a gameplay hit or confirmed audio cue without the owning native/game policy receipt.

The current Reaper frame graph is a dependency/validation contract only; it does not submit GPU work or render video.
