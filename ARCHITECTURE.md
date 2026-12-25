# DIND architecture

## Product boundary

DIND is a Reaper-only application. All executable application and domain logic is authored in `.rpr`; JSON files are schemas/manifests, Markdown files are documentation, and workflow YAML is CI configuration. No browser/Python/JavaScript editor or parallel runtime belongs in this repository.

DIND owns video projects, scene/shot direction, frame timing, animation, visual compositing, color management, render coordination and video delivery. External repositories remain separate domain owners.

## Studio flow

~~~text
Prompt / script → creative direction → character + world bibles
                         ↓
             storyboard → approved keyframes → controlled motion
                         ↓
              temporal / anatomy / identity QC
                         ↓
              VFX + compositing + ACES/DI
                         ↓
             picture encode → visual master QC
                         ↓
               delivery manifest + evidence

VentuSample WAV stem manifest ──→ external media reference only
                                  (no DIND audio DSP or generation)
~~~

## Subsystem ownership

| DIND subsystem | Responsibility |
|---|---|
| Project Core | Project schema, media IDs, rational timebase, clips, tracks and interchange |
| Editorial UI | Native Reaper GUI contract, timeline, viewer, media library, inspector and keyboard interaction |
| Director | Script breakdown, scene coverage, shot grammar and storyboard supervision |
| Character / World | Versioned canonical identity, costume, props, environment and continuity locks |
| Motion System | Exposure sheets, keyframes, pose interpolation, root/camera motion and animation validation |
| Compositor | Layer order, masks, alpha, blending, image operators, AOV and effect graph contracts |
| Render Coordinator | Picture render jobs, cancellation, progress, cache keys, checkpoints and result receipts |
| Color Management | Working/display spaces, ACES/OCIO transform contracts, HDR metadata and display validation |
| Delivery | Video codec selection, visual master QC, checksums, delivery presets and package validation |
| Integration Host | Versioned, permissioned adapters to external model/render providers and peer repositories |

## Cross-repository contract rules

1. DIND never imports private source files from a peer repository.
2. Every exchange is versioned, size-bounded and validated before use.
3. Ownership is preserved: Reaper is the only application language; VentuSample owns audio synthesis/DSP/mixing; Pytyliki owns CPU/benchmark discovery; OPlague owns device/driver inventory; Duck owns OS/kernel services; SAM owns merge policy and GitHub actuation.
4. Read-only evidence is not permission to mutate the host.
5. Missing, stale, malformed or ambiguous external evidence fails closed.
6. Integration state is explicit: specified, implemented, tested, integrated or release-verified.

## Delivered foundation versus target execution

The Reaper code provides the planning, validation, host-job and GUI contracts for the cinematic production workflow. It does not claim that a GPU renderer, model weights, external provider, codec backend or 8K master pipeline is bundled or target-verified. A capability remains host-required until supported by execution evidence on a configured host.

See `docs/INTEGRATION_MATRIX.md` and `docs/PRODUCTION_ACCEPTANCE.md`.