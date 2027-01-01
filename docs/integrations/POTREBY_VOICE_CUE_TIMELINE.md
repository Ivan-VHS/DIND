# Potreby voice-cue timeline handoff

DIND can consume a voice manifest as an editorial cue list for a review timeline. The integration is a planning/export contract; it does not make DIND the game's runtime audio provider.

## Mapping

- Preserve source recording ID and source in/out offsets for provenance.
- Keep rendered low/high versions grouped under one phrase ID.
- Carry the originating combat cue kind separately from the asset filename.
- Preserve the sequence order from the application event log.
- Use the same timeline position for the paired pitch variants; do not place them on two simultaneous tracks unless the editor is intentionally auditioning alternatives.
- Mark channel layout as dual mono and disable automatic stereo widening for this bank.

The current voice manifest has 67 phrase IDs, each with low and high renditions, from six source recordings. The generic clip names do not claim a semantic transcription; cue labels should only be attached after editorial review.
