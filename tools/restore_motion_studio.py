#!/usr/bin/env python3
"""Restore the pinned DIND Motion Studio source archive from repository chunks."""
from __future__ import annotations

import argparse
import base64
import hashlib
import io
import tarfile
from pathlib import Path, PurePosixPath

ROOT = Path(__file__).resolve().parents[1]
PARTS = ROOT / "motion-studio" / "source-package.parts"
DESTINATION = ROOT / "motion-studio" / "source"
EXPECTED_SHA256 = "9e4ce8b68a7d0658d0772cb62811566b24dcc9011d329d20a9b334b1bb62621a"
EXPECTED_SIZE = 31746
PART_COUNT = 7


def read_archive() -> bytes:
    encoded = "".join((PARTS / f"part-{index:02d}.b64").read_text(encoding="ascii").strip()
                      for index in range(PART_COUNT))
    try:
        payload = base64.b64decode(encoded, validate=True)
    except (ValueError, base64.binascii.Error) as exc:
        raise SystemExit(f"Invalid Motion Studio archive encoding: {exc}") from exc
    digest = hashlib.sha256(payload).hexdigest()
    if len(payload) != EXPECTED_SIZE or digest != EXPECTED_SHA256:
        raise SystemExit(
            f"Motion Studio archive integrity mismatch: size={len(payload)} sha256={digest}"
        )
    return payload


def restore(payload: bytes) -> Path:
    destination = DESTINATION / "dind-motion-studio"
    with tarfile.open(fileobj=io.BytesIO(payload), mode="r:gz") as archive:
        members = archive.getmembers()
        if not members:
            raise SystemExit("Motion Studio source archive is empty")
        normalized: list[tuple[tarfile.TarInfo, PurePosixPath]] = []
        for member in members:
            name = PurePosixPath(member.name)
            if name.is_absolute() or ".." in name.parts or not name.parts or name.parts[0] != "dind-motion-studio":
                raise SystemExit(f"Unsafe archive path: {member.name}")
            if member.issym() or member.islnk() or not (member.isdir() or member.isfile()):
                raise SystemExit(f"Unsupported archive member type: {member.name}")
            normalized.append((member, PurePosixPath(*name.parts[1:])))
        DESTINATION.mkdir(parents=True, exist_ok=True)
        for member, relative in normalized:
            target = destination if not relative.parts else destination.joinpath(*relative.parts)
            if member.isdir():
                target.mkdir(parents=True, exist_ok=True)
                continue
            target.parent.mkdir(parents=True, exist_ok=True)
            source = archive.extractfile(member)
            if source is None:
                raise SystemExit(f"Unable to read archive member: {member.name}")
            with source, target.open("wb") as output:
                output.write(source.read())
            target.chmod(0o755 if member.mode & 0o111 else 0o644)
    return destination


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--verify-only", action="store_true", help="verify the pinned source archive without extracting")
    args = parser.parse_args()
    payload = read_archive()
    if args.verify_only:
        print(f"verified Motion Studio source archive: {len(payload)} bytes, sha256={EXPECTED_SHA256}")
    else:
        print(f"restored Motion Studio source to {restore(payload)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
