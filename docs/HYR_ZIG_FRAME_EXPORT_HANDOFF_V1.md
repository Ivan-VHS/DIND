# DIND ↔ HYR Zig frame-export handoff

**Task:** `2027-01-01-hyr-zig-native-profile`  
**Owner role:** DIND — frame-based media jobs, scene/shot manifests and render handoff.

## Job contract

A frame-export job may invoke a Zig-built native utility only through an explicit job manifest. The manifest must identify the input frame sequence, integer frame rate, pixel format, dimensions, color interpretation, ordered output frames and the exact utility version.

The adapter must validate every path against the job workspace, bound frame dimensions and total bytes, reject duplicate frame indices and preserve deterministic ordering. It must never infer frame rate from file timestamps.

## HYR relationship

HYR emits canonical draw commands and can render CPU ARGB8888 reference frames. DIND owns the creative timeline and media assembly; it does not become a second simulation authority. The initial HYR Zig module contains numerical and AABB tests only, not a frame encoder.

## Python exclusion

The HopeYouRise export profile excludes Python scripts and Python-only runtime artifacts. DIND retains its own declared tools and workflows; no unrelated source files are deleted.

## Runtime expansion events

HYR's tick-based animation and combat events may be projected into the DIND timeline as ordered immutable event records. Preserve source tick, clip/frame ID, entity generation and sequence. Camera shake and particle draw output belong to the presentation lane; they must not rewrite the authoritative animation clock or the combat result.

DIND remains the owner of storyboard, keyframe authoring, exposure, timeline editing and media assembly. A C17 animation event is not a rendered frame until the media/render provider supplies a frame receipt.
