# DIND — Visual Help Atlas

> A production-oriented map of the DIND animation, compositing, and render pipeline.

## At a glance

DIND Studio is a Reaper-native production workspace. The application and workflow logic are written in `.rpr`; the native desktop editor is a separate Tk/ttk surface. Frame counts, frame rates, render stages, and output requirements should be treated as explicit project data.

## Visual workflow

No committed application screenshot was found in the repository's top-level visual assets during this pass. The diagram below documents the workflow without pretending to be a screenshot.

![DIND production pipeline diagram](DIND_PRODUCTION_FLOW.svg)

```mermaid
flowchart LR
  A[Brief and references] --> B[Frame Workstation]
  B --> C[Timeline and layers]
  C --> D[Generation and inbetween]
  D --> E[Compositing]
  E --> F[Validated render DAG]
  F --> G[Delivery manifest]
```

## Quick help

```sh
python -m reaper main.rpr
python -m reaper --check main.rpr
python -m reaper tests/test_frame_workstation.rpr
python -m native_gui.desktop
```

Start with [Native Desktop UI](docs/NATIVE_DESKTOP_UI.md), [Architecture](ARCHITECTURE.md), and [Project Atlas](PROJECT_ATLAS.md). Run the acceptance tests after changing timeline, frame-rate, render, or native GUI contracts.

## Screenshot capture checklist

When recording a real build, capture the Edit, Animate, Generate, Composite, and Deliver workspaces at a consistent window size. Label the commit/build used; keep concept artwork and implementation screenshots in separate sections.

## Useful links

[README](README.md) · [Native Desktop UI](docs/NATIVE_DESKTOP_UI.md) · [Architecture](ARCHITECTURE.md) · [Roadmap](ROADMAP.md) · [Support](SUPPORT.md)