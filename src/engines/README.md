# DIND Reaper Rendering & Finishing Engines

Canonical .rpr source bundle for DIND's rendering and finishing departments.

## Included engines

- src/engines/foundation.rpr — 3D vector math, deterministic PRNG and bounded list helpers.
- src/engines/path_tracing.rpr — analytic ray/sphere intersection, deterministic multi-bounce reference path tracing, basic sky and RGB frame assembly up to 64×64.
- src/engines/simulation.rpr — particles, Verlet/PBD cloth, bounded SPH fluid stepping, Voronoi fracture seeds, blast impulse and rigid shard motion.
- src/engines/color.rpr — ACEScg/AP1 to/from linear Rec.2020 matrices, scene-linear grade controls, SMPTE ST 2084 PQ encode/decode and HDR10 metadata validation.
- src/engines/delivery.rpr — OpenEXR half/float, DPX 10/16-bit, ProRes 4444 XQ and 2K/4K flat DCP delivery profiles, preflight and master manifest.
- src/engines/optics.rpr — Helios-44-2 58mm f/2 and Industar-61 L/Z 50mm f/2.8 starter profiles, radial warp, swirl approximation, vignetting and calibration contracts.
- src/engines/studio.rpr — capability report, self-test entrypoint and explicit DIND host-provider requirements.
- src/engines/host_dispatch.rpr — explicit dispatch and polling through DIND's optional trusted native host bridge.
- tests/dind_rendering_conformance.rpr — conformance entrypoint.

## Host integration

Load studio.rpr as the engine entrypoint. Bind the declared native providers in the DIND host. When the application needs to submit a render job, open the existing DIND bridge explicitly with the approved host adapter, serialize a validated job manifest, then call host_dispatch.rpr. The bridge is never auto-loaded and should only run with the Reaper native-FFI permission enabled and a trusted adapter configured.

## Important implementation boundary

This is an executable Reaper reference slice; it is not a claim that DIND now contains a certified production GPU renderer or complete cinema mastering pipeline.

| Area | Implemented in Reaper | Still requires a native DIND provider |
|---|---|---|
| 3D / CGI | Analytic spheres, bounded reference path tracing | Triangle meshes, BVH, texture/material system, MIS, denoising, motion blur, GPU kernels, AOV and EXR writing |
| Simulations | Particle integration, PBD cloth, bounded SPH, fracture seed plans and shard motion | Production solvers, mesh cutting/tetrahedral fracture, collision acceleration, GPU solve and persistent caches |
| ACES / HDR / DI | ACEScg/Rec.2020 linear matrices, exposure/contrast/saturation controls, ST 2084 PQ and HDR10 metadata checks | Pinned OpenColorIO ACES config, full ACES RRT/ODT/display rendering, HLG, 3D LUT execution and calibrated monitoring |
| Cinema delivery | EXR/DPX/ProRes/DCP profiles, preflight and manifest | Actual EXR/DPX/ProRes/JPEG2000 encoders, PCM writer, DCP packaging and mastering QC |
| Vintage optics | Helios/Industar starting profiles, radial warp, swirl approximation and vignette | Per-lens metrology, PSF/MTF, chromatic aberration and physically based depth-of-field rendering |

READY_FOR_HOST is a dispatch plan, not an encoded file. Helios/Industar parameters are art-directed starting points, not factory measurements of a particular lens copy.

## Runtime verification

The Reaper reference CLI was not installed in the authoring environment. The source tree and relative-import references were checked statically, but execution by the Reaper runtime and native host providers remains to be run in CI.
