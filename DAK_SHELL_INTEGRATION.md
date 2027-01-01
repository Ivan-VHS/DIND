# DAK Shell integration contract

**Repository:** `Ivan-VHS/DIND`
**Status:** scoped integration contract added on the DAK Shell cross-platform feature branch; runtime adapter acceptance remains tied to the evidence listed below.

## Contribution

**Role:** read-only-production-plan-dashboard.

**Surface:** Optional DAK launcher's project-production status card.

## Exposed capability scope

- Typed storyboard/shot/job plan summaries
- Dependency and delivery plan review
- Asset provenance display when provider outputs exist

**Platform scope:** Desktop host dashboard.

**Authority model:** read-only plan inspection; execution requires configured provider.

## Verification commands

```sh
reaper --check DIND.rpr
reaper tests/test_dind_studio.rpr
```

## Explicit non-goals

- A validated plan is not a completed render
- No media renderer or cloud upload is implied
- No access to private media without explicit user action

## Integration rule

DAK Shell consumes only a versioned public contract and a host adapter that has passed its own tests. This document does not claim that an unfinished adapter, platform port, runtime integration or release artifact already exists. Update this contract together with implementation and test evidence when the exposed scope changes.