#!/usr/bin/env python3
"""Strictly offline DIND frame inference through the installed Reaper ImageForge runtime."""
from __future__ import annotations

import argparse
import contextlib
import hashlib
import json
import os
import re
import shutil
import socket
import sys
import struct
import zlib
from dataclasses import dataclass
from pathlib import Path, PurePosixPath
from typing import Any, Callable


class OfflineInferenceError(RuntimeError):
    """A local input, model, inference or output integrity error."""


SUPPORTED_TASKS = {"text2img", "img2img", "inpaint", "outpaint", "upscale", "controlnet"}
FORBIDDEN_FIELDS = {
    "api_key", "apikey", "authorization", "bearer_token", "access_token",
    "captcha_token", "base_url", "remote_url", "endpoint", "cloud_provider",
    "telemetry_url",
}


@dataclass(frozen=True)
class LocalModel:
    model_id: str
    path: Path
    tasks: tuple[str, ...]

    def supports(self, task: str) -> bool:
        return task in self.tasks


def set_offline_environment() -> None:
    """Disable Hub/model telemetry and all automatic online fallbacks."""
    for key, value in {
        "HF_HUB_OFFLINE": "1",
        "TRANSFORMERS_OFFLINE": "1",
        "DIFFUSERS_OFFLINE": "1",
        "HF_HUB_DISABLE_TELEMETRY": "1",
        "DO_NOT_TRACK": "1",
        "WANDB_DISABLED": "true",
        "COMET_DISABLE_AUTO_LOGGING": "1",
        "NO_ALBUMENTATIONS_UPDATE": "1",
        "DISABLE_TELEMETRY": "1",
    }.items():
        os.environ[key] = value


@contextlib.contextmanager
def block_network():
    """Reject TCP and DNS while inference runs; local filesystem/Unix sockets remain available."""
    original_connect = socket.socket.connect
    original_connect_ex = socket.socket.connect_ex
    original_sendto = socket.socket.sendto
    original_getaddrinfo = socket.getaddrinfo

    def deny_connect(sock: socket.socket, address: Any) -> Any:
        if sock.family in (socket.AF_INET, socket.AF_INET6):
            raise OfflineInferenceError("Offline policy blocked a TCP network connection.")
        return original_connect(sock, address)

    def deny_connect_ex(sock: socket.socket, address: Any) -> Any:
        if sock.family in (socket.AF_INET, socket.AF_INET6):
            raise OfflineInferenceError("Offline policy blocked a TCP network connection.")
        return original_connect_ex(sock, address)

    def deny_sendto(sock: socket.socket, data: bytes, address: Any) -> Any:
        if sock.family in (socket.AF_INET, socket.AF_INET6):
            raise OfflineInferenceError("Offline policy blocked a UDP network send.")
        return original_sendto(sock, data, address)

    def deny_dns(*_args: Any, **_kwargs: Any) -> Any:
        raise OfflineInferenceError("Offline policy blocked DNS resolution.")

    socket.socket.connect = deny_connect
    socket.socket.connect_ex = deny_connect_ex
    socket.socket.sendto = deny_sendto
    socket.getaddrinfo = deny_dns
    try:
        yield
    finally:
        socket.socket.connect = original_connect
        socket.socket.connect_ex = original_connect_ex
        socket.socket.sendto = original_sendto
        socket.getaddrinfo = original_getaddrinfo


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def _read_json(path: Path) -> dict[str, Any]:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise OfflineInferenceError(f"Could not read JSON {path}: {exc}") from exc
    if not isinstance(value, dict):
        raise OfflineInferenceError(f"Expected a JSON object in {path}.")
    return value


def _plain_directory(value: str, label: str) -> Path:
    raw = Path(value).expanduser()
    if raw.is_symlink():
        raise OfflineInferenceError(f"{label} must not be a symlink: {raw}")
    resolved = raw.resolve()
    if not resolved.exists() or not resolved.is_dir():
        raise OfflineInferenceError(f"{label} directory does not exist: {resolved}")
    return resolved


