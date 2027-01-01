# DIND — Sovereign Roadmap 2027.1

**Локальный срез единого портфельного плана; не самостоятельная дорожная карта.**  
Канонический источник: [Reaper / SOVEREIGN-ROADMAP.md](https://github.com/Ivan-VHS/Reaper/blob/main/SOVEREIGN-ROADMAP.md)  
Машинный реестр: [sovereign-roadmap.v1.json](https://github.com/Ivan-VHS/Reaper/blob/main/sovereign-roadmap.v1.json)  
Локальная привязка: [sovereign-roadmap.binding.v1.json](sovereign-roadmap.binding.v1.json)  
Репозиторий: Ivan-VHS/DIND · SHA источника `c34b5f187a8f27f731089bf490698934e52e8b80`

## Роль и границы

**Reaper-native video and animation production workflow**  
Creative brief, project, scene, storyboard, shot, typed production jobs, rendering and QC.

- Use typed job manifests and explicit dependencies/outputs.
- External render/provider execution requires host authorization, budgets and QC evidence.
- Do not fork VentuSample audio-production modules.
- Keep media asset provenance, cancellation and render recovery observable.

## Единый порядок фаз

S0 — инвентаризация → S1 — Reaper semantics/toolchain → S2 — безопасная автоматизация и SVG quality gate → S3 — OS/hardware evidence → S4 — research/workbenches → S5 — game engine/game → S6 — releases/independent verification.

## Задачи владельца

### DIND-001 — Freeze brief, project, scene, shot and production-job contracts
**Фаза:** S4 · **Статус:** planned · **Риск:** medium  
**Зависимости:** нет  
**Приёмка:** validated schema and dependency-cycle rejection

### DIND-002 — Implement storyboard/timeline and asset-provenance workbench
**Фаза:** S4 · **Статус:** planned · **Риск:** medium  
**Зависимости:** DIND-001  
**Приёмка:** project round-trip, ordering and bounded asset-import tests

### DIND-003 — Integrate render providers with explicit authorization and QC receipts
**Фаза:** S4 · **Статус:** planned · **Риск:** medium  
**Зависимости:** DIND-001, BUPT-003  
**Приёмка:** provider timeouts, resource caps, output hashes and QC evidence

### DIND-004 — Package production studio and reproducible export pipeline
**Фаза:** S6 · **Статус:** planned · **Риск:** medium  
**Зависимости:** DIND-002, DIND-003  
**Приёмка:** clean environment and media fixture release report

### DIND-005 — Qualify media ingest, decoding and frame-accurate playback backends
**Фаза:** S4 · **Статус:** planned · **Риск:** medium  
**Зависимости:** DIND-001, DIND-002  
**Приёмка:** supported media formats and decoders are named; malformed/truncated media fails safely; proxy and playback state are bounded; timebase/frame stepping, seek and project reopen are verified on declared targets; contract-only viewers are not claimed as a working playback backend

### DIND-006 — Implement compositing graph, frame evaluator and final render pipeline
**Фаза:** S4 · **Статус:** planned · **Риск:** medium  
**Зависимости:** DIND-002, DIND-005  
**Приёмка:** node graph rejects cycles and invalid types; deterministic CPU reference output exists before optional GPU acceleration; frame scheduling, cancellation, memory budgets, color management and encoders are tested; GPU support is reported only for tested devices

### DIND-007 — Implement credential-safe AI provider dispatch and production job receipts
**Фаза:** S4 · **Статус:** planned · **Риск:** medium  
**Зависимости:** DIND-001, DIND-003  
**Приёмка:** provider credentials never enter project files/logs; dispatch, polling, retry and download use bounded timeouts and output caps; artifacts carry hashes and provenance; cancellation and provider failure are recoverable

### DIND-008 — Integrate VentuSample audio deliverables by versioned contract without local DSP
**Фаза:** S4 · **Статус:** planned · **Риск:** medium  
**Зависимости:** DIND-001, VS-001, VS-002  
**Приёмка:** DIND consumes only approved VentuSample exports, stems, track metadata and render receipts; no local audio-production or DSP engine is added; sync and frame-rate mapping are verified; missing/mismatched audio assets fail visibly

## Глобальное правило SVG

Каждый SVG во всех репозиториях должен быть не менее 209920 байт (205 × 1024). Файл остаётся валидным, визуальный результат и доступность сохраняются; увеличивать размер бессмысленным padding запрещено. Проверку и критерии ведёт RPR-014 в каноническом реестре.

## Завершение

verified требует реализации на точном commit, свежих обязательных checks и artifact/test evidence с SHA-256. Отсутствующие, пропущенные или устаревшие проверки не считаются PASS. Приоритеты, зависимости и статус меняются только в каноническом реестре Reaper.
