# DIND Native Desktop UI

DIND includes a native desktop editor implemented with Python Tk/ttk widgets and direct Canvas drawing. It uses no HTML, CSS, browser runtime or WebView. Reaper remains the production planning and orchestration layer; the editor persists the canonical dind.project.v1 manifest.

## Run

Use Python 3.10+ with Tk support from the repository root:

~~~sh
python -m native_gui.desktop
python -m native_gui.desktop --demo
python -m native_gui.desktop path/to/sequence.dind.json
~~~

## Workspaces

- **Edit:** local Media Pool, still-image Program Monitor, multitrack timeline, seek, snap, clip drag, split, timing inspector and undo.
- **Animate:** clip-local keyframe insertion and exposure-sheet overview.
- **Generate:** local prompt/style/provider brief draft. It does not submit inference.
- **Composite:** editable track/layer order and enabled state.
- **Deliver:** manifest preflight and delivery-request export.

The graphite/champagne visual language is rendered with native Canvas primitives: contact shadows, faceted bevels, raised edges, inset surfaces, stamped labels, warm metallic highlights and eased hover/press transitions. Playback transport animates the playhead and monitor scanline only.

## Capability boundary

Pillow is optional for still-image monitor previews. This desktop surface does not claim video decoding, audio playback, GPU compositing, model inference, encoding or muxing. Those remain host responsibilities and are shown as host-required gates. A delivery manifest is a request, not a rendered master.

## Validation

~~~sh
python -m compileall -q tools tests native_gui
python -m unittest discover -s tests -v
python tools/validate.py
~~~
