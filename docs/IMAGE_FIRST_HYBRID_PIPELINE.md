# DIND Image-First Hybrid Anime Pipeline v1

This adds an executable, provider-configured host path for the Reaper-authored
Image-First production request. It extends the existing Wan text-to-video
workflow instead of replacing it.

## Pipeline

1. **Identity bible** — create one model sheet per character. The sheet becomes
   the fixed reference for every shot; the previous shot's final frame is never
   promoted into the next character anchor.
2. **Image-first keyframes** — create the first and last frame of every shot,
   plus the authored peak, anticipation and recovery poses.
3. **Hybrid motion** — cinema_video shots use the configured Wan I2V graph.
   handdrawn_keyframes shots use a separate keyframe-animation graph. The
   animation graph may return a video or an ordered image sequence; sequences
   are assembled at the configured animation rate before conforming to the
   project frame rate.
4. **Temporal finishing** — conform dimensions/FPS, optionally run FFmpeg
   deflicker and minterpolate, apply the same configured 3D LUT and shared
   grade/grain/vignette to every shot.
5. **Compositing** — composite explicitly listed RGBA overlay layers per shot.
6. **Sound** — mix supplied VentuSample/dialogue/Foley stems with gain and delay
   metadata. Missing audio is a hard failure; the runner does not synthesize
   silence or fabricate a soundtrack.
7. **Master/QC** — concatenate shots, mux the audio master, encode MP4 H.264 +
   AAC and MP3 320 kbit/s, decode-check both, probe stream metadata, hash
   artifacts and write a run manifest.

## Reaper remains the creative control plane

src/dind_hybrid_anime.rpr defines the canonical project, character bible,
scene/shot prompts, keyframe phases, audio inputs and delivery intent.
src/dind_hybrid_production.rpr compiles that input into
dind.hybrid_production_plan.v1. Version 1 intentionally requires one canonical
character reference per shot; multi-character shots fail validation instead of
silently conditioning only the first character. Extend the host workflow with
additional identity-image inputs before removing that guard. versioned identity locks, four prompt layers,
ImageForge reference/keyframe action envelopes, Wan I2V vs. hand-drawn motion
routes, deterministic seeds, chunk schedules, continuity/anatomy/compositing/QC
contracts, edit timeline and master-delivery intent.

examples/hybrid_anime.rpr is the production entry point. It calls the Reaper
compiler and emits the compiled host request. tools/dind_hybrid_pipeline.py
validates and consumes that Reaper-authored plan. Python is restricted to host
infrastructure: ComfyUI HTTP transport, local file movement, FFmpeg execution,
technical probes and evidence persistence. It does not recreate shot prompts,
choose the motion route or assign generation seeds.

## ComfyUI workflow setup

The host intentionally does not invent model/node combinations. Export four
API-format workflows from the installed ComfyUI instance and place them under
the configured project root:

- workflows/character_model_sheet_api.json — character turnaround/model sheet;
- workflows/keyframe_still_api.json — reference-conditioned still keyframes;
- workflows/wan22_i2v_api.json — Wan 2.2 image-to-video for cinematic shots;
- workflows/keyframe_animation_api.json — keyframe/pose-conditioned animation.

config/hybrid_host.example.json shows the binding map. Replace the example node
IDs and input names with IDs from each actual API export. The runner checks
every configured node and input before submitting any generation job. Prompt
text, negative prompts, per-image seeds, shot routes and stage order come from
the Reaper-generated production plan; Python does not author substitute prompts. The
character-sheet and keyframe workflows must return image outputs. The motion
workflows may return MP4/MOV/WebM/GIF or an ordered image sequence. The
keyframe-animation graph must consume first and last keyframes; use a workflow
that really supports those conditioning inputs.

Keep the project root and model files local to the runner. Copy the example
config to /etc/dind/hybrid.local.json and set project_root to the absolute path
/var/lib/dind/projects/hybrid-anime. Never commit private ComfyUI API exports,
model weights, tokens, or local project media.

Required local assets:

    /var/lib/dind/projects/hybrid-anime/workflows/...
    /var/lib/dind/projects/hybrid-anime/audio/short_anime_premix.wav

If using multiple stems, change audio.tracks in the Reaper request. Each track
accepts path, gain and delay_ms.

## Local validation and render

Install the pinned Reaper runtime and ensure ComfyUI, FFmpeg and ffprobe are on
the runner PATH. Then:

    python -m reaper --check examples/hybrid_anime.rpr
    python -m reaper examples/hybrid_anime.rpr > hybrid_request.json
    python tools/dind_hybrid_pipeline.py --manifest hybrid_request.json --config /etc/dind/hybrid.local.json --dry-run

Review the dry-run output. It validates the Reaper-compiled production plan,
identity jobs, every prompt/seed/shot route, all workflow paths,
configured node/input bindings, media paths and local binaries without
submitting inference.

Only after the operator approves model choice, GPU usage, generated references
and the cost of the run:

    python tools/dind_hybrid_pipeline.py --manifest hybrid_request.json --config /etc/dind/hybrid.local.json --approve

Outputs are written under:

    <project_root>/runs/<run-id>/identity/
    <project_root>/runs/<run-id>/shots/
    <project_root>/runs/<run-id>/audio/
    <project_root>/runs/<run-id>/deliveries/hybrid_anime.mp4
    <project_root>/runs/<run-id>/deliveries/hybrid_anime.mp3
    <project_root>/runs/<run-id>/deliveries/run_manifest.json

## GitHub Actions

.github/workflows/render-hybrid-anime.yml is a manually dispatched,
self-hosted Linux GPU workflow. Dry-run is the default. The approve_generation
input must be explicitly enabled before local GPU inference starts. The runner
needs the gpu label, the Reaper runtime, ComfyUI/model workflows, the host
config and the VentuSample audio master. GitHub-hosted ephemeral runners cannot
see private local model weights or the local ComfyUI service.

## Honest quality boundary

The pipeline provides deterministic project/shot seeds, stable reference
handoff, technical media QC, shared finishing filters, optional LUT application,
composite overlays, audio mixing, hashes and provenance. These are not the
same as a perceptual guarantee. A vision-QC model or human picture review is
still required to certify face identity, anatomy, costume continuity, acting,
lip-sync and flicker. The FFmpeg grade is a configurable finishing pass; it is
not advertised as full ACES/OCIO mastering. Configure the correct provider
workflow/model and review actual outputs before publication.
