# DIND Cinema Production Engine v1

## Purpose

The Cinema Engine is the Reaper-native application control plane for frame-based animation and movie production. It composes the existing DIND AI Video, ImageForge, timeline, NLE, compositing and temporal-QC modules into one deterministic production manifest.

Reaper owns application logic, project decisions, validation, timeline construction, provider routing and work-order dependencies. A permissioned host owns actual model inference, GPU execution, media transfer, compositing, codecs and file I/O.

## Pipeline

1. Project and sequence validation.
2. Frame-accurate timeline compilation using zero-based, half-open frame ranges.
3. Exposure-sheet creation (on_ones, on_twos, on_threes, on_fours).
4. Approved keyframe image work orders, tied to character locks and reference assets.
5. Chunked frame-sequence generation. Every chunk carries its frame range, seed, keyframe dependencies and continuity dependency on the preceding chunk.
6. Per-shot chunk assembly and temporal QC for identity, anatomy, flicker, motion, camera, style and environment.
7. VFX graph rendering with declared AOVs and pass-through behavior when no effects are assigned.
8. ACES/OCIO color transformation with provenance and highlight preservation.
9. Timeline-ordered sequence assembly.
10. Master encoding using the existing `render.timeline_master` host operation.
11. Master validation using `render.validate_master`, including decode, frame count, dropped/black frames, color metadata and checksum. This cinema sequence is video-only; audio mux is deliberately left disabled.

## Provider profile

A project must declare its output location relative to the DIND project root. The current video master path supports the host-approved integer frame rates 12, 15, 24, 25, 30, 48, 50 and 60 fps, with dimensions up to 8192 by 8192:

~~~rpr
{
    "project_id": "anime-short-001",
    "output_path": "deliveries/anime-short-001.mp4",
    "fps": 24,
    "width": 1920,
    "height": 1080,
    "color_space": "ACEScg"
}
~~~

A provider profile is a Reaper data object with these fields:

~~~rpr
{
    "provider_id": "provider.local-or-remote",
    "state": "qualified",
    "transport": "local",
    "credential_ref": "keychain://provider/credential",
    "max_frames_per_job": 24,
    "capabilities": [
        "host.preflight",
        "animation.keyframe_generation",
        "animation.frame_generation",
        "video.sequence_assembly",
        "video.temporal_analysis",
        "video.temporal_repair",
        "compositing.graph",
        "vfx.render_graph",
        "color.aces_transform",
        "render.timeline",
        "render.master_qc"
    ]
}
~~~

Use one provider profile per independently hosted service when appropriate. credential_ref is a vault/keychain handle; raw API keys and tokens must never be stored in a project, timeline, source file or work order.

A provider is routable only when its profile is marked qualified and declares the requested capability. The engine maps the project style alias `anime` to the host's `anime_cinematic` profile; other host-supported style IDs pass through for preflight validation. Missing providers produce blocked work orders rather than synthetic success.

## Public API

Import cinema/engine.rpr or call the facade exposed by src/dind_main.rpr.

~~~rpr
import "cinema/engine.rpr" as cinema

make plan := cinema.cinema_compile_sequence(
    project,
    "sequence-main",
    shots,
    providers,
    approval_ref,
    "h264",
    24
)

assert(plan[0] == "PLAN_READY", "production plan must validate")
~~~

The result uses dind.cinema-production.v1 and contains the timeline, stage catalogue, provider capability requirements, host preflight, per-frame/keyframe/chunk/QC/VFX/ACES work orders, shot and sequence assembly, master encode and master-QC jobs, dependencies, idempotency keys, approval references and delivery profile.

## Execution and safety boundary

PLAN_READY means that Reaper compiled a valid work graph. It does not mean that an AI model ran or that an MP4 exists.

Every generation, QC, compositing and delivery job remains pending a permissioned DIND Host Adapter. The host must resolve the provider ID, validate the workflow and endpoint, fetch credentials from the host secret store, check user approval, submit with the idempotency key, poll/cancel/retry jobs, persist outputs and return media receipts.

A shot is publishable only after:
- the host reports a completed job;
- frame count, frame rate, dimensions and decode checks pass;
- an artifact URI and 64-character SHA-256 receipt are present;
- the temporal-QC report passes the DIND thresholds.

A master is publishable only after the host returns a completed media artifact, frame/geometry/decode checks pass, a SHA-256 receipt is present, and a matching dind.master_qc_report.v1 confirms checksum, color metadata and decode integrity. The Reaper API exposes this as cinema_validate_master_acceptance. A failed temporal report can be passed to cinema_plan_temporal_repair to compile a targeted video.temporal_repair work order. The planner caps the repair budget at two rounds, depends on both the original source and QC report, and preserves source assets. Pass the result to cinema_extend_with_temporal_repair to add the approved job to the existing plan and include video.temporal_repair in the host capability requirements; duplicate repair jobs are rejected. No automatic publish follows a review or reject state.

## Verification

Run from the DIND root with the Reaper reference runtime installed:

~~~sh
python -m reaper --check cinema/engine.rpr
python -m reaper tests/test_cinema_engine.rpr
python -m reaper examples/cinema_sequence.rpr
~~~

The acceptance fixture uses a local test provider profile to verify routing and graph construction. It does not invoke a real model or host renderer. Production readiness additionally requires qualified provider adapters, model weights or credentials, GPU/CPU workers, a media compositor, an encoder and a trusted evidence-return path.
