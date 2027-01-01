# DIND — System Core

**Canonical graph:** `.architecture/system-core.v1.json`  
**Schema:** `.architecture/system-core.v1.schema.json`  
**Validation:** `python tools/validate_system_core.py`

This repository is organized as a domain-owned modular monolith. The composition root coordinates the subsystems below; it does not reimplement their algorithms or absorb responsibilities owned by another project.

## Composition root

`composition` is the sole declared composition entrypoint. Every subsystem must be reachable through its dependency graph; cyclic dependencies are rejected.

## Owned subsystems

### `project-contracts`

Stable result envelope, project identity and validated source/shot contracts.

Sources: `src/core.rpr`, `core/result.rpr`, `src/core/contracts.rpr`

Verification: `tests/core_smoke.rpr`
### `temporal-graph`

Shot graph, frame ranges, keyframes, simulation and deterministic ordering.

Sources: `src/engines/foundation.rpr`, `src/engines/simulation.rpr`, `src/engines/engine_registry.rpr`

Verification: `tests/ai_generation.rpr`
### `host-and-provider-boundary`

Capability-gated host and provider operations; no hidden execution.

Sources: `src/engines/host_abi.rpr`, `src/engines/host_dispatch.rpr`, `media/import_policy.rpr`

Verification: `reaper-ops/test_delivery_integrity.rpr`
### `delivery-integrity`

Artifact provenance, checksum, media validation and final QC.

Sources: `src/engines/delivery.rpr`, `storage/manifest.rpr`

Verification: `reaper-ports/v1/tests/production_pipeline_test.rpr`

## Lifecycle and evidence

Initial state: `cold`. Readiness is granted only after required dependencies complete their own initialization and verification. The validator checks module identity, dependency closure, cycle freedom, lifecycle references and the existence of every declared source and test file.

## Architecture authority

The system-core graph is the active source of subsystem ownership, dependency order, lifecycle and evidence references. Older numbered catalogues and rule registers are historical input, not independent backlogs or completion scores. A future capability belongs in the owning subsystem with a versioned contract and executable verification; it is not added as another top-level checklist item.

## Boundaries

- The composition root orchestrates owned modules; it does not duplicate their domain algorithms.
- Cross-repository capabilities are consumed through versioned contracts and explicit adapters, never shared mutable state.
- A declared capability is not evidence of execution, hardware access, safety, or production readiness.
