# Contributing to DIND

DIND is a Reaper-native production planning and orchestration project. Contributions must preserve the distinction between validated production plans and media that has actually been rendered, generated, encoded, or delivered.

## Development setup
- Python 3.10 or newer for repository tooling.
- The Reaper runtime version pinned by the CI workflow for language validation.
- External media-generation providers and a DIND Host Adapter are not required for local contract tests.

## Local verification
```sh
python tools/assemble_source_bundle.py --extract
python -m compileall -q tools tests
python -m unittest discover -s tests -v
python tools/validate.py
```

Run Reaper source and delivery-profile checks using the same pinned runtime and commands as the repository CI workflow.

## Engineering expectations
- Keep production requests, approvals, provider jobs, artifacts, and QC evidence explicit and traceable.
- Use versioned schemas for machine-readable contracts and update fixtures/tests with every breaking change.
- Preserve idempotency, bounded retries, cancellation, and resumability in host-adapter work.
- Do not claim a plan is a rendered film or that an unconnected provider integration is operational.
- Never commit API keys, access tokens, private media, or unreleased client assets.
- Document provider requirements, limitations, licensing, and attribution obligations.

## Pull requests
Describe the production workflow affected, contract changes, backward-compatibility impact, and exact validation performed. Remove credentials and private production material from fixtures and logs.

## Shared Ivan-VHS style contract

Apply the shared [Ivan-VHS / Infernal Systems Manifesto](IVAN_VHS_STYLE_MANIFESTO.md) and repository [AI context](SYSTEM_CONTEXT.prompt). This shared layer supplements, and never weakens, this repository's local architecture, safety, security, licensing, API/ABI, source-of-truth and verification requirements. Reuse existing capabilities before introducing new subsystems; keep side effects, resource limits and maturity evidence explicit; update tests and documentation with affected contracts.

## Local shared-style check

Run the contract guard directly with `bash scripts/validate_ivan_vhs_style.sh`. For automatic local execution, install the development-only pre-commit tool and activate the repository hook:

```sh
python -m pip install pre-commit
pre-commit install
pre-commit run --all-files
```

The same repository-contract guard runs in GitHub Actions. Pre-commit is a development tool, not an application/runtime dependency.
