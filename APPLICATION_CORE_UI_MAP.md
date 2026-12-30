# DIND — Application Core & UI Reachability Map

## Product boundary

**One product:** DIND Studio.  
**Canonical authoring entry:** `dind_studio.rpr` (the actual path/name must be confirmed against the current source tree before implementation).  
**Orchestration language:** Reaper.  
**Canonical work-order model:** `dind.job.v1`.  
**UI status:** native UI policy/host contracts exist; the concrete desktop renderer and host adapter still require qualification.

## Application kernel

DIND Studio owns project/work-order lifecycle, asset identity/provenance, scene/shot graph, rational timeline timebase, provider/host routing, approval state, idempotency, continuity checks, QC and delivery receipts. Reaper sources remain canonical; generated bundles are not edited by hand.

## Module-to-UI map

| Module | Main UI destination | Required reachable actions |
|---|---|---|
| Project and Asset Registry | Project / Media Bin | Create/open projects, import assets and inspect provenance |
| Story Desk | Story | Edit briefs, narrative structure and scene intent |
| Character Bible | Characters | Manage stable character identity and reference locks |
| Storyboard | Shots | Create/reorder shots and inspect framing/continuity references |
| Motion Desk | Timeline / Exposure Sheets | Edit keyframes, in-betweens, camera and animation plans |
| VFX and Look | Compositing / Look | Inspect graph, layers, color and finishing instructions |
| Sound and Delivery | Delivery | Reference VentuSample assets and configure output specifications |
| Provider Gateway | Jobs | Preview provider work, request explicit dispatch and inspect receipts |
| Continuity and QC | Review | Validate timing, identity, checksums and output requirements |
| Studio UI / CLI | Command Center | Reach the same work-order operations and diagnostic reports |

## Native rules

- Use the qualified native RGUI host adapter; do not add HTML/CSS/JavaScript or WebView runtime UI.
- A plan is not a dispatched job; a dispatch receipt is not proof of finished media.
- Provider execution requires an explicit host adapter, approval, bounded scope and idempotency.
- Preserve rational timebase, deterministic seeds, asset continuity and QC evidence.
- Audio/DSP remains owned by VentuSample.

## Completion gate

First locate and qualify the real DIND Studio entry and host implementation. Then enumerate every Reaper command/service and project operation, map it to a native page/action, and test timeline frame accuracy, keyframe ordering, project-root boundaries, provider refusal/cancellation, output dimensions/frames and verified delivery receipts.