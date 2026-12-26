# Project Atlas — DIND

> A production-pipeline map connecting director intent, Reaper work orders, story/shot systems, generation, animation, post-production and host execution.

**Mission.** DIND is a Reaper-native production control plane for AI anime, animation, cartoons and films. It creates deterministic production plans and provider-neutral work orders; actual media generation and delivery require a separately installed and permissioned Host Adapter.

## Start here

[README](README.md) · [Architecture](ARCHITECTURE.md) · [Public entry point](dind_studio.rpr) · [Studio orchestration](src/dind_studio.rpr) · [AI Video Engine 4.1](docs/AI_VIDEO_ENGINE_4_1.md) · [Project schema](contracts/dind.project.v1.schema.json) · [Tests](tests)

## From director intent to a verified master

```mermaid
flowchart LR
    N0["Public Reaper entry"]
    N1["Studio orchestrator"]
    N2["Project and story contracts"]
    N3["AI image/video engines"]
    N4["Production pipeline"]
    N5["Post-production"]
    N6["Host adapter boundary"]
    N7["Acceptance and QC"]
    N0 --> N1
    N1 --> N2
    N2 --> N3
    N3 --> N4
    N4 --> N5
    N5 --> N6
    N6 --> N7
    X["QC evidence + media artifacts"] -. "returned by approved host" .-> N7
```

| Stage | Source | Responsibility |
|---|---|---|
| Public Reaper entry | [`dind_studio.rpr`](dind_studio.rpr) | Stable public import surface for deterministic production plans. |
| Studio orchestrator | [`src/dind_studio.rpr`](src/dind_studio.rpr) | Builds typed, deterministic dind.job.v1 work orders. |
| Project and story contracts | [`contracts`](contracts) | Project, scene, shot, character, motion and delivery schemas. |
| AI image/video engines | [`src/ai_video_v4/dind_main.rpr`](src/ai_video_v4/dind_main.rpr) | Prompt-to-video planning, storyboard validation and provider-neutral job graphs. |
| Production pipeline | [`pipeline`](pipeline) · [`story`](story) · [`timeline`](timeline) · [`generation`](generation) · [`animation`](animation) | Coordinate scene coverage, shot sequencing, keyframes, motion and dependent chunks. |
| Post-production | [`compositing`](compositing) · [`render`](render) · [(removed from the product map)](src/dind_audio_delivery.rpr) | VFX, compositing, grade, audio delivery, encode and mux plans. |
| Host adapter boundary | [`src/dind_host_contract.rpr`](src/dind_host_contract.rpr) · [`integrations`](integrations) | Permissioned provider execution, media transfer, polling, cancellation and artifact retrieval. |
| Acceptance and QC | [`tests/test_dind_studio.rpr`](tests/test_dind_studio.rpr) · [`tests/test_dind_ai_video_v4.rpr`](tests/test_dind_ai_video_v4.rpr) | Validate production plans and workflow contracts before host execution. |

## The completion boundary

A successful call to `build_director_production_plan` means **PLAN_READY**. It does not mean that a film was rendered.

The Host Adapter is responsible for validating provider capabilities, requiring approvals, submitting and polling jobs, resolving dependent video chunks, retrieving media, verifying checksums and persisting artifact manifests. A production job remains host-required until real artifacts and QC evidence return.

## Cross-module contracts

- **Director intent is explicit:** project profile, fps, dimensions, color space, scenes, shots, characters, grade, audio and delivery live in typed request data.
- **Identity is revision-locked:** character bibles, model sheets and invariants must remain attached to downstream shot and generation jobs.
- **Generation is dependency-aware:** keyframes, inbetweens and video chunks must retain ordering and preceding-frame continuity.
- **Post-production is planned, not presumed:** VFX, AOV, grade, sound, encode and mux actions need host capability and approval.
- **QC gates are mandatory:** identity, anatomy, palette, camera axis and temporal consistency require evidence; a repair pass must be followed by re-QC.
- **Artifacts are immutable evidence:** preserve checksums, source work order, provider version and QC outcome.

## Verification route

With the Reaper runtime installed:

```sh
python -m reaper --check dind_studio.rpr
python -m reaper tests/test_dind_studio.rpr
```

Additional acceptance fixtures include [hybrid pipeline tests](tests/test_dind_hybrid_pipeline.py), [AI Video Engine tests](tests/test_dind_ai_video_v4.rpr) and [prompt-to-video tests](tests/test_prompt_to_video.rpr). These validate plans and contracts; they do not substitute for a provider-backed render receipt.

---
*Atlas schema: v1 · Repository: `Ivan-VHS/DIND` · Updated: 2026-12-27*
