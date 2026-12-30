# Ecosystem integration matrix

This matrix records relevant source material discovered in the accessible Ivan-VHS repositories. Source links point to the owning projects; DIND stores capability metadata and routing policy rather than copying peer engines.

| Repository | What DIND uses | Boundary | DIND status |
|---|---|---|---|
| [DAK](https://github.com/Ivan-VHS/DAK) | Mora app discovery, theme tokens and future Duck video/GPU capability contracts | DAK owns OS, kernel, drivers and platform authority | Mora manifest prepared; host launch not yet connected |
| [Reaper](https://github.com/Ivan-VHS/Reaper) | .rpr automation and pure timeline/render-job calculations through the one canonical Reaper compiler | Reaper owns grammar, semantic core, IR and runtime | Example script supplied; compiler bridge not connected |
| [Noi](https://github.com/Ivan-VHS/Noi) | Offline playback, frame review, look-development, lens profiles and optional scale/temporal-quality planning through the existing Reaper bridge | Noi owns playback/look-development; DIND owns project, timeline and delivery state | Provider bridge source exists and is registered here; runtime adapter remains unconnected |
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | Read-only CPU, memory, ISA and bounded benchmark report | Pytyliki owns processor probing and measurement | Versioned import mapping; no runtime adapter |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | WAV stems and deterministic sound-pack/export provenance | VentuSample alone owns audio DSP and multitrack engine | File-exchange contract; no shared-process bridge |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | Read-only device inventory and device-status evidence | OPlague owns device/driver inspection; DIND cannot mutate drivers | Snapshot mapping; no device operations |
| [Kaskad](https://github.com/Ivan-VHS/Kaskad) | Exact/reproducible computational evidence for timebase and render regression runs | A finite test is evidence for tested inputs, not a proof of overall quality | Evidence envelope mapping |
| [Potreby](https://github.com/Ivan-VHS/Potreby) | Deterministic frame/pose clip interchange and asset validation patterns | Potreby owns its game and fighter data | Motion mapping; no fighter assets copied |
| [SAM](https://github.com/Ivan-VHS/SAM) | Fail-closed CI/release decision policy and auditable gate model | SAM owns merge eligibility and the sole GitHub auto-merge actuator | Policy mapping; no actuator connected |
| [Kungen](https://github.com/Ivan-VHS/Kungen) | Curriculum progression, observable quality checks and offline handbook structure | Only the learning/publishing pattern is reused | Studio Academy content model |

## Artifact and model-weight audit

- repository-mesh.v1.json is the machine-readable inventory.
- mora-app.json is shaped to the current Duck/Mora app manifest.
- reaper/dind_pipeline.rpr uses the documented Reaper reference syntax subset.
- noi/noi-review-bridge.v1.json registers Noi's existing reaper/noi_dind_bridge.rpr source and its bounded planning/quality contract.
- The pytyliki, oplag, kaskad, potreby, ventusample, sam and kungen subfolders define the remaining boundaries.

RVoid's runtime source can load a local verified checkpoint, but the checkpoint itself is not included. Pytyliki and Reaper provide bounded executable neural code; neither finding implies a pretrained model catalog.

No DIND adapter currently calls a peer repository at runtime. The Noi bridge is a registered source contract, not a connected playback, scaling or rendering service. No peer source tree has been vendored. Browser preview does not provide native GPU rendering, ACES/DI, full VFX, audio mixing, tracking, simulation or 8K master export. Each of those capabilities needs an executable adapter, feature-specific tests and target hardware evidence before it can be marked integrated.
