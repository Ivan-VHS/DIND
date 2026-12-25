# Production acceptance gates

This document separates implemented Reaper control logic from host-executed production capabilities. A capability moves to implemented only after Reaper source exists, to tested only after its Reaper acceptance tests pass on the supported runtime, and to release-verified only after repeatable target evidence exists.

## Reaper-only source boundary

- All executable DIND application and domain logic is `.rpr`.
- No Python, JavaScript, TypeScript, HTML or CSS application runtime is shipped.
- JSON files are data contracts/manifests; Markdown is documentation; YAML is CI configuration.
- `DIND.rpr` is the canonical application entry point.
- Static source checks do not replace Reaper compiler execution.

## Current implemented control-plane scope

- Director-led project validation, scene/shot coverage and storyboard panel planning.
- Revision-locked character records and reference-conditioned model-sheet work orders.
- Keyframe, controlled-motion and inbetween plans.
- Bounded chunk generation and sequential frame-handoff metadata.
- Character identity, anatomy, palette, camera-axis and temporal QC rules.
- Bounded targeted repair plans and mandatory re-QC policy.
- VFX/AOV/compositing, motivated lighting and color/ACES finishing work orders.
- Picture-master encode and visual QC contracts.
- Native GUI scene, actions, accessibility and host-launch contracts.
- Credential-safe, approval-gated provider and render host boundaries.

These are Reaper-side plans and validation contracts. They are not evidence that model inference, rendering or export has already happened.

## Explicitly external

VentuSample owns audio generation, DSP, mixing and sound export. DIND may receive linked WAV stem manifests as external media references. DIND does not implement audio generation, playback, a mixer, speech recognition or audio master processing.

A qualified host is still required for model weights/inference, GPU rendering/compositing, actual media decode/encode, ACES/OCIO execution and 4K/8K performance validation.

## Required production gates

| Capability | Acceptance criteria before claiming delivery |
|---|---|
| Reaper source | Compile all entry points and acceptance fixtures with the pinned Reaper runtime |
| Native media engine | Deterministic demux/decode, seek accuracy, media probing, cancellation and corrupt-file recovery |
| NLE timeline | Ripple/roll/slip edits, trims, nested sequences, track routing, undo/redo, autosave recovery and large-project stress tests |
| Frame evaluation | Integer frame clock, rational rate conversion, deterministic interpolation and no accumulated time drift |
| 2D animation | Exposure sheets, holds, onion skin, drawing layers, cel management and per-frame export tests |
| 3D / CGI | Scene graph, mesh/material import, camera model, animation curves, shading and deterministic offline render evidence |
| VFX compositor | Typed node graph, alpha rules, color metadata, masks, temporal nodes and bounded memory behavior |
| Camera / tracking | Lens metadata, feature tracking, solve residuals, stabilization and reviewable camera tracks |
| Simulation | Fixed-step solver contracts, determinism, cache invalidation and stability tests |
| Color pipeline | Explicit working/display spaces, OCIO provenance, ACES transform tests, HDR metadata and output verification |
| Video export / mastering | Real codec backends, container validation, render resume, checksums, delivery presets and independent playback validation |
| High resolution | Sustained 4K/8K render tests, peak-memory budgets, tile/strip rendering and recovery |
| External stem exchange | Valid VentuSample manifest, checksum/provenance, project-relative path validation and round-trip asset relinking |
| Production packaging | Reproducible release builds, license/SBOM review and clean-machine smoke tests |

## Exit criteria

A release candidate must have a declared platform/codec/GPU support matrix, no unresolved crash or data-loss defects in the supported path, project round-trip fixtures, cancellation and recovery tests, render checksums, representative visual review, explicit capability maturity labels, green CI evidence and an auditable release decision.