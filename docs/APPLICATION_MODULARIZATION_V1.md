# DIND — Application Modularization v1

**Product boundary:** Reaper-native video and animation production studio  
**Portfolio task:** `2027-01-01-application-modularization`  
**Status:** canonical target map created; source migration is not yet claimed complete.

## User-facing product

Keep the complete DIND experience intact. The canonical entry points are: dind_studio.rpr; DIND.rpr; Reaper Studio workbench. Internal modules are ownership boundaries within the product, not separately installed micro-apps.

## Canonical module ownership

| Module | Responsibility | Owns | Contract |
|---|---|---|---|
| `project-breakdown` | Translate the creative brief into canonical project, scene, storyboard and shot structures. | project identity, scene graph, shot breakdown | production project schema |
| `timeline-camera` | Own shot order, timebase, camera, motion, character/keyframe and sequence editing models. | timeline, camera plan, keyframe tracks | timeline/shot contract |
| `asset-library` | Own imported asset references, manifests, provenance and project-scoped media organization. | asset IDs, source manifests, derived asset links | media asset schema |
| `job-orchestration` | Validate dependency graphs, inputs, bounded job manifests and stage transitions; planning is not execution. | job graph, job manifest, dispatch plan | typed job manifest contract |
| `provider-execution` | Own explicit local/external execution adapters and their capability/authorization boundaries. | provider profiles, execution receipts | provider adapter contract |
| `review-render-delivery` | Own QC evidence, approved render outputs, review decisions and final package manifests. | QC receipts, render metadata, delivery manifest | delivery/QC contract |

Implementation roots currently identified: `reaper/`, `config/`, `tests/`, `docs/`. Machine-readable ownership is in `config/application-modules.v1.json`.

## Canonical data and compatibility

- Public APIs, ABI, schemas and stable identifiers remain canonical under their existing owners.
- Reaper workflow, job manifest, asset reference and provider hand-off contracts remain canonical in the production plan modules.
- Projects, scenes, shots, characters, timelines, source assets, media manifests, render outputs and QC evidence remain linked by stable project/scene/shot/job IDs.
- Workspace, sequence, render profile and review preferences live in project/workstation settings, separate from canonical creative content.
- Storyboards, shot plans, job state, approved media, revision decisions and delivery history remain recoverable and version-linked.
- Source-media hashes, frame rate/timebase, application/tool versions, provider IDs, render settings and QC receipts remain attached to deliverables.
- Legacy names are not guessed or deleted in the inventory phase. Discover actual entry points/callers before declaring an alias.
- Every discovered old path becomes a temporary thin facade to its canonical owner; no facade may duplicate data stores or business logic.

## Migration and cleanup

1. Inventory existing files, callers, data stores, settings, serialized formats, generators and launch paths.
2. Consolidate proven duplicate responsibility behind one canonical module API.
3. Route old launch/import/command names through temporary compatibility facades; migrate callers incrementally.
4. Verify parity across normal, boundary, failure, persistence, restart and recovery cases.
5. Delete superseded implementations only after no callers remain, consumer migration is complete, backups/rollback are tested, and builds/CI/docs/packages are updated.

No source code, assets, user data, settings, project history or supported workflows are deleted in this phase. See the [portfolio modularization standard](https://github.com/Ivan-VHS/Reaper/blob/main/docs/APPLICATION_MODULARIZATION_PORTFOLIO_STANDARD_V1.md) and [manifest schema](https://github.com/Ivan-VHS/Reaper/blob/main/schemas/application-modules.v1.schema.json).

## Existing local task-path compatibility

This repository's current local portfolio workflow still consumes `config/.portfolio/task.json`. It is retained as a temporary compatibility mirror of the canonical root `.portfolio/task.json`; its pre-migration content is archived under `config/.portfolio/history/`. Remove this path only after the workflow and all callers migrate and CI verifies the root path exclusively.
