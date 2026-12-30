# GitHub Copilot instructions — Ivan-VHS / Infernal Systems

Read the repository root SYSTEM_CONTEXT.prompt and IVAN_VHS_STYLE_MANIFESTO.md before implementing or reviewing changes. Read the local CONTRIBUTING.md, architecture documents, safety/security policies, schemas and tests relevant to the change.

## Review and implementation rules

- Inspect the actual source and identify the authoritative owner before proposing a change.
- Prefer integrating existing components and contracts over adding a new subsystem or parallel implementation.
- Preserve project-specific architecture, safety, licensing, API/ABI, resource limits and maturity labels.
- Keep side effects, failure behavior, cancellation, retries, ownership and recovery explicit where applicable.
- Use deterministic tests and the repository's documented build, lint and test commands. Never invent test or benchmark results.
- Use idiomatic host-language patterns. Shared naming and visual guidance must not override local formatters, public APIs or versioned design tokens.
- Do not make style-only review findings. Report concrete regressions with a reproducer, impact and changed-line evidence.
- Never claim planned or specified functionality is implemented without source and test evidence.
- Keep secrets, credentials, biometric data and private personal information out of commits.
- Do not weaken required reviews, branch protection, security checks or repository-specific delivery policy.
