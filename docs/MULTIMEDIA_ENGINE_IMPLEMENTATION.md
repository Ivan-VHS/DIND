# DIND multimedia engines — Reaper implementation and host gates

**Source language:** canonical Reaper `.rpr`  
**Contract set:** `dind.multimedia-engines.v1`  
**State:** expanded source foundation; not production-qualified as a desktop video/CGI application.

## Design boundary

DIND application and domain policy is Reaper source. The language does not gain device privileges by naming a host operation. A host provider must be supplied by the desktop/media/GPU platform, must identify its ABI generation, and must carry an explicit capability grant. Reaper's existing System Runtime ABI catalogues window, surface, GPU and audio stream operations, but the catalog is not evidence that DIND can directly invoke all of them from `.rpr`: source-language bindings and platform adapters remain separate acceptance gates.

The new `src/engines/host_abi.rpr` defines DIND's own versioned request/provider records, capability allow-list, correlation IDs, and fail-closed admission. It is a policy contract, not an FFI call and not a substitute for a native provider.

## Nine requested domains

| Domain | Real Reaper work in this change | Still requires a real host/backend |
|---|---|---|
| Video decoding | Asset descriptors, container/codec allow-list, bounded frame requests, frame-handle validation, request-correlated result checks | Demuxer, codec decoder, hardware/software decode, colour/range metadata, frame storage and actual decoded pixels |
| Playback | Rational-FPS transport state, monotonic-clock frame scheduler, seek/pause/resume and skipped-frame accounting | Clock binding, decode queue, display/vsync present, A/V sync, buffering, audio clock and real-time telemetry |
| Interactive GUI | Reaper-owned semantic tree, studio workspace, toolbar, named handlers, deterministic render-plan instructions, window lifecycle records and focus-scoped input state/event validation | Browser/desktop renderer, native windows/surfaces, input acquisition, accessibility bridge and execution of event symbols in a bound Reaper runtime |
| GPU compositing | Executable CPU reference equations for normal/multiply/screen/add/difference/overlay in linear light; imported Reaper GPU device/frame/resource/command/fence validators; output receipt checks | GPU device adapter, resource allocation, shader compilation, command submission, fences, pixel buffers, alpha/colour conformance and real output |
| CGI | Mesh/index validation, 3D vector operations, camera matrix projection, normal calculation | Rasterization, path tracing, materials, lighting, textures, denoising, AOVs, geometry processing and render scheduling |
| Physics | Deterministic bounded mass-spring integration with gravity, damping and ground-plane collision | Qualified rigid-body, cloth, fluid, hair, destruction and collision/contact solvers; performance and stability validation |
| ACES | AP0↔AP1 and ACEScg↔XYZ D60 matrices; ACEScct encode/decode with fixed constants and round-trip tests | Full ACES RRT/ODT, display/output transforms, OCIO configuration, HDR mastering, display validation and pipeline conformance |
| PCM audio | Versioned offline PCM16 request/result bridge and artifact receipt validation for VentuSample | **PCM/DSP/audio engine remains owned by VentuSample.** DIND does not own sample buffers, mix kernels, real-time callbacks or device playback |
| Video encoding | Encode request/profile validation, codec admission and artifact/receipt checks | Actual encoder, muxer, audio mux, stream timestamps, container finalization and decode-after-encode verification |

## Reaper source modules

- `src/engines/host_abi.rpr` — provider, capability and response envelopes.
- `src/engines/engine_registry.rpr` — nine domain registry with explicit maturity/boundary labels.
- `src/media/video_decode.rpr` — video asset, frame request and frame-handle contracts.
- `src/media/playback.rpr` — deterministic frame transport and monotonic scheduling.
- `src/media/video_encode.rpr` — encoding request and artifact receipt validation.
- `src/ui/studio_gui.rpr` — DIND semantic UI tree, toolbar, viewer, media bin, inspector, timeline and named event handlers.
- `src/ui/native_window.rpr` and `src/ui/focused_input.rpr` — host-issued window lifecycle and focused event/input-state contracts.
- `src/render/gpu_compositor.rpr` and `src/render/gpu_device_contract.rpr` — blend reference math, device/resource/frame/command/fence validation and host admission.
- `src/cgi/scene.rpr` — vector, matrix, mesh and camera-projection math.
- `src/physics/world.rpr` — deterministic CPU mass-spring step.
- `src/physics/rigid_body_obb.rpr` — fixed-point 2D OBB rigid-body solver ported from the Reaper reference module.
- `src/color/aces.rpr` — AP0/AP1, ACEScg/XYZ D60 and ACEScct reference operations.
- `src/audio/ventusample_bridge.rpr` — DIND-to-VentuSample offline-render boundary.

## Safety and correctness requirements

1. Missing provider or capability returns `BLOCKED` before any host work.
2. Every asynchronous/media result is correlated to a request or session generation.
3. Frame ranges are half-open; playback scheduling uses rational FPS and monotonic time.
4. A render plan or a frame handle does not prove that pixels were decoded, rendered or written.
5. Output receipts are validated against project, frame count, format and digest fields. A production host must additionally hash the actual artifact and probe the final stream.
6. No unsafe ambient filesystem, global input capture, implicit shell launch, GPU reset or driver mutation is introduced.
7. Real-time audio remains outside the DIND Reaper process. VentuSample owns offline audio production/DSP and its own audio mechanisms.
8. A pure reference math test does not qualify a GPU driver, codec, simulator, display or hardware clock.

## Verification

The existing project suite remains in `tests/conformance.rpr`. The additional `tests/multimedia_engines.rpr` tests:

- valid and denied host-provider grants;
- video asset, frame request, frame-handle and response correlation;
- rational frame scheduling, seek and transport transitions;
- semantic GUI construction, render-plan generation and action routing;
- linear-light RGBA blend math and GPU receipt matching;
- mesh/camera projection and triangle normal calculation;
- fixed-step mass-spring integration and timestep rejection;
- fixed-point oriented-box rigid-body contacts, impulse/friction response and deterministic correction;
- GPU resource, frame, command dependency and fence-lifecycle validation;
- focused input event validation and native-window lifecycle transitions;
- ACEScct encode/decode round-trip;
- VentuSample offline PCM16 request/receipt validation;
- encode request/receipt validation and all-nine engine registry invariants.

CI checks and executes both `.rpr` test programs on the pinned Reaper reference runtime. A passing reference-runtime suite confirms those Reaper source-level operations only; it does not qualify unbound platform adapters or the native Reaper AOT backend.

## Production promotion blockers

DIND must remain below Production Ready until there are target-specific, reproducible integration runs for: a media decoder and encoder; a real viewer/presenter and UI event host; GPU raster/composite and CGI renderer; qualified physics solvers; ACES RRT/ODT and HDR output; and the separately owned VentuSample integration. Include malformed-media tests, cancellation, long-duration A/V sync, GPU resource-loss recovery, memory budgets, output hash/probe evidence and crash recovery.
