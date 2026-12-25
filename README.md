# DIND — Digital Image & Narrative Director

DIND is an integrated video-editing, animation and production workspace. It is designed as a modular studio with a lightweight editor surface, versioned project contracts and explicit adapters to the Ivan-VHS repository ecosystem.

**Current implementation status:** foundation and browser editor preview. The repository does not yet contain a production 8K renderer, GPU path tracer, ACES pipeline, full VFX compositor or native codec engine. Those capabilities are gated behind measurable native backends and acceptance tests; the interface never presents an unavailable capability as completed.

## Product direction

- Non-linear timeline with video, image, audio and animation lanes.
- Frame-based timebase, clip trims, keyframes and project interchange.
- Local media import, project save/load and preview export.
- Contract-driven integrations for Duck/Mora, Reaper, Pytyliki, VentuSample, OPlague, Kaskad, Potreby, SAM and Kungen.
- Native render-engine roadmap for deterministic frame evaluation, compositing, colour management and export.

## Run the current preview

Requires Python 3.10+.

~~~sh
python tools/launch.py
~~~

The launcher serves the local application and opens it in a browser. No network service is required.

## Integration rule

DIND consumes versioned public contracts and artifacts. It does not import private implementation files from peer repositories or duplicate their domain engines. See [the integration matrix](docs/INTEGRATION_MATRIX.md) and [architecture](ARCHITECTURE.md).

## Neural, audio and visual integration foundation

The ecosystem inventory and initial routing layer are maintained in:

- `integrations/neural/registry.v1.json` — neural runtimes, model interfaces, contracts and readiness boundaries.
- `integrations/audio/capability-map.v1.json` — VentuSample, audio-domain adapters and system audio ownership.
- `integrations/visual/capability-map.v1.json` — procedural graphics, sprite animation, vision utilities and frame contracts.
- `integrations/video/pipeline-map.v1.json` — DIND timeline/render boundaries and missing native video backends.
- `integrations/dind_media_hub.rpr` — Reaper-language admission and routing policy.
- `tests/dind_media_hub.rpr` — executable policy fixtures.

These files catalog peer capabilities; they do not imply that external engines, model weights, device drivers or codecs have been copied into DIND or are already executable inside the studio. Neural execution is local/offline by default, and unverified or contract-only backends are rejected.

See [the ecosystem integration matrix](docs/INTEGRATION_MATRIX.md) for source ownership, status and remaining work.

## Repository

- `app/` — browser editor surface.
- `contracts/` — DIND-owned versioned project and media contracts.
- `integrations/` — peer adapters and external contract references.
- `tools/` — local launcher and validators.
- `tests/` — offline contract and timebase tests.
- `docs/` — architecture, boundaries and production acceptance gates.

## Design

The interface follows Duck/Mora's black, white and signal-yellow palette, with restrained motion, clear controls and reduced visual noise.
