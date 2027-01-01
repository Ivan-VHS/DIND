#!/usr/bin/env python3
"""Prepare ChatGPT motion prompts and validate/assemble returned media bundles.

ChatGPT generation itself is performed in the ChatGPT interface. This tool
handles the local, auditable hand-off after the generated assets are saved.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import shutil
import subprocess
import sys
import tempfile
from fractions import Fraction
from pathlib import Path
from typing import Any

BUNDLE_SCHEMA = "ivhs.chatgpt-motion-bundle.v1"
BRIEF_SCHEMA = "ivhs.chatgpt-motion-brief.v1"
ALLOWED_FRAME_SUFFIXES = {".png", ".jpg", ".jpeg", ".webp"}
MAX_FRAMES = 100_000
MAX_DIMENSION = 16_384


class BundleError(ValueError):
    """Raised when a motion brief or generated bundle is unsafe or invalid."""


def _read_json(path: Path) -> dict[str, Any]:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except OSError as exc:
        raise BundleError(f"cannot read {path}: {exc}") from exc
    except json.JSONDecodeError as exc:
        raise BundleError(f"invalid JSON in {path}: {exc}") from exc
    if not isinstance(value, dict):
        raise BundleError("the JSON root must be an object")
    return value


def _positive_int(value: Any, label: str, maximum: int) -> int:
    if isinstance(value, bool) or not isinstance(value, int) or not 1 <= value <= maximum:
        raise BundleError(f"{label} must be an integer from 1 to {maximum}")
    return value


def validate_bundle(manifest_path: Path) -> tuple[dict[str, Any], list[Path]]:
    """Validate manifest shape, safe frame paths, ordering and SHA-256 digests."""
    manifest_path = Path(manifest_path).resolve(strict=True)
    data = _read_json(manifest_path)
    if data.get("schema") != BUNDLE_SCHEMA:
        raise BundleError(f"schema must be {BUNDLE_SCHEMA}")
    for key in ("project_id", "sequence_id"):
        if not isinstance(data.get(key), str) or not data[key].strip():
            raise BundleError(f"{key} must be a non-empty string")

    fps = data.get("fps")
    canvas = data.get("canvas")
    frames = data.get("frames")
    if not isinstance(fps, dict) or not isinstance(canvas, dict):
        raise BundleError("fps and canvas must be objects")
    fps_num = _positive_int(fps.get("num"), "fps.num", 240_000)
    fps_den = _positive_int(fps.get("den"), "fps.den", 100_000)
    if Fraction(fps_num, fps_den) > 240:
        raise BundleError("frame rate must not exceed 240 fps")
    width = _positive_int(canvas.get("width"), "canvas.width", MAX_DIMENSION)
    height = _positive_int(canvas.get("height"), "canvas.height", MAX_DIMENSION)
    if not isinstance(data.get("loop", False), bool):
        raise BundleError("loop must be boolean")
    if not isinstance(frames, list) or not 1 <= len(frames) <= MAX_FRAMES:
        raise BundleError(f"frames must contain between 1 and {MAX_FRAMES} entries")

    root = manifest_path.parent.resolve(strict=True)
    resolved_frames: list[Path] = []
    seen_indices: list[int] = []
    for position, item in enumerate(frames):
        if not isinstance(item, dict):
            raise BundleError(f"frames[{position}] must be an object")
        index = item.get("index")
        if isinstance(index, bool) or not isinstance(index, int) or index < 0:
            raise BundleError(f"frames[{position}].index must be a non-negative integer")
        seen_indices.append(index)

        raw_path = item.get("path")
        if not isinstance(raw_path, str) or not raw_path.strip():
            raise BundleError(f"frames[{position}].path must be a non-empty relative path")
        relative = Path(raw_path)
        if relative.is_absolute() or ".." in relative.parts:
            raise BundleError(f"unsafe frame path: {raw_path}")
        if relative.suffix.lower() not in ALLOWED_FRAME_SUFFIXES:
            raise BundleError(f"unsupported frame format: {relative.suffix}")
        candidate = (root / relative).resolve(strict=True)
        try:
            candidate.relative_to(root)
        except ValueError as exc:
            raise BundleError(f"unsafe frame path escapes bundle root: {raw_path}") from exc
        if not candidate.is_file():
            raise BundleError(f"frame is not a regular file: {raw_path}")

        digest = item.get("sha256")
        if not isinstance(digest, str) or len(digest) != 64 or any(c not in "0123456789abcdef" for c in digest):
            raise BundleError(f"frames[{position}].sha256 must be a lowercase SHA-256 hex digest")
        actual = hashlib.sha256(candidate.read_bytes()).hexdigest()
        if actual != digest:
            raise BundleError(f"sha256 mismatch for frame {index}: {raw_path}")
        resolved_frames.append(candidate)

    if seen_indices != list(range(len(frames))):
        raise BundleError("frame indices must be ordered and contiguous from zero")
    data["_validated_width"] = width
    data["_validated_height"] = height
    data["_fps_fraction"] = Fraction(fps_num, fps_den)
    return data, resolved_frames


def build_chatgpt_prompt(brief: dict[str, Any]) -> str:
    """Compile a concise, structured prompt for manual use in ChatGPT."""
    if brief.get("schema") != BRIEF_SCHEMA:
        raise BundleError(f"brief schema must be {BRIEF_SCHEMA}")
    required = ("project", "subject", "action", "scene", "camera", "visual_style", "palette", "continuity_anchor")
    for key in required:
        if not isinstance(brief.get(key), str) or not brief[key].strip():
            raise BundleError(f"{key} must be a non-empty string")
    target = brief.get("target")
    if target not in {"gif", "video"}:
        raise BundleError("target must be 'gif' or 'video'")
    duration = brief.get("duration_seconds")
    if isinstance(duration, bool) or not isinstance(duration, (int, float)) or not 0 < duration <= 180:
        raise BundleError("duration_seconds must be greater than 0 and at most 180")
    aspect = brief.get("aspect_ratio", "16:9")
    preserve = brief.get("preserve", [])
    avoid = brief.get("avoid", [])
    for label, values in (("preserve", preserve), ("avoid", avoid)):
        if not isinstance(values, list) or any(not isinstance(v, str) or not v.strip() for v in values):
            raise BundleError(f"{label} must be a list of non-empty strings")

    lines = [
        f"# ChatGPT {target.upper()} generation brief — {brief['project']}",
        "",
        "Create the requested motion asset. Treat this brief as the single source of truth.",
        f"**Output:** {target.upper()} | **Duration:** {duration}s | **Aspect ratio:** {aspect}",
        f"**Subject:** {brief['subject']}",
        f"**Action:** {brief['action']}",
        f"**Scene:** {brief['scene']}",
        f"**Camera:** {brief['camera']}",
        f"**Visual style:** {brief['visual_style']}",
        f"**Palette:** {brief['palette']}",
        f"**Continuity anchor:** {brief['continuity_anchor']}",
        "",
        "## Required continuity",
        "Keep identity, proportions, costume, materials, lighting direction, palette, background geometry and camera geography stable unless the action explicitly changes them.",
    ]
    lines.extend(f"- {value}" for value in preserve)
    lines.extend(["", "## NEGATIVE CONSTRAINTS"])
    lines.extend(f"- Do not include: {value}." for value in avoid)
    lines.extend([
        "",
        "## Motion and delivery rules",
        "Use one readable primary action, clear anticipation, a controlled key pose, follow-through and a stable settle. Avoid accidental camera cuts, extra subjects, flicker, morphing anatomy, changing logos or invented text.",
    ])
    if target == "gif":
        lines.append("For a seamless loop, make the last pose and motion phase connect naturally to the first frame; avoid a visible jump at the seam. If direct animated-GIF output is unavailable, return a uniform spritesheet with equal-sized cells, no gutters, borders, labels or cell numbering so it can be assembled locally.")
    else:
        lines.append("Prefer a single coherent shot unless the brief explicitly lists cuts. Keep motion physically legible and preserve temporal identity between frames. If native video output is unavailable, return a numbered frame sequence and its exact timing plan.")
    lines.extend([
        "",
        "Do not claim that a file was exported unless it is actually attached. Do not invent metadata, model versions or measurements. Return a brief note describing any limitation.",
    ])
    return "\n".join(lines) + "\n"


def assemble_gif(manifest_path: Path, output_path: Path) -> Path:
    data, paths = validate_bundle(manifest_path)
    try:
        from PIL import Image  # optional dependency, required only for GIF assembly
    except ImportError as exc:
        raise BundleError("GIF assembly requires Pillow: python -m pip install Pillow") from exc

    images = []
    try:
        for path in paths:
            with Image.open(path) as source:
                image = source.convert("RGBA")
                if image.size != (data["_validated_width"], data["_validated_height"]):
                    raise BundleError(f"frame dimensions differ from manifest: {path.name}")
                images.append(image.copy())
        if not images:
            raise BundleError("no frames to assemble")
        fps = data["_fps_fraction"]
        duration_ms = max(1, round(1000 * fps.denominator / fps.numerator))
        output_path = Path(output_path).resolve()
        output_path.parent.mkdir(parents=True, exist_ok=True)
        first, *rest = images
        first.save(
            output_path,
            format="GIF",
            save_all=True,
            append_images=rest,
            duration=duration_ms,
            loop=0 if data.get("loop", False) else 1,
            disposal=2,
            optimize=False,
        )
        return output_path
    finally:
        for image in images:
            image.close()


def _ffconcat_quote(path: Path) -> str:
    value = str(path.resolve())
    return value.replace("\\", "\\\\").replace("'", "'\\''")


def assemble_mp4(manifest_path: Path, output_path: Path, ffmpeg: str = "ffmpeg") -> Path:
    data, paths = validate_bundle(manifest_path)
    executable = shutil.which(ffmpeg)
    if executable is None:
        raise BundleError(f"FFmpeg executable not found: {ffmpeg}")
    fps: Fraction = data["_fps_fraction"]
    frame_duration = float(1 / fps)
    output_path = Path(output_path).resolve()
    output_path.parent.mkdir(parents=True, exist_ok=True)

    with tempfile.TemporaryDirectory(prefix="chatgpt-motion-") as tmp:
        concat_file = Path(tmp) / "frames.ffconcat"
        rows = ["ffconcat version 1.0"]
        for frame in paths:
            rows.append(f"file '{_ffconcat_quote(frame)}'")
            rows.append(f"duration {frame_duration:.12f}")
        rows.append(f"file '{_ffconcat_quote(paths[-1])}'")
        concat_file.write_text("\n".join(rows) + "\n", encoding="utf-8")
        command = [
            executable, "-hide_banner", "-loglevel", "error", "-y",
            "-f", "concat", "-safe", "0", "-i", str(concat_file),
            "-vsync", "vfr", "-pix_fmt", "yuv420p", "-movflags", "+faststart",
            "-an", str(output_path),
        ]
        result = subprocess.run(command, capture_output=True, text=True, check=False)
        if result.returncode != 0:
            detail = result.stderr.strip() or f"FFmpeg exited with {result.returncode}"
            raise BundleError(f"FFmpeg failed: {detail}")
    return output_path


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="ChatGPT motion prompt and media bundle tools")
    sub = parser.add_subparsers(dest="command", required=True)

    prompt_parser = sub.add_parser("prompt", help="compile a JSON brief into a ChatGPT prompt")
    prompt_parser.add_argument("--brief", required=True, type=Path)
    prompt_parser.add_argument("--output", type=Path)

    validate_parser = sub.add_parser("validate", help="verify frame paths, order and SHA-256 hashes")
    validate_parser.add_argument("--bundle", required=True, type=Path)

    gif_parser = sub.add_parser("gif", help="assemble a GIF from verified frames (requires Pillow)")
    gif_parser.add_argument("--bundle", required=True, type=Path)
    gif_parser.add_argument("--output", required=True, type=Path)

    mp4_parser = sub.add_parser("mp4", help="assemble an MP4 from verified frames (requires FFmpeg)")
    mp4_parser.add_argument("--bundle", required=True, type=Path)
    mp4_parser.add_argument("--output", required=True, type=Path)
    mp4_parser.add_argument("--ffmpeg", default="ffmpeg")

    args = parser.parse_args(argv)
    try:
        if args.command == "prompt":
            prompt = build_chatgpt_prompt(_read_json(args.brief))
            if args.output:
                args.output.parent.mkdir(parents=True, exist_ok=True)
                args.output.write_text(prompt, encoding="utf-8")
            else:
                sys.stdout.write(prompt)
            return 0
        if args.command == "validate":
            data, frames = validate_bundle(args.bundle)
            print(f"CHATGPT_MOTION_BUNDLE:PASS frames={len(frames)} canvas={data['canvas']['width']}x{data['canvas']['height']} fps={data['fps']['num']}/{data['fps']['den']}")
            return 0
        if args.command == "gif":
            output = assemble_gif(args.bundle, args.output)
        else:
            output = assemble_mp4(args.bundle, args.output, args.ffmpeg)
        print(f"CHATGPT_MOTION_EXPORT:PASS {output}")
        return 0
    except (BundleError, OSError) as exc:
        print(f"CHATGPT_MOTION_ERROR: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
