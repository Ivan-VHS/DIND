# Application UI

DIND's application UI is native. Do not add HTML, CSS, JavaScript, browser
runtimes or WebView dependencies to this directory or to the application
runtime.

## Supported native entry points

- **Python Tk/Canvas desktop:** `python -m native_gui.desktop`
- **C++20 / Qt desktop:** build the root CMake target `dind-studio`
- **Reaper-native application and workflow:** `main.rpr` and
  `dind_studio.rpr`

The Python and Qt front ends use the DIND project model and local project
format. Reaper remains the production-planning and orchestration layer.

The former `index.html` was a standalone mock editor that referenced a missing
`main.js`; it was not a functioning application entry point. Its separate
CSS was removed rather than preserved as a dead web surface.

## Native UI changes

Implement screens, interaction, rendering and accessibility in
`native_gui/` or `native/`, following their existing architecture. Keep
project data and domain behavior in the shared DIND model and Reaper contracts.
Do not reintroduce a browser-based implementation as a shortcut.
