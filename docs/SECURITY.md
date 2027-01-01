# Security Policy

## Reporting a vulnerability
Do not publish exploitable details, provider credentials, private media, client data, or tokens in public Issues or Pull Requests.

Use GitHub's private **Report a vulnerability** / Security Advisory flow when available. Otherwise contact the repository owner through the contact methods on https://github.com/Ivan-VHS. Include affected versions, impact, reproduction steps, and a suggested mitigation where possible.

## Security-sensitive areas
DIND may handle provider credentials, external job identifiers, source media, generated media, delivery manifests, and local file paths. Contributions to these areas must:
- keep secrets outside source control and logs;
- validate paths, manifests, provider responses, and downloaded artifacts;
- require explicit approval before billable or externally visible provider operations;
- use bounded timeouts/retries and safe cancellation behavior;
- verify artifact checksums and avoid overwriting unrelated user data.

Reports are triaged as promptly as practical. No response or remediation timeframe is guaranteed. Please allow maintainers to investigate and coordinate a fix before public disclosure.
