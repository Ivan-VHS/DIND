"""Small, deterministic DIND project and timebase primitives."""

from __future__ import annotations

from fractions import Fraction
import math
from typing import Any


def frames_to_seconds(frame: int, numerator: int, denominator: int = 1) -> Fraction:
    if type(frame) is not int or frame < 0:
        raise ValueError("frame must be a non-negative integer")
    if type(numerator) is not int or numerator <= 0 or type(denominator) is not int or denominator <= 0:
        raise ValueError("frame-rate numerator and denominator must be positive integers")
    return Fraction(frame * denominator, numerator)


def seconds_to_frames(seconds: Fraction | int | float | str, numerator: int, denominator: int = 1) -> int:
    if type(numerator) is not int or numerator <= 0 or type(denominator) is not int or denominator <= 0:
        raise ValueError("frame-rate numerator and denominator must be positive integers")
    if isinstance(seconds, bool) or (isinstance(seconds, float) and not math.isfinite(seconds)):
        raise ValueError("seconds must be a finite non-negative number")
    value = Fraction(str(seconds)) if isinstance(seconds, float) else Fraction(seconds)
    if value < 0:
        raise ValueError("seconds must be non-negative")
    exact = value * Fraction(numerator, denominator)
    # Decimal timecodes are often serialized with a finite number of digits.
    # A sub-frame tolerance keeps a truncated half-frame (for example
    # 1/48 second written to 18 decimal places at 24 fps) from rounding down.
    half_frame_tolerance = Fraction(1, 10**17)
    adjusted = exact + half_frame_tolerance
    # Round half up without converting to a binary float.
    return (2 * adjusted.numerator + adjusted.denominator) // (2 * adjusted.denominator)


