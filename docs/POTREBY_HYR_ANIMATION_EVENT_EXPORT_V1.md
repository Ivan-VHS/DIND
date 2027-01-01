# Potreby → HYR → DIND animation event export v1

Potreby owns deterministic combat state; HopeYouRise owns reusable presentation primitives; DIND owns shot/timeline orchestration. Exported events are read-only presentation evidence, never gameplay commands.

## Time and ordering

All animation markers use the authoritative Potreby simulation tick at 60 Hz plus a per-tick sequence. Wall-clock timestamps and render-frame rates must not determine combat or event order. A frame-rate conversion uses a rational numerator/denominator with carried remainder. Missing source commit, match digest or fighter identity makes a render job non-reproducible.

## Permitted event kinds

The v1 export supports clip-state changes, frame markers, camera markers and scene markers. It does not permit events to confirm a hit, alter damage, consume input, award a round or emit an authoritative audio cue. Such outcomes must carry a receipt from the owning Potreby native simulation.

## Asset and rendering ownership

DIND assembles a reviewable shot graph and invokes explicitly configured render providers. HYR emits a canonical render-command view. VentuSample owns audio assets and DSP. The animation export contains identifiers and metadata only; it does not silently copy licensed media or embed arbitrary file paths.

## Validation

Reject unknown schema versions, duplicate event IDs, negative ticks, non-monotonic ordering and entity/fighter references with stale generations. Keep raw renderer output separate from grading, compositing and editorial transforms.
