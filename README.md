# DIND AI Production Studio 5.1

DIND is a **Reaper-only** application source tree for planning and supervising AI anime, animation, cartoons and cinematic video. All executable application and domain logic is authored in Reaper (`.rpr`). There is no parallel Python, JavaScript or browser-editor implementation.

## Canonical entry points

- `DIND.rpr` — canonical application entry point and startup validation.
- `main.rpr` — compatible interactive launch entry.
- `dind_studio.rpr` — stable public production API.
- `src/dind_studio.rpr` — director-led planning, character/world bibles, keyframes, motion, temporal QC, VFX, color and picture-master delivery.
- `native_gui/boot.rpr` and `native_gui/scene.rpr` — native GUI boot and scene contracts.
- `tests/` and `examples/` — Reaper executable acceptance fixtures.

Markdown documentation, JSON schemas/manifests and GitHub workflow YAML are documentation, data or CI configuration, not alternate application languages.

## Production workflow

1. Creative brief, dramatic intent and scene decomposition.
2. Shot direction, storyboards and approved animatic coverage.
3. Revision-locked character and world bibles.
4. Reference-conditioned keyframe generation (genga).
5. Controlled camera, body, facial and root motion.
6. Pose-conditioned inbetweens (douga), bounded frame chunks and frame handoff.
7. Identity, anatomy, palette, camera-axis and temporal QC with bounded repair and mandatory re-QC.
8. VFX/CGI layers, AOVs and compositing.
9. Motivated lighting, color script, ACES/OCIO finishing contract and display transform.
10. Picture encode, visual master validation and checksum-backed delivery evidence.

## Reaper API

~~~rpr
import "dind_studio.rpr" as dind

make result := dind["build_director_production_plan"](request)
assert(result[0] == "PLAN_READY", "DIND production plan must validate")
~~~

A request contains `project`, `scenes`, `shots`, `characters`, `director`, `grade`, `provider`, `workflow` and `delivery`. Character and shot data are checked before production work orders are emitted.

## Ownership boundary

DIND has **no audio generation, DSP, playback engine, stem mixer or speech-generation subsystem**. Audio assets and sound production remain owned by VentuSample. DIND may store a data-only link to a WAV stem manifest from `integrations/ventusample/audio-exchange.v1.json`; it does not generate, mix or process those assets. Timeline stem references are read-only external media links.

A qualified and permissioned DIND Host Adapter must validate workflow graphs, obtain approval for generation/render actions, dispatch and poll jobs, resolve frame dependencies, retrieve artifacts, and return verifiable provenance and visual QC evidence. A Reaper plan is not a rendered movie.

## Runtime and checks

With the configured Reaper runtime installed:

~~~sh
python -m reaper --check DIND.rpr
python -m reaper DIND.rpr
python -m reaper tests/test_dind_studio.rpr
python -m reaper tests/test_prompt_to_video.rpr
python -m reaper tests/generation_smoke.rpr
~~~

The command uses the external Reaper reference runtime; it is not a Python application implementation. Repository CI checks the Reaper-only source boundary and static integrity. Compiler and provider-render tests require the actual configured Reaper runtime and qualified host.

## Image generation

DIND exposes its Reaper ImageForge integration for style frames, character/environment concepts, props and approved still-image references. Foundation-model weights are not bundled; a local or remote qualified provider must be configured through the host. Generated stills remain candidate assets until approved and used in a shot.

See `docs/INTEGRATION_MATRIX.md` and `docs/PRODUCTION_ACCEPTANCE.md` for integration maturity and release gates.