def validate_project(data: Any) -> list[str]:
    errors: list[str] = []
    if not isinstance(data, dict):
        return ["project document must be an object"]
    if data.get("schema") != "dind.project.v1":
        errors.append("schema must be dind.project.v1")
    if not isinstance(data.get("project"), dict):
        errors.append("project metadata is required")
        return errors

    meta = data["project"]
    for key in ("id", "name"):
        if not isinstance(meta.get(key), str) or not meta[key].strip():
            errors.append(f"project.{key} must be a non-empty string")

    width = meta.get("width")
    height = meta.get("height")
    if type(width) is not int or width < 16 or width > 16384:
        errors.append("project.width must be an integer from 16 to 16384")
    if type(height) is not int or height < 16 or height > 16384:
        errors.append("project.height must be an integer from 16 to 16384")

    duration_frames = meta.get("duration_frames")
    if type(duration_frames) is not int or duration_frames < 1:
        errors.append("project.duration_frames must be a positive integer")

    colour_pipeline = meta.get("colour_pipeline")
    if colour_pipeline is not None and colour_pipeline not in {
        "srgb-preview", "acescg-scene-linear", "rec709-display", "rec2020-pq"
    }:
        errors.append("project.colour_pipeline is unsupported")

    fps = meta.get("fps")
    if not isinstance(fps, dict):
        errors.append("project.fps must be a rational frame-rate object")
    else:
        numerator = fps.get("numerator")
        denominator = fps.get("denominator")
        if type(numerator) is not int or numerator <= 0 or numerator > 240000:
            errors.append("project.fps.numerator must be an integer from 1 to 240000")
        if type(denominator) is not int or denominator <= 0 or denominator > 10000:
            errors.append("project.fps.denominator must be an integer from 1 to 10000")

    assets = data.get("assets")
    tracks = data.get("tracks")
    if not isinstance(assets, list):
        errors.append("assets must be an array")
        assets = []
    if not isinstance(tracks, list):
        errors.append("tracks must be an array")
        tracks = []

    asset_ids: set[str] = set()
    for index, asset in enumerate(assets):
        if not isinstance(asset, dict):
            errors.append(f"assets[{index}] must be an object")
            continue
        asset_id = asset.get("id")
        if not isinstance(asset_id, str) or not asset_id:
            errors.append(f"assets[{index}].id is required")
        elif asset_id in asset_ids:
            errors.append(f"duplicate asset id: {asset_id}")
        else:
            asset_ids.add(asset_id)
        if asset.get("kind") not in {"video", "image", "audio", "sequence"}:
            errors.append(f"assets[{index}].kind is unsupported")
        if not isinstance(asset.get("name"), str) or not asset["name"].strip():
            errors.append(f"assets[{index}].name must be a non-empty string")
        if not isinstance(asset.get("uri"), str) or not asset["uri"].strip():
            errors.append(f"assets[{index}].uri must be a non-empty string")
        asset_size = asset.get("size_bytes")
        if asset_size is not None and (type(asset_size) is not int or asset_size < 0):
            errors.append(f"assets[{index}].size_bytes must be a non-negative integer")
        asset_duration = asset.get("duration_frames")
        if asset_duration is not None and (type(asset_duration) is not int or asset_duration < 1):
            errors.append(f"assets[{index}].duration_frames must be a positive integer")
        asset_digest = asset.get("sha256")
        if asset_digest is not None and (
            not isinstance(asset_digest, str) or len(asset_digest) != 64
            or any(character not in "0123456789abcdef" for character in asset_digest)
        ):
            errors.append(f"assets[{index}].sha256 must be a lowercase SHA-256 digest")

    track_ids: set[str] = set()
    clip_ids: set[str] = set()
    for ti, track in enumerate(tracks):
        if not isinstance(track, dict):
            errors.append(f"tracks[{ti}] must be an object")
            continue
        track_id = track.get("id")
        if not isinstance(track_id, str) or not track_id:
            errors.append(f"tracks[{ti}].id is required")
        elif track_id in track_ids:
            errors.append(f"duplicate track id: {track_id}")
        else:
            track_ids.add(track_id)
        if not isinstance(track.get("name"), str) or not track["name"].strip():
            errors.append(f"tracks[{ti}].name must be a non-empty string")
        if track.get("kind") not in {"video", "audio", "animation", "effects"}:
            errors.append(f"tracks[{ti}].kind is unsupported")
        clips = track.get("clips", [])
        if not isinstance(clips, list):
            errors.append(f"tracks[{ti}].clips must be an array")
            continue
        for ci, clip in enumerate(clips):
            prefix = f"tracks[{ti}].clips[{ci}]"
            if not isinstance(clip, dict):
                errors.append(f"{prefix} must be an object")
                continue
            clip_id = clip.get("id")
            if not isinstance(clip_id, str) or not clip_id:
                errors.append(f"{prefix}.id is required")
            elif clip_id in clip_ids:
                errors.append(f"duplicate clip id: {clip_id}")
            else:
                clip_ids.add(clip_id)
            start = clip.get("start_frame")
            length = clip.get("duration_frames")
            if type(start) is not int or start < 0:
                errors.append(f"{prefix}.start_frame must be a non-negative integer")
            if type(length) is not int or length <= 0:
                errors.append(f"{prefix}.duration_frames must be a positive integer")
            if (type(start) is int and start >= 0 and type(length) is int and length > 0
                    and type(duration_frames) is int and start + length > duration_frames):
                errors.append(f"{prefix} extends beyond project.duration_frames")
            source_in = clip.get("source_in_frame")
            if source_in is not None and (type(source_in) is not int or source_in < 0):
                errors.append(f"{prefix}.source_in_frame must be a non-negative integer")
            media_id = clip.get("media_id")
            if media_id is not None and media_id not in asset_ids:
                errors.append(f"{prefix}.media_id references an unknown asset")
            keyframes = clip.get("keyframes", [])
            if not isinstance(keyframes, list):
                errors.append(f"{prefix}.keyframes must be an array")
                continue
            seen_frames: set[int] = set()
            for ki, keyframe in enumerate(keyframes):
                if not isinstance(keyframe, dict):
                    errors.append(f"{prefix}.keyframes[{ki}] must be an object")
                    continue
                frame = keyframe.get("frame")
                if type(frame) is not int or frame < 0:
                    errors.append(f"{prefix}.keyframes[{ki}].frame must be a non-negative integer")
                elif frame in seen_frames:
                    errors.append(f"{prefix} has duplicate keyframe frame {frame}")
                else:
                    seen_frames.add(frame)
                opacity = keyframe.get("opacity", 1)
                if (isinstance(opacity, bool) or not isinstance(opacity, (int, float))
                        or not math.isfinite(opacity) or not 0 <= opacity <= 1):
                    errors.append(f"{prefix}.keyframes[{ki}].opacity must be a finite number between 0 and 1")
                for field in ("x", "y", "scale_x", "scale_y", "rotation_deg"):
                    value = keyframe.get(field)
                    if value is None:
                        continue
                    if isinstance(value, bool) or not isinstance(value, (int, float)) or not math.isfinite(value):
                        errors.append(f"{prefix}.keyframes[{ki}].{field} must be a finite number")
                    elif field in {"scale_x", "scale_y"} and value <= 0:
                        errors.append(f"{prefix}.keyframes[{ki}].{field} must be greater than zero")
    return errors
