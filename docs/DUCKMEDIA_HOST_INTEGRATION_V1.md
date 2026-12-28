# DuckMedia host integration v1.1

DIND continues to own the edit/production graph. It consumes DuckMedia through a separately installed and permissioned host adapter; no codec source or native library is copied into DIND. The `.rpr` contract validates job intent and completion evidence only.

The adapter must constrain paths to the selected project root, sandbox untrusted media probing/decoding, use an explicit codec allowlist, and return a matching job ID, output asset, SHA-256, engine version, codec/container identifiers and QC evidence. The adapter also reports that strict container validation ran and identifies the monotonic clock epoch used for timed preview/render work.

DuckMedia v0.1.1 rejects RIFF chunks outside declared/file bounds, unsupported Y4M chroma variants and truncated frames, and it rejects backwards audio/video master-clock updates. DIND must keep MP4/MOV/MKV and compressed audio/video codecs unsupported until Duck publishes those modules with conformance tests. This contract does not claim an operational host adapter or completed rendering.
