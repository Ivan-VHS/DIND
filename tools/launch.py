#!/usr/bin/env python3
"""Launch or syntax-check the Reaper-native DIND application."""

from __future__ import annotations

import argparse
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="Compile-check the Reaper entry point without launching it.")
    args = parser.parse_args()

    command = [sys.executable, "-m", "reaper"]
    if args.check:
        command.append("--check")
    command.append("main.rpr")

    print("DIND Reaper entry point: " + " ".join(command), flush=True)
    try:
        return subprocess.run(command, cwd=ROOT, check=False).returncode
    except OSError as exc:
        print(f"Unable to start the Reaper runtime: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
