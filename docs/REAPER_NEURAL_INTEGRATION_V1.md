# DIND ↔ Reaper Neural Integration v1

**Owner:** DIND consumes Reaper neural contracts and runtimes.  
**Policy language:** Reaper (.rpr).  
**State:** Reaper-side adapter contracts and work-order planning; host execution remains separately qualified.

## Reaper capabilities consumed

**Pinned source:** `Ivan-VHS/Reaper@51eddf5d49e48b308cafb85fbce6f746892692a8`. The exact contract identifiers and provider families are recorded in `neural/reaper-neural-dependency.v1.json`; update the pin only with a reviewed compatibility change.


DIND integrates the existing Reaper neural ecosystem by stable contract identifiers rather than copying internal model implementations:

- RVoid — Reaper's local decoder-only Transformer family, using rvoid.request.v1, rvoid.transformer.v1 and rvoid.training-policy.v1. Suitable for text reasoning, script analysis, prompt refinement, story and shot planning when a model artifact and tokenizer are actually bound.
- Neural Frameworks v1 — Balam, Chinch Sopio-M, JJUUy, Bell AMI, U men YART, Soni Spros, Pbravanchio and EVANJELLY. These are bounded reference model families for dense, recurrent, reconstruction, radial-basis, residual, SOM, gated and ensemble tasks.
- Neural Systems v1 / Neural Contract System — versioned model, port, resource, privacy, lifecycle, training and provenance policy.
- Reaper Compute Fabric — bounded graph/tensor/gradient/quantization/KV-cache primitives. It is a compute foundation, not by itself a complete multimodal generator.
- DAK Neuro Runtime v1 — CPU tensor primitives for matrix multiplication, softmax, normalization, attention, 1D convolution and pooling.

## DIND task routing

| DIND task | Route | Important boundary |
|---|---|---|
| Director reasoning, storyboard analysis, script summary, shot-prompt refinement | reaper.rvoid.runtime.v1 | Text-only route; actual weights and tokenizer must be bound. |
| Small local classification/regression/reconstruction | reaper.neural.reference.v1 | CPU reference model family; not image/video generation. |
| Tensor graph and bounded numerical operations | reaper.rcf.reference.v1 or dak.neuro.runtime.v1 | Primitives only; a model graph and execution provider are still needed. |
| Image generation/editing/restoration/upscale | dind.media.image.provider.v1 | Separate image model/provider and approved host action required. |
| Video generation/editing/inpainting | dind.media.video.provider.v1 | Separate video model/provider and approved host action required. |
| Vision, segmentation, detection and tracking | dind.media.vision.provider.v1 | Separate vision model/provider required. |
| Motion estimation, pose estimation and frame interpolation | dind.media.motion.provider.v1 | Separate motion model/provider required. |
| Audio transcription and speech models | dind.media.audio.provider.v1 | Separate audio model/provider required. |

RVoid is not silently treated as a text-to-image, video-diffusion, audio or general multimodal model. The RVoid local runtime code exists, but its repository does not ship pretrained general-purpose weights. A bound, licensed model artifact and tokenizer are mandatory before inference.

## Request and result flow

1. DIND builds a dind.reaper-neural-request.v1 envelope with request identity, task, modality, opaque payload reference, SHA-256 input digest, privacy mode and explicit resource limits.
2. neural/dind_neural.rpr selects a compatible provider and rejects task/modality mismatches.
3. A model must be in bound lifecycle with artifact, provenance, rights and (for RVoid) tokenizer references and digests.
4. DIND emits neuro.infer or neuro.train as HOST_ACTION_REQUIRED. No .rpr function performs filesystem, network, GPU or model-loader side effects.
5. The trusted host verifies artifacts and rights again, dispatches only under granted capabilities, and returns dind.reaper-neural-result.v1.
6. DIND validates request/model/input identity, uncertainty, output references and safety state before importing the output into the production timeline.

## Training governance

DIND accepts offline training requests only. Training requires dataset and separate train/validation/test digests, provenance, rights, consent evidence, and explicit operator approval. The held-out test partition is not an optimizer input. Candidate weights are not promoted automatically; the host must run evaluation, safety and rollback gates.

## Host and DAK boundary

- Model weights, tokenizer assets, GPU allocations, tensor storage, process scheduling and inference are owned by a trusted host/runtime, not by DIND's Reaper policy.
- The DAK NeuroLink API is a user-space/system-service boundary, not a kernel model runtime. Current DAK CPU operations do not constitute a full Transformer loader or GPU/NPU inference service.
- Local-only execution is the default. Remote transfer is rejected unless remote_allowed, explicit operator approval and rights evidence are all present.
- An accepted plan is not an executed inference. DIND imports a result only after the host supplies provenance-bearing evidence and passes validation.
