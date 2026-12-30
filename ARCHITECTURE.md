# DIND architecture

## Integration boundary

DIND is the orchestration and production workspace. Peer repositories remain owners of their specialist engines:

- Reaper owns Reaper-language contracts, the bounded dense MLP runtime, RVoid local Transformer runtime and procedural generative modules.
- Pytyliki owns the native C11 Neuro Suite.
- SAM owns the cross-repository neuro bundle and Kontexa cognitive/provider adapter; its upstream manifest records mirrored Pytyliki and Reaper components.
- VentuSample owns creative audio generation, sample analysis, DSP and audio workstation functions.
- Potreby owns its sprite/animation domain and animation bridge.
- DAK owns operating-system/system graphics and audio boundaries, bounded neural math primitives and Kavun visual-search policy.
- OPlague owns device-inspection/security policy; it is not a generative neural model.
- Kaskad contributes mathematical/audio research references, not a neural inference engine.
- Kungen contributes editorial and visual assets, not a video codec or AI image model.

DIND consumes versioned manifests, public ABIs and adapter contracts. It does not vendor private peer implementation sources or claim the peer runtime is installed merely because the source repository is accessible.

## Runtime admission

| DIND subsystem | Responsibility |
|---|---|
| Project Core | Project schema, media IDs, rational timebase, clips, tracks and interchange |
| Editorial UI | Timeline, viewer, media library, inspector, transport and keyboard interaction |
| Motion System | Exposure sheets, keyframes, animation clips, pose sampling and animation validation |
| Scene / Camera | Virtual camera, lens metadata, tracking inputs and transform tracks |
| Compositor | Layer order, masks, alpha, blending, image operators and effect graph |
| Render Coordinator | Render jobs, cancellation, progress, cache keys, checkpoints and result receipts |
| Color Management | Declared color spaces, transforms, HDR metadata and display validation |
| Delivery | Codec selection, mux, master presets, hashes and package validation |
| Integration Host | Versioned adapters to the ten peer repositories |

1. the modality is known;
2. the backend is explicitly marked runtime-available;
3. a host adapter is bound;
4. required model artifacts have been verified;
5. a local-only request does not export data;
6. neural work is not dispatched from a real-time audio callback.

1. DIND never imports private source files from a peer repository.
2. Every exchange is versioned, size-bounded and validated before use.
3. Peer ownership is preserved: Reaper owns its language; Noi owns media playback and look-development; VentuSample owns audio/DSP; Pytyliki owns CPU/benchmark discovery; OPlague owns device/driver inventory and lifecycle; DAK owns kernel and OS services; SAM owns merge policy and GitHub actuation.
4. Read-only evidence is not permission to mutate the host.
5. Missing, stale, malformed or ambiguous external evidence fails closed and produces a reason-coded diagnostic.
6. Integration state is explicit: specified, implemented, tested, integrated or release-verified.

## Media flow

- Duck / Mora: integrations/mora-app.json follows the discovered Mora application manifest shape. The local launcher is the current entrypoint; a native Mora launch adapter remains future work.
- Reaper: scripts target the single canonical .rpr language. DIND does not ship another parser or claim that the example is already executed by a connected Reaper runtime.
- Noi: the registered integration references Noi's existing Reaper bridge for media-review planning, optional scale requests and temporal-quality checks. DIND does not claim that playback, AI inference or media rendering is connected or executed.
- Pytyliki: optional hardware facts are imported from pytyliki.report.v1. DIND does not silently tune CPU affinity or alter host settings.
- VentuSample: DIND references WAV outputs and manifest provenance. Audio synthesis, DSP, multitrack routing and audio export remain in VentuSample.
- OPlague: device snapshots are read-only evidence. DIND never stages or installs drivers.
- Kaskad: render and timebase tests may be recorded as computational evidence with explicit precision and provenance. A finite run is not a proof of visual correctness.
- Potreby: motion manifests map into dind.motion-clip.v1. The source distinguishes deterministic rig/vector clips from finished artist-authored raster sheets; DIND preserves that distinction.
- SAM: release eligibility follows a fail-closed evidence model. SAM remains the only external merge actuator; DIND does not bypass protections.
- Kungen: DIND Studio Academy uses curriculum progression, observable learning outcomes and handbook publishing patterns. No unrelated karate content is imported.

Audio and neural processing use worker jobs; real-time playback callbacks must not run model inference. Media sources remain non-destructive and export targets must be explicit.

## Capability states

- `implemented`: the source repository documents a bounded working implementation.
- `runtime_available_optional_dependency`: executable runtime source exists, but optional packages and a local checkpoint/backend are required.
- `contract_only`: schema or policy exists without an executable model/runtime.
- `catalog_only`: source is inventoried but no DIND host adapter is linked.
- `concept_reference_only`: assets are useful references but lack production frame/layout metadata.
- `not_found`: no implementation was found in the inspected repositories.

Capability states describe repository evidence, not successful execution inside DIND. Before a status is promoted to DIND-ready, add an adapter, verify licenses and provenance, run offline fixtures, and record hardware/resource requirements.

## Explicit non-claims

This integration foundation does not provide pretrained image/video diffusion weights, a production neural audio model, an integrated 8K/ACES renderer, a complete VFX compositor, or a native video codec implementation. The GitHub scan found one ONNX file used as a DAK test fixture; it is not a production generative model. RVoid has a local Transformer runtime but no pretrained checkpoint is bundled.
