#!/usr/bin/env python3
"""Infrastructure-only preflight for the DIND local ComfyUI/GPU production host."""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
import os
import shutil
import subprocess
import sys
import urllib.error
import urllib.request
from pathlib import Path
from typing import Any


class PreflightError(RuntimeError):
    pass


def read_json(path: Path) -> dict[str, Any]:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise PreflightError(f"Cannot read {path}: {exc}") from exc
    if not isinstance(value, dict):
        raise PreflightError(f"Expected a JSON object in {path}")
    return value


def safe_asset_path(root: Path, relative_path: str) -> Path:
    candidate = (root / relative_path).resolve()
    try:
        candidate.relative_to(root.resolve())
    except ValueError as exc:
        raise PreflightError(f"Model path escapes the configured model root: {relative_path}") from exc
    return candidate


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def parse_nvidia_smi_rows(output: str) -> list[dict[str, Any]]:
    rows: list[dict[str, Any]] = []
    for name, total, free in csv.reader(output.splitlines(), skipinitialspace=True):
        if not name.strip():
            continue
        rows.append({
            "name": name.strip(),
            "vendor": "nvidia",
            "provider": "nvidia-smi",
            "memory_total_mib": int(total.strip()),
            "memory_free_mib": int(free.strip()),
        })
    return rows


def _amd_path_value(record: dict[str, Any], *paths: str) -> Any:
    for path in paths:
        value: Any = record
        for part in path.split("."):
            if not isinstance(value, dict):
                value = None
                break
            key = next((item for item in value if str(item).casefold() == part.casefold()), None)
            value = value.get(key) if key is not None else None
        if value is not None:
            return value
    return None


def _amd_memory_mib(value: Any) -> int | None:
    unit = ""
    if isinstance(value, dict):
        unit = str(value.get("unit") or "").strip().casefold()
        value = value.get("value")
    try:
        amount = float(value)
    except (TypeError, ValueError):
        return None
    if amount < 0:
        return None
    factors = {
        "b": 1.0 / (1024.0 * 1024.0),
        "byte": 1.0 / (1024.0 * 1024.0),
        "bytes": 1.0 / (1024.0 * 1024.0),
        "kib": 1.0 / 1024.0,
        "mib": 1.0,
        "mb": 1_000_000.0 / (1024.0 * 1024.0),
        "gib": 1024.0,
        "gb": 1_000_000_000.0 / (1024.0 * 1024.0),
    }
    factor = factors.get(unit)
    if factor is None:
        return None
    return int(amount * factor)


def _amd_gpu_records(payload: Any) -> list[dict[str, Any]]:
    if isinstance(payload, dict):
        nested = next((payload[key] for key in payload if str(key).casefold() in {"gpus", "gpu"} and isinstance(payload[key], list)), None)
        payload = nested if nested is not None else [payload]
    if not isinstance(payload, list):
        return []
    return [row for row in payload if isinstance(row, dict)][:16]


def parse_amd_smi_rows(static_output: str, metric_output: str) -> list[dict[str, Any]]:
    """Parse AMD SMI JSON while refusing to guess VRAM units or free-memory values."""
    try:
        static_rows = _amd_gpu_records(json.loads(static_output))
        metric_rows = _amd_gpu_records(json.loads(metric_output))
    except json.JSONDecodeError as exc:
        raise ValueError(f"AMD SMI returned invalid JSON: {exc}") from exc

    metric_by_id = {}
    for row in metric_rows:
        gpu_id = _amd_path_value(row, "gpu", "gpu_id", "id")
        if gpu_id is not None:
            metric_by_id[str(gpu_id)] = row

    rows: list[dict[str, Any]] = []
    for index, static in enumerate(static_rows):
        gpu_id = _amd_path_value(static, "gpu", "gpu_id", "id")
        if gpu_id is None:
            continue
        metric = metric_by_id.get(str(gpu_id), {})
        name = _amd_path_value(static, "asic.market_name", "asic.name", "name", "product_name")
        total = _amd_memory_mib(_amd_path_value(
            metric, "mem_usage.total_vram", "vram.total_vram", "memory.total"))
        free = _amd_memory_mib(_amd_path_value(
            metric, "mem_usage.free_vram", "vram.free_vram", "memory.free"))
        if total is None or free is None or total <= 0 or free > total:
            continue
        rows.append({
            "name": str(name or f"AMD GPU {gpu_id or index}").strip(),
            "vendor": "amd",
            "provider": "amd-smi",
            "memory_total_mib": total,
            "memory_free_mib": free,
        })
    return rows

