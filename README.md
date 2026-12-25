# DIND — Digital Image & Narrative Director

**DIND is a Reaper-native animation, video and production workspace.** It targets anime, frame-by-frame 2D animation, hybrid 2D/3D, motion design, editorial, VFX, compositing and finishing.

All authored DIND application and domain logic in this repository is written in **Reaper .rpr**. JSON files are project and adapter data, Markdown files are documentation, and GitHub Actions YAML is verification infrastructure—not a second application language.

> **Current maturity:** DIND now has a substantial executable project/workflow core and deterministic creative-production contracts. It is **not yet a production-ready GUI editor, pixel renderer, AI inference runtime or video mastering system**. The UI, media, GPU, codec and model backends remain explicit host integration gates.

## Run the Reaper application

Requirements: Python 3.12+ and the pinned Reaper reference runtime.

~~~sh
python -m reaper DIND.rpr
~~~

The entry point opens the command-driven DIND workspace. Start with help, then create a project or open an existing .dind.json project file. The studio command prints the semantic workspace layout and readiness summary.

### Main command groups

| Group | Commands | Purpose |
|---|---|---|
| Project | new, open, summary, show, check, save | Project lifecycle, validation and overview |
| Editorial | scene, shot, track, asset, clip | Scene/shot breakdown, tracks and media references |
| Timeline edits | move-clip, trim-left, trim-right, split-clip, remove-clip | Non-destructive frame-based clip edits |
| Animation | animation-new, animation-key, animation-sample, exposure-check, rig-check | Sidecar takes, scalar animation, cel sheets and pose validation |
| Storyboard/VFX | storyboard-check, composite-check | Virtual-camera storyboard and DAG validation |
| Rendering | render-plan, render-preflight, delivery | Chunk plans, host capability preflight and delivery manifests |
| AI | ai-request, ai-video-plan | Validated generation requests and provider job envelopes |
| Production | task, task-status, review, review-status | Department queues, approval and revision gates |
| Help | studio, capabilities, help, quit | Workspace information and capability status |

The JSON sidecar commands expect explicit data documents. Their shape is checked before DIND accepts the operation; they never start a native renderer or an AI provider by themselves.

## What is implemented in Reaper source

### Project and editorial core

- Versioned project state with scenes, shots, tracks, assets, clips, tasks, reviews, render jobs, delivery manifests and revision events.
- Rational frame-rate declarations and integer frame indices, including common integer and fractional rates.
- Half-open timeline intervals [start, end) with source in-points and explicit layer ordering.
- Clip move, left/right trim, split with source-continuous ranges, and non-ripple remove.
- Project validation, duplicate-ID protection, task lifecycle transitions, shot readiness gates and review approval.
- Deterministic frame-range render chunk planning and delivery metadata.

### Anime and animation contracts

- Scalar keyframe channels with hold, linear, ease-in, ease-out and smoothstep interpolation.
- Animation takes with ordered numeric channels and frame evaluation.
- Exposure-sheet validation for key, breakdown, inbetween, hold and blank cells, including layer-overlap checks.
- Deterministic douga/inbetween frame schedules.
- Storyboard shots with virtual-camera move descriptors and a curated vintage-lens metadata catalogue.
- Character-rig and pose validation using authored bone lengths, tolerances and temporal joint-displacement limits.
- Bounded 2D point-particle kinematics under constant acceleration.

These modules validate timing, metadata and authored constraints. They do not rasterize cels, draw strokes, deform a production character rig or simulate fluids, cloth and rigid bodies.

### Compositing and render planning

- Compositor node descriptors and cycle detection with deterministic topological evaluation order.
- Render profile contracts for EXR/PNG/TIFF sequences, ProRes, DNxHR, H.264, HEVC and AV1 targets.
- Bit-depth and HDR profile validation.
- Preflight requirements derived from the profile and active graph nodes: decode, frame graph, encoder, GPU, color, VFX and audio capabilities.
- Fail-closed host capability comparison and structured render-result validation.

A READY_TO_SUBMIT result means only that a declared capability set satisfies the preflight contract. It does **not** mean a renderer was submitted or a frame was rendered.

### AI image/video planning

The generic AI request module validates image, frame, sequence, video, inbetween, upscale and restoration request manifests.

The AI-video module adds:

- Text-to-video, image-to-video, video-to-video, keyframe-to-video and storyboard-to-video request modes.
- Provider/model/checkpoint hashes, precision and capability descriptors.
- Temporal windows with overlap, anchor frames, deterministic per-frame seeds and frame-rate-locked timestamps.
- Reference, pose, depth, edge, optical-flow, segmentation, camera and mask conditioning declarations.
- Fictional-character identity continuity and consent/rights gates for real-person likenesses.
- Quality metric gates, frame-result provenance validation and delivery manifest construction.

A job remains awaiting_provider_host; a film plan remains planned_not_rendered. DIND does not include a production image/video checkpoint or perform model inference in this repository.

### Media ecosystem routing

The Reaper media hub is the policy entry point for peer engines:

- Audio work is routed to **VentuSample** through an offline host adapter; DIND does not duplicate its DSP engine.
- Procedural image/geometry work can be routed to Reaper's generative runtime when that runtime is bound.
- Sprite/frame work is gated on the Potreby adapter and complete frame metadata.
- Neural jobs require an explicitly bound backend, verified model artifacts, correct data-transfer policy and worker execution—not real-time audio callbacks.
- Video export requires both a renderer and a codec adapter.

