# DIND AI PRODUCTION STUDIO

<p align="center"><strong>REAPER-NATIVE AI ANIMATION / FILM PRODUCTION CONTROL PLANE</strong></p>
<p align="center">[English (US)](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)</p>
<p align="center"><sub>SOVEREIGN EDITION 2027 · AI PRODUCTION ORCHESTRATION</sub></p>

## 1. 🜏 ONTOLOGICAL CONTRACT

DIND is a production-control layer that converts creative intent into typed, reviewable work orders spanning story, shots, characters, keyframes, motion, VFX, sound, delivery and quality control.

## 2. ⚔️ SOVEREIGNTY DECLARATION

DIND orchestrates local or explicitly configured providers; it does not bundle foundation-model weights, cloud credits, or finished media. Real execution depends on separately installed and authorized host adapters, provider workflows, FFmpeg/ComfyUI and media inputs. The control plane can plan without claiming the render occurred.

## 3. 🩸 BLOOD PACT SPEC

- A validated plan is not a rendered frame or finished film.
- Provider execution requires an explicit host adapter and approval.
- Use idempotency keys for remote jobs and preserve dispatch receipts.
- Chunk hand-off must carry the prior final frame into the next segment.
- Mark a job complete only after media, checksums and QC evidence are present.

## 4. 🔮 STAGE Ω ROADMAP

Current: Reaper-native `dind.job.v1` work orders, production planning, prompt-to-video plans and short-anime host workflow. Next: stronger provider capability negotiation, continuity evidence and artifact manifests. Ω: reproducible end-to-end production orchestration with auditable media provenance and human-approved creative decisions.

## 5. ⚙️ BOOTSTRAP CHAIN

The primary entry is `dind_studio.rpr`; prompt-to-video engine is `src/ai_video_v4/dind_main.rpr` (4.1.0), with compatibility entry `src/dind_main.rpr`. Short-anime source bundle is assembled with `python tools/assemble_source_bundle.py --extract`. No standalone self-compiling binary is claimed.

~~~sh
python -m reaper --check dind_studio.rpr
python -m reaper tests/test_dind_studio.rpr
python -m reaper tests/test_dind_imageforge.rpr
python tools/assemble_source_bundle.py --extract
~~~

## 6. 🛡️ THREAT MODEL MATRIX

| Threat surface | Control / response | Limit |
|---|---|---|
| False completion / placeholder media | Keep plan, dispatch, received media and QC as separate states. | `PLAN_READY` does not mean rendered. |
| Duplicate provider job | Idempotency keys, request receipts, polling and reconciliation. | Provider exactly-once semantics are not assumed. |
| Chunk continuity loss | Hand the previous final frame to the next chunk; preserve identity references. | Perceptual continuity still needs review/QC. |
| Unlicensed media/model input | Record prompt/reference provenance and model/provider terms. | No automatic commercial clearance is claimed. |

## 7. 📐 CONFORMANCE VECTORS

Run Reaper checks and acceptance fixtures; for short-anime use dry-run first. A real render additionally requires local ComfyUI workflow, model weights, FFmpeg/ffprobe, mastered audio and explicit `--approve`. No model or finished MP4 is bundled.

~~~sh
python -m reaper --check dind_studio.rpr
python -m reaper tests/test_dind_studio.rpr
python -m reaper tests/test_dind_imageforge.rpr
python tools/assemble_source_bundle.py --extract
~~~

The listed commands validate Reaper source structure and acceptance fixtures. They do not certify a provider render or completed film.

## 8. 🗣️ ERROR DIALECT

Preserve the exact workflow, provider, job ID, approval, dispatch response, artifact path and QC outcome. Distinguish structural Reaper diagnostics from provider errors and media-validation failures.

Preserve job ID, provider, workflow version, idempotency key, dispatch state, artifact location, checksum, and QC evidence. Distinguish planned, submitted, running, completed, failed, cancelled, and host-required states.

## 9. 🧬 ABI / TYPE ALGEBRA

`dind.job.v1` is the production work-order contract. Reaper plans typed inputs/outputs; the Host Adapter dispatches provider jobs and returns artifact/QC evidence. Interfaces cover ComfyUI, Comfy API v2, and asynchronous HTTP adapters. The plan is not the media payload.

## 10. ⏳ TEMPORAL ANCHOR

- Anchor date: **2026-12-28**
- Baseline commit: `4e2ff70babb025ac85ac535585bea6720e18db3ac217daf97f190bcf7b8a148a`
- Git tree object: `fdfe1dceacf9446bdeaa664b7c322bd3d18c9b819137b7fd554b67da0cfe79b8`

Commit and Git tree IDs identify the exact baseline snapshot; they are native Git object IDs, not a fabricated SHA-3 digest.

## 11. 🎭 AESTHETIC ARCHETYPE

Dark Architect / Production Ledger: deep black staging surface, white typography, restrained crimson status, gold approval accents, shot-grid precision, and explicit separation of creative intent from provider state.

## 12. 🔄 ECOSYSTEM SYMBIOSIS

DIND consumes Reaper and ImageForge planning/inference contracts; VentuSample can provide mastered WAV; Noi can review resulting video. Other systems provide only scoped metadata or evidence according to their own contracts.

## 13. 🪦 ANTI-PATTERNS GRAVEYARD

No plan presented as a film. No bundled foundation-model weights. No silent provider dispatch. No auto-approved post-processing. No claiming perceptual continuity from a valid JSON manifest alone. No general content-rights clearance.

## 14. 📜 LICENSE AS COVENANT

No general open-source license grant is currently published for original DIND repository content. The licensing framework is a draft and grants no rights by itself. Obtain a separate written permission/license from the relevant rights holder before copying, modifying, publishing, or redistributing original content. Third-party components retain their own licenses.

## 15. ✍️ AUTHORIAL SIGNATURE

Repository owner / maintainer handle: `Ivan-VHS`. No personal GPG fingerprint is asserted; verify signatures through GitHub metadata.

**Maintainer seal:** Ivan-VHS · DIND · Sovereign Edition 2027

---

<p align="center"><sub>Plan is not render. Dispatch is not delivery. QC is evidence.</sub></p>
