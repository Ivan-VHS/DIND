# DIND Studio

**Current release: 0.1.1 — Mora Noir / White / Signal Yellow**

DIND Studio is a local-first video-editing and animation-workbench foundation. This release refreshes the studio shell with a high-contrast charcoal / warm-white / signal-yellow visual system while preserving the editing workflow.

## Included in v0.1.1

- Local video, audio and image import.
- Multi-track timeline with clip placement, move and split operations.
- Playback preview and transform inspector.
- Keyframes for position, scale, rotation and opacity, with linear and hold interpolation.
- Local project persistence and the `.dind` project format.
- Browser-based WebM export via Canvas and MediaRecorder.
- Updated Mora-inspired visual system, responsive layout and design-system notes.

## Honest capability boundary

This is an early browser-first studio release, not a finished Hollywood/VFX/CGI pipeline. True ACES/DI mastering, HDR/EXR/DPX/ProRes delivery, 8K production qualification, full cel-animation exposure sheets, rigging, camera tracking, path tracing and physical simulations are not implemented in this release. The browser exporter is WebM, and output quality depends on the browser and device.

## Reconstruct the source archive

The XZ release archive is stored as ordered binary parts under `releases/`.

### Linux / macOS

```sh
cat releases/DIND-Studio-0.1.1.tar.xz.part* > DIND-Studio-0.1.1.tar.xz
sha256sum DIND-Studio-0.1.1.tar.xz
tar -xJf DIND-Studio-0.1.1.tar.xz
cd dind-app
npm install
npm run dev
```

Expected SHA-256 for the reconstructed `tar.xz`:

```
d0e3bd93bd28e6628980e5143d4968f4ca644d697bfe8d4634c941dc7c2e145e
```

### Windows PowerShell

```powershell
$parts = Get-ChildItem .\releases\DIND-Studio-0.1.1.tar.xz.part* | Sort-Object Name
$out = [IO.File]::Create(".\DIND-Studio-0.1.1.tar.xz")
try {
  foreach ($part in $parts) {
    $bytes = [IO.File]::ReadAllBytes($part.FullName)
    $out.Write($bytes, 0, $bytes.Length)
  }
} finally {
  $out.Dispose()
}
Get-FileHash .\DIND-Studio-0.1.1.tar.xz -Algorithm SHA256
tar -xJf .\DIND-Studio-0.1.1.tar.xz
Set-Location .\dind-app
npm install
npm run dev
```

## Repository structure inside the archive

```text
dind-app/
  src/                  application and editor modules
  tests/                timeline tests
  docs/                 capabilities, integrations and design system
  integrations/         versioned Reaper and VentuSample contracts
  .architecture/        module and pipeline contracts
  .ecosystem/            ecosystem component manifest
  .github/workflows/     CI workflow
  README.md
  ARCHITECTURE.md
  package.json
```

## Integration ownership

- **Reaper** — language/compiler and typed automation contracts; runtime integration is not claimed by this release.
- **VentuSample** — offline audio/DSP ownership; runtime integration is not claimed by this release.
- **Duck** — future native packaging and desktop integration.

See `docs/CAPABILITIES.md`, `docs/INTEGRATIONS.md` and `docs/DESIGN_SYSTEM.md` in the archive for the implementation boundary and design details.

## Validation

The timeline unit suite passes 7/7 tests. CSS syntax and JSON/YAML manifests were checked. A full dependency-install / production bundle build has not yet been verified in this environment.