Capability maps under integrations are inventory data, not runtime discovery. A repository being present on GitHub does not by itself make its engine executable inside DIND. See ARCHITECTURE.md and docs/INTEGRATION_MATRIX.md.

## Workspace layout

~~~text
DIND.rpr
src/
  dind_app.rpr              Interactive Reaper command surface
  dind_core.rpr             Versioned project, timeline and production state
  dind_timeline.rpr         Clip move/trim/split/remove
  dind_animation.rpr        Animation takes, numeric channels and exposures
  dind_ai.rpr               Generic AI request contract
  dind_ai_video.rpr         Temporal video-generation job planning
  core/contracts.rpr        Shared identifiers, numeric and path contracts
  domain/project.rpr        Versioned project document
  timeline/timeline.rpr     Frame timeline validation and overlap analysis
  animation/                Keyframes, exposure sheets, rigs, storyboard, lens data
  render/                   Compositor DAG and render preflight
  ui/shell.rpr              Semantic studio shell description
  quality/gates.rpr         Production evidence and release gates
  vfx/point_particles.rpr   Deterministic particle kinematics
integrations/
  dind_media_hub.rpr        Explicit modality-to-adapter admission
  audio/                    VentuSample capability inventory
  neural/                   Model/runtime readiness inventory
  visual/                   Procedural and frame/animation inventory
  video/                    Timeline-to-export dependency inventory
tests/                      Reaper conformance suites
examples/anime_short.rpr    Hybrid anime-shot planning example
docs/                       Architecture, integration and production notes
~~~

## Verification

The GitHub Actions workflow installs a pinned Reaper runtime and its standard library, parse-checks the entry point and test fixtures, then executes these Reaper suites:

~~~sh
python -m reaper --check DIND.rpr
python -m reaper tests/dind_conformance.rpr
python -m reaper tests/dind_studio_conformance.rpr
python -m reaper tests/dind_ai_video.rpr
python -m reaper tests/dind_media_hub.rpr
~~~

A passing source conformance suite proves the Reaper logic and contracts exercised by those tests. It does not prove GUI usability, render quality, codec compatibility, model availability or production-scale performance.

## Production readiness gates

The project must remain marked **not production-ready** until evidence exists for all of the following:

1. Native desktop shell, viewer, drawing surface, tablet input, undo/redo and crash recovery.
2. Real media import, demux/decode, synchronized playback, proxy generation and waveform/thumbnail caches.
3. Executable 2D drawing, cel/paint tools, rig deformation, 3D scene evaluation and deterministic simulations.
4. Pixel-executing VFX compositor: alpha, masks, keying, roto, tracking, optical flow, stabilization, deep compositing and AOV handling.
5. Qualified color pipeline: ACES transforms, LUT processing, HDR monitoring/output and reference-display validation.
6. Audio playback/mixing/dubbing/final mux through the VentuSample adapter.
7. Production renderer and codec/muxer with ProRes/DNxHR/EXR/AV1 acceptance, audio/video sync, cancellation and recovery.
8. AI model/provider adapter, verified checkpoints, licensing/provenance, temporal consistency and quality evaluation.
9. Reproducible builds, security review, memory/performance budgets, soak tests and human release approval.

See ROADMAP.md and docs/AI_VIDEO_GENERATION_V1.md. Until these gates pass, render and AI operations are planning/validation only; DIND must not present an uncreated frame, master or model output as complete.


## Cross-repository Reaper runtime bridge

DIND now has a single peer runtime bridge that imports the actual public .rpr modules selected from all nine inspected peer repositories. The bridge uses sparse, revision-pinned checkouts in CI; peer implementation source remains in its owner repository.

Run these commands in a DIND session:

- ecosystem — list all nine repository owners, capabilities and adapter states.
- ecosystem-check — validate the shared inventory and fail-closed defaults.
- media-hub — show neural, audio, visual, animation and video route outcomes.
- peer-smoke — run cross-repository Reaper conformance checks for Mora/DAK graphics, Reaper procedural generators, Pytyliki host limits, VentuSample audio admission, OPlague read-only policy, Kaskad CASCADE-H, Potreby visual profile, SAM approval threshold and Kungen provenance.

The smoke test verifies module contracts and deterministic procedural outputs. It does not claim that a GPU render, audio DSP export, model inference, device change, frame playback or GitHub merge occurred. A peer operation still needs its dedicated native adapter, verified artifact/provenance and explicit authorization.

For local peer-runtime testing, check out the required peer repositories beside DIND at the pinned revisions recorded in .github/workflows/dind-rpr.yml. The full inventory and limitations are documented in docs/PEER_RUNTIME_BRIDGE.md.


## Anime generation and sequence planning

The Reaper-native anime generation layer is available through the anime-plan command. It reads a DIND generation-job JSON data document, validates its prompt blueprint, conditioning references, anchors, action phases, temporal windows, rational frame rate and bounded model profile, then writes a plan-only manifest.

The planner supports declared diffusion and flow-matching profiles, locked-anchor or controlled-jitter seeds, pose/depth/canny/reference-atlas/LoRA conditioning, overlapping temporal windows and explicit frame-sequence/sprite-atlas export requirements. It lists every host capability needed by the requested job and remains blocked until an actual generation host is bound.

The command does not load weights, run ControlNet, generate frames, execute optical flow, write PNG/EXR/WebP files, or build a final movie. The tests/ai_generation.rpr fixture covers the prompt compiler, generation-job validation, temporal windows, seed policy, host-admission states, sequence manifests and atlas geometry.
