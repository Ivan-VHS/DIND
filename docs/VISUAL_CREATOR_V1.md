# DIND Visual Creator v1

## Purpose

Visual Creator is DIND's structured art-direction and image-generation layer above Reaper ImageForge. It turns a visual brief into an approval-bound `dind.job.v1` work order while retaining the subject, style, medium, camera, lighting, palette, materials, atmosphere, negative prompt and identity constraints.

## Ownership

- **DIND:** project/asset context, creative brief, prompt order, character locks, approvals, review and asset provenance.
- **Reaper ImageForge:** installed local model discovery, task-specific Diffusers pipeline selection, inference, PNG output and metadata.
- **DIND Host Adapter:** permission checks, idempotent submission, polling, artifact retrieval, checksum/decode verification and persistence.

## Reaper API

Import the stable DIND Studio module and call:

~~~rpr
import "dind_studio.rpr" as dind

make plan := dind["build_visual_generation_job"](brief)
assert(plan[0] == "PLAN_READY", "visual work order must validate")
~~~

The brief schema is demonstrated in `tests/test_dind_visual_creator.rpr`. Public functions are `visual_creator_version`, `visual_creator_capabilities`, `validate_visual_brief`, `compose_visual_prompt`, `build_visual_generation_job` and `build_visual_asset_review`.

## Generation coverage

Supported ImageForge task names remain `text2img`, `img2img`, `inpaint`, `outpaint`, `controlnet` and `upscale`. Text-to-sketch or sketch-to-image conditioning is expressed through a compatible ControlNet workflow. Do not advertise a separate task unless the selected model manifest and runtime implement it.

The creative brief covers:
- art direction: styles, genres, illustration and fine-art media;
- cinematography: framing, camera/lens, perspective, lighting and atmosphere;
- design: character, costume, materials, architecture, landscape, product and environment concepts;
- finish: color script, texture, resolution, retouching, artifact checks and review notes.

## Integrity gates

Every generated result remains `GENERATED_CANDIDATE_REVIEW_REQUIRED`. Keep approved references immutable. Preserve prompt, negative prompt, model, seed, input image, mask/conditioning source, dimensions and output metadata. A plan is not a submission; a submitted job is not a completed render; a completed render is not an approved asset.

The local ImageForge service binds to loopback. DIND must not forward source images to remote endpoints by default. No model weights are stored in this repository.

## Validation

Run the contract fixture with the installed Reaper runtime:

~~~sh
python -m reaper tests/test_dind_visual_creator.rpr
~~~

This validates the Reaper contract. Actual image output still requires a compatible model checkpoint, accelerator/dependencies and an explicitly approved DIND Host Adapter.