def safe_child(root: Path, value: str, *, must_exist: bool = False, label: str = "path") -> Path:
    if not isinstance(value, str) or not value.strip():
        raise OfflineInferenceError(f"{label} must be a non-empty relative path.")
    relative = PurePosixPath(value.replace("\\", "/"))
    if relative.is_absolute() or any(part in {"", ".", ".."} for part in relative.parts):
        raise OfflineInferenceError(f"{label} must stay beneath its configured root: {value}")
    candidate = root.joinpath(*relative.parts)
    current = root
    for part in relative.parts:
        current = current / part
        if current.is_symlink():
            raise OfflineInferenceError(f"{label} must not traverse symlinks: {value}")
    resolved = candidate.resolve()
    try:
        resolved.relative_to(root.resolve())
    except ValueError as exc:
        raise OfflineInferenceError(f"{label} escapes its configured root: {value}") from exc
    if must_exist and not resolved.is_file():
        raise OfflineInferenceError(f"{label} file does not exist: {resolved}")
    return resolved


def discover_local_models(models_dir: Path) -> list[LocalModel]:
    models: list[LocalModel] = []
    seen: set[str] = set()
    for folder in sorted(models_dir.iterdir(), key=lambda item: item.name.casefold()):
        if folder.is_symlink() or not folder.is_dir():
            continue
        manifest_path = folder / "imageforge.json"
        index_path = folder / "model_index.json"
        if not manifest_path.is_file() and not index_path.is_file():
            continue
        if manifest_path.is_file():
            data = _read_json(manifest_path)
            model_id = str(data.get("id", folder.name)).strip()
            tasks_raw = data.get("tasks", ["text2img"])
        else:
            model_id, tasks_raw = folder.name, ["text2img"]
        if not model_id or model_id in seen:
            raise OfflineInferenceError(f"Duplicate or empty local model ID: {model_id!r}")
        if not isinstance(tasks_raw, list):
            raise OfflineInferenceError(f"Model {model_id} tasks must be an array.")
        tasks = tuple(dict.fromkeys(str(item) for item in tasks_raw))
        pipeline = data.get("pipeline")
        pipelines = data.get("pipelines", {})
        if pipeline is not None and not re.fullmatch(r"[A-Za-z][A-Za-z0-9]*Pipeline", str(pipeline)):
            raise OfflineInferenceError(f"Model {model_id} has an invalid Diffusers pipeline name.")
        if not isinstance(pipelines, dict):
            raise OfflineInferenceError(f"Model {model_id} pipelines must be a task-to-class object.")
        for task_name, pipeline_name in pipelines.items():
            if task_name not in SUPPORTED_TASKS or not re.fullmatch(r"[A-Za-z][A-Za-z0-9]*Pipeline", str(pipeline_name)):
                raise OfflineInferenceError(f"Model {model_id} has an invalid task pipeline mapping.")
        variant = data.get("variant")
        if variant is not None and not re.fullmatch(r"[A-Za-z0-9_-]{1,32}", str(variant)):
            raise OfflineInferenceError(f"Model {model_id} has an invalid weight variant.")
        unsupported = set(tasks) - SUPPORTED_TASKS
        if unsupported:
            raise OfflineInferenceError(f"Model {model_id} declares unsupported tasks: {sorted(unsupported)}")
        seen.add(model_id)
        models.append(LocalModel(model_id, folder.resolve(), tasks))
    return models


def _model_inventory(model: LocalModel) -> list[Path]:
    root = model.path.resolve()
    if root.is_symlink() or not (root / "model_index.json").is_file():
        raise OfflineInferenceError(
            f"Model {model.model_id} is not a complete Diffusers directory (model_index.json is required)."
        )
    weights = sorted(root.rglob("*.safetensors"))
    if not weights:
        raise OfflineInferenceError(f"Model {model.model_id} contains no local Safetensors weights.")
    for path in weights:
        if path.is_symlink():
            raise OfflineInferenceError(f"Model weights must not be symlinks: {path}")
        try:
            path.resolve().relative_to(root)
        except ValueError as exc:
            raise OfflineInferenceError(f"Model weight escapes its model directory: {path}") from exc
    inventory = [root / "model_index.json"]
    manifest = root / "imageforge.json"
    if manifest.is_file():
        inventory.append(manifest)
    inventory.extend(weights)
    for path in inventory:
        if path.is_symlink():
            raise OfflineInferenceError(f"Model metadata and weights must not be symlinks: {path}")
        try:
            path.resolve().relative_to(root)
        except ValueError as exc:
            raise OfflineInferenceError(f"Model file escapes its model directory: {path}") from exc
    return sorted(set(inventory))


