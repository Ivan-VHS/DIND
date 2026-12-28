# DIND StopMotion Core — native animation editor

The StopMotion Core panel uses **10 primary controls**. Each control opens a native
Win32 popup menu; across those menus there are exactly **50 registered actions**.
Every action also has a keyboard shortcut in the Reaper source catalogue. The
visible strip is compact; the command set is not reduced.

## Ten primary controls

| Control | Commands |
|---|---|
| Transport | Forward/reverse playback, previous/next frame, first/last frame, loop, real-time pacing |
| Frames | Exposure hold, duplicate frame, clear selected drawing |
| Onion | Enable, previous/next count, opacity, previous/next tint |
| Draw | Pencil, brush, eraser, flood fill, straight line |
| Select | Rectangle, lasso, move layer, rotate selected region |
| Color | Primary picker, secondary picker, swap colors |
| Layers | Add, delete, merge down, visibility, lock, alpha lock, blend cycle, grouping |
| History | Undo, redo |
| Project | Save native project, export BMP sequence, export AVI video |
| View | Grid, safe area, camera guide, horizontal view flip, zoom in/out, fit |

## Native implementation

- `native_gui/animation_panel_data.rpr` is the single data source for the five
  command rings, 50 action IDs, keyboard shortcuts, state keys, repeat delays,
  and the ten menu routes.
- `tools/build_native_animation.py` validates that all 50 commands are unique
  and are routed exactly once, then generates the C command table.
- `native_gui/animation_core.c` is the portable C17 frame, exposure, raster,
  layer, blend, undo/redo, playback, project persistence and export engine.
- `native_gui/animation_app_win32.c` is the standalone Win32 window and GDI
  renderer. It provides a real pixel canvas, pointer drawing, the ten native
  popup menus, frame timeline, layer selection, keyboard dispatch and dialogs.
  It does not use Qt, WPF, a browser surface, or an external UI library.
- `native_gui/animation_commands.rpr` and `native_gui/bridge.rpr` retain the
  Reaper command envelope and host acknowledgement contract for integration.

The canvas is 480×270 pixels, with up to 240 frames and eight layers. The core
uses lazy pixel buffers, copy-on-write duplicated exposures, a bounded memory
budget, and a 16-step undo/redo history. The native project format is
`.dindanim`. Image-sequence export writes numbered 32-bit BMP frames. Video
export writes an uncompressed AVI at the project's rational frame rate; that
format is lossless but can produce large files.

## Build on Windows

Install the pinned Reaper runtime in the Python environment so the safe
data-only `.rpr` importer is available, then run:

```powershell
python -m pip install -e ..\Reaper
python tools\build_native_animation.py --check
cmake -S native_gui -B build\native-animation -A x64
cmake --build build\native-animation --config Release --parallel
ctest --test-dir build\native-animation -C Release --output-on-failure
.\build\native-animation\Release\dind-stopmotion.exe
```

The CI workflow builds the Win32 executable and runs the C17 regression suite.
It publishes `dind-stopmotion.exe` as the `dind-stopmotion-win64` artifact.

## Deliberate boundaries

This is a native Windows/GDI implementation, not the Vulkan 1.3/HDR renderer
described in the original concept. It is a working desktop raster editor and
not a full production drawing package: lasso selection currently resolves to
its enclosing rectangle; the line tool draws straight segments; rotate is a
90-degree transform clipped to the selected rectangle. The AVI writer is
uncompressed. These boundaries are explicit rather than being hidden behind
buttons that report success without doing the operation.
