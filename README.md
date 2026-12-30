# DIND: Reaper-Native AI Video and Animation Studio

> **Shared style canon:** [Ivan-VHS / Infernal Systems](IVAN_VHS_STYLE_MANIFESTO.md) · [AI context](SYSTEM_CONTEXT.prompt)


> A local-first production control plane that turns creative briefs into structured, reviewable work plans for video, animation and cinematic production.

**English** · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

## What DIND does

- Turns prompts and creative briefs into validated project, scene, storyboard and shot plans.
- Organizes work orders for characters, keyframes, motion, compositing, rendering and delivery.
- Defines typed job manifests, dependency graphs and production-stage contracts.
- Keeps provider dispatch, received media and quality-control evidence as separate states.
- Provides explicit host-bridge contracts for authorized local or external execution adapters.
- Uses Reaper source files as the canonical application logic and workflow definition.

## Important execution boundary

A compiled or validated plan is not a rendered video. DIND does not bundle foundation-model weights, cloud credits or completed media. Actual generation and rendering require separately installed, explicitly configured and authorized host adapters and media providers. A job is complete only when the expected artifacts and quality-control evidence have been received.

## Quick start

Requirements: a compatible Reaper reference runtime and Python 3.10 or newer for supporting source tools.

Check the primary studio entry point:

~~~bash
python -m reaper --check dind_studio.rpr
~~~

Run the project acceptance programs:

~~~bash
python -m reaper tests/test_dind_studio.rpr
python -m reaper tests/test_dind_imageforge.rpr
~~~

Inspect the prompt-to-video plan entry point:

~~~bash
python -m reaper --check DIND.rpr
python -m reaper DIND.rpr
~~~

This last command compiles and reports a work plan; it does not claim that video media has already been generated.

## Source organization

The canonical product source is Reaper (.rpr). The repository includes:

- story, project, scene, shot and timeline models;
- animation, motion, camera and compositing contracts;
- media import, asset manifests and render profiles;
- prompt and storyboard planning, provider routing and host-bridge interfaces;
- workflow tests and production examples.

The root README.rpr file is a Reaper-native source/documentation artifact and is intentionally distinct from the four Markdown language entry points.

## Documentation

- [Documentation index](docs/README.md)
- [Reaper studio entry point](dind_studio.rpr)
- [Prompt-to-video module](src/dind_main.rpr)

## Contributing and license

See [CONTRIBUTING.md](CONTRIBUTING.md) and [LICENSE](LICENSE).


## Market, enterprise and growth strategy

See the [2027 market positioning, enterprise packaging, SaaS fit, SEO and 90-day growth plan](docs/GROWTH_VISIBILITY_PLAYBOOK_2026.md). It distinguishes current capabilities from commercial roadmap items and defines measurable adoption goals.


## Product site and market operations

- **Public product page source:** [product-site/index.html](product-site/index.html)
- **Quick start, team evaluation and alternatives:** [product-site/guides/](product-site/guides/)
- **Market, demo and enterprise runbook:** [marketing/GO_TO_MARKET_SYSTEM.md](marketing/GO_TO_MARKET_SYSTEM.md)
- **Privacy-safe CRM import template:** [marketing/crm/lead-import-template.csv](marketing/crm/lead-import-template.csv)
- **Search and growth strategy:** [docs/GROWTH_VISIBILITY_PLAYBOOK_2026.md](docs/GROWTH_VISIBILITY_PLAYBOOK_2026.md)

The product site is a static source in this repository. Its quality workflow checks titles, descriptions, headings, structured data, local links and accessibility basics. After this change is merged, enable **Settings → Pages → Build and deployment → Source: GitHub Actions** to publish it. Verify the generated Pages URL before adding canonical URLs, a sitemap or a custom domain. The CRM template contains pseudonymous IDs only; keep contact data in an approved CRM, not in Git.
