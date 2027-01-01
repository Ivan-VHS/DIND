# DIND — Brief-to-Production Video and Animation Studio

**Signature feature:** turn creative intent into one typed production graph connecting projects, scenes, shots, motion, compositing, render jobs, received media, QC evidence and delivery.

## The recognizable production flow

**Brief → Project → Scenes / Shots → Timeline and Frame Evaluation → Compositing → Render Plan → Media Ingest → QC → Delivery.**

A planned or dispatched job is not a finished render. A project is complete only when its expected artifacts and quality-control evidence have been received and validated.

## The product's defining modules

- **Project Core:** project schema, media IDs, rational timebase, clips, tracks and interchange.
- **Editorial UI:** timeline, viewer, media library, inspector and transport.
- **Motion System:** exposure sheets, keyframes, animation clips and pose sampling.
- **Scene / Camera:** virtual camera, lens metadata, tracking and transform tracks.
- **Compositor:** layer order, masks, alpha, blending and effect graph.
- **Render Coordinator:** jobs, cancellation, progress, cache keys, checkpoints and receipts.
- **Color Management / Delivery:** declared color spaces, codec, mux, hashes and package validation.
- **Integration Host:** versioned adapters to peer repositories.

## Canonical implementation authority

- [Architecture](ARCHITECTURE.md) — studio graph and subsystem ownership.
- [Focused Viewer & Production Workbench](docs/FOCUSED_VIEWER_EXPERIENCE_V1.md) — viewer-first interaction.
- [Documentation index](docs/README.md) — product, inference and engineering contracts.
- [Reaper-native studio entry](dind_studio.rpr) — canonical application workflow source.

## Portfolio boundaries

Reaper owns language semantics and workflow tooling; Noi owns playback, frame review and look-development; VentuSample owns all audio/DSP and delivers WAV/stem artifacts; Kaskad owns mathematical definitions and exact-computation evidence; DAK owns OS and launch policy. DIND consumes versioned artifacts/contracts and does not import private peer source.

## Verification and truthful delivery

Validate project/job schemas and dependency graphs before dispatch. Provider execution requires an explicitly configured and authorized host adapter. Media identity, source provenance, expected outputs and QC receipts must be preserved to delivery. Never claim a render, inference or quality score that has not actually been returned and checked.
