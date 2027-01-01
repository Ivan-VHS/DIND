# DIND — Portfolio Roadmap 2027

**Task:** 2027-01-01-portfolio-roadmap-auto-realization
**Role:** Reaper-native video, animation and cinematic production planning.

## Baseline
DIND converts briefs into project/scene/storyboard/shot structures and typed production jobs. A validated job graph is a plan; it does not mean a media provider has rendered a file.

## Stages
1. **P0 — Brief and project manifest.** Normalize brief, deliverables, aspect ratios, frame rates, target platform, rights and approval state. Gate: schema validation and missing-brief-field failures.
2. **P1 — Dependency graph.** Model sequences, scenes, shots, characters, animation, camera, compositing, render profiles and delivery dependencies. Gate: cycle detection and deterministic topological order.
3. **P2 — Typed media jobs.** Define versioned input/output manifests, frame ranges, color space, codec, dimensions and provider identity. Gate: producer/consumer schema conformance.
4. **P3 — Authorized execution.** Dispatch only approved bounded jobs to configured local/external providers; track cancellation, retries and resource limits. Gate: no dispatch without authorization and idempotency key.
5. **P4 — Render QC.** Verify output existence, duration, frame count, hashes, profile and technical quality. Gate: receipt tied to provider, settings and output digest.
6. **P5 — Delivery.** Package media, project files, rights/provenance and review notes. Gate: reproducible inventory and final human sign-off.

## First slice
Validate the studio and project entry points; build a sample dependency graph; add negative fixtures for cycles and missing media; distinguish planned jobs from rendered outputs.

## Cross-repository boundaries
Reaper owns creative policy and typed planning. VentuSample owns audio creation and render output. Noi owns offline media review. Builder-UPT supplies reproducible toolchain/package workflows.

## Completion
A plan, storyboard or synthetic preview is never presented as a completed render. Only verified provider output with a delivery receipt counts.