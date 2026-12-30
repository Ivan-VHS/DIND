# DIND ↔ Reaper Neural Integration v1

**Owner:** DIND consumes Reaper neural contracts and runtimes.  
**Policy language:** Reaper (.rpr).  
**State:** Reaper-side adapter contracts and work-order planning; host execution remains separately qualified.

## Reaper capabilities consumed

**Pinned source:** `Ivan-VHS/Reaper@51eddf5d49e48b308cafb85fbce6f746892692a8`. The exact contract identifiers and provider families are recorded in `neural/reaper-neural-dependency.v1.json`; update the pin only with a reviewed compatibility change.


DIND integrates the existing Reaper neural ecosystem by stable contract identifiers rather than copying internal model implementations:

- RVoid — Reaper's local decoder-only Transformer family, using rvoid.request.v1, rvoid.transformer.v1 and rvoid.training-policy.v1. Suitable for text reasoning, script analysis, prompt refinement, story and shot planning when a model artifact and tokenizer are actually bound.
- Neural Frameworks v1 — one shared **Python CPU reference framework** with eight model families: Balam (dense), Chinch Sopio-M (fixed-window Elman recurrent), JJUUy (dense encoder/decoder), Bell AMI (Gaussian radial-basis), U men YART (residual dense), Soni Spros (1D self-organizing map), Pbravanchio (gated dense) and EVANJELLY (Balam ensemble). The upstream package uses the Python standard library, with no pretrained weights shipped; model records/checkpoints are supplied or trained locally and selected by model ID.
- Neural Systems v1 — a separate deterministic Reaper-source dense-network contract with bounded inference/training records. It is not the same runtime as the Python eight-family framework and is not yet a native AOT/GPU implementation.
- Neural Contract System — versioned model, port, resource, privacy, lifecycle, training and provenance policy.
- Reaper Compute Fabric — bounded graph/tensor/gradient/quantization/KV-cache primitives. It is a compute foundation, not by itself a complete multimodal generator.
- DAK Neuro Runtime v1 — CPU tensor primitives for matrix multiplication, softmax, normalization, attention, 1D convolution and pooling.

## DIND task routing

| DIND task | Route | Important boundary |
|---|---|---|
| Director reasoning, storyboard analysis, script summary, shot-prompt refinement, Studio chat and code assistance | reaper.rvoid.runtime.v1 | Text/code route; actual weights and tokenizer must be bound. |
| Dense Reaper-source prediction | reaper.neural.systems.v1 | Deterministic bounded dense-network record; reference Reaper runtime required. |
| Classification/regression/sequence/reconstruction/clustering | reaper.neural.reference.v1 | Selects one of the eight Python CPU model families by bound model ID; not image/video generation. |
| DAK CPU tensor primitives (matmul, softmax, attention, layer norm, conv1d, pooling) | dak.neuro.runtime.v1 | User-space CPU host ABI and policy handoff are integrated. |
| Reaper Compute Fabric graph/quantization/KV operations | reaper.rcf.reference.v1 | Catalog-only in this increment; a dedicated DIND host adapter is still required. |
| Image generation/editing/restoration/upscale | dind.media.image.provider.v1 | Separate image model/provider and approved host action required. |
| Video generation/editing/inpainting | dind.media.video.provider.v1 | Separate video model/provider and approved host action required. |
| Vision, segmentation, detection and tracking | dind.media.vision.provider.v1 | Separate vision model/provider required. |
| Motion estimation, pose estimation and frame interpolation | dind.media.motion.provider.v1 | Separate motion model/provider required. |
| Audio transcription and speech models | dind.media.audio.provider.v1 | Separate audio model/provider required. |

RVoid is not silently treated as a text-to-image, video-diffusion, audio or general multimodal model. The RVoid local runtime code exists, but its repository does not ship pretrained general-purpose weights. A bound, licensed model artifact and tokenizer are mandatory before inference.

## Request and result flow

1. DIND builds a dind.reaper-neural-request.v1 envelope with request identity, task, modality, opaque payload reference, SHA-256 input digest, privacy mode and explicit resource limits.
2. neural/dind_neural.rpr selects a compatible provider and rejects task/modality mismatches.
3. A model must be in bound lifecycle with artifact, provenance, rights and (for RVoid) tokenizer references and digests. The Python reference families are selected by model ID; their common runtime is not a native Reaper VM backend.
4. DIND emits neuro.infer or neuro.train as HOST_ACTION_REQUIRED. No .rpr function performs filesystem, network, GPU or model-loader side effects.
5. The trusted host verifies artifacts and rights again, dispatches only under granted capabilities, and returns dind.reaper-neural-result.v1.
6. DIND validates request/model/input identity, uncertainty, output references and safety state before importing the output into the production timeline.

For native DAK tensor primitives, DIND emits a nested `dak.neurolink-tensor-request.v1` payload under the `neuro.tensor_op` host action. It carries the operation, opaque input/output references, output shape, aggregate element budget, deadline, memory budget and local-only privacy state. DAK Reaper policy validates this exact schema and returns `dak.neurolink-host.v1`; the trusted host resolves references into caller-owned buffers and invokes the C dispatcher.

## Training governance

DIND accepts offline training requests only. Training requires dataset and separate train/validation/test digests, provenance, rights, consent evidence, and explicit operator approval. The held-out test partition is not an optimizer input. Candidate weights are not promoted automatically; the host must run evaluation, safety and rollback gates.

## Host and DAK boundary

- Model weights, tokenizer assets, GPU allocations, tensor storage, process scheduling and inference are owned by a trusted host/runtime, not by DIND's Reaper policy.
- The DAK CPU host dispatcher now performs real caller-buffer tensor operations through the existing C primitives after native admission. It is still a user-space CPU path: it is not a Transformer loader, GPU/NPU executor or kernel model runtime. The DAK privileged system-service operations 121–125 remain planned.
- Local-only execution is the default. Remote transfer is rejected unless remote_allowed, explicit operator approval and rights evidence are all present.
- An accepted plan is not an executed inference. DIND imports a result only after the host supplies provenance-bearing evidence and passes validation.