def create_model_lock(models_dir: Path, selected_ids: set[str] | None = None) -> dict[str, Any]:
    models = discover_local_models(models_dir)
    if selected_ids:
        models = [item for item in models if item.model_id in selected_ids]
    if not models:
        raise OfflineInferenceError("No eligible local ImageForge models were found to lock.")
    records = []
    for model in models:
        inventory = _model_inventory(model)
        records.append({
            "model_id": model.model_id,
            "directory": model.path.name,
            "files": [
                {
                    "path": path.relative_to(model.path).as_posix(),
                    "bytes": path.stat().st_size,
                    "sha256": sha256_file(path),
                }
                for path in inventory
            ],
            "weight_count": sum(path.suffix.lower() == ".safetensors" for path in inventory),
        })
    return {
        "schema": "dind.local_model_lock.v1",
        "model_store": str(models_dir.resolve()),
        "models": records,
    }


def write_model_lock(models_dir: Path, output: Path) -> dict[str, Any]:
    lock = create_model_lock(models_dir)
    output = output.expanduser().resolve()
    try:
        output.relative_to(models_dir.resolve())
    except ValueError as exc:
        raise OfflineInferenceError("Model lock output must remain inside the local model store.") from exc
    output.parent.mkdir(parents=True, exist_ok=True)
    if output.exists() or output.is_symlink():
        raise OfflineInferenceError(f"Refusing to overwrite an existing model lock: {output}")
    temporary = output.with_name(output.name + ".tmp")
    try:
        with temporary.open("x", encoding="utf-8") as stream:
            stream.write(json.dumps(lock, ensure_ascii=False, indent=2) + "\n")
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary, output)
    finally:
        temporary.unlink(missing_ok=True)
    return lock


def verify_model_lock(models_dir: Path, model_id: str, lock_path: Path) -> LocalModel:
    lock = _read_json(lock_path)
    if lock.get("schema") != "dind.local_model_lock.v1":
        raise OfflineInferenceError("Unsupported local model lock schema.")
    if Path(str(lock.get("model_store", ""))).resolve() != models_dir.resolve():
        raise OfflineInferenceError("Model lock belongs to a different model store.")
    records = [item for item in lock.get("models", []) if isinstance(item, dict) and item.get("model_id") == model_id]
    if len(records) != 1:
        raise OfflineInferenceError(f"Model {model_id!r} is not uniquely present in the SHA-256 lock.")
    models = [item for item in discover_local_models(models_dir) if item.model_id == model_id]
    if len(models) != 1:
        raise OfflineInferenceError(f"Local model {model_id!r} is not uniquely installed.")
    model = models[0]
    record = records[0]
    if record.get("directory") != model.path.name:
        raise OfflineInferenceError("Model directory no longer matches the SHA-256 lock.")
    locked = record.get("files")
    if not isinstance(locked, list) or not locked:
        raise OfflineInferenceError("Model lock has no file entries.")
    locked_paths: set[str] = set()
    for item in locked:
        if not isinstance(item, dict):
            raise OfflineInferenceError("Malformed model lock file record.")
        relative = item.get("path")
        path = safe_child(model.path, relative, must_exist=True, label="locked model file")
        if relative in locked_paths:
            raise OfflineInferenceError(f"Duplicate path in model lock: {relative}")
        locked_paths.add(relative)
        if type(item.get("bytes")) is not int or path.stat().st_size != item["bytes"]:
            raise OfflineInferenceError(f"Model file size changed since lock creation: {relative}")
        if not re.fullmatch(r"[0-9a-f]{64}", str(item.get("sha256", ""))):
            raise OfflineInferenceError(f"Invalid SHA-256 for model file: {relative}")
        if sha256_file(path) != item["sha256"]:
            raise OfflineInferenceError(f"Model file checksum mismatch: {relative}")
    current = {path.relative_to(model.path).as_posix() for path in _model_inventory(model)}
    if current != locked_paths:
        raise OfflineInferenceError("Local model file inventory changed since SHA-256 lock creation.")
    return model


def _reject_remote_or_secret_fields(value: Any, location: str = "manifest") -> None:
    if isinstance(value, dict):
        for key, item in value.items():
            normalized = str(key).lower().replace("-", "_")
            if normalized in FORBIDDEN_FIELDS:
                raise OfflineInferenceError(f"Forbidden remote/secret field: {location}.{key}")
            _reject_remote_or_secret_fields(item, f"{location}.{key}")
    elif isinstance(value, list):
        for index, item in enumerate(value):
            _reject_remote_or_secret_fields(item, f"{location}[{index}]")


