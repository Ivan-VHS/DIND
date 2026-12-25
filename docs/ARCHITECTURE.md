# DIND architecture

## Product boundary

DIND is a single application whose product logic is Reaper `.rpr`. Reaper remains the only language authority. Modules in this repository are ordinary Reaper modules; they do not create a second parser, compiler, runtime, media ABI or hidden foreign-language application.

The application is organized as a modular monolith:

```text
DIND Reaper source
  ├── project model
  ├── track and timeline model
  ├── animation/keyframe model
  ├── render-profile model
  └── capability registry
          │
          ▼
Reaper semantic core / reference runtime
          │
          ▼
Versioned host-service boundary (future)
  ├── persistent storage
  ├── media probe and demux/decode
  ├── audio I/O and DSP integration
  ├── GPU resource and compositor services
  └── encode / image-sequence output
```

The lower host-service layer is a future integration boundary, not a current implementation. Reaper's current source documentation distinguishes its hosted reference runtime from its bounded native C17 compiler subset. DIND therefore validates and runs its present `.rpr` domain logic through the reference runtime; it does not claim a self-contained native desktop binary.

## Time model

The timeline uses integer frame indices and a rational frame rate:

`fps = fps_num / fps_den`

This avoids accumulating floating-point seconds as the authoritative edit position. Seconds are derived only for display or interchange. A clip stores a timeline start frame and a half-open source range `[source_in, source_out)`; its duration is `source_out - source_in`. A clip is visible on frame `f` when:

`timeline_start <= f < timeline_start + duration`

The project record is a versioned positional contract until Reaper's typed-record capability is suitable for this use. Its layout is:

| Index | Field |
|---:|---|
| 0 | schema identifier |
| 1 | schema version |
| 2 | project name |
| 3–4 | width, height |
| 5–6 | frame-rate numerator, denominator |
| 7–8 | audio sample rate, channel count |
| 9 | working color-profile label |
| 10 | audio bit depth |
| 11 | tracks |
| 12 | media-asset records |

Track layout: `[id, name, kind, muted, solo, locked, clips]`.

Clip layout: `[id, asset_id, track_id, timeline_start, source_in, source_out, enabled, opacity]`.

Keyframe layout: `[frame, scalar_value, interpolation]`, where interpolation is `hold`, `linear` or `smooth` for the segment that begins at that keyframe.

Render-profile layout: `[schema, width, height, fps_num, fps_den, first_frame, end_frame_exclusive, container, codec, color_profile, bit_depth]`.

## Determinism and validation

- Frame positions are integer-valued and non-negative.
- Frame rates are positive rational values and bounded by the current project contract.
- Clip source ranges are half-open and must have positive duration.
- IDs are unique within their owning collection.
- Animation keyframes are strictly frame-ordered.
- Invalid project, clip, keyframe and render-profile data fail closed.
- Render settings describe a requested output; they do not prove an encoder exists.

## Color and image fidelity

A color-profile string is metadata only in this milestone. Selecting `ACEScg`, Rec.709, Display-P3 or an HDR label does not apply a transform, manage display calibration, preserve scene-linear values or produce an HDR master. Those behaviors require a verified color-management and pixel-processing backend.

Likewise, a resolution field accepting 7680×4320 does not prove 8K playback or rendering throughput.

## Integration policy

Reaper owns the language and application orchestration. A later media host must expose a versioned capability contract and explicit resource ownership. It must not parse `.rpr` or duplicate DIND timeline semantics. Any specialist repository integration must preserve its domain ownership and be covered by contract tests.

The first host boundary should be persistent project I/O with atomic writes and bounded file access. Media probing, decoding, audio, GPU composition and encoding are separate capabilities; they must not be combined into a single unverifiable "render" call.
