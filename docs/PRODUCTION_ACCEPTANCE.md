# Production acceptance gates

This document separates Reaper-side editor and production contracts from native platform execution. A capability moves to implemented only after code exists, to tested only after independent tests pass, and to release-verified only after repeatable target evidence exists.

## Current Reaper-native delivered slice

- Canonical Reaper frame workstation state in 'studio/frame_workstation.rpr'.
- Rational 24/1 fps clock with a bounded 120-frame timeline and five named tracks.
- Crown stage geometry, extrusion/material specification, A/B diff, onion reference, wireframe state, layer controls, themes, prompt anchor and bounded inspector parameters.
- Five-track editing metadata, 64-entry undo/redo, versioned in-session snapshots and restore.
- Five-stage dependency-validated render graph and explicit OpenEXR / ProRes 4444 export request manifests.
- Native GUI semantic scene with 71 validated nodes, action registry, event routing and keyboard shortcuts.
- Host-measurement contracts for scopes; synthetic measurements are not accepted as media evidence.
- Reaper acceptance tests and CI checks for the workstation module and native scene.
- Browser application files have been removed. The Reaper entry point is 'main.rpr'.

## Explicit host boundary

The DIND repository contains Reaper application logic, scene declarations, event/action contracts and the host protocol. It does **not** currently contain a qualified compiled OS-window renderer or a complete media engine. The following remain host-required until independently installed and qualified:

- Native desktop surface creation, drawing, input, focus, accessibility and DPI handling.
- Media demux/decode, accurate seeking, waveform and scope measurements.
- GPU compositor, optical flow and actual Genga/Doga inference.
- ACES/OCIO transforms, HDR display output and calibrated monitor verification.
- EXR sequence writing, ProRes 4444 encoding, muxing and output verification.
- Realtime audio devices, audio playback and measured loudness.
- Durable project storage, crash recovery and atomic snapshot persistence.

A Reaper scene passing validation is not evidence that a visible OS window opened. An export request is not an encoded file. An AI work order is not generated media.

## Required production gates

| Capability | Acceptance criteria before claiming delivery |
|---|---|
| Native media engine | Deterministic demux/decode, seek accuracy, media probing, cancellation and corrupt-file recovery on supported platforms |
| NLE timeline | Ripple/roll/slip edits, trims, nested sequences, track routing, undo/redo, autosave recovery and large-project stress tests |
| Frame evaluation | Integer frame clock, rational rate conversion, deterministic keyframe interpolation and no accumulated floating-point drift |
| 2D animation | Exposure sheets, held frames, onion skin, drawing layers, cel management, palette/line-art controls and per-frame export tests |
| 3D / CGI | Scene graph, mesh/material import, camera model, animation curves, shading, resource lifetime and deterministic offline render evidence |
| VFX compositor | Typed node graph, premultiplied-alpha rules, color-space metadata, masks, mattes, temporal nodes and bounded memory behavior |
| Camera / tracking | Lens metadata, feature tracking, solve residual reports, stabilization and reviewable virtual-camera tracks |
| Simulation | Fixed-step solver contracts, determinism policy, cache invalidation and stability tests for particles, cloth, fluids and rigid bodies |
| Color pipeline | Explicit working/display spaces, OCIO configuration provenance, ACES transform tests, HDR metadata and monitor/output verification |
| Export / mastering | Real codec backends, audio mux, container validation, render resume, checksums, delivery presets and independent playback validation |
| High resolution | Sustained 4K/8K render tests on qualified hardware, peak-memory budgets, tile/strip rendering and failure recovery |
| Production packaging | Reproducible release builds, signed artifacts where configured, SBOM/license review and clean-machine smoke tests |

## Exit criteria

A release candidate must have a declared platform/codec/GPU support matrix, no unresolved crash or data-loss defects in the supported path, project round-trip fixtures, cancellation and recovery tests, render checksums, representative visual review, explicit feature maturity labels, green CI evidence and an auditable release decision.
