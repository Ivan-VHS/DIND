# DIND Visual Intelligence v1

## Purpose

DIND Visual Intelligence is the director-aware reasoning layer for generated stills and anime keyframes. It combines the shot brief, revision-locked character design, art direction, composition, camera, lighting, palette and surface materials into a reproducible image-generation request.

Reaper ImageForge remains the local inference provider. DIND remains the owner of story intent, characters, shots, review, continuity and downstream media use.

## Reaper-native module and public API

Implementation: src/ai_image_v1/dind_visual_intelligence.rpr.

The public DIND Studio and AI Video Engine surfaces expose:

- visual_intelligence_contract()
- compose_visual_prompt(shot, character_lock, profile)
- build_visual_keyframe_job(...)
- evaluate_visual_quality(report)
- build_visual_repair_plan(...)
- build_visual_feedback_event(...)

The prompt compiler preserves the revision-locked character identity and shot intent while adding camera/lens, staging, lighting, palette, materials and render direction. Keyframe seeds are derived deterministically from the shot seed and frame index.

## Quality and repair policy

The default gate checks identity similarity, palette similarity, composition similarity, prompt alignment, anatomy errors and visible artifacts. A passing numeric report still enters human review. A failed report produces explicit repair work orders, at most two iterations, and requires a plan-bound approval reference. Approved keyframes remain immutable unless a separately approved revision replaces them.

The quality metrics must come from a configured vision-QC provider or a human review. The Reaper source module enforces thresholds; it does not claim that a rule-based check is a neural vision model.

## Feedback and learning policy

DIND can emit typed feedback events with the project, asset, model, seed, prompt, decision, normalized score and tags. These events are curation records, not proof that model weights were changed. They must be persisted by the DIND asset ledger. Any dataset export, LoRA fine-tune or other weight update requires a separate explicit training job, rights/consent checks and validation.

## Execution boundary

The .rpr modules create deterministic work orders. The separately installed and permissioned DIND Host Adapter submits them to the loopback-only Reaper ImageForge service. Models and LoRA files are operator-installed local assets and are not committed to Git. Planning never reports inference, rendering or media delivery as completed.

## Validation

Run with the Reaper runtime:

~~~sh
python -m reaper tests/test_dind_visual_intelligence.rpr
~~~

A real keyframe additionally requires a compatible locally installed model, the ImageForge service, and an approved host adapter.
