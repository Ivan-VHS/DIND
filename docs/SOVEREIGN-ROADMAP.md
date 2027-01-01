# DIND — Sovereign Roadmap 2027.1

**Срез единого портфельного плана.** Самостоятельной дорожной картой этот файл не является.  
**Канонический источник:** [Ivan-VHS/Reaper / SOVEREIGN-ROADMAP.md](https://github.com/Ivan-VHS/Reaper/blob/main/SOVEREIGN-ROADMAP.md)  
**Машинный реестр:** [sovereign-roadmap.v1.json](https://github.com/Ivan-VHS/Reaper/blob/main/sovereign-roadmap.v1.json)  
**Локальная привязка:** sovereign-roadmap.binding.v1.json  
**Версия:** 2027.1 · **Репозиторий:** Ivan-VHS/DIND

## Назначение и границы

**Роль:** Reaper-native video and animation production workflow.  
**Фокус:** Creative brief, project, scene, storyboard, shot, typed production jobs, rendering and QC.

- Use typed job manifests and explicit dependencies/outputs.
- External render/provider execution requires host authorization, budgets and QC evidence.
- Do not fork VentuSample audio-production modules.
- Keep media asset provenance, cancellation and render recovery observable.

## Порядок портфеля

- **S0:** единая инвентаризация, владение, binding и консолидация документов.
- **S1:** семантика и toolchain Reaper.
- **S2:** типизированные межрепозиторные контракты и безопасная автоматизация.
- **S3:** нативная система, hardware и evidence.
- **S4:** исследовательские и производственные workbenches.
- **S5:** игровой движок и игра-клиент.
- **S6:** релизы, совместимость и независимая проверка.

Локальный список ниже показывает только задачи-владельцы этого репозитория. Зависимости и статусы синхронизируются с каноническим JSON. Нельзя переупорядочивать задачи локально или считать зависимость выполненной без receipt.

## Задачи репозитория

### DIND-001 — Freeze brief, project, scene, shot and production-job contracts
**Фаза:** S4 · **Статус:** planned  
**Зависимости:** нет  
**Приёмка:** validated schema and dependency-cycle rejection

### DIND-002 — Implement storyboard/timeline and asset-provenance workbench
**Фаза:** S4 · **Статус:** planned  
**Зависимости:** DIND-001  
**Приёмка:** project round-trip, ordering and bounded asset-import tests

### DIND-003 — Integrate render providers with explicit authorization and QC receipts
**Фаза:** S4 · **Статус:** planned  
**Зависимости:** DIND-001, BUPT-003  
**Приёмка:** provider timeouts, resource caps, output hashes and QC evidence

### DIND-004 — Package production studio and reproducible export pipeline
**Фаза:** S6 · **Статус:** planned  
**Зависимости:** DIND-002, DIND-003  
**Приёмка:** clean environment and media fixture release report

## Критерий завершения

Статус **verified** допустим только при наличии результата реализации на точном commit, свежих успешных обязательных checks и artifact/test evidence с SHA-256. Отсутствующие или устаревшие данные не являются PASS.

## Исполнение

Reaper формирует порядок и проверяет условия. Реализация производится в этом репозитории его нативными инструментами и языками. До прохождения S2 удалённое автономное изменение репозитория запрещено; локальные изменения — только на чистой topic branch с явным подтверждением, ограниченными путями и восстановлением.
