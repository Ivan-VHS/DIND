# DIND AI Production Studio 5.0

Reaper-native production control plane for AI anime, animation, cartoons and films.

## Source layout

- `dind_studio.rpr` — stable public entry point.
- `src/dind_studio.rpr` — production orchestration and typed work-order plans.
- `tests/test_dind_studio.rpr` — acceptance fixture for the complete production plan.

## Production pipeline

1. Director profile and dramatic intent.
2. Scene coverage, shot direction and storyboard panels.
3. Revision-locked character bible, model sheets, turnaround and expressions.
4. Approved pose-to-pose keyframe generation (genga).
5. Root, body, facial and camera motion controls.
6. Pose-conditioned inbetween animation (douga), chunked video generation and frame handoff.
7. Identity, anatomy, palette, camera-axis and temporal consistency gates with bounded two-pass repair and mandatory re-QC.
8. Layered VFX/CGI, AOVs and compositing plans.
9. Motivated lighting, color script, grade and display transform.
10. Dialogue/ADR, Foley, ambience, score, stem mix, picture encode, mux and master QC.

## Reaper API

Import the root module and call:

```rpr
import "dind_studio.rpr" as dind

make result := dind["build_director_production_plan"](request)
assert(result[0] == "PLAN_READY", "DIND production plan must validate")
```

The request object contains:

- `project`: project id/title, kind, style, fps, dimensions and color space.
- `scenes`: ordered scene records with slugline/story beat, location/time and sound prompts.
- `shots`: shot ids, scene references, framing, staging, blocking, camera direction, keyframes, motion, VFX and lighting.
- `characters`: canonical designs with revision, face/body/silhouette/costume/palette, signature features, references and invariants.
- `director`, `grade`, `audio`, `provider`, `workflow`, `delivery`: explicit production profiles.

See `tests/test_dind_studio.rpr` for an executable example fixture.

## Execution contract

The Reaper module creates deterministic `dind.job.v1` work orders. It does not claim that a plan is a rendered film.

A separately installed and permissioned **DIND Host Adapter** must:
- validate provider workflow graphs and required model capabilities;
- require approval for generation, motion, VFX, grade, sound and encode actions;
- submit, poll, cancel and resume provider jobs with idempotency keys;
- resolve dependent video chunks by passing the preceding chunk's final frame;
- retrieve media and QC evidence, verify checksums and persist artifact manifests;
- run media processing, compositing, audio DSP, encoding and muxing.

A job stays host-required until the adapter returns an artifact and evidence. Failed or incomplete jobs must not be represented as completed masters.

## Runtime

With the Reaper runtime installed:

```sh
python -m reaper --check dind_studio.rpr
python -m reaper tests/test_dind_studio.rpr
```

The compiler/runtime must be present to execute the acceptance test. Structural inspection alone is not a substitute for compiler validation or a real provider render.
