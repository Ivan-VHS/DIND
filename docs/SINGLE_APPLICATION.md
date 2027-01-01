# One Program Contract — DIND

**Target product:** DIND Studio  
**Canonical application entry:** `dind_studio.rpr`  
**Canonical orchestration language:** Reaper  
**Application boundary:** one auditable AI animation and film-production studio.

## Composition

One production application owns the lifecycle:

1. Project and asset registry — source identity, provenance and versioned manifests.
2. Story Desk — briefs, narrative structure and scene intent.
3. Character Bible — stable identity and reference locks.
4. Storyboard — shot list, framing and continuity references.
5. Motion Desk — keyframes, in-betweens, camera and animation plans.
6. VFX and Look — compositing, color and finishing instructions.
7. Sound and Delivery — externally integrated media tasks and output specifications.
8. Provider Gateway — explicit, approved host/provider dispatch.
9. Continuity and QC — artifact validation, checksums and review receipts.
10. Studio UI and CLI — views over the same work-order model.

## Single-program rules

- The Reaper Studio entry owns the application lifecycle; browser/native surfaces are adapters, not separate DIND products.
- A plan is not a dispatched job; a dispatch receipt is not finished media.
- Provider execution requires an explicit host adapter and approval.
- Idempotency, continuity hand-off, checksums and QC evidence are mandatory before completion.
- Audio/DSP engines remain owned by VentuSample and are integrated through contracts.
- Preserve the user-facing creative decision points; do not silently replace them with automation.

## Migration gate

Route all authoring, planning and dispatch through the canonical `dind.job.v1` model. Consolidate duplicate source entry points only after Reaper conformance and host-adapter tests pass.

**Completion means:** one DIND Studio application and one work-order graph from creative brief to verified delivery.