def validate_manifest(manifest: dict[str, Any]) -> tuple[Path, Path, Path, dict[str, Any]]:
    if not isinstance(manifest, dict) or manifest.get("schema") != "dind.offline_inference_request.v1":
        raise OfflineInferenceError("Expected schema dind.offline_inference_request.v1.")
    _reject_remote_or_secret_fields(manifest)
    expected_policy = {
        "network_access": False, "outbound_tcp": False, "dns": False,
        "telemetry": False, "cloud_providers": False, "api_keys": False,
        "captcha": False, "remote_model_downloads": False, "remote_code": False,
    }
    policy = manifest.get("policy")
    if not isinstance(policy, dict) or any(policy.get(key) is not False for key in expected_policy):
        raise OfflineInferenceError("Manifest does not carry the complete strict-offline policy.")
    project_id = manifest.get("project_id")
    if not isinstance(project_id, str) or not re.fullmatch(r"[A-Za-z0-9._-]{1,80}", project_id):
        raise OfflineInferenceError("project_id must contain 1..80 letters, digits, dot, underscore or hyphen.")
    project_root = _plain_directory(str(manifest.get("project_root", "")), "project_root")
    model = manifest.get("model")
    profile = manifest.get("profile")
    frames = manifest.get("frames")
    if not isinstance(model, dict) or not isinstance(profile, dict) or not isinstance(frames, list) or not frames:
        raise OfflineInferenceError("Manifest requires model, profile and at least one frame.")
    if model.get("backend") != "reaper.imageforge.diffusers.safetensors" or model.get("format") != "diffusers-safetensors":
        raise OfflineInferenceError("Only the local Reaper ImageForge Diffusers/Safetensors backend is enabled.")
    model_id = model.get("model_id")
    if not isinstance(model_id, str) or not model_id.strip():
        raise OfflineInferenceError("A local model_id is required.")
    model_store = _plain_directory(str(model.get("model_store", "")), "model_store")
    output_dir = safe_child(project_root, str(profile.get("output_dir", "")), label="output_dir")
    if output_dir.exists():
        raise OfflineInferenceError(f"Output directory already exists; refusing to overwrite: {output_dir}")
    if profile.get("device") not in {"auto", "cuda", "mps", "cpu"}:
        raise OfflineInferenceError("Device must be auto, cuda, mps or cpu.")
    if type(profile.get("low_vram")) is not bool:
        raise OfflineInferenceError("low_vram must be boolean.")
    for field, minimum, maximum in (("width", 64, 4096), ("height", 64, 4096), ("steps", 1, 150)):
        value = profile.get(field)
        if type(value) is not int or not minimum <= value <= maximum:
            raise OfflineInferenceError(f"profile.{field} must be an integer in {minimum}..{maximum}.")
    if profile["width"] % 8 or profile["height"] % 8:
        raise OfflineInferenceError("Frame width and height must be multiples of eight.")
    guidance = profile.get("guidance_scale")
    if isinstance(guidance, bool) or not isinstance(guidance, (int, float)) or not 0 <= guidance <= 30:
        raise OfflineInferenceError("guidance_scale must be numeric in 0..30.")
    if profile.get("scheduler", "dpmpp") not in {"default", "dpmpp", "euler", "ddim", "unipc"}:
        raise OfflineInferenceError("Unsupported ImageForge scheduler.")
    strength = profile.get("strength", 0.65)
    if isinstance(strength, bool) or not isinstance(strength, (int, float)) or not 0 < strength <= 1:
        raise OfflineInferenceError("profile.strength must be numeric in (0, 1].")
    base_seed, stride = profile.get("base_seed"), profile.get("seed_stride")
    if type(base_seed) is not int or not 0 <= base_seed <= 2**64 - 1:
        raise OfflineInferenceError("base_seed must be an unsigned 64-bit integer.")
    if type(stride) is not int or stride < 1:
        raise OfflineInferenceError("seed_stride must be a positive integer.")
    if not isinstance(manifest.get("approval_ref"), str) or not manifest["approval_ref"].strip():
        raise OfflineInferenceError("An explicit approval_ref is required.")
    previous_index = -1
    seen_ids: set[str] = set()
    for position, frame in enumerate(frames):
        if not isinstance(frame, dict):
            raise OfflineInferenceError("Every frame must be an object.")
        index, frame_id = frame.get("frame_index"), frame.get("frame_id")
        if type(index) is not int or index < 0 or index <= previous_index:
            raise OfflineInferenceError("Frame indices must be unique, increasing non-negative integers.")
        if not isinstance(frame_id, str) or not re.fullmatch(r"[A-Za-z0-9._-]{1,80}", frame_id) or frame_id in seen_ids:
            raise OfflineInferenceError("frame_id must be unique and contain only letters, digits, dot, underscore or hyphen.")
        if not isinstance(frame.get("prompt"), str) or not frame["prompt"].strip():
            raise OfflineInferenceError(f"Frame {frame_id} requires a prompt.")
        task = frame.get("task")
        if task not in SUPPORTED_TASKS:
            raise OfflineInferenceError(f"Frame {frame_id} uses an unsupported ImageForge task.")
        expected_seed = base_seed + index * stride
        if type(frame.get("seed")) is not int or frame["seed"] != expected_seed or expected_seed > 2**64 - 1:
            raise OfflineInferenceError(f"Frame {frame_id} seed does not match the deterministic seed schedule.")
        source = frame.get("source_image")
        if task == "text2img":
            if source not in (None, ""):
                raise OfflineInferenceError("text2img frames must not specify source_image.")
        elif task in {"img2img", "inpaint", "outpaint", "upscale"}:
            if not isinstance(source, str) or not source.strip():
                raise OfflineInferenceError(f"{task} frame requires source_image.")
            if source == "@previous" and position == 0:
                raise OfflineInferenceError("@previous cannot be used by the first frame.")
            if source != "@previous":
                safe_child(project_root, source, must_exist=True, label=f"{frame_id}.source_image")
        elif task == "controlnet":
            if not isinstance(frame.get("control_image"), str) or not frame["control_image"].strip():
                raise OfflineInferenceError("ControlNet frame requires control_image.")
            safe_child(project_root, frame["control_image"], must_exist=True, label=f"{frame_id}.control_image")
        if task == "inpaint":
            safe_child(project_root, str(frame.get("mask", "")), must_exist=True, label=f"{frame_id}.mask")
        if task == "controlnet":
            safe_child(project_root, frame["control_image"], must_exist=True, label=f"{frame_id}.control_image")
        if frame.get("lora"):
            safe_child(project_root, str(frame["lora"]), must_exist=True, label=f"{frame_id}.lora")
        for field, minimum, maximum in (("width", 64, 4096), ("height", 64, 4096), ("steps", 1, 150)):
            value = frame.get(field)
            if value is not None and (type(value) is not int or not minimum <= value <= maximum):
                raise OfflineInferenceError(f"{frame_id}.{field} is outside its supported range.")
        if frame.get("scheduler", profile.get("scheduler", "dpmpp")) not in {"default", "dpmpp", "euler", "ddim", "unipc"}:
            raise OfflineInferenceError(f"{frame_id} uses an unsupported scheduler.")
        frame_guidance = frame.get("guidance_scale", profile["guidance_scale"])
        if isinstance(frame_guidance, bool) or not isinstance(frame_guidance, (int, float)) or not 0 <= frame_guidance <= 30:
            raise OfflineInferenceError(f"{frame_id}.guidance_scale must be numeric in 0..30.")
        frame_strength = frame.get("strength", profile.get("strength", 0.65))
        if isinstance(frame_strength, bool) or not isinstance(frame_strength, (int, float)) or not 0 < frame_strength <= 1:
            raise OfflineInferenceError(f"{frame_id}.strength must be numeric in (0, 1].")
        if frame.get("width", profile["width"]) % 8 or frame.get("height", profile["height"]) % 8:
            raise OfflineInferenceError(f"{frame_id} dimensions must be multiples of eight.")
        previous_index = index
        seen_ids.add(frame_id)
    lock_path_value = model.get("lock_file", ".dind-model-lock.json")
    lock_path = safe_child(model_store, str(lock_path_value), must_exist=True, label="model lock file")
    return project_root, model_store, output_dir, {"model": model, "profile": profile, "frames": frames, "lock_path": lock_path}


