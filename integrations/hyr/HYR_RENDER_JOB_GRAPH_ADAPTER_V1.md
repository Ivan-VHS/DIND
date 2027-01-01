# DIND × HYR render job graph adapter v1

**Owner:** DIND production/render workflow  
**Consumer:** HYR render intent and DAK host scheduler  
**Status:** pipeline contract; no renderer implementation is implied.

## Role

DIND describes production-level shot, sequence, asset preparation and frame-export dependencies. HYR describes engine-side render passes. DAK owns execution resources, worker threads and GPU provider dispatch. These graphs are related but not interchangeable.

## Mapping

A DIND job may reference:
- project/shot/sequence identity and revision;
- input HYR scene/render snapshot generation;
- render profile and requested output;
- dependencies and declared read/write artifacts;
- memory/GPU/time budgets;
- retry and cancellation policy.

A bridge maps a fully validated DIND DAG into host jobs. It does not pass arbitrary callbacks or device handles into HYR.

## Correctness

Reject cycles, missing predecessors, stale scene generations, conflicting artifact writes and budget overflow before dispatch. Publish outputs in stable task-ID order after all dependencies succeed. Keep simulation authority separate from render-farm scheduling.

## Qualification

Fixtures cover cycle detection, dependency ordering, stale input snapshots, duplicate output ownership, cancellation, retry idempotency and deterministic manifest hashes. Real GPU output requires a separately qualified DAK backend.
