from __future__ import annotations

import argparse
from pathlib import Path
from typing import Any

from reaper.gui_builder_rpr import parse_rpr_declarations


ROOT = Path(__file__).resolve().parents[1]
DEFAULT_SOURCE = ROOT / "native_gui" / "animation_panel_data.rpr"
DEFAULT_OUTPUT = ROOT / "build" / "generated" / "animation_controls.generated.h"


class AnimationCatalogError(ValueError):
    pass


def load_catalog(source_path: Path = DEFAULT_SOURCE) -> tuple[list[list[Any]], list[list[Any]]]:
    try:
        source = source_path.read_text(encoding="utf-8")
    except (OSError, UnicodeError) as exc:
        raise AnimationCatalogError(f"cannot read animation catalogue: {exc}") from exc
    declarations = parse_rpr_declarations(source, str(source_path))
    groups = declarations.get("groups")
    controls = declarations.get("controls")
    if not isinstance(groups, list) or len(groups) != 5:
        raise AnimationCatalogError("groups must define the five animation rings")
    if not isinstance(controls, list) or len(controls) != 50:
        raise AnimationCatalogError("controls must contain exactly 50 entries")

    expected_counts = {group[0]: group[1] for group in groups if
                       isinstance(group, list) and len(group) == 2}
    if len(expected_counts) != 5:
        raise AnimationCatalogError("each group must have a unique name and count")

    seen_names: set[str] = set()
    seen_actions: set[str] = set()
    seen_shortcuts: set[str] = set()
    group_counts = {name: 0 for name in expected_counts}
    for expected_id, row in enumerate(controls, start=1):
        if not isinstance(row, list) or len(row) != 10:
            raise AnimationCatalogError(f"control {expected_id} must have ten fields")
        order, name, group, caption, action, shortcut, tooltip, state, repeat_ms, capability = row
        if order != expected_id:
            raise AnimationCatalogError(f"control order must be contiguous at {expected_id}")
        if not all(isinstance(value, str) and value.strip() for value in
                   (name, group, caption, action, shortcut, tooltip, state, capability)):
            raise AnimationCatalogError(f"control {expected_id} contains an empty text field")
        if group not in expected_counts:
            raise AnimationCatalogError(f"control {name} references unknown group {group}")
        if isinstance(repeat_ms, bool) or not isinstance(repeat_ms, int) or not 0 <= repeat_ms <= 1000:
            raise AnimationCatalogError(f"control {name} has an invalid repeat delay")
        if name in seen_names or action in seen_actions or shortcut in seen_shortcuts:
            raise AnimationCatalogError(f"duplicate control name, action or shortcut at {name}")
        seen_names.add(name)
        seen_actions.add(action)
        seen_shortcuts.add(shortcut)
        group_counts[group] += 1

    if group_counts != expected_counts:
        raise AnimationCatalogError(f"group counts do not match: {group_counts!r}")
    return groups, controls


def c_string(value: str) -> str:
    encoded = value.encode("utf-8")
    pieces = ['"']
    for byte in encoded:
        if byte == 0x22:
            pieces.append(r'\"')
        elif byte == 0x5C:
            pieces.append(r'\\')
        elif 0x20 <= byte <= 0x7E:
            pieces.append(chr(byte))
        else:
            pieces.append(f"\\{byte:03o}")
    pieces.append('"')
    return "".join(pieces)


def render_header(groups: list[list[Any]], controls: list[list[Any]]) -> str:
    group_indices = {group[0]: index for index, group in enumerate(groups)}
    lines = [
        "/* Generated from native_gui/animation_panel_data.rpr. Do not edit. */",
        "#ifndef DIND_ANIMATION_CONTROLS_GENERATED_H",
        "#define DIND_ANIMATION_CONTROLS_GENERATED_H",
        "",
        "#include <stddef.h>",
        "#include <stdint.h>",
        "",
        "typedef struct {",
        "    uint32_t id;",
        "    uint32_t group_index;",
        "    const char *name;",
        "    const char *caption;",
        "    const char *action_id;",
        "    const char *shortcut;",
        "    const char *tooltip;",
        "    uint32_t repeat_delay_ms;",
        "    const char *host_capability;",
        "} DindAnimationControl;",
        "",
        f"#define DIND_ANIMATION_GROUP_COUNT {len(groups)}u",
        "static const char *const DIND_ANIMATION_GROUPS[DIND_ANIMATION_GROUP_COUNT] = {",
    ]
    lines.extend(f"    {c_string(group[0])}," for group in groups)
    lines.extend([
        "};",
        "",
        f"#define DIND_ANIMATION_CONTROL_COUNT {len(controls)}u",
        "static const DindAnimationControl DIND_ANIMATION_CONTROLS[DIND_ANIMATION_CONTROL_COUNT] = {",
    ])
    for row in controls:
        (control_id, name, group, caption, action, shortcut, tooltip,
         state_binding, repeat_ms, capability) = row
        del state_binding  # Reaper state binding is reflected by the C core at runtime.
        lines.append(
            "    {"
            f"{control_id}u, {group_indices[group]}u, {c_string(name)}, "
            f"{c_string(caption)}, {c_string(action)}, {c_string(shortcut)}, "
            f"{c_string(tooltip)}, {repeat_ms}u, {c_string(capability)}"
            "},"
        )
    lines.extend([
        "};",
        "",
        "#endif /* DIND_ANIMATION_CONTROLS_GENERATED_H */",
        "",
    ])
    return "\n".join(lines)


def build_header(source_path: Path = DEFAULT_SOURCE) -> str:
    groups, controls = load_catalog(source_path)
    return render_header(groups, controls)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Generate the native C animation control table from Reaper .rpr data"
    )
    parser.add_argument("--source", type=Path, default=DEFAULT_SOURCE)
    parser.add_argument("--output", type=Path, default=DEFAULT_OUTPUT)
    parser.add_argument("--check", action="store_true",
                        help="validate the Reaper data source without writing a header")
    args = parser.parse_args(argv)
    try:
        generated = build_header(args.source)
        if args.check:
            print("DIND animation catalogue: 50 controls, five groups, unique bindings — PASS")
            return 0
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(generated, encoding="utf-8", newline="\n")
    except (AnimationCatalogError, OSError, ValueError) as exc:
        parser.exit(2, f"build-native-animation: {exc}\n")
    print(f"Generated {args.output} from {args.source}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