def dry_run(manifest: dict[str, Any]) -> dict[str, Any]:
    _project_root, model_store, output_dir, normalized = validate_manifest(manifest)
    model = verify_model_lock(model_store, normalized["model"]["model_id"], normalized["lock_path"])
    unsupported = sorted({item["task"] for item in normalized["frames"] if not model.supports(item["task"])})
    if unsupported:
        raise OfflineInferenceError(f"Model {model.model_id} does not declare support for: {', '.join(unsupported)}")
    return {
        "status": "DRY_RUN_PASSED",
        "project_id": manifest["project_id"],
        "model_id": model.model_id,
        "model_path": str(model.path),
        "frame_count": len(normalized["frames"]),
        "frame_range": [normalized["frames"][0]["frame_index"], normalized["frames"][-1]["frame_index"]],
        "tasks": sorted({item["task"] for item in normalized["frames"]}),
        "output_dir": str(output_dir),
        "network": "blocked",
        "telemetry": "disabled",
        "model_lock": str(normalized["lock_path"]),
        "execution": "not_started",
    }


def configure_deterministic_torch() -> None:
    try:
        import torch
    except ImportError as exc:
        raise OfflineInferenceError("PyTorch is missing; install the Reaper runtime with its [imageforge] extra.") from exc
    try:
        torch.use_deterministic_algorithms(True)
        backend = getattr(torch.backends, "cudnn", None)
        if backend is not None:
            backend.deterministic = True
            backend.benchmark = False
    except Exception as exc:
        raise OfflineInferenceError(f"Could not enable deterministic PyTorch execution: {exc}") from exc




