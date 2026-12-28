# DuckMedia host integration v1

DIND continues to own the edit/production graph. It consumes DuckMedia through a separately installed and permissioned host adapter; no codec source or native library is copied into DIND. The .rpr contract validates job intent and completion evidence only.

The host must constrain all paths to the selected project root, sandbox untrusted media probing/decoding, use an explicit codec allowlist, avoid loading arbitrary modules from metadata, and return a matching job ID, output asset, SHA-256, engine version, codec/container identifiers and QC evidence.

The delivered DuckMedia baseline supports WAVE PCM and Y4M/YUV420P only. The adapter must fail closed for MP4/MOV/MKV and compressed audio/video codecs until Duck publishes those modules with format conformance tests. This repository does not claim a live host adapter or completed rendering merely because the contract exists.
