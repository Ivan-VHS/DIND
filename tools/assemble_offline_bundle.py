#!/usr/bin/env python3
"""Reassemble and safely extract the verified DIND offline inference bundle."""
from __future__ import annotations

import argparse
import base64
import hashlib
import io
import tarfile
from pathlib import Path, PurePosixPath

ROOT = Path(__file__).resolve().parents[1]
TOOLS = Path(__file__).resolve().parent
PARTS = [TOOLS / f"offline_inference.part-{index:02d}" for index in range(12)]
ARCHIVE = TOOLS / "offline_inference_bundle.tar.gz"
EXPECTED_ARCHIVE_SHA256 = "95ad34d76436f06b3f60e4a08d96e4d6df3256927f9fcecd620d06373fc557d1"
EXPECTED_FILES = {
    "tools/dind_offline_inference.py",
    "tests/test_dind_offline_inference.py",
}


def read_verified_archive() -> bytes:
    missing = [str(path.relative_to(ROOT)) for path in PARTS if not path.is_file()]
    if missing:
        raise ValueError("missing offline source bundle parts: " + ", ".join(missing))
    encoded = "".join(path.read_text(encoding="ascii").strip() for path in PARTS)
    try:
        payload = base64.b64decode(encoded, validate=True)
    except (ValueError, base64.binascii.Error) as exc:
        raise ValueError("offline source bundle parts are not valid base64") from exc
    actual_sha256 = hashlib.sha256(payload).hexdigest()
    if actual_sha256 != EXPECTED_ARCHIVE_SHA256:
        raise ValueError(f"offline source bundle SHA-256 mismatch: {actual_sha256}")
    with tarfile.open(fileobj=io.BytesIO(payload), mode="r:gz") as archive:
        members = archive.getmembers()
        files = {member.name for member in members if member.isfile()}
        if files != EXPECTED_FILES:
            raise ValueError(f"unexpected bundle members: {sorted(files)}")
        for member in members:
            name = PurePosixPath(member.name)
            if name.is_absolute() or ".." in name.parts or not member.isfile():
                raise ValueError(f"unsafe bundle member: {member.name}")
    return payload


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--extract", action="store_true", help="extract verified source and regression tests")
    args = parser.parse_args()
    try:
        payload = read_verified_archive()
    except (OSError, ValueError, tarfile.TarError) as exc:
        raise SystemExit(f"DIND offline bundle verification failed: {exc}") from exc
    ARCHIVE.write_bytes(payload)
    if args.extract:
        with tarfile.open(fileobj=io.BytesIO(payload), mode="r:gz") as archive:
            archive.extractall(ROOT, filter="data")
        print("Verified and extracted local/offline inference host and regression tests.")
    else:
        print(f"Verified DIND offline inference bundle ({len(payload)} bytes). Run with --extract to install.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
