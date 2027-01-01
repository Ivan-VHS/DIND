# DIND — Unified Master Roadmap 2027

**Document ID:** DIND-MASTER-ROADMAP/2.0.0  
**Role:** Reaper-native video, animation, cinematic production planning and typed media-job orchestration.

## 0. Product authority and safety

This is the sole combined DIND roadmap. DIND owns creative intent, projects, frame-accurate timelines, storyboards, shots, animation data, camera paths, compositing descriptions, render profiles and production job policy. Reaper .rpr is the canonical application/domain language; no second parser/compiler/runtime is introduced.

A validated storyboard or job graph is not a rendered file. Real decode, GPU work, model inference, playback, composition, encoding and muxing require explicit host providers. A provider is real only when it emits a verifiable artifact receipt. VentuSample exclusively owns audio creation, DSP, mixing and audio output; DIND may own editorial cue and timeline metadata only.

## 1. Canonical time, project and data models

Authoritative edit time is integer frame index with rational frame rate fps_num/fps_den; seconds are derived for display/interchange only. Source and timeline ranges are half-open. Exposure rows use half-open ranges to avoid cut ambiguity.

The rich production planner contract dind.project.v1 uses rational frame rate, frame-based duration, project/sequence/shot and nested track/clip/keyframe records. The native Qt/C++20 ProjectDocument store schemaVersion 1 uses milliseconds and flat asset/track/clip arrays. These schemas are distinct; no silent interchange. A versioned migration adapter must preserve IDs, frame rate, timing, assets and unknown-field/error behavior with round-trip tests.

Current Reaper modules own project, timeline, animation, exposure sheets, camera, optics metadata, anatomy/range checks, compositing descriptors, VFX point-particle kinematics, editorial audio metadata, render-profile metadata and pipeline dependency ledger. Current bounded animation core implements easing/timing, numeric keyframes, exposure cells, camera motion, supplied-timestamp lip-sync, animatic and layer/pixel blend descriptors. It does not imply a brush/stylus raster engine, GPU compositor, optical-flow interpolation or video encoder.

## 2. Unified production stages M0–M9

| Stage | Product outcome | Maturity/exit gate |
|---|---|---|
| M0 | Repository/studio identity, rights, source and version policy | Contract and product identity validated |
| M1 | Studio experience, workspaces, shortcuts, accessibility and UX QA | Real host interaction, focus/keyboard and accessibility tests |
| M2 | Project and frame-accurate timeline, rational timebase, tracks and clips | Project/clip save-load, half-open boundary and dependency tests |
| M3 | 2D animation, exposure sheets, drawing references, interpolation and shot direction | Deterministic frame/keyframe/cel fixtures; no false raster claim |
| M4 | AI generation planning: brief, prompt, model routing and provider envelopes | Typed request, quotas, permissions, identity/seed and cancellation contracts |
| M5 | Media ingest and playback | Real decoders, proxy provider, viewer, media fixtures and A/V sync |
| M6 | Compositing and final render | Executable pixel/GPU graph, frame evaluator, encoder and verified output |
| M7 | AI provider execution | Credential-safe dispatch, polling, download, retry and output provenance |
| M8 | Audio post-production handoff | Audio DSP/device/mix engine remains VentuSample; DIND consumes returned artifacts |
| M9 | Release hardening | Recovery, performance, packaging, compatibility and production receipts |

M0–M4 are primarily Reaper source contracts/planning foundations. M5–M8 require qualified host/provider implementations. M9 is not complete until all required release gates and target evidence pass.

## 3. Dependency-ordered roadmap P0–P7

**P0 Brief/project identity:** normalize brief, deliverables, aspect ratio, fps, target, rights and approvals. Gate: schema and missing-field rejection.

**P1 Dependency graph:** sequences, scenes, shots, characters, animation, camera, compositing, render profiles and dependencies. Gate: acyclic graph, deterministic topological order and cycle diagnostics.

**P2 Typed media jobs:** versioned input/output manifests, frame ranges, colour space, codec, dimensions, provider identity, budgets and idempotency. Gate: producer/consumer contract tests.

**P3 Authorized execution:** approved local/external provider, least-privilege credentials, cancellation, retry caps, time/output quotas and idempotency. Gate: dispatch denied without explicit authority.

**P4 Render QC:** output existence, duration, frames, hashes, profile, color/audio metadata and technical quality. Gate: receipt tied to provider, settings and artifact digest.

**P5 Delivery:** media, project, rights/provenance, source references, review notes and package manifest. Gate: inventory is reproducible and human-approved.

**P6 Production host:** native interactive studio, project persistence, media probe/decode, playback clock, frame cache, input and compositor. Gate: actual end-to-end host workflows and failure recovery.

**P7 Qualification/release:** independent readers, 1080p/4K/8K measurements on declared hardware, color/audio reference checks, security and accessibility. Gate: exact-head CI and reproducible release receipt.

## 4. Multimedia domains and owner boundaries

