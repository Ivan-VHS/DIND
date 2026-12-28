# DIND: core function compression architecture

**Version:** 1.0  
**Status:** target architecture / migration blueprint  
**Target public domain operations:** **24** (within the portfolio standard of 4–40)  
**Primary implementation:** Reaper-language production orchestration with permissioned local native render adapters

## 1. Objective and scope

AI production planning, character/storyboard/keyframes, animation/video, consistency repair, VFX/audio, mastering and ImageForge artifact provenance.

The objective is to reduce the *public application surface* to 24 stable domain operations. This is not a requirement to delete every small helper or to fuse the whole codebase into one giant function. Internal helpers, algorithms, parsers, data structures and low-level routines remain private to their owning modules. The consolidation removes duplicate entry points, repeated argument validation, scattered orchestration and parallel implementations of the same policy.

This document is an architecture target, not a claim that the full migration is already complete. The current branch's facade work is the first vertical slice:

> Current public adapter dispatches 24 Studio/ImageForge operations to existing Reaper source modules and keeps legacy named functions as wrappers. Treat it as orchestration, not as the implementation of inference or rendering.

## 2. Target architecture

```text
CLI / GUI / API / automation / tests
                |
                v
       versioned request adapter
                |
                v
     24 core domain operations
                |
                v
    domain services and subsystem owners
                |
                v
 private helpers / platform drivers / storage
```

The public contract has three levels:

1. **Adapters** translate transport-specific input to a typed request. They do not contain business rules.
2. **Core operations** are the 24 stable domain workflows listed below. Each operation validates its own request and coordinates owners.
3. **Internal services and helpers** retain focused algorithms, state machines and data ownership. They are not exported as application entry points unless a real reuse boundary requires it.

A single dispatcher may route an operation name to the appropriate core workflow, but it must stay a transport/dispatch layer. It must not become the owner of all domain logic.

## 3. Core function catalogue

| # / operation | Responsibility | Existing implementation owners to consolidate behind it |
|---|---|---|
| 1. `validate_project()` | validate project schema, output profile, scene/shot/character requirements | src/dind_studio.rpr |
| 2. `build_story()` | validate and normalize story/scene/shot graph and beat structure | src/dind_studio.rpr |
| 3. `lock_characters()` | build canonical character locks and bible/version identities | src/dind_studio.rpr |
| 4. `plan_shots()` | build director intent, shot direction and camera/body constraints | src/dind_studio.rpr |
| 5. `build_storyboard()` | turn scenes/shots into ordered storyboard records | src/dind_studio.rpr |
| 6. `plan_keyframes()` | construct keyframe tasks from shot direction and character locks | src/dind_studio.rpr |
| 7. `generate_images()` | validate/submit local ImageForge image generation jobs | src/ai_image_v1/dind_imageforge.rpr |
| 8. `edit_images()` | validate inpaint/outpaint/img2img jobs and source/mask lineage | src/ai_image_v1/dind_imageforge.rpr |
| 9. `plan_motion()` | build motion/inbetween and camera/body-root-motion plans | src/dind_studio.rpr |
| 10. `generate_video_chunks()` | build bounded chunk jobs with temporal continuity metadata | src/dind_studio.rpr |
| 11. `evaluate_consistency()` | compare generated artifacts with character/shot locks and policy | src/dind_studio.rpr |
| 12. `repair_consistency()` | build repair jobs without silently replacing approved artifacts | src/dind_studio.rpr |
| 13. `plan_vfx()` | build VFX, compositing, lighting and look-development plans | src/dind_studio.rpr |
| 14. `plan_scene_audio()` | build dialogue, Foley, ambience and music jobs | src/dind_studio.rpr |
| 15. `build_master_plan()` | combine picture/audio/delivery tasks into a dependency graph | src/dind_studio.rpr |
| 16. `plan_render()` | create render/encode/mux jobs and resource budgets | render host adapter |
| 17. `render_master()` | submit approved jobs to the permissioned local render host | render host adapter |
| 18. `validate_delivery()` | validate codecs, dimensions, FPS, audio, checksums and QC reports | delivery/QC modules |
| 19. `manage_assets()` | track immutable image/audio/video artifacts and their hashes | artifact provenance modules |
| 20. `manage_models()` | discover local models and validate capabilities/weights policy | src/ai_image_v1/dind_imageforge.rpr |
| 21. `validate_generation_result()` | validate dimensions, metadata, digest and model provenance | src/ai_image_v1/dind_imageforge.rpr |
| 22. `record_approval()` | record user approval and bind it to the exact job/payload digest | approval modules |
| 23. `reconcile_jobs()` | poll local jobs, normalize status and recover interrupted tasks | host job orchestration modules |
| 24. `audit_production()` | emit a provenance chain linking source brief, jobs, model, artifacts and delivery | audit/manifest modules |

## 4. Request and response contract

Every adapter must normalize input into the language-native equivalent of this envelope:

```json
{
  "schema": "dind.command.v1",
  "request_id": "opaque-correlation-id",
  "operation": "one.of.the.core.operations",
  "idempotency_key": "optional-for-side-effects",
  "deadline_ms": 5000,
  "payload": {}
}
```

Successful response:

```json
{
  "schema": "dind.result.v1",
  "request_id": "same-correlation-id",
  "ok": true,
  "result": {},
  "diagnostics": []
}
```

Failure response:

