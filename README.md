# DIND AI Production Studio 5.1 — Reaper-native anime/film pipeline

DIND uses **Reaper as its only application/control language**. Reaper owns direction, story/shot structure, character locks, prompts, frame ranges, task ordering, dependencies, approvals and the versioned execution request. The host adapter is deliberately limited to provider transport and media I/O; it does not make creative decisions or maintain a second production plan.

## Production layers

1. Reaper authors the director plan, storyboard, revision-locked character bible and shot direction.
2. Reaper creates keyframe, pose-conditioned motion, sequential video-chunk, consistency, VFX, lighting, grade, sound, encode and mux work orders.
3. src/dind_execution.rpr turns that plan into dind.execution_request.v1 and writes it atomically with Reaper's write_json builtin.
4. host/dind_host.py submits approved image/video tasks to ComfyUI, uploads references and previous-chunk final frames, retrieves media, stitches segments and encodes H.264 MP4 with FFmpeg.
5. The host creates a SHA-256 render receipt and technical QC evidence. Publication is always disabled until review and the remaining production stages are complete.

## Source map

- dind_studio.rpr — stable Reaper entry point, re-exports the studio and execution APIs.
- src/dind_studio.rpr — Reaper production planning and work orders.
- src/dind_execution.rpr — Reaper-only execution-request authoring.
- examples/short-anime/short_anime.rpr — original 8-second, four-shot “The Moon Signal” example; starts with external approvals disabled.
- host/dind_host.py — ComfyUI transport, image upload, chunk handoff, FFmpeg encode, technical QC and receipts.
- contracts/dind.execution-request.v1.schema.json — execution-request contract.
- contracts/dind.render-receipt.v1.schema.json — render receipt contract.
- config/comfyui-bindings.example.json — editable mapping for exported ComfyUI API workflows; example node IDs are placeholders.
- tests/test_dind_studio.rpr — Reaper acceptance fixture.
- tests/test_dind_host.py — host validation, workflow-binding, handoff and safety tests.

## Reaper API

    import "dind_studio.rpr" as dind
    make plan := dind["build_director_production_plan"](request)
    make execution := dind["build_render_execution"](plan, "film_001", approvals)
    make written := dind["write_render_execution"](execution, "output/film_001.execution.json")

The execution manifest is a deterministic queue authored by Reaper. Generation is rejected unless the explicit Reaper approval fields and the host CLI --execute flag are both present.

## Build and run

Python-side host tests (standard library only):

    python -m compileall -q tools tests host
    python -m unittest discover -s tests -v
    python tools/validate.py

With the Reaper runtime installed:

    python -m reaper --check dind_studio.rpr
    python -m reaper tests/test_dind_studio.rpr
    mkdir -p output
    python -m reaper examples/short-anime/short_anime.rpr
    python host/dind_host.py doctor

Then configure your own ComfyUI API-format graphs and node bindings, review the prompt/workflow/model choices, set all four sample approvals to true, regenerate the execution manifest, and explicitly start rendering:

    python host/dind_host.py render output/moon_signal.execution.json --bindings config/comfyui-bindings.json --execute

An optional mastered WAV exported by VentuSample may be muxed with --audio-file /path/to/master.wav. Full setup is documented in host/README.md.

## Repository production mesh

The integration mesh describes nine peer repositories: Reaper (application logic), DAK (Mora host), Pytyliki (host characterization), VentuSample (audio), OPlague (device evidence), Kaskad (computational evidence), Potreby (motion clips), SAM (release gate) and Kungen (academy/docs). Their ownership contracts are preserved. The DIND host currently imports selected evidence and accepts a manually exported VentuSample WAV; other peer-runtime adapters are not all live process-to-process integrations yet. See integrations/repository-mesh.v1.json and the per-peer contracts under integrations/.

## Important execution boundary

A valid Reaper plan is not a rendered film. A real MP4 requires an installed ComfyUI server, compatible image/video workflows, model weights, correct workflow node bindings and FFmpeg. The current host executes image and video jobs and performs the final encode; VFX/CGI, final shot grading, perceptual temporal/identity QC, VentuSample automation and full sound mix are still delegated. A receipt marked MP4_MASTER_ENCODED_QC_REVIEW_REQUIRED proves that an MP4 was encoded and technical probes ran; it is not a creative-quality pass or release approval. Never report a file as complete when provider jobs or QC are missing.
