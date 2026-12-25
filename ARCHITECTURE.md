# DIND architecture

## Boundary

DIND is the product-level film and animation application. Reaper owns source semantics, project policy, data contracts and deterministic orchestration. The DIND repository contains only `.rpr` application source; it does not introduce a second product language.

A Reaper contract can validate an intent and produce a bounded dispatch plan. It cannot decode a file, allocate a GPU resource, render a pixel, run a simulation or encode a movie by itself. Those operations require a trusted host backend that advertises the exact capability and returns verifiable results.

## Pipeline

1. **Project** — canvas, rational frame rate, duration, audio profile and color configuration.
2. **Ingest** — metadata probe, format admission, decode, proxies, thumbnails and asset registration.
3. **Editorial** — tracks, clips, trims, rational speed, transitions and integer-frame timing.
4. **Animation** — keyframe tracks, deterministic frame selection, rig/pose metadata and motion-clip contracts.
5. **Scene** — camera/lens, vector and raster layers, compositing nodes and dependency graph.
6. **Image pipeline** — working color space, display transform, HDR target, grain and mastering metadata.
7. **Render** — range validation, resource budget, capability admission, explicit approval, native execution, output verification.
8. **Sound** — offline audio requests are delegated to VentuSample; DIND does not own DSP.

## Rendering and quality

8K, ACES, HDR, ray tracing, volumetrics, fluid/cloth simulation, camera tracking, denoising and frame generation are targets, not claims about the current implementation. Each requires a real host capability with a tested implementation. The contract layer rejects unsupported profiles rather than fabricating success.

The render scheduler must eventually support:
- integer frame ranges and deterministic retries;
- tiled rendering and bounded working sets;
- proxy/preview quality levels distinct from final masters;
- cancellation and checkpointed render jobs;
- per-frame checksums and render manifests;
- output decode-back verification and golden-frame comparisons;
- explicit hardware/software fallback selection.

## Source ownership

Domain code from other repositories is not copied into DIND as if DIND owned it. The integration matrix records the provider, adapter surface and current execution boundary.
