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

## Advanced prompt-to-video engine

The advanced Reaper-native prompt-to-video extension is available at
`src/ai_video_v4/dind_main.rpr` (engine 4.1.0), with compatibility entry
points exposed from `src/dind_main.rpr`.

The prompt-first path turns a free-form prompt into an approved storyboard
request, validates model-produced shot plans, then builds provider-neutral
generation, continuity, animation, VFX/compositing, NLE and delivery plans.
Provider contracts include local ComfyUI, Comfy API v2 and generic asynchronous
HTTP adapters.

See [AI Video Engine 4.1 integration](docs/AI_VIDEO_ENGINE_4_1.md) for the
source map, examples, test entry point and execution boundaries. The engine
plans and validates jobs; actual inference, media transfer, compositing and
encoding remain responsibilities of an explicitly configured and approved
DIND Host Adapter.


## Local AI image generation

DIND uses Reaper ImageForge as its local image-generation provider for style frames, character and environment concepts, props, and approved still-image references. Start the provider from the Reaper repository with:

~~~sh
python -m pip install -e '.[imageforge]'
reaper-imageforge serve --host 127.0.0.1 --port 8765
~~~

DIND owns the creative context and review workflow; Reaper owns model loading and inference. The service does not bundle foundation-model weights. Generated stills are candidate assets, not finished animated shots. See [ImageForge integration v1](docs/IMAGEFORGE_INTEGRATION_V1.md).


Reaper-native still-image orchestration is exposed in \`src/ai_image_v1/dind_imageforge.rpr\` and from both DIND Studio APIs. Its contract fixture is \`tests/test_dind_imageforge.rpr\`:

~~~sh
python -m reaper tests/test_dind_imageforge.rpr
~~~

## Unified Reaper Cinema Production Engine v1

The new `cinema/engine.rpr` module unifies DIND's existing video, ImageForge, animation, timeline, compositing and QC contracts into a single Reaper-native sequence compiler. It produces frame-accurate sequence placements, exposure sheets, approved keyframe work orders, dependent frame-generation chunks, temporal-QC jobs, QC-gated VFX graph rendering, ACES color transforms, shot and sequence assembly, master encoding and final master-QC work orders.

The public facade is exposed through `src/dind_main.rpr`:

~~~rpr
import "src/dind_main.rpr" as dind

make plan := dind.compile_cinema_sequence(
    project,
    "sequence-main",
    shots,
    providers,
    approval_ref,
    "h264",
    24
)

assert(plan[0] == "PLAN_READY", "cinema production plan must validate")
make dispatch := dind.cinema_dispatch_manifest(plan)
assert(dispatch[0] == "OK", "host dispatch must be ready")
~~~

The engine requires a project-relative master output path and uses zero-based, half-open frame ranges, deterministic job IDs and idempotency keys, explicit chunk dependencies, provider capability routing, approval references and a host preflight gate. Providers must be configured as qualified and declare the required DIND Host Contract capability. Credentials stay in the host secret store.

`PLAN_READY` is a validated work graph, not a claim that a model ran or an MP4 exists. Actual AI inference, GPU execution, media transfer, compositing, encoding and evidence collection remain the responsibility of the separately installed and permissioned DIND Host Adapter. Master delivery is accepted only after media metadata/decode checks, a SHA-256 receipt and temporal-QC evidence pass.

See [Cinema Production Engine v1](docs/CINEMA_PRODUCTION_ENGINE_V1.md), [acceptance test](tests/test_cinema_engine.rpr) and [example](examples/cinema_sequence.rpr).
