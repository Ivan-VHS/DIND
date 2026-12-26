# DIND Cinematic AI Upgrade v2

**Role:** high-quality image/video production orchestration. DIND owns shot planning, reference conditioning, temporal/identity validation, VFX/compositing and delivery orchestration; audio generation remains with VentuSample.

## Current baseline

DIND 4.1 already defines prompt-to-storyboard planning, model descriptors and qualified routing, shot/chunk plans, continuity context, host/provider adapters and evidence-based quality gates. It explicitly does not bundle model weights, GPU inference, a renderer, decoder, compositor or encoder. A `PLAN_READY` result is not a generated video. Runtime acceptance has not been claimed in the current documentation.

## Production pipeline

1. **Creative brief:** derive script, beats, shot list, style bible, character bible, location bible, lens/camera language and color script.
2. **Previsualization:** board keyframes and motion intent; lock character identity, costume, props, geography, screen direction and lens.
3. **Reference-conditioned generation:** generate stills and motion references first; route each task to a model qualified for its mode, duration, resolution, reference support and license.
4. **Shot execution:** chunk long shots with overlap, carry last-frame/character-sheet handoffs, pin seeds and record model/provider/parameters for every chunk.
5. **Repair loops:** detect and repair face/identity drift, anatomy errors, extra objects, flicker, geometry warp, camera jitter, lighting mismatch and transition discontinuity.
6. **Finishing:** temporal interpolation, retiming, compositing, mattes/AOVs, color management, ACES/DI, upscale only when evidence supports it, NLE conform and encode.
7. **Master QC:** decode integrity, exact frame count/FPS/resolution, black/duplicate/missing frames, temporal flicker, identity consistency, color metadata, audio sync and artifact review.

## Model router

Model qualification must be evidence-based: supported modes, max duration/resolution, frame rate, reference inputs, aspect ratio, motion class, style conditioning, license and operational availability. Prefer specialist models per task; do not assume one video model is best at storyboard, image generation, motion, interpolation and repair. Require fallbacks and record every router decision.

## Temporal and identity evaluation

A quality report must contain measured metrics and artifact references, not unverified booleans. Use per-character identity embeddings or trusted vision review where available, optical-flow and flicker metrics, scene-geometry checks and shot-to-shot continuity review. Numeric thresholds are task-specific and must be calibrated against a labelled corpus. Failed or unmeasured checks cannot become PASS.

## Host contract

The DIND host is responsible for authenticated provider transport, secret-store access, uploads, polling, cancellation, downloads, media probing, rendering, NLE assembly and encoding. Every action must have explicit user approval, budget, deadline and auditable job ID. Provider output is untrusted until verified locally.

## Release gates

- A test suite proving storyboard and provider contracts.
- Contract tests against each configured real provider/runtime.
- A rendered golden sequence with pinned inputs/models/settings.
- Character consistency, temporal artifact and media-integrity regression reports.
- Verified offline/local fallback and resumable/cancellable jobs.
- A delivery manifest containing source digests, model provenance, color profile, codecs and QC results.

The goal is cinematic production quality, not a prompt demo. No release should imply real inference or finished media without a verified provider/renderer receipt and a QC-passing artifact.