# DIND — Digital Image & Narrative Director

DIND is a Reaper-first studio core for film, anime, animation and post-production workflows. The application logic in this repository is authored in Reaper .rpr only. No JavaScript, Python, HTML, CSS or native source is used as DIND application code in this increment.

## What is implemented in Reaper

- Versioned project manifest and media-asset contracts.
- Rational frame-rate arithmetic, including fractional rates such as 24000/1001.
- Multitrack timeline validation, clip source ranges, asset references and overlap checks.
- Exposure-sheet validation and ordered scalar/vector keyframe tracks.
- A compositing graph contract with deterministic topological ordering and cycle-safe edge rules.
- Export-profile validation for common ProRes, DNxHR, H.264/H.265 and image-sequence targets.
- Render preflight that checks explicitly supplied host capabilities and requires confirmation.
- Production task-state transitions and a delivery QC checklist.
- A single Reaper entry point at DIND.rpr and a source-level conformance fixture.

## Run

Install or check out Reaper, then from the DIND repository root:

~~~sh
python -m reaper --check DIND.rpr
python -m reaper --check src/dind/studio.rpr
python -m reaper tests/dind_studio_v1.rpr
python -m reaper examples/film_pipeline.rpr
~~~

The conformance fixture is intentionally a .rpr program. Its assertions use the Reaper reference runtime.

## Architecture

- DIND.rpr — application entry point.
- src/dind/core.rpr — bounded shared validation.
- src/dind/timebase.rpr — exact rational frame arithmetic.
- src/dind/project.rpr — projects, assets, tracks and clips.
- src/dind/animation.rpr — exposure sheets and keyframes.
- src/dind/compositor.rpr — compositing DAG contracts.
- src/dind/render.rpr — export profile and render preflight.
- src/dind/pipeline.rpr — task lifecycle and delivery gate.
- src/dind/studio.rpr — public application facade.
- tests/ and examples/ — Reaper-native verification and sample flow.

## Honest capability boundary

This increment is a real Reaper source-level studio core with validated AI-generation and delivery plans, not yet a complete interactive video editor or an operational diffusion engine. .rpr supplies project, prompt, generation, temporal-consistency, compositing and export contracts. Actual diffusion/flow-matching inference, ControlNet/LoRA loading, temporal attention, pixel-buffer compositing, filesystem writes, media decoding/encoding, waveform and frame preview, GPU rendering, ACES transforms, audio DSP and native window presentation still require host services that this repository does not yet contain.

Generation, compositing, render and export modules deliberately return validated plans with executed=false. They never report that a frame, atlas or movie exists merely because a profile passed validation. See docs/AI_GENERATION_PIPELINE.md and docs/PRODUCTION_GATES.md for the host contracts and remaining release gates.

## License

Apache-2.0. See LICENSE.
