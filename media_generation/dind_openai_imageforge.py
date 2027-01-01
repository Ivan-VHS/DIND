#!/usr/bin/env python3
"""Generate a GPT Image 2.6 PNG or animated GIF and record its provenance."""
from __future__ import annotations

import argparse
import base64
import hashlib
import json
import os
import sys
import urllib.error
import urllib.request
import uuid
from datetime import datetime, timezone
from pathlib import Path

ENDPOINT = "https://api.openai.com/v1/images/generations"
MODELS = {"gpt-image-2.6-sunburst", "gpt-image-2.6-flare"}
QUALITIES = {"low", "medium", "high", "xhigh", "max", "auto"}


def build_payload(kind: str, prompt: str, model: str, quality: str,
                  size: str, frames: int, delay_ms: int) -> dict:
    if kind not in {"image", "gif"}:
        raise ValueError("kind must be image or gif")
    if model not in MODELS:
        raise ValueError(f"unsupported model: {model}")
    if quality not in QUALITIES:
        raise ValueError(f"unsupported quality: {quality}")
    if not prompt.strip():
        raise ValueError("prompt must not be empty")
    if size != "auto":
        try:
            width, height = (int(part) for part in size.lower().split("x", 1))
        except (ValueError, TypeError):
            raise ValueError("size must be auto or WIDTHxHEIGHT") from None
        if width % 16 or height % 16 or max(width, height) > 3840:
            raise ValueError("custom dimensions must be multiples of 16 and no edge may exceed 3840")
        pixels = width * height
        if pixels < 655360 or pixels > 8294400 or max(width, height) / min(width, height) > 3:
            raise ValueError("custom dimensions are outside the supported size/pixel/aspect limits")
    payload = {"model": model, "prompt": prompt, "quality": quality,
               "size": size, "output_format": "png" if kind == "image" else "gif"}
    if kind == "gif":
        if not 2 <= frames <= 16:
            raise ValueError("GIF frame count must be between 2 and 16")
        if not 20 <= delay_ms <= 2000:
            raise ValueError("GIF frame duration must be between 20 and 2000 ms")
        payload.update(frame_count=frames, frame_duration_ms=delay_ms)
    return payload


def call_api(payload: dict, api_key: str) -> bytes:
    request = urllib.request.Request(
        ENDPOINT, data=json.dumps(payload).encode("utf-8"),
        headers={"Authorization": f"Bearer {api_key}", "Content-Type": "application/json"},
        method="POST",
    )
    try:
        with urllib.request.urlopen(request, timeout=240) as response:
            result = json.loads(response.read().decode("utf-8"))
    except urllib.error.HTTPError as exc:
        detail = exc.read().decode("utf-8", errors="replace")
        raise RuntimeError(f"OpenAI Images API returned HTTP {exc.code}: {detail}") from exc
    except urllib.error.URLError as exc:
        raise RuntimeError(f"OpenAI Images API request failed: {exc}") from exc
    try:
        return base64.b64decode(result["data"][0]["b64_json"], validate=True)
    except (KeyError, IndexError, ValueError) as exc:
        raise RuntimeError("API response did not contain a valid base64 image") from exc


def record_asset(root: Path, output: Path, kind: str, prompt: str,
                 model: str, payload: dict) -> dict:
    relative = output.resolve().relative_to(root.resolve()).as_posix()
    digest = hashlib.sha256(output.read_bytes()).hexdigest()
    manifest_path = root / "media_generation" / "assets.manifest.v1.json"
    manifest_path.parent.mkdir(parents=True, exist_ok=True)
    if manifest_path.exists():
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    else:
        manifest = {"schema_version": 1, "assets": []}
    asset = {
        "asset_id": str(uuid.uuid4()), "modality": kind, "file": relative,
        "provider": "OpenAI Images API", "model": model, "prompt": prompt,
        "created_at": datetime.now(timezone.utc).isoformat(),
        "rights_note": "Review source/reference rights and likeness permissions before publication.",
        "review_status": "pending", "sha256": digest,
        "generation_parameters": payload,
    }
    manifest["assets"].append(asset)
    manifest_path.write_text(json.dumps(manifest, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    return asset


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--kind", choices=("image", "gif"), required=True)
    parser.add_argument("--prompt", required=True)
    parser.add_argument("--output", required=True, help="Output path inside the repository")
    parser.add_argument("--model", choices=sorted(MODELS), default="gpt-image-2.6-sunburst")
    parser.add_argument("--quality", choices=sorted(QUALITIES), default="max")
    parser.add_argument("--size", default="1536x1024")
    parser.add_argument("--frames", type=int, default=16)
    parser.add_argument("--delay-ms", type=int, default=80)
    parser.add_argument("--dry-run", action="store_true")
    args = parser.parse_args()
    try:
        payload = build_payload(args.kind, args.prompt, args.model, args.quality,
                                args.size, args.frames, args.delay_ms)
        if args.dry_run:
            print(json.dumps(payload, indent=2, ensure_ascii=False))
            return 0
        api_key = os.environ.get("OPENAI_API_KEY")
        if not api_key:
            raise RuntimeError("Set OPENAI_API_KEY in the environment; never commit API keys.")
        root = Path(__file__).resolve().parents[1]
        output = (root / args.output).resolve()
        output.relative_to(root.resolve())
        output.parent.mkdir(parents=True, exist_ok=True)
        output.write_bytes(call_api(payload, api_key))
        asset = record_asset(root, output, args.kind, args.prompt, args.model, payload)
        print(json.dumps({"status": "generated_pending_review", "asset": asset}, indent=2, ensure_ascii=False))
        return 0
    except (ValueError, OSError, RuntimeError, json.JSONDecodeError) as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
