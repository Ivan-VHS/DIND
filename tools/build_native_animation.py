from __future__ import annotations

import argparse
import ast
import re
from pathlib import Path
from typing import Any


ROOT = Path(__file__).resolve().parents[1]
DEFAULT_SOURCE = ROOT / "native_gui" / "animation_panel_data.rpr"
DEFAULT_OUTPUT = ROOT / "build" / "generated" / "animation_controls.generated.h"


class AnimationCatalogError(ValueError):
    pass


def parse_data_only_rpr(source: str, filename: str) -> dict[str, Any]:
    """Parse only immutable top-level Reaper list literals; never execute source."""
    normalized = re.sub(
        r"(?m)^\\s*make\\s+([A-Za-z_][A-Za-z0-9_]*)\\s*:=",
        r"\\1 =",
        source,
    )
    try:
        tree = ast.parse(normalized, filename=filename, mode="exec")
    except SyntaxError as exc:
        raise AnimationCatalogError(f"invalid data-only Reaper source: {exc}") from exc
    declarations: dict[str, Any] = {}
    for statement in tree.body:
        if not isinstance(statement, ast.Assign) or len(statement.targets) != 1:
            raise AnimationCatalogError("only top-level immutable make list declarations are accepted")
        target = statement.targets[0]
        if not isinstance(target, ast.Name) or not target.id.isidentifier():
            raise AnimationCatalogError("Reaper declaration names must be simple identifiers")
        if target.id in declarations:
            raise AnimationCatalogError(f"duplicate Reaper declaration: {target.id}")
        try:
            value = ast.literal_eval(statement.value)
        except (ValueError, TypeError, SyntaxError) as exc:
            raise AnimationCatalogError(f"declaration {target.id} is not a literal value") from exc
        if not isinstance(value, list):
            raise AnimationCatalogError(f"declaration {target.id} must be a list literal")
        declarations[target.id] = value
    return declarations


def load_catalog(source_path: Path = DEFAULT_SOURCE) -> tuple[list[list[Any]], list[list[Any]], list[list[Any]]]:
    try:
        source = source_path.read_text(encoding="utf-8")
    except (OSError, UnicodeError) as exc:
        raise AnimationCatalogError(f"cannot read animation catalogue: {exc}") from exc
    declarations = parse_data_only_rpr(source, str(source_path))
    groups = declarations.get("groups")
    controls = declarations.get("controls")
    menus = declarations.get("menus")
    if not isinstance(groups, list) or len(groups) != 5:
        raise AnimationCatalogError("groups must define the five animation rings")
    if not isinstance(controls, list) or len(controls) != 50:
        raise AnimationCatalogError("controls must contain exactly 50 entries")
    if not isinstance(menus, list) or len(menus) != 10:
        raise AnimationCatalogError("menus must define exactly ten primary controls")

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

    mapped_actions: list[str] = []
    menu_ids: set[str] = set()
    control_actions = {row[4] for row in controls}
    for menu_index, menu in enumerate(menus, start=1):
        if not isinstance(menu, list) or len(menu) != 4:
            raise AnimationCatalogError(f"menu {menu_index} must have four fields")
        menu_id, title, tooltip, action_ids = menu
        if not all(isinstance(value, str) and value.strip() for value in (menu_id, title, tooltip)):
            raise AnimationCatalogError(f"menu {menu_index} contains an empty label or action ID")
        if menu_id in menu_ids or not isinstance(action_ids, list) or not action_ids:
            raise AnimationCatalogError(f"menu {menu_index} is duplicated or empty")
        menu_ids.add(menu_id)
        for action_id in action_ids:
            if action_id not in control_actions:
                raise AnimationCatalogError(f"menu {title} references unknown command {action_id}")
            mapped_actions.append(action_id)
    if len(mapped_actions) != 50 or set(mapped_actions) != control_actions or len(set(mapped_actions)) != 50:
        raise AnimationCatalogError("the ten menus must route every one of the 50 actions exactly once")
    return groups, controls, menus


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


def render_header(groups: list[list[Any]], controls: list[list[Any]], menus: list[list[Any]]) -> str:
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
        "typedef struct {",
        "    const char *action_id;",
        "    const char *title;",
        "    const char *tooltip;",
        "    uint32_t action_count;",
        "    const char *const *actions;",
        "} DindAnimationMenu;",
        "",
    ])
    for index, menu in enumerate(menus):
        lines.append(f"static const char *const DIND_ANIMATION_MENU_ACTIONS_{index}[{len(menu[3])}u] = {{")
        lines.extend(f"    {c_string(action_id)}," for action_id in menu[3])
        lines.append("};")
    lines.extend([
        "",
        f"#define DIND_ANIMATION_MENU_COUNT {len(menus)}u",
        "static const DindAnimationMenu DIND_ANIMATION_MENUS[DIND_ANIMATION_MENU_COUNT] = {",
    ])
    for index, (action_id, title, tooltip, actions) in enumerate(menus):
        lines.append(
            "    {"
            f"{c_string(action_id)}, {c_string(title)}, {c_string(tooltip)}, "
            f"{len(actions)}u, DIND_ANIMATION_MENU_ACTIONS_{index}"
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
    groups, controls, menus = load_catalog(source_path)
    return render_header(groups, controls, menus)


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
            print("DIND animation catalogue: 50 commands, ten native menus, unique routes — PASS")
            return 0
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(generated, encoding="utf-8", newline="\n")
    except (AnimationCatalogError, OSError, ValueError) as exc:
        parser.exit(2, f"build-native-animation: {exc}\n")
    print(f"Generated {args.output} from {args.source}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
