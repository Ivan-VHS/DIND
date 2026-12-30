# DIND — Brief-to-Production Planning Core

**Document type:** Product Core contract v1  
**Status:** Architecture target and consolidation guide. A validated plan is not a rendered video; actual media execution remains dependent on explicitly configured host adapters and providers.

## Signature feature

DIND turns a creative brief into a **typed, evidence-trackable production plan** for video, animation and cinematic work. Its defining capability is to connect story, scene, storyboard, shot, motion, compositing, rendering and delivery through one validated dependency graph.

## Canonical production flow

1. Accept a brief and normalize it into a versioned project intent.
2. Decompose the project into scenes, storyboards, shots, characters and assets.
3. Validate camera, motion, animation, compositing and render requirements.
4. Compile the work into typed job manifests and a dependency graph.
5. Dispatch eligible jobs only through explicitly configured and authorized host/provider adapters.
6. Ingest returned media with source and job identity.
7. Run quality-control checks and close a job only when expected artifacts and evidence are present.

## One production core

- **Reaper source model:** owns canonical application logic and workflow definitions.
- **Project/scene/shot model:** owns creative structure, identifiers, timing and relationships.
- **Job planner:** owns dependency validation, ordering and typed manifests.
- **Host bridge:** owns authorization and provider-specific execution boundaries.
- **Media registry:** owns imported/returned artifacts, manifests and provenance.
- **Quality control and delivery:** own validation evidence and completion state.

## Integration rules

- Keep creative intent, executable job plan, provider request, received media and QC outcome as distinct typed states.
- Use one canonical project/scene/shot identity model from brief through delivery.
- A planned or dispatched job is not a completed render.
- Providers remain replaceable adapters; no provider-specific behavior should fork the canonical production model.
- Do not silently fabricate media, model availability, render completion or quality scores.
- Reuse current Reaper-native models and host-bridge contracts before creating parallel planning modules.

## Acceptance gates

- Invalid or cyclic job graphs fail before dispatch.
- Every job has stable identity, declared inputs/outputs, dependencies and execution requirements.
- Dispatch is blocked without an authorized configured adapter.
- Returned media is linked to its originating job and validated against the expected manifest.
- Project completion requires all mandatory artifacts and QC evidence.
- Tests distinguish plan compilation, dispatch, media ingestion and final delivery.

## Product boundary

DIND is a production-planning and orchestration studio. It does not bundle foundation-model weights, cloud credits or finished video, and it does not claim that compiling a plan has rendered any media.