def validate_png(path: Path, expected_width: int, expected_height: int) -> None:
    """Validate PNG chunk CRCs, dimensions and the complete IDAT zlib stream using stdlib only."""
    signature = b"\\x89PNG\\r\\n\\x1a\\n"
    channels_by_type = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}
    with path.open("rb") as stream:
        if stream.read(8) != signature:
            raise OfflineInferenceError("PNG signature is invalid.")
        got_ihdr = False
        got_idat = False
        idat_closed = False
        got_iend = False
        expected_bytes: int | None = None
        decoded_bytes = 0
        decompressor = zlib.decompressobj()
        while not got_iend:
            header = stream.read(8)
            if len(header) != 8:
                raise OfflineInferenceError("PNG ended before IEND.")
            chunk_length, chunk_type = struct.unpack(">I4s", header)
            if chunk_length > 1_073_741_824:
                raise OfflineInferenceError("PNG chunk exceeds the 1 GiB safety limit.")
            crc = zlib.crc32(chunk_type)
            if chunk_type == b"IHDR":
                if got_ihdr or got_idat or chunk_length != 13:
                    raise OfflineInferenceError("PNG IHDR ordering or length is invalid.")
                data = stream.read(13)
                if len(data) != 13:
                    raise OfflineInferenceError("PNG IHDR is truncated.")
                crc = zlib.crc32(data, crc)
                width, height, bit_depth, color_type, compression, filter_method, interlace = struct.unpack(">IIBBBBB", data)
                if width != expected_width or height != expected_height:
                    raise OfflineInferenceError("PNG IHDR dimensions do not match the requested frame.")
                if width < 1 or height < 1 or color_type not in channels_by_type:
                    raise OfflineInferenceError("PNG pixel format is unsupported.")
                if bit_depth not in {8, 16} or compression != 0 or filter_method != 0 or interlace != 0:
                    raise OfflineInferenceError("PNG bit depth, compression, filter or interlace mode is unsupported.")
                row_bytes = (width * channels_by_type[color_type] * bit_depth + 7) // 8
                expected_bytes = height * (row_bytes + 1)
                got_ihdr = True
            elif chunk_type == b"IDAT":
                if not got_ihdr or idat_closed or expected_bytes is None:
                    raise OfflineInferenceError("PNG IDAT ordering is invalid.")
                got_idat = True
                remaining = chunk_length
                while remaining:
                    piece = stream.read(min(65536, remaining))
                    if not piece:
                        raise OfflineInferenceError("PNG IDAT is truncated.")
                    remaining -= len(piece)
                    crc = zlib.crc32(piece, crc)
                    try:
                        decoded = decompressor.decompress(piece, expected_bytes + 1 - decoded_bytes)
                    except zlib.error as exc:
                        raise OfflineInferenceError(f"PNG IDAT zlib stream is invalid: {exc}") from exc
                    decoded_bytes += len(decoded)
                    if decoded_bytes > expected_bytes or decompressor.unconsumed_tail:
                        raise OfflineInferenceError("PNG expands beyond its declared dimensions.")
            else:
                if chunk_type == b"IEND":
                    if chunk_length != 0 or not got_idat:
                        raise OfflineInferenceError("PNG IEND is invalid or appears before IDAT.")
                    got_iend = True
                elif got_idat:
                    idat_closed = True
                remaining = chunk_length
                while remaining:
                    piece = stream.read(min(65536, remaining))
                    if not piece:
                        raise OfflineInferenceError("PNG chunk is truncated.")
                    remaining -= len(piece)
                    crc = zlib.crc32(piece, crc)
            crc_bytes = stream.read(4)
            if len(crc_bytes) != 4 or struct.unpack(">I", crc_bytes)[0] != (crc & 0xFFFFFFFF):
                raise OfflineInferenceError("PNG chunk CRC mismatch.")
            if chunk_type == b"IEND":
                break
        if stream.read(1):
            raise OfflineInferenceError("Unexpected trailing bytes after PNG IEND.")
        try:
            tail = decompressor.flush()
        except zlib.error as exc:
            raise OfflineInferenceError(f"PNG IDAT zlib stream could not finish: {exc}") from exc
        decoded_bytes += len(tail)
        if not got_ihdr or not got_idat or expected_bytes is None:
            raise OfflineInferenceError("PNG is missing IHDR or IDAT.")
        if not decompressor.eof or decoded_bytes != expected_bytes:
            raise OfflineInferenceError("PNG IDAT stream is incomplete or has an invalid decoded size.")


