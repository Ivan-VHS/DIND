# Engineering Standard 2027 — DIND adoption

**Baseline:** [Ivan-VHS Engineering Standard 2027](https://github.com/Ivan-VHS/Reaper/blob/main/.github/ENGINEERING_STANDARD_2027.md), v1.0, 2026-12-28. This record supplements `AGENTS.md`, the manifest-driven pipeline design and the generated-source ownership rules.

## Repository-specific acceptance rules

1. Keep DIND an animation/video orchestration pipeline. Do not duplicate the implementation of ComfyUI, Reaper or other external runtimes.
2. Edit canonical tracked source inputs only. Regenerate extracted/assembled host adapter sources through the repository's assembly tool; never hand-edit generated copies as the source of truth.
3. Resolve every user-controlled path under the approved project root. Reject traversal, symlink escapes, unexpected special files and cross-project audio/media paths.
4. Validate schemas, character references, shot render modes, keyframe ordering, required first/last keyframes and graph bindings before submitting a render.
5. Update only declared graph-node inputs. Missing graph context or nodes must fail closed before any external renderer is invoked.
6. Pin deterministic seeds, frame rate, resolution, color/audio settings and runtime revisions. A plan, submitted job, completed job and inspected render are separate states.
7. Require output inspection for claims about visual consistency, motion quality, audio/video synchronization and export integrity. Syntax validation is not render qualification.

## Existing verification and first improvements

- Recursive tree snapshot: **250 entries**; **5** workflow definitions.
- `AGENTS.md` specifies source-bundle extraction, Python compilation, unit tests and contract validation; Reaper runtime checks use the exact pinned revision. Preserve the SHA comparison.
- Add negative tests for path traversal, missing context, graph mismatch, invalid keyframe sequences and external-render failure.
- Keep the small workflow set intentional. Add a new workflow only for a distinct, measurable gate.

## GitHub protection gap observed

The active API-visible main ruleset contains only a branch-deletion prohibition. It does not itself declare PR requirements, required status checks or a non-fast-forward prohibition. Classic branch protection could not be read by the connected integration (HTTP 403), so separate protection remains unverified.

**Required settings follow-up:** configure PRs, force-push prevention and real manifest/unit/Reaper-contract checks on `main`. Do not substitute a syntax pass for a completed render.
