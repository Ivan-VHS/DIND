# DIND — Reaper-Native AI Video & Animation Production Studio

> A local-first production control plane that turns creative briefs into structured, reviewable plans for video, animation, storyboards, and cinematic work.

[English (US)](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

DIND organizes the path from a creative brief to an executable production plan. It models projects, scenes, shots, timelines, characters, motion, compositing, and delivery as typed data with explicit dependencies. Reaper `.rpr` source is the canonical application and workflow definition.

## Production workflow

- **Brief-to-plan:** turn a prompt or creative brief into validated project, scene, storyboard, and shot plans.
- **Production breakdown:** organize work for characters, keyframes, motion, camera, compositing, rendering, and delivery.
- **Typed job manifests:** define job inputs, dependencies, expected outputs, and production-stage contracts.
- **Media and asset records:** manage imports, asset manifests, timeline models, and render profiles.
- **Provider boundaries:** keep provider dispatch, received media, and quality-control evidence as separate states.
- **Host integrations:** expose explicit bridge contracts for authorized local or external execution adapters.

## Quick start

Requirements: a compatible Reaper reference runtime and Python 3.10+ for supporting source tools.

Check the primary studio entry point:

```bash
python -m reaper --check dind_studio.rpr
```

Run the project acceptance programs:

```bash
python -m reaper tests/test_dind_studio.rpr
python -m reaper tests/test_dind_imageforge.rpr
```

Inspect the prompt-to-video planning entry point:

```bash
python -m reaper --check DIND.rpr
python -m reaper DIND.rpr
```

The final command compiles and reports a production plan. It does **not** mean that video files have already been generated or rendered.

## Execution boundary

A validated plan is not a finished video. DIND does not bundle model weights, cloud credits, or completed media. Actual generation and rendering require separately installed, explicitly configured, and authorized host adapters and media providers. A job is complete only after its expected artifacts and quality-control evidence have been received.

## Source organization

The canonical product source is Reaper (`.rpr`). The repository includes:

- project, story, scene, shot, and timeline models;
- animation, motion, camera, and compositing contracts;
- media import, asset manifests, and render profiles;
- prompt and storyboard planning, provider routing, and host-bridge interfaces;
- workflow tests and production examples.

The root [README.rpr](README.rpr) is a Reaper-native source/documentation artifact. It is intentionally separate from these four Markdown language entry points.

## Documentation

- [Documentation index](docs/README.md)
- [Studio entry point](dind_studio.rpr)
- [Prompt-to-video module](src/dind_main.rpr)
- [Contributing](CONTRIBUTING.md) · [License](LICENSE)

## Search terms

AI video production workflow · animation production planning · prompt to storyboard · shot list generator · cinematic production pipeline · Reaper language · typed job manifest · render orchestration · local-first media workflow
