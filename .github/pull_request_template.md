## Summary

<!-- Describe the production workflow or contract change. -->

## Change type
- [ ] Reaper source / contract
- [ ] Host adapter / provider integration
- [ ] Validation / tests
- [ ] Documentation
- [ ] Build / CI / release

## Verification
- [ ] `python -m compileall -q tools tests`
- [ ] `python -m unittest discover -s tests -v`
- [ ] `python tools/validate.py`
- [ ] Reaper checks run against the pinned runtime where applicable

## Safety and production integrity
- [ ] No credentials, private media, or client data were committed.
- [ ] External or billable operations still require explicit approval.
- [ ] A production plan is not described as completed media.
- [ ] Schemas, fixtures, and evidence manifests are synchronized.

## Reviewer notes
<!-- Provider requirements, migration notes, risks, or sample output. -->
