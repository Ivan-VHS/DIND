# DIND Native Animation Control Panel

The **StopMotion Core** panel defines 50 animation commands in
`native_gui/animation_panel.rpr`. Its catalog is data-driven: controls carry
an action ID, keyboard chord, accessible description, reactive state binding,
repeat interval, and required host capability. The native scene is assembled
from that catalog; command behavior does not live in button rendering code.

## Control rings

| Ring | Controls | Count |
|---|---|---:|
| Transport | Forward/reverse playback, frame stepping, first/last frame, loop and real-time mode | 8 |
| Onion skin | Enable, previous/next exposure counts, opacity, tint, hold, duplicate and clear | 10 |
| Drawing | Pencil, brush, eraser, fill, line/Bezier, rectangle, lasso, move, rotate and color controls | 12 |
| Layers | Add, delete, merge, visibility, lock, alpha lock, blend cycle and grouping | 8 |
| System | Undo/redo, save, sequence/video export, guides, camera view, flip and zoom | 12 |

## Dispatch contract

`native_gui/animation_commands.rpr` translates an action ID into a
`dind.animation-command.v1` JSON request. The host must validate the action,
project and selection IDs, frame index, capability and repeat interval before
performing side effects. Its reply must echo both request and action IDs in a
`dind.animation-result.v1` envelope. A queued export is not a completed
export; it must return a job ID and later provide output evidence.

Drawing and layer mutations must be undoable. Clear-frame, duplicate-frame,
layer operations and canvas flips are explicitly marked in the request.
Pointer press/release events are used for bounded repeat on frame stepping and
zoom; the host must stop repeats on pointer release, focus loss, window close,
or surface failure. All shortcuts are unique in the shared shortcut catalog.

## Native implementation boundary

The Reaper/RGUI scene and command contracts are part of this repository.
They are **not** a substitute for the platform host. At this revision
`native_gui/host_adapter_contract.rpr` deliberately reports that the native
OS window/render/input adapter is not present. Consequently the 50 controls
are fully specified and testable as Reaper contracts, but an actual native
window, pixel drawing engine, layer storage, and verified media export still
require a trusted adapter implementing the documented ABI and capabilities.
No HTML/CSS mockup or fake-success path is used for this panel.

## Validation

Run the native contract fixture with the pinned Reaper runtime:

```sh
python -m reaper --check tests/native_gui_smoke.rpr
python -m reaper tests/native_gui_smoke.rpr
```

The fixture validates all 50 controls, unique action IDs and shortcuts,
registered command routing, scene-tree composition, keyboard dispatch,
repeat lifecycle decisions and fail-closed host acknowledgements. It does not
claim a rendered window or exported sequence/video without the external host.
