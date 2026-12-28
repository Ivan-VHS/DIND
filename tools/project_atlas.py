#!/usr/bin/env python3
"""Validate and build the DIND machine-readable Markdown project atlas."""

from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path
from urllib.parse import quote

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "project-atlas" / "atlas.json"
OUTPUT = ROOT / "PROJECT_ATLAS.md"
SCHEMA = "project-atlas.v1"


def load_manifest() -> dict:
    try:
        data = json.loads(MANIFEST.read_text(encoding="utf-8"))
    except FileNotFoundError as exc:
        raise ValueError("project-atlas/atlas.json is missing") from exc
    except json.JSONDecodeError as exc:
        raise ValueError(f"Invalid atlas JSON: {exc}") from exc

    if not isinstance(data, dict) or data.get("schema") != SCHEMA or data.get("version") != 1:
        raise ValueError(f"Expected {SCHEMA} version 1")
    required = ("repository", "summary", "flow", "modules", "sources", "verification", "boundaries", "ecosystem")
    for key in required:
        if key not in data:
            raise ValueError(f"Missing manifest field: {key}")

    repo = data["repository"]
    if not re.fullmatch(r"[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+", str(repo.get("full_name", ""))):
        raise ValueError("repository.full_name must use owner/name form")
    if not repo.get("name") or not repo.get("subtitle") or not data.get("summary"):
        raise ValueError("repository.name, subtitle and summary are required")

    module_ids = [item.get("id") for item in data["modules"]]
    if not module_ids or any(not item for item in module_ids) or len(module_ids) != len(set(module_ids)):
        raise ValueError("modules must have unique non-empty ids")

    for section in ("flow", "modules", "sources", "verification", "boundaries", "ecosystem"):
        if not isinstance(data[section], list):
            raise ValueError(f"{section} must be an array")

    for section in ("modules", "sources"):
        for item in data[section]:
            path = item.get("path")
            if not path:
                raise ValueError(f"Every {section} entry needs a path")
            candidate = Path(path)
            if candidate.is_absolute() or ".." in candidate.parts:
                raise ValueError(f"Unsafe repository path: {path}")
            resolved = (ROOT / candidate).resolve()
            if ROOT.resolve() not in resolved.parents and resolved != ROOT.resolve():
                raise ValueError(f"Path escapes repository root: {path}")
            if not resolved.exists():
                raise ValueError(f"Referenced path does not exist: {path}")

    for item in data["verification"]:
        if not item.get("label") or not item.get("command"):
            raise ValueError("Every verification entry needs label and command")
    for item in data["ecosystem"]:
        if not item.get("name") or not re.fullmatch(r"[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+", str(item.get("full_name", ""))):
            raise ValueError("Every ecosystem edge needs name and owner/repository")
    return data


def source_url(full_name: str, path: str) -> str:
    return f"https://github.com/{full_name}/blob/main/{quote(path, safe='/@._-')}"


def render(data: dict) -> str:
    repo = data["repository"]
    full_name = repo["full_name"]
    lines = [
        f"# {repo['name']} — Project Atlas",
        "",
        f"**{repo['subtitle']}**",
        "",
        data["summary"],
        "",
        "## Production flow",
        "",
    ]
    for index, item in enumerate(data["flow"], 1):
        lines.append(f"{index}. **{item['label']}** — {item['detail']}")
    lines.extend(["", "## Modules", ""])
    for item in data["modules"]:
        lines.extend([
            f"### {item['title']}",
            "",
            f"*{item['layer']}* — {item['description']}",
            "",
            f"[Source: {item['path']}]({source_url(full_name, item['path'])})",
            "",
        ])
    lines.extend(["## Source inventory", "", "| Kind | Source | Note |", "|---|---|---|"])
    for item in data["sources"]:
        label = item["label"]
        path = item["path"]
        kind = item.get("kind", "source")
        note = item.get("note", path).replace("|", "\\|")
        lines.append(f"| {kind} | [{label}]({source_url(full_name, path)}) | {note} |")

    lines.extend(["", "## Verification", ""])
    for item in data["verification"]:
        lines.append(f"- **{item['label']}**")
        lines.append(f"  - `{item['command']}`")
        if item.get("scope"):
            lines.append(f"  - {item['scope']}")

    lines.extend(["", "## Execution boundaries", ""])
    for item in data["boundaries"]:
        lines.append(f"- **{item['title']}** — {item['detail']}")

    lines.extend(["", "## Repository ecosystem", "", "| Repository | Role |", "|---|---|"])
    for item in data["ecosystem"]:
        url = f"https://github.com/{item['full_name']}"
        lines.append(f"| [{item['name']}]({url}) | {item['role'].replace('|', '\\|')} |")

    lines.extend(["", ""])
    return "\n".join(lines)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", choices=("validate", "build", "check"))
    args = parser.parse_args()
    try:
        data = load_manifest()
        expected = render(data)
        if args.command == "validate":
            print(
                f"Atlas valid: {data['repository']['full_name']} "
                f"({len(data['modules'])} modules, {len(data['sources'])} sources)"
            )
            return 0
        if args.command == "build":
            OUTPUT.write_text(expected, encoding="utf-8", newline="\n")
            print(f"Built {OUTPUT.relative_to(ROOT)}")
            return 0
        if not OUTPUT.is_file():
            print("Atlas Markdown is missing. Run: python tools/project_atlas.py build", file=sys.stderr)
            return 1
        actual = OUTPUT.read_text(encoding="utf-8")
        if actual != expected:
            print("Project Atlas Markdown is out of date; run: python tools/project_atlas.py build", file=sys.stderr)
            return 1
        print(f"Atlas manifest and Markdown source map are consistent: {OUTPUT.relative_to(ROOT)}")
        return 0
    except (OSError, ValueError) as exc:
        print(f"Project Atlas error: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
