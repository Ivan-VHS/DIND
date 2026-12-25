# Production gates

DIND is not production-ready yet. A checkbox is completed only after implementation, positive/negative/boundary tests, integration evidence and reproducible target results exist.

## Gate 1 — authoring data and edit model

- [x] Versioned project v2, track, asset and shot records
- [x] Rational frame-rate contract
- [x] Frame-based clip ranges, visibility, move and trim operations
- [x] Scalar keyframes and hold/linear/smooth interpolation
- [x] Anime exposure sheets with genga/douga/cleanup/paint roles
- [x] Virtual camera records and deterministic path sampling
- [x] Helios/Industar optical-profile metadata
- [x] Numeric joint-range and rig guardrails
- [x] Compositing-layer descriptor validation
- [x] Deterministic 2D constant-gravity point-particle evaluation
- [x] Editorial audio-track and cue metadata
- [x] Render-profile metadata validation only
- [ ] Persistent project save/load with atomic replacement
- [ ] Schema migrations, undo/redo and recovery journal

## Gate 2 — media ingest and playback

- [ ] File chooser and capability-gated filesystem access
- [ ] Container/codec probing with explicit unsupported-format diagnostics
- [ ] Real audio/video demux and decode
- [ ] Proxy generation and relinking
- [ ] Frame cache, scrubbing and dropped-frame telemetry
- [ ] Audio waveform, synchronized playback and preview output

## Gate 3 — editing workspace

- [ ] Interactive desktop shell, viewer, timeline, media bin and inspectors
- [ ] Multitrack ripple/roll/slip/slide operations
- [ ] Graph editor, onion skin and exposure-sheet UI
- [ ] Storyboard, shot list and sequence/scene management UI
- [ ] Accessibility, keyboard maps, autosave and crash recovery

## Gate 4 — picture, color and sound

- [ ] Pixel compositor with alpha/premultiplication and linear-light semantics
- [ ] Masks, chroma/luma keying, tracking, stabilization and optical flow
- [ ] Color-managed processing with ACES conformance tests
- [ ] HDR metadata, output transforms and display validation
- [ ] 10/16-bit processing without unintended quantization
- [ ] PCM audio playback, mixing, automation, meters and loudness analysis

## Gate 5 — animation, simulation and CGI

- [ ] Character asset and rig import/export
- [ ] Image-based anatomy/pose validation and consistent character review
- [ ] 2D/3D hybrid render graph, cel/NPR shaders and line rendering
- [ ] Particle, fluid, cloth, hair and rigid-body solvers
- [ ] 3D scene graph, materials, lighting, virtual camera and path tracing
- [ ] AOV generation and multilayer compositing
- [ ] Genga/douga production tools and frame review

## Gate 6 — render and delivery

- [ ] Real render scheduler, cancellation and resumable jobs
- [ ] Rendered-frame output, checksums and deterministic manifests
- [ ] Image-sequence and video encoders
- [ ] Color/HDR and audio/video sync validation
- [ ] 4K/8K performance and memory benchmarks on named hardware
- [ ] Crash, corruption, long-project and malformed-media tests
- [ ] Reproducible installers, signing, release notes and support policy

## Release rule

A metadata field, preset catalog, capability row, parser acceptance or green documentation check is not evidence that a decoder, compositor, simulator, CGI renderer, color transform, audio engine or encoder works.