def execute(manifest: dict[str, Any], run_id: str, engine_factory: Callable[..., Any] | None = None) -> dict[str, Any]:
    project_root, model_store, output_dir, normalized = validate_manifest(manifest)
    model = verify_model_lock(model_store, normalized["model"]["model_id"], normalized["lock_path"])
    frames = normalized["frames"]
    unsupported = sorted({item["task"] for item in frames if not model.supports(item["task"])})
    if unsupported:
        raise OfflineInferenceError(f"Model {model.model_id} does not declare support for: {', '.join(unsupported)}")
    if not re.fullmatch(r"[A-Za-z0-9._-]{1,80}", run_id):
        raise OfflineInferenceError("run_id has an invalid format.")
    run_root = output_dir / run_id
    if run_root.exists():
        raise OfflineInferenceError(f"Run folder already exists; refusing to overwrite: {run_root}")
    run_root.parent.mkdir(parents=True, exist_ok=True)
    run_root.mkdir()
    set_offline_environment()
    with block_network():
        if engine_factory is None:
            configure_deterministic_torch()
            try:
                from reaper.imageforge import ImageForge, ImageRequest
            except ImportError as exc:
                raise OfflineInferenceError(
                    "Reaper ImageForge is not installed. Install the matching runtime with pip install -e '.[imageforge]'."
                ) from exc
            engine = ImageForge(
                models_dir=model_store,
                output_dir=run_root / ".engine",
                device=normalized["profile"]["device"],
                low_vram=normalized["profile"]["low_vram"],
            )
            make_request = ImageRequest.from_payload
        else:
            engine = engine_factory(
                models_dir=model_store,
                output_dir=run_root / ".engine",
                device=normalized["profile"]["device"],
                low_vram=normalized["profile"]["low_vram"],
            )
            make_request = lambda payload: payload

        profile = normalized["profile"]
        frame_root = run_root / "frames"
        frame_root.mkdir()
        frame_records = []
        previous_output: Path | None = None
        for frame in frames:
            task = frame["task"]
            source = frame.get("source_image")
            if source == "@previous":
                if previous_output is None:
                    raise OfflineInferenceError("@previous is invalid for the first frame.")
                source_path = previous_output
            elif source:
                source_path = safe_child(project_root, source, must_exist=True, label="source_image")
            else:
                source_path = None
            payload: dict[str, Any] = {
                "model": model.model_id,
                "task": task,
                "prompt": frame["prompt"],
                "negative_prompt": frame.get("negative_prompt", ""),
                "width": int(frame.get("width", profile["width"])),
                "height": int(frame.get("height", profile["height"])),
                "steps": int(frame.get("steps", profile["steps"])),
                "guidance_scale": float(frame.get("guidance_scale", profile["guidance_scale"])),
                "seed": frame["seed"],
                "scheduler": frame.get("scheduler", profile.get("scheduler", "dpmpp")),
                "strength": float(frame.get("strength", profile.get("strength", 0.65))),
                "num_images": 1,
            }
            if source_path is not None:
                payload["image"] = str(source_path)
            if frame.get("mask"):
                payload["mask"] = str(safe_child(project_root, frame["mask"], must_exist=True, label="mask"))
            if frame.get("control_image"):
                payload["control_image"] = str(safe_child(project_root, frame["control_image"], must_exist=True, label="control_image"))
            if frame.get("lora"):
                payload["lora"] = str(safe_child(project_root, frame["lora"], must_exist=True, label="lora"))
            try:
                request = make_request(payload)
                result = engine.generate(request)
            except Exception as exc:
                raise OfflineInferenceError(f"Local inference failed on frame {frame['frame_index']}: {exc}") from exc

            generated = Path(result.image_path).resolve()
            if not generated.is_file():
                raise OfflineInferenceError(f"ImageForge did not produce output for frame {frame['frame_index']}.")
            if int(result.seed) != frame["seed"]:
                raise OfflineInferenceError(f"Seed metadata mismatch on frame {frame['frame_index']}.")
            if int(result.width) != payload["width"] or int(result.height) != payload["height"]:
                raise OfflineInferenceError(f"Image dimensions mismatch on frame {frame['frame_index']}.")
            validate_png(generated, payload["width"], payload["height"])
            destination = frame_root / f"frame_{frame['frame_index']:08d}_{frame['frame_id']}.png"
            temporary = destination.with_suffix(".png.tmp")
            shutil.copyfile(generated, temporary)
            os.replace(temporary, destination)
            frame_records.append({
                "frame_index": frame["frame_index"],
                "frame_id": frame["frame_id"],
                "seed": frame["seed"],
                "task": task,
                "model_id": model.model_id,
                "path": destination.relative_to(run_root).as_posix(),
                "bytes": destination.stat().st_size,
                "sha256": sha256_file(destination),
                "width": payload["width"],
                "height": payload["height"],
                "imageforge_metadata": str(Path(result.metadata_path).resolve()),
            })
            previous_output = destination

        summary = {
            "schema": "dind.offline_run_manifest.v1",
            "status": "LOCAL_INFERENCE_COMPLETED_REVIEW_REQUIRED",
            "project_id": manifest["project_id"],
            "model_id": model.model_id,
            "model_lock_sha256": sha256_file(normalized["lock_path"]),
            "seed_policy": "base_seed + frame_index * seed_stride",
            "network_access": False,
            "outbound_tcp": False,
            "dns": False,
            "telemetry": False,
            "frames": frame_records,
            "frame_count": len(frame_records),
            "limitations": [
                "ImageForge generates still frames; it is not an optical-flow or video-diffusion model.",
                "Temporal identity, anatomy and motion quality still require image-sequence review.",
                "A video container must be assembled by a separately configured local encoder.",
            ],
        }
        temporary_manifest = run_root / "run_manifest.json.tmp"
        final_manifest = run_root / "run_manifest.json"
        temporary_manifest.write_text(json.dumps(summary, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        os.replace(temporary_manifest, final_manifest)
    return summary


def read_manifest(path: Path) -> dict[str, Any]:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise OfflineInferenceError(f"Could not read manifest {path}: {exc}") from exc
    if not isinstance(value, dict):
        raise OfflineInferenceError("Manifest root must be a JSON object.")
    return value


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    lock_command = commands.add_parser("lock-models", help="hash installed local Safetensors model files")
    lock_command.add_argument("--models-dir", required=True)
    lock_command.add_argument("--output", default=None)
    run_command = commands.add_parser("run", help="execute a Reaper-authored offline frame manifest")
    run_command.add_argument("--manifest", required=True)
    choice = run_command.add_mutually_exclusive_group(required=True)
    choice.add_argument("--dry-run", action="store_true")
    choice.add_argument("--approve", action="store_true")
    run_command.add_argument("--run-id", default=None)
    args = parser.parse_args(argv)
    try:
        if args.command == "lock-models":
            models_dir = _plain_directory(args.models_dir, "models_dir")
            output = Path(args.output).expanduser().resolve() if args.output else models_dir / ".dind-model-lock.json"
            result = write_model_lock(models_dir, output)
            print(json.dumps({
                "status": "MODEL_LOCK_CREATED",
                "model_count": len(result["models"]),
                "path": str(output),
            }, ensure_ascii=False, indent=2))
            return 0

        manifest = read_manifest(Path(args.manifest).expanduser().resolve())
        if args.dry_run:
            print(json.dumps(dry_run(manifest), ensure_ascii=False, indent=2))
            return 0
        run_id = args.run_id or (str(manifest["project_id"]) + "-offline")
        print(json.dumps(execute(manifest, run_id), ensure_ascii=False, indent=2))
        return 0
    except (OfflineInferenceError, OSError, ValueError, TypeError) as exc:
        print(f"DIND OFFLINE INFERENCE ERROR: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