def inspect_model_files(
    models_root: Path,
    registry: dict[str, Any],
    model_ids: list[str],
) -> tuple[list[dict[str, Any]], list[str]]:
    models = registry.get("models", {})
    inspected: list[dict[str, Any]] = []
    missing: list[str] = []
    for model_id in model_ids:
        model = models.get(model_id)
        if not isinstance(model, dict):
            missing.append(f"registry model is undefined: {model_id}")
            continue
        for relative_path in model.get("files", []):
            path = safe_asset_path(models_root, str(relative_path))
            if not path.is_file() or path.stat().st_size == 0:
                missing.append(f"{model_id}: {relative_path}")
                continue
            inspected.append({
                "model_id": model_id,
                "path": str(path),
                "bytes": path.stat().st_size,
                "sha256": sha256_file(path),
            })
    return inspected, missing


def inspect_workflows(project_root: Path, config: dict[str, Any], required_ops: list[str]) -> list[str]:
    problems: list[str] = []
    operations = config.get("operations")
    if not isinstance(operations, dict):
        return ["host config has no operations object"]
    for operation_name in required_ops:
        operation = operations.get(operation_name)
        if not isinstance(operation, dict):
            problems.append(f"missing operation: {operation_name}")
            continue
        relative_path = str(operation.get("file", "")).strip()
        if not relative_path:
            problems.append(f"{operation_name}: workflow file is empty")
            continue
        workflow_path = (project_root / relative_path).resolve()
        try:
            workflow_path.relative_to(project_root.resolve())
        except ValueError:
            problems.append(f"{operation_name}: workflow path escapes project root")
            continue
        if not workflow_path.is_file():
            problems.append(f"{operation_name}: workflow file missing: {relative_path}")
            continue
        try:
            graph = json.loads(workflow_path.read_text(encoding="utf-8"))
        except (OSError, json.JSONDecodeError):
            problems.append(f"{operation_name}: invalid workflow JSON: {relative_path}")
            continue
        if not isinstance(graph, dict) or not graph:
            problems.append(f"{operation_name}: workflow graph is empty: {relative_path}")
            continue
        for node_id in operation.get("output_nodes", []):
            if str(node_id) not in graph:
                problems.append(f"{operation_name}: output node {node_id} absent from {relative_path}")
        for binding_name, binding in operation.get("bindings", {}).items():
            node_id = str(binding.get("node", ""))
            input_name = binding.get("input")
            valid = node_id in graph and isinstance(graph[node_id], dict) and input_name in graph[node_id].get("inputs", {})
            if not valid and binding.get("required", True):
                problems.append(f"{operation_name}: binding {binding_name} does not match {relative_path}")
    return problems


def inspect_gpu() -> tuple[list[dict[str, Any]], str | None]:
    nvidia = shutil.which("nvidia-smi")
    if nvidia:
        result = subprocess.run(
            [nvidia, "--query-gpu=name,memory.total,memory.free",
             "--format=csv,noheader,nounits"],
            check=False, capture_output=True, text=True, timeout=15,
        )
        if result.returncode == 0:
            try:
                rows = parse_nvidia_smi_rows(result.stdout)
            except (ValueError, csv.Error) as exc:
                rows = []
                nvidia_error = f"cannot parse nvidia-smi output: {exc}"
            else:
                nvidia_error = None
            if rows:
                return rows, None
            if nvidia_error is None:
                nvidia_error = "nvidia-smi returned no visible GPU devices"
        else:
            nvidia_error = result.stderr.strip() or "nvidia-smi failed"
    else:
        nvidia_error = "nvidia-smi is not installed"

    amd = shutil.which("amd-smi")
    if amd:
        static_result = subprocess.run(
            [amd, "static", "--json"],
            check=False, capture_output=True, text=True, timeout=15,
        )
        metric_result = subprocess.run(
            [amd, "metric", "--json"],
            check=False, capture_output=True, text=True, timeout=15,
        )
        if static_result.returncode == 0 and metric_result.returncode == 0:
            try:
                rows = parse_amd_smi_rows(static_result.stdout, metric_result.stdout)
            except ValueError as exc:
                return [], f"cannot parse AMD SMI output: {exc}"
            if rows:
                return rows, None
            return [], "AMD SMI did not expose bounded total/free VRAM metrics with explicit units"
        error = (static_result.stderr or metric_result.stderr or "AMD SMI query failed").strip()
        return [], error

    return [], f"{nvidia_error}; amd-smi is not installed or AMD GPU is not exposed to this runner"

def check_comfyui(base_url: str, timeout: float = 5.0) -> tuple[bool, str]:
    url = base_url.rstrip("/") + "/system_stats"
    try:
        request = urllib.request.Request(url, headers={"Accept": "application/json"})
        with urllib.request.urlopen(request, timeout=timeout) as response:
            payload = json.loads(response.read().decode("utf-8"))
        if not isinstance(payload, dict):
            return False, "ComfyUI /system_stats did not return a JSON object"
        return True, "ComfyUI /system_stats reachable"
    except (urllib.error.URLError, TimeoutError, OSError, UnicodeDecodeError, json.JSONDecodeError) as exc:
        return False, f"ComfyUI unavailable at {url}: {exc}"


