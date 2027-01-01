# DIND — Product Completion Profile (2027)


> **Portfolio baseline:** [Free Toolchain and Product Quality Standard — 2027](https://github.com/Ivan-VHS/Reaper/blob/docs/free-toolchain-standard-2027/docs/FREE_TOOLCHAIN_AND_PRODUCT_QUALITY_2027.md). The shared contract owns default free toolchains, release evidence and common security gates; this profile defines the product-specific implementation.
**Product boundary:** Reaper-native local-first production control plane for video, animation and cinematic work. DIND owns briefs, typed production plans, work orders, dependencies, adapter contracts and QC evidence. A validated plan is not a rendered video or generated asset.

## Approved free stack
- Canonical workflow/policy source: Reaper and its versioned contracts.
- Supporting tools: Python 3.15.3 only where existing runtime minimums allow; preserve the current documented minimum for user workflows.
- Media validation and processing: FFmpeg/FFprobe; use Blender for applicable 3D/render adapters. Both remain external tools discovered and version-checked by the host.
- Optional local image/video generation: ComfyUI and compatible local providers only through explicit host adapters; no hosted key, cloud credit, or bundled model weights in the baseline.
- QA: Reaper checks/conformance fixtures, pytest/Hypothesis for Python adapters, Ruff/Pyright, JSON Schema validators for versioned manifests, FFmpeg probe-based media checks and deterministic fixture renders.

## Release gates
1. Validate every project, scene, shot, asset, keyframe, provider and job manifest against a versioned schema.
2. Reject missing dependencies, dependency cycles, invalid paths, unsupported codecs, oversized inputs and unknown provider capabilities before dispatch.
3. Keep planned, queued, dispatched, received, QC-passed and delivered states distinct; record an artifact digest and provenance for each completed stage.
4. Test adapter timeout, cancellation, retry, duplicate callback, partial output and provider failure; fail closed when execution evidence is missing.
5. Verify that local providers are optional and no remote service is contacted unless a user explicitly configures it.
6. Run representative end-to-end pipelines with small licensed fixtures: brief → shot plan → adapter dispatch → received media → QC → packaged delivery.
7. Validate frame rate, dimensions, duration, audio/video stream metadata, color metadata and output integrity with FFprobe and reproducible reports.
8. Build and launch every shipped UI/CLI entry point from a clean checkout; package dependencies and license notices without claiming external rendering capability that is not installed.

## Acceptance evidence
A production job is complete only when the declared deliverables exist, pass QC, have verified hashes and are stored with their source manifest and tool/provider versions. A generated plan or a successful dispatch request is not a render completion.
