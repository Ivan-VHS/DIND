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

## Repository

- `app/` — browser editor surface.
- `contracts/` — DIND-owned versioned project and media contracts.
- `integrations/` — peer adapters and external contract references.
- `tools/` — local launcher and validators.
- `tests/` — offline contract and timebase tests.
- `docs/` — architecture, boundaries and production acceptance gates.

## Design

The interface follows Duck/Mora's black, white and signal-yellow palette, with restrained motion, clear controls and reduced visual noise.
