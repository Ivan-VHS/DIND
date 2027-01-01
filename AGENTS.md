# Repository engineering instructions — DIND
> **Shared engineering baseline:** Read [SYSTEM_CONTEXT.prompt](SYSTEM_CONTEXT.prompt) and [IVAN_VHS_STYLE_MANIFESTO.md](IVAN_VHS_STYLE_MANIFESTO.md) alongside this file. This file contains repository-specific rules; the shared context supplies the portfolio-wide workflow and ownership contracts. Preserve this repository's product role, local safety boundaries and authoritative APIs. Where a shared preference conflicts with a local safety, architecture, licensing or compatibility contract, the local contract takes precedence.


## Product identity and boundaries

DIND is a hybrid animation and video-production pipeline. Its manifest-driven workflow coordinates visual references, character consistency, shots, keyframes, ComfyUI graph bindings, audio sources, finishing and Reaper integration. Keep it a pipeline/orchestration project rather than duplicating the full implementation of external runtimes.

The checked-in source bundle is assembled into host adapter sources by the repository's own assembly tool. Do not edit generated or extracted copies as the source of truth; change the tracked canonical inputs and regenerate through the documented workflow.

## Safety and correctness rules

- Resolve every user-provided path under the approved project root. Reject path traversal and symlink escapes; keep this fail-closed.
- Validate manifest schema, project bounds, character references, shot render modes, keyframe ordering and required first/last keyframes before invoking any external renderer.
- ComfyUI graph binding must update only declared node inputs and must fail closed for missing context or graph nodes.
- Keep deterministic seeds and frame-rate/dimension contracts explicit. Distinguish a planned graph from a submitted render and a submitted render from a verified output.
- Keep audio paths inside the project root and require referenced files to exist. Do not claim audio/video output quality without an actual render and output inspection.
- Reaper .rpr examples are source-level contracts. A syntax check is not proof that a host project opened or rendered successfully.

## Required validation

Run from the repository root:

~~~sh
python tools/assemble_source_bundle.py --extract
python -m compileall -q tools tests
python -m unittest discover -s tests -v
python tools/validate.py
~~~

For Reaper integration qualification, install the exact runtime commit pinned by .github/workflows/ci.yml, then run:

~~~sh
python -m reaper --check examples/short_anime.rpr
python -m reaper --check examples/audio_export.rpr
~~~

The GitHub Actions workflow verifies the checked-out DIND SHA-256 revision, installs the pinned Reaper runtime, and executes the Python and .rpr contract checks. Do not substitute a floating runtime version or bypass the SHA comparison.

## Change discipline

When changing a manifest or workflow, update its schema, validator and regression tests in the same change. Add negative tests for missing context, invalid boundaries and unsafe paths as well as positive-path tests. Preserve asset provenance, licenses and source attribution.

Report exact evidence: unit tests, manifest validation, syntax checks, actual renderer submission, rendered output and human inspection are different stages. Never describe a syntax pass as a completed render.

## Continuity doctrine and implementation evidence (mandatory)

Use [Continuity Doctrine v1](docs/CONTINUITY_DOCTRINE_V1.md) as the cross-cutting engineering baseline and maintain [Continuity Evidence Ledger](docs/CONTINUITY_EVIDENCE_LEDGER_V1.json) as the repository-local control inventory.

For each C001-C100 control:
- map the requirement to the actual domain-owned source, contract, configuration or executable guard;
- identify positive, negative, boundary and failure-path tests that exercise that behavior;
- record the exact repository-native command and CI workflow;
- record the verified revision and the remaining work before changing its maturity status.

A path in candidate_evidence is only a navigation hint, not proof. Keep controls planned or blocked until an implementation and its executable verification are reviewed. A partial or implemented status requires an assigned verification command and reviewed evidence references. A green ledger audit proves only ledger structure and safe references; it does not certify product completeness.

Use only this repository's existing languages, runtimes, compilers and build system. Do not add a language or parallel subsystem for portfolio uniformity. Preserve local ownership, API/ABI, data formats, safety boundaries and source-of-truth rules.

Run:
python -m py_compile tools/validate_continuity_doctrine.py tests/test_continuity_doctrine.py
python -m unittest discover -s tests -p "test_continuity_doctrine.py" -v
python tools/validate_continuity_doctrine.py

 
## Repository completeness profile

Keep [repository-completeness.v1.json](repository-completeness.v1.json) and [the completeness guide](docs/REPOSITORY_ENGINEERING_COMPLETENESS_V1.md) aligned with the real source tree and deployed workflows. The structural verifier is `tools/verify_repository_completeness.py`; run `python tools/verify_repository_completeness.py` after changing paths, documentation links or workflow contracts. Update the profile and its tests in the same change. A passing structural audit is not product-completion evidence.


## Reaper-mandated execution authority v1 (mandatory)

- Reaper is the only admission, policy and dispatch authority for executable foreign-language layers in this repository. Do not directly launch a foreign interpreter, shell, language CLI, plugin or child program outside a verified Reaper dispatch path.
- Foreign-language execution is default-deny. Enable an adapter only after a Reaper dispatcher, bounded frontend, semantic bridge, typed-IR verifier, backend, source maps, differential conformance, explicit capability, operator approval and resource limits are all present and tested.
- The universal foreign dispatcher is not qualified. Keep foreign execution blocked; never use a raw interpreter or shell as a fallback. A catalogue entry, .rpr wrapper or parser check is not execution evidence.
- Reaper owns application/domain policy and orchestration. Preserve this repository's declared native boundary (native media codecs, rendering kernels and platform presentation adapters); native code is allowed only behind a versioned ABI, reviewed adapter and Reaper admission. Do not rewrite qualified native mechanisms merely for language uniformity.
- Preserve JSON/YAML/Markdown/HTML/CSS/SQL/Dockerfile and other interchange artifacts as data or target descriptors. Reaper owns applicable validation, query contracts, generation and orchestration, not destructive extension renaming.
- Keep legacy sources until positive, negative, malformed-input, boundary and differential parity evidence passes. See [Reaper-mandated execution authority](docs/REAPER_MANDATORY_EXECUTION_V1.md) and its executable policy/tests.
