# DIND

**Reaper-native video, animation and compositing studio.**

DIND is a frame-based production workspace for live-action, anime, hybrid 2D/3D, motion design, VFX and finishing. Executable application/domain logic is canonical Reaper `.rpr`.

## Included source foundation

- Versioned project, safe media-path and frame-timeline contracts, overlap analysis and rational timecode.
- Keyframes, easing, storyboard, virtual camera and anime exposure sheets (genga/douga).
- Character rig geometry and temporal pose checks.
- Acyclic compositor graph, render-profile validation and fail-closed capability preflight.
- Semantic Reaper UI model, native-window lifecycle request, focused input validation, named actions and workspace render plan.
- Video decode/encode request contracts, frame-handle checks and rational playback scheduler.
- CPU reference blend math, plus GPU device/resource/command/fence validation and receipt contracts.
- CGI mesh/vector/camera math, deterministic mass-spring CPU simulation and fixed-point 2D OBB rigid-body solving (SAT, angular impulse, friction and positional correction).
- ACES AP0/AP1, ACEScg/XYZ D60 matrices and ACEScct encode/decode reference operations.
- VentuSample offline PCM16 bridge contract. VentuSample remains the audio/DSP owner.

## Source layout

~~~text
main.rpr
src/
  core/contracts.rpr
  domain/project.rpr
  timeline/timeline.rpr
  animation/
    keyframes.rpr
    storyboard.rpr
    exposure.rpr
    rig.rpr
    optical_profiles.rpr
  media/
    video_decode.rpr
    playback.rpr
    video_encode.rpr
  engines/
    host_abi.rpr
    engine_registry.rpr
  ui/
    shell.rpr
    studio_gui.rpr
    native_window.rpr
    focused_input.rpr
  render/
    compositor.rpr
    pipeline.rpr
    gpu_compositor.rpr
    gpu_device_contract.rpr
  cgi/scene.rpr
  physics/world.rpr
  physics/rigid_body_obb.rpr
  color/aces.rpr
  audio/
    cues.rpr
    ventusample_bridge.rpr
  vfx/point_particles.rpr
tests/
  conformance.rpr
  multimedia_engines.rpr
examples/anime_short.rpr
~~~

## Important execution boundary

The new Reaper modules implement request validation, deterministic scheduling, reference mathematics, scene/mesh math, and a bounded mass-spring simulation. They do **not** by themselves supply a media demuxer/decoder, video presenter, desktop window manager, GPU command backend, rasterizer/path tracer, fluid/rigid-body solvers, ACES RRT/ODT display transforms or codec/muxer.

DIND audio integration is deliberately an offline request/receipt bridge to **VentuSample**, which owns PCM buffers, DSP and audio rendering. DIND does not contain a competing PCM or real-time audio engine.

Reaper's System Runtime ABI describes native desktop/GPU/audio host operations, but its operation catalogue is not a DIND source-call binding and does not prove a platform provider is installed. Missing or ungranted host capabilities fail closed.

See [Multimedia engine implementation](docs/MULTIMEDIA_ENGINE_IMPLEMENTATION.md), [Architecture](docs/ARCHITECTURE.md) and [Production gates](docs/PRODUCTION_GATES.md).

## Verify

From a checkout with the pinned Reaper reference runtime installed:

    python -m reaper --check main.rpr
    python -m reaper --check tests/conformance.rpr
    python -m reaper tests/conformance.rpr
    python -m reaper --check tests/multimedia_engines.rpr
    python -m reaper tests/multimedia_engines.rpr

A passing reference-runtime test validates Reaper source behavior only. It is not native-backend parity or hardware/codec qualification.
