# DIND Noir rendering integration v1

**Consumer:** DIND production/render graph  
**Canonical policy:** Reaper `reaper.media-render/v1`  
**Adapter source:** `src/quality/noir_render.rpr`  
**Integration point:** `src/render/pipeline.rpr`  
**Verification:** `tests/multimedia_engines.rpr`

## Layer allocation

DIND retains the owners already established in its multimedia implementation:

- `src/media/video_decode.rpr` and `src/media/playback.rpr` own DIND request/frame metadata and rational playback policy.
- `src/color/aces.rpr` owns DIND's ACES reference transforms; it is not replaced by a second color engine.
- `src/render/gpu_compositor.rpr` owns linear-light blend reference math.
- `src/render/gpu_device_contract.rpr` owns the existing device/resource/frame/command/fence shape validation.
- `src/quality/noir_render.rpr` maps Reaper's HDR metadata, post-process and telemetry contracts into DIND render admission.
- `src/engines/host_abi.rpr` authorizes the concrete provider generation and capability set.
- The native media/GPU/desktop provider still owns decode, upload, shader compilation, GPU execution, timing queries, fences and presentation.

No codec, Vulkan device, shader executor or new GUI toolkit is copied into DIND.

## Capability additions

The host-provider catalogue gains explicit optional operations for display HDR metadata, GPU upload/pipeline lifecycle, GPU timestamp and memory-budget queries, and device recovery. These strings are DIND provider capabilities. The host must map them to a qualified adapter and must not treat a Reaper policy declaration as a system privilege grant.

An HDR request requires matching PQ/HLG metadata, BT.2020 output, 10-bit-or-better representation, output enumeration, HDR metadata read and surface commit. Auto quality requires real GPU timestamp and memory-budget providers. Without those metrics the plan stays static; CPU wall time is not substituted for GPU time.

## Render admission

`dind_render_plan_with_noir` wraps the existing render graph/profile validation and then evaluates the Noir provider contract. The base render plan remains the source of truth for timeline, node dependencies and output format. The Noir envelope adds a versioned policy profile, optional HDR metadata, optional measured telemetry and the provider ID/generation. It does not claim execution.

The shared quality decision is supplied by Reaper and checked against its four-field transition shape. DIND does not implement a second quality algorithm.

## Safety and output evidence

- Missing shader/pipeline/upload/present capability blocks submission.
- HDR cannot silently fall back while still being labelled HDR.
- Unknown telemetry is represented by `nothing` plus a false validity flag.
- The provider must correlate every output to the render job and device generation.
- The render result is complete only after the existing DIND artifact digest and QC receipt gates pass.
- Audio production remains owned by VentuSample. DIND's video-frame and graphics path does not take ownership of DSP or device callbacks.

The source conformance test validates policy and admission. It does not qualify a physical GPU, codec, display or render farm.
