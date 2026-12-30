# DIND Motion Studio — integration contract

## Product boundary

DIND owns the motion-project schema, local desktop workflow, deterministic timeline evaluation, project validation, render job orchestration and delivery verification. It consumes explicit versioned hand-off contracts and does not import private peer source.

## Pipeline

`.motion.json` project → schema and asset validation → keyframe sampling / supplied-rig QA → Blender background render → 16-bit PNG frame verification → FFmpeg encode → FFprobe verification → render receipt.

The default profile is 7680×4320, 24 FPS, Cycles, 128 samples, 16-bit PNG and HEVC Main 10. This is an output target. It does not promise that an arbitrary GPU or scene can render at that size or deliver photorealistic results.

## Repository ownership

| Owner | Responsibility |
|---|---|
| DIND | project contract, UI, render orchestration, frame QA and output receipt |
| Reaper | language/compiler semantics and bounded `motion_studio` validate/plan app adapter |
| Duck | OS authority, Mora workbench discovery and project-scoped capabilities |
| Blender | scene, mesh, rig, skinning, lighting and actual image rendering |
| FFmpeg / FFprobe | encode and inspect final delivery streams |
| VentuSample | audio generation and mixing; final audio hand-off only |
| Pytyliki / OPlague | read-only machine/GPU/driver evidence |
| Potreby | deterministic fighter motion export contract |
| Kaskad / Kungen | camera calibration and authored movement references |
| SAM | CI evidence and fail-closed release gate |

## Security and failure behavior

External programs run only after an explicit render action, through argument-vector subprocess calls with bounded timeouts. Assets must resolve inside the project folder. No shell execution, driver installation, kernel privilege, network inference or hidden background capture is enabled. Missing frames, wrong dimensions, encoding failure or invalid stream metadata fail the job.

## Quality limitations

Skeletal checks operate on supplied landmark samples and rig metadata. They cannot infer pixel-level anatomy or certify rendered fingers, facial details, cloth, skin or physical correctness. Source mesh, topology, armature, weights, animation, constraints, camera, materials, light and human review remain necessary. The project ships with a functional Blender/FFmpeg orchestration path, not bundled models, assets or a path tracer.

## CI

The repository restores the exact SHA-256-pinned source archive and runs the Python and C11 suites. The CI runner does not perform a full 8K Blender render; target GPU/render qualification must be done on the intended machine and recorded as separate evidence.
