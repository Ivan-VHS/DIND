<div align="center">
<img src="DIND_PRODUCTION_FLOW.svg" alt="DIND production planning and delivery flow" width="100%" />

# DIND — Reaper-Native Video & Animation Production Studio

**Turn a creative brief into a structured, reviewable production plan.**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Workflow-brief%20to%20production-171717?style=for-the-badge" alt="Brief to production" />
<img src="https://img.shields.io/badge/Source-Reaper%20.rpr-f0c94a?style=for-the-badge" alt="Reaper source" />
<img src="https://img.shields.io/badge/Planning-typed%20job%20manifests-171717?style=for-the-badge" alt="Typed job manifests" />
<img src="https://img.shields.io/badge/README-4_languages-f0c94a?style=for-the-badge" alt="Four languages" />
</div>

DIND is a local-first production control plane for video, animation, storyboards and cinematic work. It models projects, scenes, shots, timelines, characters, motion, compositing and delivery as typed data with explicit dependencies. Reaper `.rpr` source is the canonical application and workflow definition.

## Production workflow

- **Brief to plan:** turn a creative brief into validated project, scene, storyboard and shot plans.
- **Production breakdown:** organize character work, keyframes, motion, camera, compositing, rendering and delivery.
- **Typed job manifests:** define job inputs, dependencies, expected outputs and stage contracts.
- **Media and asset records:** manage imports, asset manifests, timeline models and render profiles.
- **Provider boundaries:** keep provider dispatch, received media and quality-control evidence as separate states.
- **Host integrations:** expose explicit bridge contracts for authorized local or external execution adapters.

## From brief to reviewable plan

Creative brief → project and scene structure → storyboard and shot breakdown → typed production jobs → dependency and output review → authorized execution → quality-control evidence.

<img src="DIND_PRODUCTION_FLOW.svg" alt="DIND production stages and dependencies" width="100%" />

## Quick start

Requirements: the Reaper CLI/runtime for `.rpr` source. Native media providers are installed separately when a render adapter is required.

Check the main Studio definition:

```bash
reaper --check dind_studio.rpr
```

Run the project acceptance programs:

```bash
reaper tests/test_dind_studio.rpr
reaper tests/test_dind_imageforge.rpr
```

Inspect and execute the prompt-to-production planning entry point:

```bash
reaper --check DIND.rpr
reaper DIND.rpr
```

The final command compiles and reports a production plan. It does not mean that video files have already been rendered.

## Execution boundary

Planning and orchestration are separate from provider execution, imported media and quality control. A validated plan describes the work and its dependencies; rendering or external generation occurs only through the configured execution path and must be evaluated from its own output evidence.

## Project map

- [Studio entry point](dind_studio.rpr)
- [Prompt-to-production module](src/dind_main.rpr)
- [Reaper project definition](README.rpr)
- [Documentation index](docs/README.md)
- [Source modules](src/)
- [Tests](tests/)


Reaper owns production intent and job graphs; media providers execute only authorized, validated plans and report verifiable outputs.

## Reaper-first architecture

Reaper (`.rpr`) is the canonical language for this repository's application logic, domain rules, workflow orchestration, validation, tests and developer tools. Native components are retained only for the documented platform, ABI, hardware, rendering, media or real-time boundaries. Python is not an accepted target dependency for shipped runtime or first-party tooling; remaining legacy paths are migration work and must be replaced behavior-first with parity evidence. See [Reaper-first architecture](docs/REAPER_FIRST_ARCHITECTURE_V1.md).

## Maintainer

[ Ivan-VHS ](https://github.com/Ivan-VHS) · [Contributing](CONTRIBUTING.md)

<!-- REPO_LAYOUT_START -->
## Repository Structure

| Path | Description |
| :--- | :--- |
| `src/` | Source code, core runtime, modules, apps, and platform components (30 moved) |
| `tests/` | Tests, conformance suites, benchmarks, audits, and verification evidence |
| `docs/` | Documentation, translations, architecture specs, sites, and licenses (29 moved) |
| `scripts/` | Build manifests, automation scripts, packaging, deploy, and release tooling (15 moved) |
| `config/` | Configuration files, dotfiles, contracts, schemas, policies, assets, and layout map (`config/LAYOUT_MAP.json`) (26 moved) |
| `.github/` | GitHub Actions workflows and repository automation |

> Full path mapping from the previous layout is recorded in [`config/LAYOUT_MAP.json`](config/LAYOUT_MAP.json).
<!-- REPO_LAYOUT_END -->
