# DIND: Reaper-Native AI Video and Animation Studio

DIND is an ambitious, Reaper-native production workspace for animation, video editing, compositing, color, dialogue, sound, and finishing.

## Source-language rule

All DIND application/domain logic and its conformance tests are authored in **Reaper .rpr**. This repository does not add Python, JavaScript, TypeScript, C, C++, Rust, or HTML application source. The Reaper reference runtime is the host used to check and execute .rpr; it is not DIND application source.

## Current implementation

This branch establishes the first executable DIND domain slice:

- Versioned project contract with integer dimensions, rational frame rates, color-space labels, audio format, and revision.
- Media, track, and clip records with explicit identity, source ranges, frame positions, media compatibility, and per-track overlap rejection.
- Deterministic numeric keyframe evaluation with linear, hold, and smoothstep interpolation.
- Storyboard and animatic timing with ordered contiguous panels, shot metadata, and draft/approved readiness.
- Production task queues, legal state transitions, and revision-bound review decisions.
- Directed compositing-graph validation, unique node identities, required output node, resolved inputs, and cycle rejection.
- Export-profile validation and fail-closed render admission.
- A 15-workspace studio navigation model covering storyboard, layout, key animation, in-between, backgrounds, timeline, compositing, DI, audio, render, and review.
- Reaper-native conformance scenarios and a pinned GitHub Actions workflow.

## Important capability boundary

**This is not yet a production-ready video editor or animation studio.** The present code is an executable domain/model foundation. It does not contain a native desktop renderer, media decoder, playback engine, pixel compositor, GPU renderer, OCIO/ACES transform implementation, audio device/DSP engine, ProRes/DNxHR codec implementation, persistence adapter, or render-farm worker. Storyboard timing and review decisions are data/logic contracts; they do not render thumbnails, send notifications, or persist changes.

A valid project contract is not proof that a media file exists. A valid comp graph is not a rendered image. A valid export profile is not an encoded master.

## Run with the Reaper reference runtime

Requirements: Python 3.10+ for the current Reaper reference host.

From the DIND repository root:

~~~sh
git clone https://github.com/Ivan-VHS/Reaper.git .toolchain/Reaper
python -m pip install -e ./.toolchain/Reaper
python -m reaper --check main.rpr
python -m reaper main.rpr
python -m reaper tests/domain_conformance.rpr
python -m reaper tests/shell_conformance.rpr
python -m reaper tests/production_conformance.rpr
~~~

The reference runtime is the currently documented execution path. Native AOT parity is not implied.

## Project layout

- main.rpr — application entry point.
- src/dind/project.rpr — project and shared value contracts.
- src/dind/timeline.rpr — media, track, clip, and frame-range validation.
- src/dind/animation.rpr — numeric keyframe tracks and evaluation.
- src/dind/storyboard.rpr — storyboard panels and animatic timing.
- src/dind/production.rpr — tasks, review decisions, and revision matching.
- src/dind/compositing.rpr — node graph validation.
- src/dind/render.rpr — delivery settings and render admission.
- src/dind/application_shell.rpr — studio workspaces, theme, and capability matrix.
- tests/*.rpr — executable conformance scenarios.

## Next production gates

1. Run the pinned Reaper reference-runtime workflow and resolve any syntax/runtime/test failures.
2. Add a native window host and validated semantic view-model bridge.
3. Implement media probing, decode, frame cache, playback clocks, and audio/video sync.
4. Implement a deterministic frame evaluator, 2D compositor, alpha/depth handling, and color-management test vectors.
5. Add qualified codec/muxer backends, crash-safe project persistence, autosave, recovery, and export verification.
6. Add GPU/3D and distributed-render backends only after deterministic CPU acceptance tests pass.

No capability is promoted to production until implementation, negative/boundary tests, integration evidence, and end-to-end acceptance tests pass.
