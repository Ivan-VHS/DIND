# DIND integration

DIND remains the creative video-editing and production control plane. Its permissioned DuckMedia host adapter performs actual media I/O: safe probe/import, demux/decode for preview/frame extraction, encode/mux for approved delivery and playback scheduling for timeline preview.

The declared minimum engine is DuckMedia 0.1.1. That version validates RIFF/container boundaries, rejects unsupported Y4M chroma and truncated frame data, and protects the shared clock from backwards timestamps. DIND requests remain plans until the host returns an output asset, SHA-256, engine version, codec/container identity and validation evidence, including strict-container validation and a monotonic clock epoch.

Paths stay inside the selected project root. Credentials never belong in `.rpr` files. The current engine handles PCM WAVE and Y4M/YUV420P only; other codecs/containers must remain unsupported until implemented and qualified.
