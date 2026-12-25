# DIND AI Video Production Stack

DIND combines its existing prompt-to-video request registry, generation job graph, provider host bridge and NLE project model with a production-profile layer for anime, live-action film and cartoons.

## Integrated Reaper modules

- `production/profiles.rpr` — genre-specific visual language, camera language and negative-prompt constraints.
- `production/temporal_qc.rpr` — character locks, adjacent-shot and chunk handoff metadata, temporal acceptance.
- `production/anatomy_qc.rpr` — anatomy, silhouette and identity review contracts.
- `production/anime_passes.rpr` — separate genga, clean-line and cel-shading render passes.
- `production/optics_profiles.rpr` — camera lens and film-look metadata.
- `production/composite_plan.rpr` — layered composition, AOV and VFX simulation work orders.
- `production/delivery_qc.rpr` — media integrity, frame-count, fps, resolution and provenance gates.
- `production/production_pipeline.rpr` — composes the above into one per-shot production plan.
- `src/dind_main.rpr` — public API that exposes production plans and QC validators to DIND entry points.

## Web workbench

The browser editor includes a local AI Generation panel. It exports a versioned `.dind.request.json` handoff with genre, prompt, dimensions, rational frame rate, frame count and explicit host-adapter requirements. The panel does not call a model directly.

## Execution boundary

Reaper owns creative intent, style rules, shot planning, identity constraints, quality policy and the dependency graph. A trusted, installed host adapter owns provider API calls, credentials, GPU inference, media decode, VFX execution and encoding. Credentials must never be embedded in `.rpr` source or exported request manifests.

A plan, queued job or successful provider response is not by itself a finished master. DIND requires verified output evidence: provider/model revision, input digest, output artifact identity, decode result, frame count, fps, dimensions and quality reports.

## Verification

Run the Reaper smoke test from the repository root:

```sh
python -m reaper tests/production_profiles.rpr
```

The test is authored against the documented Reaper source surface. It must be executed with the target Reaper checkout before this capability is marked runtime-verified. Python/CI static checks do not establish GPU inference or final-render readiness.
