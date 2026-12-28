# Support

This document describes how to get help with DIND AI Production Studio.

## Before opening a request
1. Read the README, the production contracts, and relevant documents under `docs/`.
2. Search existing GitHub Issues for the same behavior.
3. Include the version or commit, affected production stage, smallest reproducible fixture, and exact validation command.

## Where to ask
- **Defects:** open a GitHub Issue with reproduction steps, expected and actual behavior, and sanitized logs.
- **Workflow proposals:** explain the production problem, desired outcome, acceptance criteria, and provider/rights implications.
- **Usage questions:** open a focused question issue and include what you already tried.
- **Security vulnerabilities:** do not use a public Issue; follow [SECURITY.md](SECURITY.md).

## Local verification
Run `python tools/assemble_source_bundle.py --extract`, `python -m compileall -q tools tests`, `python -m unittest discover -s tests -v`, and `python tools/validate.py`.

Support is maintainer-led. Response times are not guaranteed. External provider availability, credentials, costs, and service levels are controlled by those providers and are not implied by a valid DIND work order.
