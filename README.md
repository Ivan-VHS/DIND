<!-- DIND README · English · top-tier repository identity v1 -->
<div align="center">
<img src="config/DIND_PRODUCTION_FLOW.svg" alt="DIND production planning and delivery flow" width="100%" />

# DIND — Reaper-Native Video & Animation Production Studio

**Turn a creative brief into a structured, reviewable production plan.**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Workflow-Brief%20to%20production-171717?style=for-the-badge" alt="Brief to production workflow" />
<img src="https://img.shields.io/badge/Source-Reaper%20.rpr-d4af37?style=for-the-badge" alt="Reaper source" />
<img src="https://img.shields.io/badge/Planning-Typed%20job%20manifests-171717?style=for-the-badge" alt="Typed job manifests" />
</div>

## Overview

DIND is a local-first production control plane for video, animation, storyboards and cinematic work. It models projects, scenes, shots, timelines, characters, motion, compositing and delivery as typed data with explicit dependencies. Reaper `.rpr` source is the canonical application and workflow definition.

## Production planning capabilities

- Brief to plan: turn a creative brief into validated project, scene, storyboard and shot plans.
- Production breakdown: organize character work, keyframes, motion, camera, compositing, rendering and delivery.
- Typed job manifests: define job inputs, dependencies, expected outputs and stage contracts.
- Media and asset records: manage imports, asset manifests, timeline models and render profiles.
- Provider boundaries: keep dispatch, received media and quality-control evidence as separate states.
- Host integrations: explicit bridge contracts for authorized local or external execution adapters.

## Brief-to-delivery workflow

```text
Creative brief → project and scene structure → storyboard and shot breakdown → typed production jobs → dependency and output review → authorized execution → quality-control evidence.
```

## Quick start and checks

The Reaper CLI/runtime is required for `.rpr` source. Native media providers are installed separately when a render adapter is needed. Start by checking the Studio entry point and running the project acceptance programs.

```bash
reaper --check dind_studio.rpr
reaper tests/test_dind_studio.rpr
reaper tests/test_dind_imageforge.rpr
reaper --check DIND.rpr
reaper DIND.rpr
```

The final `reaper DIND.rpr` command compiles and reports a production plan; it does not mean that media has already been rendered.

## Execution boundary

Planning and orchestration are separate from provider execution, imported media and quality control. A validated plan describes work and dependencies; it does not mean that video files have already been rendered. Rendering or external generation occurs only through a configured execution path and must be evaluated from its own output evidence.

## Architecture ownership

Reaper owns creative intent, project structure, typed job graphs, validation and delivery policy. Media providers execute only authorized, validated plans and report verifiable outputs. The host adapter remains responsible for actual media execution.

## Documentation

- [Studio entry point](scripts/dind_studio.rpr)
- [Prompt-to-production module](src/dind_main.rpr)
- [Reaper project definition](scripts/README.rpr)
- [Documentation index](docs/README.md)
- [Source modules](src/)
- [Tests](tests/)
- [Contributing](docs/CONTRIBUTING.md)

## Acceptance commands

The checks above validate planning and application contracts. Render outputs, provider results and quality-control evidence must be checked separately for each execution path.

## Contributing and license

Contributions should preserve the distinction between validated plans and completed media output. See [CONTRIBUTING.md](docs/CONTRIBUTING.md).

---

<sub>Maintained by [Ivan-VHS](https://github.com/Ivan-VHS). A valid production plan is not represented as a completed render.</sub>
