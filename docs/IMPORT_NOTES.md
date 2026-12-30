# Imported archive review

Reviewed inputs: DIND_pure_rpr_v2_66MB.zip and DIND_rpr_studio_66MB.zip.

## Portable intent rewritten in Reaper source

The source intent has been retained as canonical Reaper modules: project and render configuration; frame-by-frame key poses; genga/douga, cleanup and paint exposure roles; camera-rig descriptors and deterministic camera-path interpolation; Helios/Industar optical-profile metadata; numeric joint-range guardrails; compositing-layer metadata; deterministic constant-gravity 2D point-particle kinematics; editorial audio-track metadata; and a production pipeline manifest with honest capability states.

## Inputs not imported verbatim

The 66 MiB dind_animation_video_anime_v2.rpr input is not valid canonical Reaper source. Its opening constructs (module, config, tool, named-argument pseudo-calls) and anim_frame_lut statement are not syntax used by the current Reaper language reference. The file also ends with an incomplete anim_ token.

The file has 512,651 lines, including 512,610 anim_frame_lut records. Those records contain 7,768 distinct complete rows; most rows repeat many times. They are opaque symbolic constants, not decoded image pixels, color transforms, keyframe curves or a specified LUT format. Retaining the repeated 66 MiB table would add bulk without a usable rendering capability.

The second archive's 69,206,016-byte dind_lut_lut_bank.bin has no recognizable image/LUT header or documented encoding in the archive. Its bytes are high-entropy opaque data. It is not copied into DIND as a working LUT.

The supplied dind_studio.rpr uses pseudo-language constructs such as pipeline and stage, and optics_profiles.rpr uses preset declarations. Their supported intent was converted to ordinary Reaper craft functions and lists.

## Fidelity boundary

A preset catalog is not a lens shader. A rig-limit check is not image-based anatomy verification. A compositing stack is not a pixel compositor. A point-particle equation is not a cloth/fluid solver. A render profile is not a renderer or encoder. These limits are reflected in src/dind/pipeline.rpr and docs/PRODUCTION_GATES.md.
