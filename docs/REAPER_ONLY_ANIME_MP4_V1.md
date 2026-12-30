# Reaper-only anime MP4 production v1

## Product boundary

DIND application logic is authored in canonical Reaper .rpr source. Reaper owns the prompt work order, storyboard validation, production plan, stage dependencies, continuity policy, quality thresholds, delivery profile and final evidence admission.

DAK, Potreby, VentuSample, Pytyliki, OPlague, Kaskad, SAM, Kungen and Rvoid remain separate subsystem owners. DIND consumes versioned contracts and evidence; it does not copy peer engines into its application.

## Production sequence

1. Reaper compiles the creative prompt into a storyboard work order.
2. A qualified planning provider returns a style bible, revision-locked character bible, environment bible, scene bible, ordered shots, keyframe prompts and continuity IDs.
3. DIND validates frame ranges, shot order, character references and continuity references.
4. Reference sheets and approved keyframes are generated before shot video.
5. Potreby motion clips may be imported as attributed motion guides. Its current source manifest describes deterministic skeletal/vector poses; it does not imply finished raster sheets.
6. The video provider generates reference-conditioned shot chunks. Adjacent chunks hand off the previous chunk's final frame.
7. Temporal QC checks identity, anatomy, palette, flicker, camera axis, missing frames and duplicate frames. Repair is bounded to two passes and is always followed by QC again.
8. DAK's qualified render host composites declared anime layers and performs the declared ACES working-space/display transform.
9. VentuSample owns sound generation, DSP, mixing and WAV export. DIND imports WAV stems and aligns them to the rational frame timebase.
10. The host assembles picture and audio, encodes H.264/AAC MP4, probes streams, decodes the full file and calculates SHA-256.
11. Kaskad may record computational evidence. SAM may evaluate release evidence. Neither is treated as an oracle for visual quality.

## Peer boundaries

- Reaper: canonical source language and reference runtime.
- DAK: GPU HAL/RHI and host services. A declared feature bit is not hardware qualification; a concrete adapter must pass DAK capability gates.
- Potreby: source-attributed skeletal/vector motion clips. Raster output must be separately produced and verified.
- VentuSample: audio DSP and WAV/stem exchange.
- Pytyliki: read-only host profile and bounded benchmark evidence.
- OPlague: read-only device/driver inventory.
- Kaskad: reproducible computational evidence, not a proof of visual quality.
- SAM: policy-first release evidence.
- Kungen: optional production learning/handbook content.
- Rvoid: optional reasoning and prompt-decomposition assistant, not a video diffusion model.

## Running the source contracts

Install the Reaper reference runtime from the Ivan-VHS/Reaper repository. From the DIND repository root, run:

    python -m reaper --check main.rpr
    python -m reaper --check src/ai_video_v4/dind_main.rpr
    python -m reaper tests/test_reaper_only_mp4.rpr
    python -m reaper tests/test_prompt_to_video.rpr

The Python command launches the canonical Reaper runtime; it is not a second DIND application-logic implementation.

## Production prerequisites and honest status

The Reaper modules compile work orders and enforce evidence gates. They do not bundle a trained video model, provider credentials, a qualified DX12/Vulkan adapter, an FFmpeg/media host or a VentuSample bridge.

Before a real MP4 can be produced, deployment must register qualified descriptors for video inference, host dispatch, render/encode and (when audio is enabled) VentuSample WAV exchange. Credentials must remain in the host secret store. The real adapter must return a completed dind.mp4-master-report.v1 with matching dimensions, rational frame rate, frame count, streams, full-file decode status, project URI and SHA-256.

A work order, storyboard, simulated provider response or passing contract test is not a rendered film. DIND marks a master complete only after the final host evidence passes.
