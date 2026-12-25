# DIND — Video & Animation Studio

DIND is a modular video and animation studio with a Reaper-native creative and production orchestration layer.

## AI video production

The mainline request-to-video engine is in `src/dind_main.rpr`. It compiles prompts and shot plans into dependency-ordered generation jobs, then hands those jobs to an explicitly installed, permissioned host adapter.

The production-profile layer adds dedicated anime, film and cartoon direction, character identity locks, temporal continuity, anatomy review, anime genga/clean-line/cel-shading pass plans, camera optics, layered VFX/AOV compositing and evidence-based delivery QC.

See [AI Video Production Stack](docs/AI_VIDEO_PRODUCTION.md) for module boundaries and acceptance instructions.

## Local editor

Open `app/index.html` in a current browser or run the local launcher in `tools/launch.py`. The editor includes a timeline, media library, inspector, preview transport and an AI Generation workbench that exports a versioned Reaper request handoff.

The browser workbench creates request manifests; it does not call a model, upload media or claim that inference has run.

## Run Reaper checks

From the repository root with the target Reaper reference runtime installed:

```sh
python -m reaper --check DIND.rpr
python -m reaper tests/production_profiles.rpr
```

## Execution boundary

Reaper owns creative intent, shot planning, style rules, identity constraints, quality policy and job dependencies. A trusted host adapter owns provider API calls, credentials, GPU inference, media decoding, compositing execution and encoding. Credentials never belong in `.rpr` files or exported request manifests.

A queued job is not a finished video. Completed media must include provider/model provenance, input digest, output artifact identity, decode evidence, frame count, frame rate, dimensions and quality reports.

VentuSample remains the external owner of audio synthesis and DSP. DIND's generation handoff defaults to video-only mode.
