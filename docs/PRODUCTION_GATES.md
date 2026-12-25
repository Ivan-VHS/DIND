# Production gates

DIND is not production-ready yet. These are release gates, not feature promises.

## Gate 1 — project foundation

- [x] Versioned project record and validation
- [x] Rational frame-rate contract
- [x] Track and clip records
- [x] Half-open source range and frame visibility
- [x] Ordered scalar keyframes and deterministic interpolation
- [x] Render-profile metadata validation
- [ ] Persistent project save/load with atomic replacement
- [ ] Schema migration and backward-compatibility tests
- [ ] Undo/redo command journal and recovery

## Gate 2 — media ingest and playback

- [ ] File chooser and capability-gated file access
- [ ] Container/codec probing with clear unsupported-format diagnostics
- [ ] Audio/video demux and decode
- [ ] Proxy generation and relinking
- [ ] Frame cache, scrub and dropped-frame telemetry
- [ ] Audio waveform and synchronized playback

## Gate 3 — editing workspace

- [ ] Desktop shell, viewer, timeline, inspector and media bin
- [ ] Multitrack editing, ripple/roll/slip/slide operations
- [ ] Keyframe editor, graph editor, onion-skin and exposure sheet
- [ ] Storyboard, shot list and scene/sequence management
- [ ] Accessibility, keyboard maps and crash recovery

## Gate 4 — picture, color and sound

- [ ] Color-managed pixel pipeline with documented transforms
- [ ] ACES implementation and conformance tests before advertising ACES support
- [ ] HDR metadata, output transforms and display validation
- [ ] 10/16-bit processing without unintended quantization
- [ ] Audio mixing, automation, meters and loudness analysis
- [ ] External audio/DSP integration only through a versioned contract

## Gate 5 — compositing, animation and CGI

- [ ] 2D compositing graph and alpha/linear-light semantics
- [ ] Masks, keying, tracking, stabilization and optical flow
- [ ] Particle, fluid, cloth and rigid-body simulation
- [ ] 3D scene graph, materials, lighting, camera and path-tracing backend
- [ ] Hybrid 2D/3D and NPR rendering
- [ ] Character rigs, constraints, deformation and animation validation
- [ ] Genga/douga exposure-sheet workflow and frame review tools

## Gate 6 — render and delivery

- [ ] Real render scheduler, cancellation and resumable jobs
- [ ] Rendered-frame checksums and deterministic manifests
- [ ] Image-sequence and video encoders
- [ ] Color/HDR and audio/video sync validation
- [ ] 4K/8K performance and memory benchmarks on named hardware
- [ ] Crash, corruption, long-project and malformed-media tests
- [ ] Reproducible installers, signing, release notes and support policy

## Release rule

A checkbox is completed only when implementation, positive/negative/boundary tests, integration evidence and reproducible target results exist. A metadata field, capability catalogue entry, parser acceptance or green documentation check is not evidence that a decoder, compositor, simulator, GPU renderer or encoder works.