def run_preflight(
    registry: dict[str, Any],
    profile_name: str,
    models_root: Path,
    project_root: Path,
    config: dict[str, Any],
    comfy_url: str,
    commercial_use: bool = False,
) -> dict[str, Any]:
    if registry.get("schema") != "dind.hybrid_model_registry.v1":
        raise PreflightError("Unsupported model registry schema")
    profile = registry.get("profiles", {}).get(profile_name)
    if not isinstance(profile, dict):
        raise PreflightError(f"Unknown model profile: {profile_name}")

    model_ids = list(profile.get("required_models", []))
    if commercial_use:
        noncommercial = [
            model_id for model_id in model_ids
            if registry["models"].get(model_id, {}).get("commercial_use") is False
        ]
        if noncommercial:
            raise PreflightError(
                "Commercial-use gate blocked non-commercial models: " + ", ".join(noncommercial)
            )

    inspected, missing_models = inspect_model_files(models_root, registry, model_ids)
    workflow_problems = inspect_workflows(project_root, config, list(profile.get("required_operations", [])))
    audio_relative = str(profile.get("required_audio", ""))
    audio_path = (project_root / audio_relative).resolve()
    try:
        audio_path.relative_to(project_root.resolve())
    except ValueError as exc:
        raise PreflightError("Audio path escapes the project root") from exc
    audio_ok = bool(audio_relative) and audio_path.is_file() and audio_path.stat().st_size > 44

    gpu_rows, gpu_error = inspect_gpu()
    comfy_ok, comfy_message = check_comfyui(comfy_url)
    ffmpeg_ok = shutil.which("ffmpeg") is not None
    ffprobe_ok = shutil.which("ffprobe") is not None

    warnings: list[str] = []
    recommended_vram = int(profile.get("recommended_vram_gib", 0))
    for gpu in gpu_rows:
        total_gib = gpu["memory_total_mib"] / 1024
        gpu["memory_total_gib"] = round(total_gib, 1)
        gpu["memory_free_gib"] = round(gpu["memory_free_mib"] / 1024, 1)
        if recommended_vram and total_gib < recommended_vram:
            warnings.append(
                f"{gpu['name']} has {total_gib:.1f} GiB; profile recommends about {recommended_vram} GiB. "
                "A smoke render is required before a full run."
            )

    blockers = list(missing_models)
    blockers.extend(workflow_problems)
    if gpu_error:
        blockers.append(gpu_error)
    if not comfy_ok:
        blockers.append(comfy_message)
    if not audio_ok:
        blockers.append(f"required VentuSample audio master missing or empty: {audio_relative}")
    if not ffmpeg_ok:
        blockers.append("ffmpeg is not available on PATH")
    if not ffprobe_ok:
        blockers.append("ffprobe is not available on PATH")

    return {
        "schema": "dind.hybrid_gpu_preflight.v1",
        "status": "READY_FOR_SMOKE_RENDER" if not blockers else "BLOCKED",
        "profile": profile_name,
        "models_root": str(models_root),
        "project_root": str(project_root),
        "gpu_devices": gpu_rows,
        "models": inspected,
        "workflow_operations": list(profile.get("required_operations", [])),
        "comfyui": {"url": comfy_url, "reachable": comfy_ok, "message": comfy_message},
        "media_tools": {"ffmpeg": ffmpeg_ok, "ffprobe": ffprobe_ok},
        "ventusample_audio": {"path": str(audio_path), "present": audio_ok},
        "warnings": warnings,
        "blockers": blockers,
        "generation_submitted": False,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--registry", type=Path, required=True)
    parser.add_argument("--profile", default=None)
    parser.add_argument("--models-root", type=Path, default=None)
    parser.add_argument("--project-root", type=Path, default=None)
    parser.add_argument("--config", type=Path, required=True)
    parser.add_argument("--comfy-url", default=os.environ.get("DIND_COMFYUI_URL", "http://127.0.0.1:8188"))
    parser.add_argument("--commercial-use", action="store_true")
    parser.add_argument("--report", type=Path, default=None)
    args = parser.parse_args()

    registry = read_json(args.registry.resolve())
    profile_name = args.profile or registry.get("default_profile")
    config = read_json(args.config.resolve())
    project_root = (args.project_root or Path(config.get("project_root", ""))).expanduser().resolve()
    models_root = (args.models_root or Path(os.environ.get("COMFYUI_MODELS_ROOT", "/opt/ComfyUI/models"))).expanduser().resolve()
    report = run_preflight(registry, str(profile_name), models_root, project_root, config, args.comfy_url, args.commercial_use)
    rendered = json.dumps(report, ensure_ascii=False, indent=2)
    if args.report:
        args.report.parent.mkdir(parents=True, exist_ok=True)
        args.report.write_text(rendered + "\n", encoding="utf-8")
    print(rendered)
    return 0 if report["status"] == "READY_FOR_SMOKE_RENDER" else 2


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except PreflightError as exc:
        print(f"DIND GPU PREFLIGHT ERROR: {exc}", file=sys.stderr)
        raise SystemExit(2)
