# DIND

DIND is the video and animation studio repository.

## Reaper Prompt-to-Video source

- `DIND_Reaper_PromptVideo_Source_v1.zip` — Reaper `.rpr` source modules and package manifest.
- Package version: 1.0.0.
- Reaper entry point: `src/dind_prompt_video.rpr`.
- Package ID: `dind.prompt-video`.

The modules provide prompt/request validation, shot planning, exposure sheets, continuity locks, provider qualification and selection, adapter envelopes, job-graph planning and delivery profiles.

**Capability boundary:** this is the Reaper orchestration layer. It does not contain neural model weights, API credentials, a live inference executor, a media decoder/compositor or encoder binaries. Actual generation and rendering require explicitly installed and qualified provider/media host adapters. Audio generation remains owned by VentuSample.

The complete handoff bundle with README, integration guide, capability matrix and Reaper smoke workbench is supplied separately in the ChatGPT attachment.
