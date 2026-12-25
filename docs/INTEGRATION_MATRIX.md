# Ecosystem integration matrix

This matrix records relevant source material discovered in the accessible Ivan-VHS repositories. Source links point to the owning projects; DIND stores capability metadata and routing policy rather than copying peer engines.

| Domain | Source | Reusable capability | Evidence / limitation | DIND status |
|---|---|---|---|---|
| Neural | [Reaper Neural Systems](https://github.com/Ivan-VHS/Reaper/blob/main/stdlib/neural_systems.rpr) | Bounded dense MLP inference and bounded training in Reaper reference runtime | No pretrained weights or GPU/AOT parity implied | Catalogued; adapter required |
| Neural | [RVoid runtime](https://github.com/Ivan-VHS/Reaper/tree/main/reaper/rvoid) | Local decoder-only Transformer, tokenizer, generation and checkpoint code | Optional PyTorch dependencies; no pretrained checkpoint in repository | Runtime source available; adapter/checkpoint required |
| Neural | [Pytyliki Neuro Suite](https://github.com/Ivan-VHS/Pytyliki/tree/main/src) | Native C11 model contracts, inference/training, bounded batches and federation checks | No pretrained model artifacts found | Catalogued; native adapter required |
| Neural | [SAM neuro bundle](https://github.com/Ivan-VHS/SAM/tree/main/neuro) | Aggregated neural components, memory/resource-safety code and Kontexa provider adapter | Includes upstream mirrors; do not count mirrors as separate models | Catalogued; provider/ABI adapter required |
| Neural | [DAK neural primitives](https://github.com/Ivan-VHS/DAK/blob/main/docs/DAK_NEURO_RUNTIME_V1.md) | Matrix multiply, softmax, layer norm, attention, convolution and pooling | Host-side bounded primitives only; no loader, model graph runtime or accelerator backend | Catalogued; native adapter required |
| Neural policy | [DAK neural contract](https://github.com/Ivan-VHS/DAK/blob/main/neural-system-contract.v1.json) | 20-profile taxonomy and safe user-space admission vocabulary | Contract marks inference/training/runtime disabled; 20 profiles are not 20 trained models | Policy only |
| Neural provider | [SAM Kontexa](https://github.com/Ivan-VHS/SAM/tree/main/neuro/kontexa) | Structural shielding, semantic chunking and OpenAI-compatible provider interface | No model bundled; endpoint must be explicitly configured | Provider adapter required |
| Neural audio | [VentuSample model contract](https://github.com/Ivan-VHS/VentuSample/tree/main/engines/Ventu.MusicEngine/Model) | ONNX manifest and backend interface with SHA-256, licence and provenance checks | No neural music weights found; current engine is procedural | Contract only |
| Neural/device policy | [OPlague](https://github.com/Ivan-VHS/OPlague) | Read-only device inspection and neural-driver policy concepts | Not a generative neural network or model runtime | Policy reference |
| Audio | [VentuSample Audio Suite](https://github.com/Ivan-VHS/VentuSample/blob/main/docs/AUDIO_SUITE.md) | 66 deterministic offline DSP effects | Processing remains in VentuSample; DIND adapter not linked yet | Catalogued; adapter required |
| Audio | [VentuSample MPC Workbench](https://github.com/Ivan-VHS/VentuSample/blob/main/docs/SAMPLE_INTELLIGENCE_MPC_WORKBENCH.md) | WAV analysis, chop maps, sample sequencing and non-destructive rendering | Diagnostics are advisory; user audition and rights/provenance remain necessary | Catalogued; adapter required |
| Audio | [VentuSample MusicEngine](https://github.com/Ivan-VHS/VentuSample/tree/main/engines/Ventu.MusicEngine) | Procedural composition, DSP synthesis, WAV stems and MIDI export | Not neural generation; current vocal layer is a formant prototype | Catalogued; adapter required |
| Audio | [DAK audio boundary](https://github.com/Ivan-VHS/DAK/blob/main/docs/AUDIO_SUBSYSTEM.md) | PCM device ABI and system audio ownership contract | No concrete HDA/AC'97/USB audio driver was found | Contract / system integration |
| Audio | [Reaper GenreFlow](https://github.com/Ivan-VHS/Reaper) | MIDI/audio request policy and session contracts | Admission/metadata logic, not a replacement for VentuSample DSP | Catalogued |
| Audio | [Kaskad audio research](https://github.com/Ivan-VHS/Kaskad) | Audio mathematics and provenance references | Research and bridge documents, not an audio runtime | Reference only |
| Visual | [Reaper Generative Studios](https://github.com/Ivan-VHS/Reaper/blob/main/applications/generative/workbench.rpr) | Glyphloom, Markforge, Surfacecraft, Diagramica and Kinetica procedural generators | Vector/geometry/material/motion primitives; not a diffusion image model or full GUI suite | Catalogued; adapter required |
| Visual / animation | [Potreby sprite pipeline](https://github.com/Ivan-VHS/Potreby) | Sprite atlas tooling and fighter animation source | Selected atlas manifest marks frame rectangles/timings/hitboxes incomplete and concept-only | Catalogued; adapter and frame metadata required |
| Visual | [DAK graphics](https://github.com/Ivan-VHS/DAK) | Framebuffer/compositor contracts, GPU runtime and image-layout utilities | Native backend and GPU dispatch still require host/device qualification | Catalogued; adapter required |
| Vision | [DAK Kavun](https://github.com/Ivan-VHS/DAK/tree/main/native/kavun) | Privacy-aware reverse-image search planning and candidate validation | Search utility, not image generation; derived-preview upload is permission-gated | Catalogued; adapter required |
| Frames | [SAM frame ABI](https://github.com/Ivan-VHS/SAM/tree/main/Ecosystem.Contracts) | Versioned native frame-input ABI | Input-event ABI, not an image/video renderer | Contract |
| Visual assets | [Kungen](https://github.com/Ivan-VHS/Kungen) | Editorial SVG, diagrams, visual identity and video-cover templates | Design assets; no codec/renderer | Asset references |
| Video | DIND | Timeline and project orchestration target | Current repository has no native codec engine, production renderer, full VFX compositor or AI video model | DIND-owned roadmap |

## Artifact and model-weight audit

The repository tree scan found a single `.onnx` file at `DAK/desktop-native/tests/models/add_float32.onnx`. It is a test model fixture, not a media-generation model. No bundled `.safetensors`, `.gguf`, `.pt`, `.pth`, `.ckpt` or production ONNX image/video/music checkpoints were found in the inspected repositories.

RVoid's runtime source can load a local verified checkpoint, but the checkpoint itself is not included. Pytyliki and Reaper provide bounded executable neural code; neither finding implies a pretrained model catalog.

## Integration rule

DIND should bind to versioned peer contracts/ABIs and explicit host adapters. Keep each domain engine in its owning repository, record source revision and licence/provenance in the adapter manifest, and never expose a capability in the UI as executable until its adapter and acceptance tests pass.


## Direct Reaper module bindings

The CI workflow now sparse-checks out and pins the peer .rpr modules actually consumed by integrations/peer_runtime.rpr:

| Owner | Imported source | Executed checks |
|---|---|---|
| DAK | integrations/reaper/desktop_shell_profile.rpr, DAK/graphics/compositor.rpr | Mora profile, framebuffer geometry and backend preference validation |
| Reaper | reaper/generative/{glyphloom,markforge,surfacecraft,diagramica,kinetica}.rpr | SVG glyph, identicon, pattern, graph and particle-plan generation |
| Pytyliki | reaper/portfolio/processor/01_logical_threads.rpr | Bounded processor-profile validation |
| VentuSample | integrations/reaper/{audio_orchestrator,audio_shell,saas_common}.rpr | Offline audio profile and real-time callback policy |
| OPlague | reaper/portfolio/read_only_guard/37_read_capability_count.rpr | Read-only capability-bound validation |
| Kaskad | reaper/chromatic_harmony.rpr | CASCADE-H 53-model self-test and triadic palette calculation |
| Potreby | reaper/presentation_contracts.rpr | Default visual-profile validation |
| SAM | reaper/portfolio/merge_gate/13_required_approvals.rpr | Required-approval threshold validation |
| Kungen | reaper/portfolio/learning_materials/61_source_count.rpr | Learning-source provenance count validation |

These imports execute Reaper contracts and bounded procedural/vector functions only. They do not turn a policy record into a full native engine. The CI workflow pins peer revisions and checks out only the paths required by the bridge.
