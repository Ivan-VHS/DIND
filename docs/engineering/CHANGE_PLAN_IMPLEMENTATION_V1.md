# Repository change-plan implementation — wave 1

**Date:** 2026-12-28  
**Branch:** `maintenance/plan-wave-1-20261228`  
**Scope:** Project-manifest numeric integrity and production-plan validation.

## Changes in this branch

- Tightened integer validation so Python booleans are not accepted as dimensions, frame counts, frame-rate terms or keyframe indexes.
- Rejected boolean and non-finite opacity values.
- Rejected boolean and non-finite seconds in the exact timebase conversion entry point.
- Added regression tests for these cases.

## Existing verification entry points

```sh
python -m compileall -q tools tests
python -m unittest discover -s tests -v
python tools/validate.py
```

## Remaining acceptance

- [ ] Expand duplicate/reference/cycle validation for all storyboard and shot graphs.
- [ ] Require explicit user approval and a permissioned host adapter before external provider submission.
- [ ] Make submit/poll/cancel/resume idempotent with bounded timeout and retry behavior.
- [ ] Require artifact checksums and QC evidence before a job can enter delivered/verified state.
- [ ] Keep audio DSP and mastering in VentuSample.

A validated work order is not a rendered film. Host execution remains a separately installed and approved boundary.
