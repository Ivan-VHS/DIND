# DIND

**DIND** is a Reaper-first video, animation and filmmaking application. Its application logic is authored in the canonical `.rpr` language.

This repository starts with a deliberately narrow, executable foundation: project settings, track and clip contracts, frame-based timeline validation, scalar keyframe interpolation, and render-profile validation. It does **not** yet contain a media decoder, real-time playback engine, GPU compositor, VFX simulator, audio renderer, or file encoder.

## Current implementation

| Area | State | What is actually present |
|---|---|---|
| Project model | Implemented | Versioned project record, resolution, rational frame rate, audio format and track validation |
| Track model | Implemented | Video/audio/text/vector/camera/effect track descriptors |
| Timeline | Implemented | Frame-based clips, source ranges, visibility checks, unique IDs and duration calculation |
| Animation | Implemented | Ordered scalar keyframes and hold/linear/smooth segment evaluation |
| Render profiles | Implemented | Export configuration validation and frame-count calculation; metadata only |
| Desktop UI | Planned | No editor shell or interactive panels yet |
| Media import/probe | Planned | No container parser or metadata probe yet |
| Playback/proxies | Planned | No demux/decode, cache or preview renderer yet |
| Compositing/VFX/CGI | Planned | No pixel renderer, node graph, 3D renderer or simulation backend yet |
| Color/HDR/ACES | Planned | Profiles can be described; no color transform or HDR mastering implementation yet |
| Export | Planned | No encoder or rendered-frame output yet |

A capability marked **implemented** means the corresponding Reaper module and contract exist. It does not imply an end-to-end media pipeline.

## Source policy

- Product and application logic belongs in `.rpr` files.
- Reaper owns parsing, semantics, diagnostics and execution.
- No Python, JavaScript, C, C++, Rust or other language is used as DIND application source.
- CI uses the existing Reaper reference runtime as the current validation host. That runtime is Python-hosted today; this is a toolchain dependency, not DIND application logic.
- Host media mechanisms must not be simulated by metadata structures or falsely reported as available.

## Development

Use the pinned Reaper toolchain revision listed in `.github/workflows/reaper-verify.yml`.

From the DIND repository root, after installing that Reaper checkout:

```sh
python -m reaper --check src/dind/main.rpr
python -m reaper tests/core_smoke.rpr
```

The test exercises the Reaper reference runtime. The native C17 AOT backend is not suitable for this application yet: the current documented backend is a bounded scalar/control-flow subset and does not compile the collection, import, string and application-runtime surface DIND needs.

## Roadmap

Read [Architecture](docs/ARCHITECTURE.md) and [Production gates](docs/PRODUCTION_GATES.md) before extending the project. The next meaningful vertical slice is persistent project I/O through a versioned, capability-gated Reaper host service, followed by a media-probe contract and deterministic proxy-generation path. Neither should be marked complete until it has executable implementation and tests.
