# DIND

DIND is the video and animation studio repository.

## Reaper Prompt-to-Video package

The first Reaper-native Prompt-to-Video orchestration package is available in:

- `DIND_Reaper_PromptVideo_v1.zip` — source package archive.
- Package version: 1.0.0.
- Reaper entry point inside the archive: `src/dind_prompt_video.rpr`.
- Source manifest: `DIND_Reaper_PromptVideo_v1/manifest.v1.json`.

The package covers prompt validation and conditioning, shot planning, exposure sheets, continuity metadata, provider qualification and matching, adapter request/response contracts, bounded job graphs, and delivery profiles.

**Capability boundary:** this is the Reaper orchestration layer. It does not include model weights, provider credentials, a live model executor, a media decoder/compositor, or encoder binaries. Actual generation and rendering require explicitly installed and qualified provider/media host adapters. Audio generation remains owned by VentuSample.

See the archive's `README.md`, `INTEGRATION.md` and `CAPABILITIES.md` for exact integration contracts and limitations.
