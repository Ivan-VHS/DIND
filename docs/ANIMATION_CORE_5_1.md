# DIND Reaper Animation Core 5.1

## Scope

This module set provides executable, deterministic Reaper functions for animation data and numeric compositing. It is not a player, raster drawing application, or GPU renderer.

## Implemented operations

- `animation/timing.rpr`: normalized hold, linear, ease-in, ease-out, cubic ease-in-out, smoothstep, smootherstep and stepped timing curves.
- `animation/keyframes.rpr`: ordered numeric channels, endpoint clamping, per-segment interpolation, inclusive frame sampling and actual numeric in-between values.
- `animation/timesheet.rpr`: exclusive-end exposure cells, per-layer non-overlap checks, 1s/2s/3s cadence generation, per-frame exposure lookup and onion-skin neighbor references.
- `animation/camera_motion.rpr`: sampled 2D pan, zoom and rotation from separate keyframe tracks.
- `animation/lipsync.rpr`: supplied ARPAbet timestamps mapped to deterministic visemes and exposure cells.
- `story/animatic.rpr`: sequential shot EDL with explicit transition overlap and per-shot J/L-cut audio windows.
- `compositing/layer_stack.rpr`: unique layer IDs, reordering, visibility and opacity operations.
- `compositing/pixel.rpr`: straight-alpha RGBA source-over and blend modes (normal, add, multiply, screen, overlay, difference).

## Contracts

- All time is integer frame space at a positive rational frame rate.
- Frame ranges use zero-based inclusive starts and exclusive ends.
- Keyframe channels are strictly increasing and numeric.
- Exposure cells on one layer may touch but may not overlap.
- Camera zoom must remain positive.
- Pixel channels and opacity are normalized to 0..1.
- Layer stacks are bottom-to-top for pixel compositing.
- Every mutating layer operation returns a new list; input lists are not mutated.

## Acceptance

```sh
python -m reaper --check tests/test_dind_animation.rpr
python -m reaper tests/test_dind_animation.rpr
```

## Explicit exclusions

A true brush/stylus raster engine, pixel-buffer onion-skin blend, optical-flow inbetweening, neural pose/anatomy repair, 3D rig solver, PSD/ORA/EXR serializers, full-frame GPU compositor and video encoder are not implemented by this module set. No API in this release advertises these as completed.
