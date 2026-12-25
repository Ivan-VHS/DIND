# DIND — Reaper-native anime short MP4 pipeline

## What this change adds

- Builds on the DIND AI Video Engine 4.1 modules already present under `src/ai_video_v4/`.
- Adds `generation/anime_short_12s.rpr`: a Reaper-owned 12-second, three-shot, 1920×1080 / 24 fps anime production preset.
- Adds one production manifest that joins the DIND 4.1 video planner with the NLE timeline, anime keying passes, compositing plans, per-shot quality gates, VentuSample audio hand-off, MP4 delivery plan and final host QC requirements.
- Adds a Reaper example and smoke test.
- Describes all eight peer repositories through their existing versioned exchange contracts. It does not vendor private peer source or claim unavailable runtime integrations.

The short contains 288 picture frames. Each of its three four-second shots contains 96 frames and is divided by the provider planner into two 48-frame chunks (six chunks total). A single character lock, character-sheet reference URI, location reference URI, screen direction and lighting/color policy are carried through the shots.

## Reaper is the only application-logic language

All creative direction, project validation, shot definitions, prompt construction, timing, dependencies, edit decisions, quality rules and delivery orchestration are in `.rpr` source. GPU inference, native host services, file transfer, media decode, image-sequence rendering, audio DSP and codec execution are external effects invoked only by an explicitly permissioned DIND Host Adapter. There is no second Python/JavaScript/C/C++ application layer in this change.

## Run the Reaper plan

From the DIND repository root, using the canonical Reaper runtime:

```sh
python -m reaper tests/test_dind_ai_video_v4.rpr
python -m reaper tests/anime_short_12s_smoke.rpr
python -m reaper examples/ai_video_v4/anime_short_12s.rpr
```

The Reaper runtime was not present in the source-packaging environment. These tests are supplied but have not been represented as executed or passing here.

## Requirements for an actual MP4

1. Install and qualify a DIND Host Adapter. It must implement the documented dispatch/poll ABI, sandboxed file and media operations, provenance capture, job cancellation and bounded retries. Host permissions must be explicit; DAK/Duck's platform fabric is default-deny and requires authorized capability reservation before GPU, video or filesystem operations.
2. Install a real anime-capable local ComfyUI graph or configure a compatible hosted provider. Export the actual ComfyUI API workflow and bind it to `workflow_payload` in `anime_short_workflow_template()`. The source intentionally contains an empty graph: DIND blocks it instead of pretending to submit inference.
3. Replace the two reference URIs with real, approved character-sheet and location-sheet assets. Upload and hash them through the host before the six shot/chunk jobs are submitted. The URI strings are references to be resolved, not embedded images.
4. Execute the six chunk jobs in dependency order, retrieve provider outputs, assemble the three shots, run identity/anatomy/temporal checks, and apply at most two targeted repairs while preserving originals.
5. Generate the score/foley/ambience pack with VentuSample CINEFORGE. The preset describes an 80 BPM, D-minor, four-bar, eight-family cue at 48 kHz / PCM24 stereo. Four bars at 80 BPM are 12 seconds (576,000 sample frames per channel (two-channel stereo)). CINEFORGE stores the scene text as metadata and uses deterministic procedural synthesis; it is not a neural text-to-audio model. DIND owns picture editing and mux orchestration; VentuSample owns all audio DSP and WAV export.
6. Apply a qualified ACES/OCIO finishing transform, encode H.264 MP4, mux the selected WAV stems, and probe the actual file. Required release evidence includes provider/reference provenance, 288 decoded picture frames, exact 24 fps, 1920×1080 dimensions, decode integrity, temporal/identity/anatomy review, color metadata, 48 kHz audio sync, container probe and SHA-256.

## Production mesh and ownership

| Repository | Production responsibility | DIND hand-off / limit |
|---|---|---|
| Reaper | Sole application-logic language/runtime | Canonical `.rpr` source and deterministic plans |
| DAK / Duck | Platform, process, storage, GPU and device authority | Explicit, default-deny host capabilities; not an inference model |
| Pytyliki | Read-only CPU, memory, ISA and bounded benchmark evidence | `integrations/pytyliki/host-profile.v1.json` (`pytyliki.report.v1` input); profiling only, not an automatic tuner |
| VentuSample | CINEFORGE sample generation, audio DSP, multitrack mixing and WAV export | `cineforge.pack.v1` plus DIND's WAV/stem exchange contract |
| OPlague | Read-only device and driver inventory | `integrations/oplag/device-evidence.v1.json`; snapshot evidence only, no driver mutation or compatibility guarantee |
| Kaskad | Reproducible timebase and render regression evidence | `integrations/kaskad/render-evidence.v1.json`; finite test evidence only, not perceptual image-quality proof |
| Potreby | Deterministic 60 Hz skeletal/vector motion clips | `integrations/potreby/motion-library.v1.json`; source-attributed pose/frame interchange; its fighter rig is not the anime courier's character model or finished PNG animation |
| SAM | Fail-closed CI/release eligibility | `integrations/sam/release-gate.v1.json`; release decision requires actual test, review and artifact evidence; no bypass |
| Kungen | Shot-design curriculum and offline production handbook patterns | `integrations/kungen/studio-academy.v1.json`; learning/documentation content only, no runtime dependency |

The DIND repository contains versioned contracts for these boundaries. They are not live RPC connections: `runtime_connected` remains false until a peer-specific, permissioned adapter is installed and passes its conformance suite. DIND does not copy peer-private source code.

## Honest completion states

- `PLAN_READY`: Reaper validated the project and compiled the video, edit, finishing and hand-off plans.
- `BLOCKED_WORKFLOW_TEMPLATE_REQUIRED`: the real provider workflow graph has not been supplied.
- `NOT_SUBMITTED_HOST_ADAPTER_REQUIRED`: no model inference request has been sent.
- `ENCODER_HOST_REQUIRED`: the H.264 MP4 delivery is planned, not encoded.
- `PASS`: only a host-probed, provenance-bearing, fully decoded output with all required QC evidence may be marked as the final master.

A valid `.rpr` production plan is not a generated MP4. No inference completion, GPU execution, WAV export, codec result or final movie file is claimed by this source package.
