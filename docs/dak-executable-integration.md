# DAK executable integration — DIND

**Role:** `typed-production-job-validator`  
**Target:** `wasm32-wasip1` · **ABI:** `dak-wasi-v1`

## Worker contract

- Input: Project, scene, shot and job identifiers
- Input: Dependency graph plus approved production profile
- Output: Portable job validation worker
- Output: Job receipt and structured diagnostics

## Runtime boundary

- Keep the worker deterministic and limit it to the declared job data.
- Open only explicit host-preopened input/output directories.
- Do not grant networking or direct media-device access to the module.
- Verify the DAKEXE envelope and payload digest before dispatch.

The shared format is implemented in [DAK/formats/dak-exec](https://github.com/Ivan-VHS/DAK/tree/main/formats/dak-exec). This project profile defines the integration target; its WASI worker remains a planned follow-on implementation.
