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

The `integrations/dind_media_hub.rpr` module is the first executable policy layer. A neural request is admitted only when:

1. the modality is known;
2. the backend is explicitly marked runtime-available;
3. a host adapter is bound;
4. required model artifacts have been verified;
5. a local-only request does not export data;
6. neural work is not dispatched from a real-time audio callback.

The router is an admission decision, not a model loader, process launcher, GPU scheduler or network client. DIND's host application must supply runtime evidence and invoke the relevant peer adapter.

## Media flow

```text
Project / Timeline
      |
      +-- Audio ---> VentuSample adapter ---> offline DSP / procedural music / WAV & MIDI
      |
      +-- Image ---> Reaper procedural generators / future image-model adapter
      |
      +-- Animation ---> Potreby sprite & frame adapter
      |
      +-- Video ---> DIND frame graph ---> native renderer ---> codec/export backend
      |
      +-- Neural jobs ---> DIND admission ---> Reaper / Pytyliki / SAM adapter
```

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


## Executable peer runtime boundary

integrations/peer_runtime.rpr is the only DIND-owned peer entrypoint. It imports public Reaper modules from the peer checkouts rather than copying their implementations:

- DAK: Mora desktop profile and framebuffer/monitor/backend contracts.
- Reaper: Glyphloom, Markforge, Surfacecraft, Diagramica and Kinetica procedural/vector modules.
- Pytyliki: processor-profile bounds.
- VentuSample: audio profile, callback and offline-render admission.
- OPlague: read-only inventory guard limits.
- Kaskad: CASCADE-H OKLCh colour model and its 53-case self-test.
- Potreby: presentation, VFX, camera, audio-cue and visual-profile contracts.
- SAM: merge approval constraints.
- Kungen: source-count and learning-material provenance constraints.

The peer-smoke command verifies the imported contracts and deterministic procedural artifacts. It does not invoke native GPU submission, DSP processing, model inference, driver changes or merge operations. Those remain host-adapter responsibilities and stay fail-closed until a trusted adapter and provenance are supplied.
