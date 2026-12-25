# DIND — Digital Image & Narrative Director

DIND is a Reaper-native production workspace for animation, editing and post-production. All product policy and application logic in this repository is authored in Reaper source files with the .rpr extension. There is no JavaScript, Python, C or C++ application implementation in DIND.

## Current source

- src/core.rpr — shared validation and result contracts.
- src/project.rpr — project, scene, track and asset records.
- src/timeline.rpr — frame-based time, clips, keyframes and timeline validation.
- src/animation.rpr — exposure sheets, inbetween scheduling, onion-skin and pose contracts.
- src/pipeline.rpr — production stages, evidence and approval gates.
- src/delivery.rpr — mastering profiles and export admission.
- src/dind.rpr — application facade and capability/departments catalogue.
- ui/workspace.rpr — Reaper UI Builder design model.
- tests/dind_conformance.rpr — executable contract regression checks.

## Verify

From a checkout with the Reaper reference runtime installed:

    python -m reaper --check src/dind.rpr
    python -m reaper --check ui/workspace.rpr
    python -m reaper tests/dind_conformance.rpr

The Python command above launches the Reaper reference runtime; it is not DIND application source code.

## Capability truth

The current implementation is a Reaper application core and contract layer, not yet a production film renderer. Project and scene records, timeline validation, numeric keyframe evaluation, exposure-sheet checks, pipeline gates and delivery-profile validation are represented in .rpr source.

The following require separately implemented and verified host backends: durable media I/O, native window/input/playback, drawing and rigging tools, GPU compositing, CGI/path tracing, fluid/cloth/particle simulation, ACES transforms and monitoring, audio/DSP/recording, codec encoding/muxing, render-farm workers and cloud storage. A valid profile is not an encoded video; an approved pipeline stage is not proof of visual quality.

## Product direction

One project graph is intended to connect storyboard, layout, animation, editorial, VFX, sound, grading and mastering. DIND uses versioned contracts at external boundaries and does not duplicate the audio engine or operating-system services owned elsewhere in the Ivan-VHS ecosystem.
