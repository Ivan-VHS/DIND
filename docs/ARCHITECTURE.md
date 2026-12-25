# DIND architecture

## Product boundary

DIND is one application with one canonical application language: Reaper .rpr. Project rules, timeline semantics, animation data, camera paths, exposure sheets, optics presets, compositing descriptions, numeric rig checks, editorial audio metadata and render-job policy live in Reaper modules.

This repository does not introduce a second parser, compiler, runtime or language-specific product layer. Reaper owns source semantics and execution. Host mechanisms are reached only through future versioned contracts; a contract record does not make a host engine exist.

## Current module graph

- main.rpr and studio.rpr: application entry point and manifest
- project.rpr: project, tracks, media assets and shots
- timeline.rpr: frame-accurate clips and edit operations
- animation.rpr: scalar curves and interpolation
- exposure_sheet.rpr: genga, douga, cleanup and paint timing
- camera.rpr: virtual-camera records and path sampling
- optics.rpr: optical-profile metadata
- anatomy.rpr: numeric rig and joint-range checks
- composite.rpr: layer-stack contracts
- vfx.rpr: constant-gravity point-particle kinematics
- audio.rpr: editorial audio tracks and cue metadata
- render.rpr: output-profile metadata validation
- pipeline.rpr: implementation and host-dependency ledger

## Time model

Authoritative edit time is an integer frame index with a rational frame rate: fps = fps_num / fps_den. Seconds are derived for display or interchange. A clip stores a timeline start and a half-open source range [source_in, source_out); duration is source_out - source_in. A clip is visible when timeline_start <= frame < timeline_start + duration.

Exposure rows also use half-open frame ranges. This avoids ambiguity at cuts and prevents floating-point time from becoming the authoritative edit position.

## Versioned records

Project v2 fields: schema/version; project name; width/height; rational frame-rate numerator/denominator; audio sample rate/channels; working color-profile label/audio bit depth; tracks; media-asset descriptors; shot descriptors; render-profile descriptors.

Track: [id, name, kind, muted, solo, locked, clips].
Clip: [id, asset_id, track_id, timeline_start, source_in, source_out, enabled, opacity].
Asset: [id, uri, media_kind, online].
Shot: [id, sequence_id, start_frame, end_frame_exclusive, description].
Keyframe: [frame, scalar_value, interpolation].
Camera-path key: [frame, camera_record, interpolation].
Exposure sheet: [schema, fps_num, fps_den, first_frame, end_frame_exclusive, layers].
Exposure: [first_frame, end_frame_exclusive, drawing_id, role].

## Reaper-only source policy

All DIND product and domain logic in this repository is .rpr. The reference runtime used to validate and execute those source modules is currently Python-hosted as part of Reaper; that host dependency is not DIND application logic. Do not add Python/JavaScript/C/C++/Rust application implementations to bypass Reaper.

The present Reaper C17 AOT compiler supports a bounded subset and does not yet compile this full application graph to a self-contained desktop binary. DIND CI therefore uses Reaper's reference runtime until native backend conformance expands. Native media mechanisms must not be disguised as .rpr no-op stubs.

## Capability boundaries

- Project, edit-time, animation, exposure-sheet and metadata contracts are real Reaper source logic.
- Optical profiles describe lens characteristics but do not physically simulate glass, bokeh or aberrations.
- Numeric rig checks enforce declared joint ranges but cannot inspect rendered images or prove anatomy.
- The compositor module validates stack descriptors; it does not blend pixels.
- The VFX module evaluates a simple 2D ballistic point particle; it does not solve cloth, hair, fluids or rigid bodies.
- Audio records describe editorial tracks; they do not decode or mix PCM.
- Color-profile labels and 8K dimensions are request metadata until a tested color and render backend exists.

The first production dependencies are persistent project storage, media probing/decoding and a real desktop playback/viewer loop. GPU compositing, ACES/HDR, simulation, 3D rendering, audio DSP and encoding follow as separate testable host capabilities.