| Domain | DIND-owned logic | External mechanism / gate |
|---|---|---|
| Video decode | Asset descriptors, allowed codecs, bounded frame requests and result correlation | Real demuxer/decoder, frame store and pixel evidence |
| Playback | Rational FPS transport, seek/pause/resume policy and skipped-frame accounting | Clock binding, decode queue, presentation/vsync and A/V sync |
| GUI | Semantic tree, workspaces, toolbar, named handlers and focus state | Real native windows/surfaces/input/accessibility bridge |
| Compositing | CPU reference equations and typed graph/command/fence contracts | Device allocation, shaders, command submission, pixel buffers and output |
| CGI | Mesh/index checks, vector ops, camera projection and normal calculation | Raster/path tracing, materials, lighting, textures, denoise and render queue |
| Physics | Deterministic bounded spring/point-particle reference math | Qualified rigid body, cloth, fluid, hair and destruction solvers |
| ACES/colour | Explicit matrices, ACEScct and metadata contracts | Full RRT/ODT, OCIO, HDR mastering and calibrated display validation |
| PCM/audio | Editorial tracks and typed handoff request only | VentuSample executes DSP, mix, render and audio-device path |
| Video encoding | Encode profile, codec admission and output receipt validation | Actual encoder, muxer, timestamps and finalized media |

Host ABI records in Reaper define request/provider/capability correlation. They are not FFI calls or evidence that a renderer exists. Native C++ ProjectDocument storage has its own schema and must not silently replace dind.project.v1.

## 5. AI anime/video production

Reaper planning covers prompt blueprints, diffusion/flow-matching job envelopes, ControlNet/LoRA/reference conditioning, anchor seeds, phase tracks, temporal windows, frame-sequence manifests, sprite-atlas layouts and export preflight. This is not a standalone AI video model.

Production requires real weights/model host, verified conditioning, identity/pose/flicker/seam checks, optical-flow frame validation, PNG/EXR/WebP sequences, alpha and metadata, GPU memory/throughput/thermal/cancellation evidence, and a final encoder/provider artifact. Local provider absence is reported as unavailable; no model capability is fabricated.

## 6. Architecture and production release gates

Project state must survive save/close/reopen. Failures must be explicit and recoverable. Every main operation has automated positive, negative, boundary and regression tests. Supported formats and limitations are documented. Performance and quality claims require reproducible measurements. A schema or UI view is never a codec, renderer, simulation or GUI implementation.

Release acceptance requires Reaper source/conformance tests, real media host decode/render, exported master reopening in independent readers, 4K/8K memory/frame-time/thermal evidence, reference colour/audio checks, interactive accessibility/DPI/recovery and exact commit CI. A provider status such as ready_for_model_dispatch only says preflight passed; it does not mean inference occurred.

## 7. Source register

- docs/ARCHITECTURE.md — Reaper-only source, current module graph, time model and host boundaries.
- docs/ROADMAP.md and docs/roadmap.rpr — product roadmap and M0–M9 machine-readable milestones.
- docs/PORTFOLIO_ROADMAP_2027.md — previous summary, now a compatibility index.
- docs/PRODUCTION_GATES.md — host capabilities and production acceptance.
- docs/MULTIMEDIA_ENGINE_IMPLEMENTATION.md — nine multimedia domains, request/provider ABI and host gates.
- docs/ANIMATION_CORE_5_1.md — executable bounded animation and compositing semantics plus explicit exclusions.
- docs/NATIVE_PROJECT_STORE_V1.md — native Qt store schema v1, atomic save/load and distinction from dind.project.v1.
- docs/PROJECT_ATLAS.md — brief-to-delivery pipeline, modules and verification commands.
- docs/AI_VIDEO_ENGINE_4_1.md, docs/SHORT_ANIME_HOST_ADAPTER.md and related AI docs — prompt, shot, continuity, provider and approval detail.
- README.md — application boundary and acceptance commands.

## 8. Candidate verification

    python -m reaper --check dind_studio.rpr
    python -m reaper tests/test_dind_studio.rpr
    python -m reaper tests/test_dind_ai_video_v4.rpr
    python -m reaper --check main.rpr
    python -m reaper tests/test_frame_workstation.rpr
    cmake -S native -B build/native -DBUILD_TESTING=ON
    cmake --build build/native --parallel

These are documentation-derived candidate lanes. Verify target existence and exact command results on the current PR head; do not infer that real rendering or provider execution passed from source checks.

## 9. Maintenance

Maintain one canonical project store and versioned migration path. Every provider call has identity, input/output schema, limits, authorization, idempotency and receipt. A plan, storyboard, mock preview or source-level composition rule never becomes a completed render by wording alone.

## 11. Complete legacy planning-source inventory

The following source paths were present in this repository tree when this master was rebuilt. Their requirements, decisions, lists, acceptance constraints and historical context are integrated in the master sections above. The files remain available as subordinate technical sources and provenance; their original status words are not implementation evidence. When a source changes, reconcile both the affected master requirement and this inventory.

- docs/ARCHITECTURE.md
- docs/ARCHITECTURE_2.md
- docs/MULTIMEDIA_ENGINE_IMPLEMENTATION.md
- docs/NATIVE_PROJECT_STORE_V1.md
- docs/POLYGLOT_FABRIC.md
- docs/PROJECT_ATLAS.md
- docs/REAPER_FIRST_ARCHITECTURE_V1.md
- docs/RELEASE_TRUST.md
- docs/ROADMAP.md
- docs/VISUAL_HELP_ATLAS.md
- docs/architecture/CORE_FUNCTION_ARCHITECTURE.md
- docs/design-system/ivan-vhs-project-profile.v1.json
- docs/engineering/CHANGE_PLAN_IMPLEMENTATION_V1.md
- docs/project-atlas/atlas.json
- docs/roadmap.rpr
