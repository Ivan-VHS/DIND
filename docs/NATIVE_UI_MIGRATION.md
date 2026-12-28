# Native UI migration — DIND

**Branch:** `native-ui/migration-20261228`  
**Inventory:** 2 HTML, 1 CSS, 1 JavaScript file. The existing `app/index.html` is a visual editor shell; no matching `app/app.js` runtime was present.

## HTML entry points

- `PROJECT_ATLAS.html` — generated project map.
- `app/index.html` — video and animation editor surface.

## Native destination

- **C++20 + Qt 6 Widgets + Qt Multimedia:** the new native desktop editor is added under `native/`.
- The first vertical slice includes a media bin, video/audio preview, transport controls, tracks, clip metadata, JSON project save/open, and a portable project-model test.
- Rendering/export of a fully composited multitrack timeline remains a separate engine milestone; the UI must not report a video render as complete until an actual render backend produces and verifies the output artifact.
- Project and motion contracts remain the canonical interchange format; no embedded browser is used.

## Acceptance criteria

CMake configure/build, project-model tests, media import validation, stable asset/track identifiers, safe JSON parsing, and explicit errors for missing media. UI and engine code remain separate.

**Status:** native C++/Qt application and CI build target added in this branch; multitrack render backend is not claimed as complete.