```json
{
  "schema": "dind.result.v1",
  "request_id": "same-correlation-id",
  "ok": false,
  "error": {
    "code": "DOMAIN-ERROR-CODE",
    "message": "safe operator-facing explanation",
    "retryable": false
  },
  "diagnostics": []
}
```

Rules:
- Preserve the exact request identifier from input through every response path.
- Validate required fields, ranges, enum values and payload size before dispatch.
- Unknown operations fail closed with a stable error code.
- Side-effecting commands require idempotency or an explicit operation identity.
- Timeouts/cancellation are explicit; no hidden unbounded loops or implicit retries.
- Never serialize secrets, raw credentials or sensitive local payloads into diagnostics.
- Keep schema versions additive; incompatible changes require a new version and a migration window.

## 5. Ownership and dependency rules

- One domain concept has one canonical owner. Other modules call it; they do not reimplement it.
- The facade owns request validation, authorization hand-off, routing, result normalization and correlation IDs.
- Domain services own business invariants and state transitions.
- Platform adapters own OS, filesystem, network, audio-device, GPU or GitHub side effects.
- Data stores own persistence, transactions and provenance.
- Presentation layers do not mutate domain state directly.
- Dependency direction is inward: adapters -> facade -> domain services -> abstractions. Domain services must not depend on CLI/GUI code.
- Avoid circular imports and hidden global state. Pass context, cancellation and clocks explicitly.

## 6. Reliability, security and performance requirements

- **Fail closed:** malformed, unsupported, stale or unauthorized requests are rejected before side effects.
- **Bounded work:** each operation defines input, memory, concurrency and execution-time ceilings.
- **Transactional updates:** validate first, mutate second; partial state must either roll back or produce a recoverable receipt.
- **Determinism:** operations that claim reproducibility receive explicit seeds, configuration and versioned inputs.
- **Concurrency:** shared mutable state is protected by a documented owner; cancellation is cooperative and bounded.
- **Observability:** structured diagnostics include operation, request ID, stable error code and duration, but not secret data.
- **Compatibility:** legacy public functions become thin adapters to the new core operation; do not fork business logic.
- **Supply-chain:** pin toolchains/dependencies where practical and retain hashes for generated or delivered artifacts.

## 7. Migration plan

| Wave | Work | Exit condition |
|---|---|---|
| 0 — inventory | Enumerate exported symbols, CLI commands, GUI handlers, scripts, workflows and external consumers. Classify each as public operation, adapter, internal helper or dead code candidate. | Every discovered entry point has an owner and destination operation; unknown callers are listed. |
| 1 — contracts | Define typed request/response types, error codes, schema version and authorization/cancellation rules for all 24 operations. | Contract tests cover valid, invalid, boundary and unknown-operation inputs. |
| 2 — ownership | Move duplicated validation/orchestration into the canonical service owner. Keep algorithm implementations focused and private. | No duplicate business rule remains in adapters. |
| 3 — facade routing | Implement the 24-operation API and route CLI/GUI/API through it. Keep compatibility wrappers. | Every legacy entry point maps to exactly one core operation. |
| 4 — verification | Add unit, contract, integration, property/fuzz, security and reproducible-build checks. | Relevant CI matrix is green on the exact PR head SHA. |
| 5 — deprecation | Mark wrappers deprecated only after downstream callers move; remove them only in a separately reviewed breaking release. | Deprecation telemetry or repository-wide search confirms no supported consumers remain. |

**Inventory status:** the source-file groupings above are an initial ownership map, not a completed exported-symbol/call-site census. Before declaring compression complete, Wave 0 must enumerate actual exported functions, command handlers, GUI callbacks, scripts and workflow entry points and record each mapping in the symbol-level ledger. Do not infer that every helper in a listed file is already routed through the facade.

## 8. Traceability and acceptance

A migration ledger must be maintained next to this document with these columns:

`legacy_symbol`, `source_path`, `new_operation`, `owner_module`, `adapter_path`, `tests`, `status`, `removal_release`.

No symbol is considered migrated merely because a facade enum value exists. It is migrated only when:
- the original implementation is reachable through the selected operation;
- all callers have been mapped or intentionally retained as compatibility wrappers;
- error and ownership semantics are unchanged or explicitly versioned;
- regression tests cover both the direct service and the facade route.

Project-specific acceptance focus:

Generation runs only against explicitly configured local providers; approval is bound to immutable request digest; model/artifact provenance is retained; long renders are chunked and resumable; accepted master is immutable; output QC is mandatory.

## 9. Definition of done

- [ ] The core public catalogue contains 24 operations — no fewer than 4 and no more than 40.
- [ ] Every exported command, CLI verb and GUI action is mapped to one operation or explicitly designated as an adapter.
- [ ] The function-to-operation traceability ledger is complete for the source inventory.
- [ ] No giant dispatch function contains domain algorithms; dispatch delegates to owner services.
- [ ] Request ID, error code, cancellation, timeout and idempotency contracts are consistent.
- [ ] Compatibility wrappers do not duplicate logic.
- [ ] Unit, contract, integration and relevant security tests pass.
- [ ] Native builds pass on supported operating systems and target architectures.
- [ ] Performance-sensitive paths have operation-specific budgets and benchmark evidence.
- [ ] The exact PR SHA has green required CI; only then may the PR be made ready for review.

---

**Architecture decision:** consolidate public workflows, not implementation detail. The goal is a small, stable domain API with clear ownership — not fewer lines at any cost.
