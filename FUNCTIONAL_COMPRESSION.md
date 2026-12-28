# Functional Compression Contract — DIND

**Target:** DIND video and animation production engine  
**Status:** Target architecture added; source-code migration remains gated on caller/dependency audit and parity tests.

Свести generation, animation, compositing, media ingest and render/export to четыре механизма; providers and render backends remain pluggable specialized handlers.

## Four public orchestration mechanisms

| Mechanism | Responsibility | Existing operation families absorbed |
|---|---|---|
| `resolve` | Нормализовать creative brief, story/shot plan, assets, media metadata, models/providers, audio and render settings. | brief validation, prompt normalization, asset/media ingest, provider capability lookup, profile resolution |
| `plan` | Построить shot/storyboard timeline, temporal plan, provider route, compositing/animation graph and render queue within budgets. | story/shot planning, model routing, audio/subtitle planning, scene graph, render scheduling, quality gates |
| `execute` | Выполнить provider calls and host adapter work, animation/compositing, frame/render passes and media transforms through explicit backends. | video/image generation, drawing/rig/interpolation, layer/mask/color compositing, temporal QC, render passes |
| `commit` | Собрать export/package, manifests, timecodes, audio/subtitle outputs, validation receipt and reproducibility evidence. | render/export, package assembly, delivery, metadata/timecode write, QC receipt, telemetry |

## Implementation owners

- `generation/`
- `media/`
- `project/`
- `render/settings.rpr`
- `core/`
- `animation/`
- `compositing/`
- `pipeline/`
- `render/`
- `src/ai_video_v4/`
- `generation/providers.rpr`
- `generation/host_bridge.rpr`
- `pipeline/delivery.rpr`
- `generation/output.rpr`
- `render/export.rpr`
- `docs/`
- `tests/`

## Non-negotiable guards

- Generation provider selection and actual provider execution are separate stages.
- Render queue planning is bounded and does not start jobs before commit/dispatch.
- Media paths and archives obey security/path policy; no unsafe extraction.
- Temporal QC, output validation and delivery receipt must remain observable separately.

## Migration order

1. Inventory exported functions and real call sites; separate wrappers, data/config and leaf algorithms.
2. Move repeated formats, presets, thresholds, units and profiles into typed registries.
3. Route public operations through the four mechanisms while retaining specialized handlers.
4. Add parity tests for normal, boundary, failure, determinism and compatibility cases.
5. Delete a duplicate public implementation only after proving it has no remaining callers and CI passes.

**Important:** This contract does not claim the source-code migration is already complete. Existing implementation files remain untouched in this first commit.
