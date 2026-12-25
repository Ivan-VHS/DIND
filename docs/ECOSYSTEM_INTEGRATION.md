# DIND — full GitHub ecosystem integration

## Scope checked

The linked GitHub installation returned nine active peer repositories in the Ivan-VHS account: DAK, Reaper, Pytyliki, VentuSample, OPlague, Kaskad, Potreby, SAM and Kungen. DIND is the target product repository. Older remembered repository names that were not returned by the linked installation are explicitly marked as uninspected in integrations/ecosystem/capability-mesh.v1.json; they are not treated as code already integrated.

## How each project contributes

| Repository | Capability brought into DIND | Integration boundary |
|---|---|---|
| DAK / Duck | Mora desktop discovery, visual system, graphics/render-graph contracts, audio/video system contracts and neural host primitives | DIND is a user-space app; it cannot own kernel policy, drivers or privileged operations |
| Reaper | Canonical .rpr application source, compiler/runtime, AI/GPU contracts and procedural studios Glyphloom, Markforge, Surfacecraft, Diagramica and Kinetica | Reaper remains the only language/compiler owner; peer modules need explicit module-host binding |
| Pytyliki | Neuro Suite, CPU/ISA profiles, bounded benchmarks and processor evidence | Read-only reports and native ABI adapters; never silently tune the host |
| VentuSample | 66-effect offline DSP, procedural MusicEngine, sample intelligence/MPC workbench, multitrack audio and CINEFORGE stems | VentuSample remains the sole audio/DSP/mixing/export owner |
| OPlague | Device inventory, driver package inspection and read-only device evidence | No DIND driver installation or privileged host mutation |
| Kaskad | CASCADE-H OKLCh chromatic harmony, computational evidence envelopes and reproducible numerical records | Model-relative palette scores remain distinct from subjective visual quality or scientific proof |
| Potreby | Deterministic skeletal motion profiles, frame clip catalogue, sprite-atlas validation and impact-to-audio events | Skeletal frame tracks must not be misrepresented as completed raster sprite sheets |
| SAM | Safe auto-merge policy, neural source provenance, native frame-input ABI and release receipts | SAM owns merge eligibility and is the sole GitHub auto-merge actuator; branch protection is never bypassed |
| Kungen | Editorial SVG/visual atlas assets, curriculum progression and offline handbook structure | Import assets/content with provenance; reuse the educational structure, not unrelated karate-domain material |

## Runtime policy

The capability maps under integrations/neural, integrations/audio, integrations/visual and integrations/video retain source paths, evidence notes and maturity labels. dind_ecosystem_hub.rpr is the single admission layer across the nine peer repositories.

Every external operation is denied or blocked until all of these are true:

1. The repository and capability are declared in the inspected inventory.
2. A trusted host adapter is actually bound.
3. The source artifact, immutable revision/hash and provenance are verified.
4. The user explicitly approves the operation.
5. External transfer is not attempted under a local-only request.

A preflight result of ELIGIBLE_NOT_EXECUTED is not a completed import, render, inference, audio mix, driver change or GitHub merge. The peer runtime must return its own result receipt before DIND may mark an operation completed.

## DIND commands

- ecosystem — print all nine peer owners, domains, capabilities and adapter states.
- ecosystem-check — validate the inventory and report the default blocked state.
- media-hub — show current neural/audio/visual/animation/video route outcomes with all peer adapters unbound.

## Important limitations

No learned image/video/audio model checkpoint was found in the inspected repositories. Reaper RVoid has optional local runtime source but no pretrained checkpoint. VentuSample's neural audio interface is a contract, not a loaded model; its documented procedural audio engines and offline DSP remain usable through a future adapter. DAK has graphics and neural primitives but not a production-ready GPU video renderer. DIND therefore does not advertise universal prompt-to-movie generation, production path tracing, ACES/DI mastering or full video encoding as already available merely because the contracts are present.

See integrations/ecosystem/capability-mesh.v1.json for the machine-readable inventory and integrations/video/pipeline-map.v1.json for the render-stage gates.
