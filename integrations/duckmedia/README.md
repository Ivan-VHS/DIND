# DIND integration

DIND remains the creative video-editing and production control plane. The DuckMedia host adapter is responsible for actual byte processing: secure probe/import, demux/decode for preview and frame extraction, encode/mux for approved delivery, and playback scheduling for timeline preview.

DIND source code builds and validates deterministic jobs. A job is not a completed media artifact until the permissioned adapter returns an output asset, SHA-256, engine version, codec/container identity and validation evidence. Paths must remain under the selected project root. Credentials are not stored in .rpr files.

The current DuckMedia baseline can natively process PCM WAVE and Y4M/YUV420P only. DIND must report all other codecs/containers as unsupported until the corresponding DuckMedia codec module is delivered and tested.
