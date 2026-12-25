# DIND peer runtime bridge

## Purpose

The DIND Reaper application consumes the public Reaper modules of the nine peer repositories through one explicit bridge: `integrations/peer_runtime.rpr`. The implementation source remains in each owning repository. DIND stores only adapter policy, test fixtures and versioned integration metadata.

## Run the integrated smoke test

From a workspace containing the pinned sibling checkouts:

~~~sh
python -m reaper --check integrations/peer_runtime.rpr
python -m reaper --check tests/dind_peer_runtime.rpr
python -m reaper tests/dind_peer_runtime.rpr
~~~

Or open DIND and run:

~~~text
peer-smoke
~~~

The smoke test checks:

- Duck/Mora desktop-shell profile plus DAK framebuffer geometry and backend preference.
- Reaper Glyphloom SVG output, Markforge identicon, Surfacecraft pattern, Diagramica graph and Kinetica particle-plan output.
- Pytyliki processor-profile bounds.
- VentuSample audio-profile and real-time callback admission.
- OPlague read-only capability bounds.
- Kaskad CASCADE-H numerical self-test and triadic palette.
- Potreby presentation profile.
- SAM required-approval threshold.
- Kungen learning-source provenance count.

## Pinned peer source revisions

CI uses sparse checkouts at these exact revisions. Updating a pin is an integration change and must be accompanied by the peer conformance run.

| Repository | Revision | Imported paths |
|---|---|---|
| DAK | `991ec838ca5ab9e8f699092a4440190ea3f7bef4` | Mora shell profile; graphics compositor contracts |
| Reaper | `f19b0b267caee97ea3704f104cefd89ba66979a9` | Glyphloom, Markforge, Surfacecraft, Diagramica, Kinetica |
| Pytyliki | `7c27676428a984ddb0f0e926e12d020eb348f827` | Processor logical-thread contract |
| VentuSample | `e9eb52fde1b4eea283aebe00f5d7967a3ff9ab02` | Audio orchestrator, audio shell, common contract |
| OPlague | `f3b173dffc2a2fa8d366c42b57e35d6f3175f516` | Read-only capability guard |
| Kaskad | `7d77e0dae39070d4c41c2ee13a484ec894eec1e8` | CASCADE-H chromatic harmony engine |
| Potreby | `b9e26d165d775fd6a1c8dc3f680f7eefdb483747505a30fdd516c89e3bb483eb` | Presentation / visual-profile contracts |
| SAM | `dffed03c6702ab5ff0c94fcff7f1e59fb3f80b33d0538aaa480758a881966522` | Required-approval merge-gate contract |
| Kungen | `3ef912e88976dcc36210b3f1d13e980c05764cee9d236d561f77b8e2bbaaa287` | Learning-material source-count contract |

## Integration semantics

A passing peer smoke test proves only that the pinned Reaper modules can be imported and that the exercised bounded contracts return the expected results. It does not prove:

- DAK has a working Vulkan/OpenGL production renderer on the current host.
- VentuSample has rendered or mixed a soundtrack in this DIND process.
- Pytyliki has benchmarked this workstation during the current run.
- OPlague has changed a device or installed a driver.
- Kaskad's colour model guarantees universal perceptual preference.
- Potreby's skeletal pose tracks are complete hand-painted raster animation sheets.
- SAM has merged a pull request.
- Kungen's karate curriculum is part of DIND's film-school content.
- Any learned video/image/audio checkpoint is available.

The bridge makes policy and procedural functionality reusable without transferring domain ownership. Native rendering, actual offline DSP dispatch, GPU resource management, checkpoint loading, media decoding/encoding, frame-input delivery, and provider execution still need their own trusted host adapters and end-to-end tests.

## Security and authority

All imports are source-pinned in CI. No secrets, credentials, model weights or external media are downloaded by the bridge. The bridge exposes no driver mutation, firmware write, automatic merge, remote inference or arbitrary shell dispatch. A future operation adapter must verify the artifact hash/provenance, resource bounds and explicit user approval before executing.
