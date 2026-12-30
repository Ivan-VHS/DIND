# DIND AI anime and video generation pipeline

## Scope and language boundary

DIND application and domain logic in this pipeline is authored in Reaper (.rpr). Prompt and model descriptors, media references, model weights, PNG/EXR/WebP frames, sprite sheets and manifests are data artifacts, not executable application languages.

This increment adds source-level contracts for prompt compilation, generation jobs, temporal consistency, anime/VFX graph operators, frame-sequence manifests, sprite-atlas layouts and host dispatch preflight. It does not bundle diffusion or flow-matching weights, perform GPU inference or write rendered media. Every plan remains plan-only with dispatch_started=false or export_started=false.

## Pipeline

### 1. Pre-production and timing

Use DIND's rational FPS values fps_num/fps_den and integer frame ranges. Fractional rates such as 24000/1001 remain exact; no frame-rate rounding is introduced. The existing timeline and storyboard provide shot ranges and action timing.

### 2. Prompt blueprint and style anchors

src/animation/prompt.rpr validates the schema dind.prompt-blueprint.v1 and compiles five labelled positive sections:

- Subject and silhouette: identity, anatomy, proportions, stance and action line.
- Keyframe and phase: anticipation, key pose, contact, follow-through, recovery, arcs and secondary motion.
- Camera and framing: angle, shot size, lens, parallax and motion.
- Lighting and material: key/rim light, contrast, material response and texture.
- Medium and palette: 2D/3D/anime finish, line treatment, palette and quantization.

The negative prompt is preserved as a separate conditioning field. It is never merged into positive text.

### 3. Model profile and conditioning

src/animation/generation.rpr accepts:
- model_family: diffusion or flow_matching.
- solver: euler or flow_matching.
- A standard sampling budget of 20–35 steps, or exactly one step for a distilled profile.
- A finite guidance value, bounded seed and explicit policy: locked_anchor or controlled_jitter.
- Optional pose, depth, canny, reference-atlas and LoRA references with independent weights from 0 to 1.

A nonempty conditioning reference requires its matching host capability. A missing reference may not have a nonzero weight.

### 4. Anchors, keyframes and action phases

Every generation job must contain at least one ordered image anchor and at least one ordered action phase. Under locked_anchor, every anchor is locked to the job seed. Phases may describe anticipation, key pose, contact, follow-through, recovery, settle, in-between and hold. Their interpolation may be hold, linear, Bézier, optical flow or morph.

The existing DIND exposure sheet, keyframe channels and geometric rig checks remain the animation-side source of truth. The new generator does not replace authored drawings or rig constraints.

### 5. Temporal-window generation

A long shot is split into windows with overlap. The stride is:

stride = window_size - overlap

For a 48-frame shot with 24-frame windows and 6-frame overlap:
- Window 0: [0, 24), with trailing overlap 6.
- Window 1: [18, 42), with leading and trailing overlap 6.
- Window 2: [36, 48), with leading overlap 6.

The final window is clipped to the sequence boundary. The crossfade count cannot exceed the overlap. Locked-anchor mode keeps one seed across all windows; controlled jitter derives a repeatable per-window seed. Overlap and deterministic seeding are necessary planning controls, not a mathematical guarantee of identity consistency. The model host must preserve reference/temporal context and be evaluated with visual QA.

### 6. Anime compositing and VFX finishing

The existing compositor remains an acyclic directed graph. This increment extends its node vocabulary with line art, cel shading, optical flow, vector warp, roto masks, luma key, shadow pass, grain and normal/depth merge. The render preflight maps these nodes to explicit host capabilities; declaring a node does not implement its pixel operation.

### 7. Frame sequence and sprite atlas

src/render/sequence.rpr validates dind.frame-sequence.v1 with exact frame range, FPS, dimensions, format, color space, bit depth, alpha and safe relative artifact paths.

A dind.spritesheet-profile.v1 profile declares frame count, rows, columns, cell dimensions, padding and maximum texture size. Atlas width and height include outer and inter-cell padding:

width = columns × cell_width + (columns + 1) × padding

height = rows × cell_height + (rows + 1) × padding

The validator rejects a layout if there are too few cells or the atlas exceeds the maximum texture size. The export planner can request a PNG/EXR/WebP sequence, alpha, JSON manifest, sprite atlas and optional audio mux, provided that every required writer is explicitly granted.

## Host capability boundary

### Model generation

- generation.diffusion or generation.flow_matching
- generation.temporal_cache
- generation.seed_control
- generation.controlnet.pose, generation.controlnet.depth, generation.controlnet.canny
- generation.reference_atlas, generation.lora
- generation.optical_flow, generation.frame_interpolation, generation.latent_morph
- image.png_sequence and image.alpha when required

### Anime/VFX finishing

- render.anime.line-art, render.anime.cel-shading
- motion.optical-flow, compositor.vector-warp
- composite.matte-key, render.shadow-pass, render.grain, composite.depth-normal

### Delivery

- image.png_sequence, image.exr_sequence, image.webp_sequence
- manifest.json, atlas.packer, image.alpha
- audio.mux and color.management when selected

Planners follow DIND's existing render convention: they compare required services against an explicit host grant list and return BLOCKED, AWAITING_CONFIRMATION or READY_TO_SUBMIT. A completed host result is accepted only when job identity, frame count, rational FPS, dimensions and safe relative paths match the plan. The host must also return a frame-wide quality report covering character identity, silhouette stability, pose consistency, flicker, window seams and reference similarity. A separate versioned policy supplies the minimum/maximum thresholds; the Reaper layer does not hard-code arbitrary universal quality scores. The completion validator records metadata completeness and the quality decision, but it does not independently inspect the files on disk.

The final state is admission only; the host must later return a real artifact reference and verified status.

## Verification commands

Run from a checkout with the Reaper toolchain installed:

~~~sh
python -m reaper --check src/animation/prompt.rpr
python -m reaper --check src/animation/generation.rpr
python -m reaper --check src/render/sequence.rpr
python -m reaper --check src/render/compositor.rpr
python -m reaper --check src/render/pipeline.rpr
python -m reaper tests/ai_generation.rpr
python -m reaper tests/conformance.rpr
python -m reaper examples/anime_generation.rpr
~~~

The conformance fixture covers prompt compilation, standard and distilled model profiles, ControlNet/LoRA conditioning, anchor requirements, phase ordering, temporal windows, deterministic seeds, blocked host admission, complete-frame checks, configurable temporal quality policy, frame-sequence metadata, sprite-atlas geometry, export packaging and anime finishing capabilities.

## Production acceptance gates still open

Before describing DIND as an operational AI anime/video generator, implement and verify:

1. A real model host that loads supported diffusion and flow-matching weights and returns every requested frame.
2. Real ControlNet, LoRA and reference-atlas preprocessing/loading.
3. Temporal/reference attention across windows with measured identity, anatomy, pose and flicker consistency.
4. Optical-flow estimation, latent/frame interpolation and cross-window seam evaluation.
5. A pixel-buffer compositor for line art, cel shading, masks, keying, warp, depth and color.
6. Real PNG/EXR/WebP/alpha/JSON/sprite-atlas writers with round-trip validation.
7. Video/audio encode and mux, media reopen tests, checksums, cancellation and interrupted-job recovery.
8. Performance, GPU-memory, thermal, repeatability and long-shot stress measurements.
9. A completed Reaper parse/typecheck/conformance run and recorded CI commit evidence.

The local runtime used for this integration did not have the Reaper package installed, so these .rpr checks have not been executed here. The code and fixtures are committed for the repository's Reaper CI/toolchain to validate.
