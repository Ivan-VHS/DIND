# DIND Visual Forge v2 — Reaper ImageForge Visual Pipeline

## Ownership

Reaper remains the owner of local model discovery, Diffusers inference, scheduler execution, GPU selection, model weights and the loopback ImageForge API. DIND owns the production brief, visual taxonomy selection, character and environment references, shot-level context, asset review and downstream registration.

The canonical visual vocabulary lives in Reaper at `reaper/generative/imageforge_pipeline_v2.rpr`. DIND references the versioned catalog ID `reaper.visual_catalog.v2`; it does not fork a second competing taxonomy.

## Pipeline

1. Validate the model, model license, hardware budget, task and source assets.
2. Compose a visual brief from the narrative prompt, style groups, selected tags and approved references.
3. Encode text and visual references; prepare multimodal, pose, depth, normal, edge, Canny, segmentation and face-identity conditioning.
4. Execute a compatible diffusion sampler and noise schedule.
5. Decode latent output and run neural-render, restoration and super-resolution stages where the qualified host provides them.
6. Apply PBR/material, lighting, camera and color-management profiles.
7. Run anatomy, hand, eye, identity, composition, texture, color and artifact checks.
8. Persist model/checkpoint, LoRA, seed, scheduler, prompt, reference hashes, output hashes and provenance evidence.
9. Keep every output in candidate review until human approval.

## Contract files

- `src/ai_image_v2/dind_visual_forge.rpr` — DIND visual brief validation, prompt composition, job planning and candidate validation.
- `src/ai_image_v1/dind_imageforge.rpr` — existing base ImageForge v1 job contract.
- `contracts/imageforge-visual-pipeline.v2.schema.json` — extended visual profile and host capability shape.
- `tests/test_dind_visual_forge.rpr` — integration fixture.
- `src/dind_studio.rpr` and `src/ai_video_v4/dind_main.rpr` — public entrypoints.

## Runtime compatibility

The currently implemented Reaper ImageForge HTTP request accepts the v1 fields only. This increment deliberately keeps that request separate from the v2 host manifest. Sampler/noise-schedule extensions, transformer/visual-tokenizer stages, quantized or distilled checkpoints, tiled latent decoding, face restoration, advanced PBR finishing and measured visual QC are declared as host capabilities; they must not be sent as unknown v1 request fields or advertised as executed until the runtime and adapter report support.

The v1 service remains loopback-only and uses locally installed model weights. Do not commit model weights, private training data, API credentials or user reference images into this repository.

## Consent and review

Face replacement or identity transfer requires an explicit permission reference in the visual brief. Identity-preserving character work should use revision-locked character bibles and approved references. Generated media is never auto-published. The host must return matching model, task, seed, dimensions, output path and provenance before DIND may create a review candidate.

## Verification

Run with the Reaper reference runtime:

~~~sh
python -m reaper tests/test_dind_visual_forge.rpr
~~~

The contract fixture validates planning and policy. It does not prove that a compatible foundation model is installed or that GPU inference, upscaling, compositing or final image quality has been executed.
