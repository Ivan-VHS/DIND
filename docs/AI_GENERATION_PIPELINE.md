# DIND AI Anime and Video Generation Pipeline v1

## Scope and source boundary

The application-side generation workflow is authored in Reaper `.rpr`. JSON, PNG, EXR, WebP, model weights, ControlNet inputs and media are data artifacts or host I/O, not alternate application languages.

This increment implements the versioned prompt, job, temporal-window, conditioning, compositing and delivery contracts. It does not bundle diffusion/flow-matching weights or a GPU inference engine. Every planner returns `executed: false`; a job becomes dispatchable only when a host explicitly advertises the required capability flags and the caller confirms dispatch.

## End-to-end pipeline

1. **Pre-production and timing.** Use DIND's rational frame clock and timeline ranges. Keep `fps_num/fps_den` exact (including 24000/1001); frame ranges are integer and end-exclusive.
2. **Prompt and visual identity.** `prompt.rpr` validates and compiles the five positive sections—subject/silhouette, keyframe/phase, camera/framing, lighting/material, medium/palette—while keeping the negative prompt as a separate field.
3. **Reference and control setup.** A job may supply locked anchor images, a reference atlas, LoRA adapter and pose/depth/canny conditioning. Control weights are bounded from 0 to 1. The locked-anchor policy enforces the same seed for every anchor in the shot.
4. **Keyframes and action phases.** A sorted phase track records anticipation, key pose, contact, follow-through, recovery, settle, in-between and hold. Each phase can reference a pose image and choose hold, linear, Bézier, optical-flow or latent-morph interpolation.
5. **Temporal generation.** The shot is split into overlapping windows. `stride = window_size - overlap`; the final window is clipped to the sequence boundary. Crossfade length cannot exceed the overlap. A locked-anchor seed remains identical between windows; controlled jitter derives a repeatable per-window seed.
6. **Compositing and anime finishing.** The graph remains an acyclic, topologically ordered DAG. Supported operator contracts include line art, cel shading, optical flow, vector warp, motion blur, shadow, particles, roto masks, luma key, LUT/color grade, depth/normal merge and grain.
7. **Frame sequence and delivery.** A sequence manifest records exact FPS, dimensions, color space, bit depth, alpha, frame span and output locations. A sprite atlas profile validates rows, columns, cell dimensions, padding and maximum texture size before packer dispatch. Export planning can package the frame sequence, JSON manifest, sprite atlas, EXR/WebP variants and audio mux.

## Main Reaper contracts

| Contract | Schema | Purpose |
|---|---|---|
| Prompt blueprint | `dind.prompt-blueprint.v1` | Stable positive/negative prompt structure |
| Generation job | `dind.generation-job.v1` | Shot range, FPS, resolution, seed, controls, anchors and phases |
| Frame sequence | `dind.frame-sequence.v1` | Ordered output frames, color, alpha and manifest URI |
| Sprite atlas profile | `dind.spritesheet-profile.v1` | Atlas packing geometry and texture budget |

### Generation profile

- `model_family`: `diffusion` or `flow_matching`.
- `solver`: `euler` or `flow_matching`.
- `step_budget`: 20–35 for a standard run, or exactly 1 when `distilled=true`.
- `seed_policy`: `locked_anchor` or `controlled_jitter`.
- `guidance_scale`: finite numeric value from 0 through 30.

### Conditioning record

The `controls` record holds optional `pose_uri`, `depth_uri`, `canny_uri`, `reference_atlas_uri` and `lora_uri`, plus matching weights. An empty URI must have a zero weight. Each nonempty URI causes the corresponding host capability to be required.

### Temporal windows

For a 48-frame shot with a 24-frame window and 6-frame overlap:

- Window 0: [0, 24), trailing overlap 6.
- Window 1: [18, 42), leading and trailing overlap 6.
- Window 2: [36, 48), leading overlap 6.

The overlap creates context for cross-window consistency; it does not by itself guarantee stable character identity. A model host must consume reference conditioning and temporal context, return the requested frame span, and report any failed or incomplete window.

## Host adapter capability contract

Generation dispatch checks the following flags when they are relevant to the job:

- Inference: `diffusion_inference` or `flow_matching_inference`.
- Consistency and determinism: `temporal_window_cache`, `deterministic_seed_control`.
- Output: `png_sequence_writer`; `alpha_output` when alpha is requested.
- Conditioning: `controlnet_pose`, `controlnet_depth`, `controlnet_canny`, `reference_atlas_conditioning`, `lora_loader`.
- Motion: `optical_flow`, `frame_interpolator`, `latent_morphing` when selected.

Compositing and export planners check their own host capabilities separately. A missing capability blocks dispatch and is returned as a machine-readable list. A successful plan is not proof that an image or movie exists.

## Conformance

Run with the Reaper reference runtime from the repository root:

~~~sh
python -m reaper --check src/dind/prompt.rpr
python -m reaper --check src/dind/generation.rpr
python -m reaper --check src/dind/sequence.rpr
python -m reaper --check src/dind/compositor.rpr
python -m reaper tests/dind_generation_v1.rpr
python -m reaper examples/anime_generation.rpr
~~~

The fixture covers prompt compilation, positive/negative separation, diffusion and distilled profiles, ControlNet/LoRA records, locked anchors, phase ordering, overlapping windows, deterministic seed policies, backend blocking, alpha, atlas geometry, export packaging and anime compositing operators.

## Production gates still open

The following are not delivered by the Reaper contracts alone:

- A model host that loads model weights and runs diffusion or flow-matching inference on CPU/GPU.
- Real ControlNet and LoRA model loading, preprocessing and tensor-shape validation.
- Temporal attention/reference conditioning across windows, optical-flow estimation and frame interpolation.
- Pixel-buffer compositing, color transforms, alpha processing and a real preview surface.
- Filesystem media ingest, frame writes, JSON manifest persistence, atlas packing and video/audio encoding.
- Real fixture renders with identity/pose stability metrics, frame-difference/flicker checks, output reopen tests, memory measurements and GPU crash recovery.

Until those host integrations and measurements pass, DIND correctly reports the workflow as a validated or blocked plan—not a completed AI-generated video.
