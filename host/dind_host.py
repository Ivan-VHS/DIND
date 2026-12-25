#!/usr/bin/env python3
"""DIND host bridge: execute Reaper-authored jobs through ComfyUI and FFmpeg.

This module is deliberately an execution adapter, not an application-logic layer:
shot order, prompts, approvals and task dependencies are authored by Reaper.
The adapter transports those jobs, retrieves media, and performs deterministic
container/codec operations requested by the Reaper execution manifest.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import time
import urllib.error
import urllib.parse
import urllib.request
import uuid
from pathlib import Path
from typing import Any

EXECUTION_SCHEMA = "dind.execution_request.v1"
RECEIPT_SCHEMA = "dind.render_receipt.v1"
MAX_JSON_BYTES = 32 * 1024 * 1024
MAX_UPLOAD_BYTES = 256 * 1024 * 1024
VIDEO_EXTENSIONS = {".mp4", ".mov", ".mkv", ".webm", ".gif"}
IMAGE_EXTENSIONS = {".png", ".jpg", ".jpeg", ".webp"}


class DindHostError(RuntimeError):
    """A controlled host-adapter error suitable for CLI reporting."""


def read_json(path: Path) -> Any:
    try:
        raw = path.read_bytes()
    except OSError as exc:
        raise DindHostError(f"cannot read {path}: {exc}") from exc
    if len(raw) > MAX_JSON_BYTES:
        raise DindHostError(f"JSON input exceeds {MAX_JSON_BYTES} bytes: {path}")
    try:
        return json.loads(raw.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise DindHostError(f"invalid UTF-8 JSON in {path}: {exc}") from exc


def write_json_atomic(path: Path, value: Any) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    data = (json.dumps(value, ensure_ascii=False, indent=2, sort_keys=True) + "\n").encode("utf-8")
    if len(data) > MAX_JSON_BYTES:
        raise DindHostError("JSON output exceeds the configured size limit")
    temporary = path.with_name(f".{path.name}.{uuid.uuid4().hex}.tmp")
    try:
        with temporary.open("xb") as stream:
            stream.write(data)
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary, path)
    finally:
        try:
            temporary.unlink(missing_ok=True)
        except OSError:
            pass


def require(condition: bool, message: str) -> None:
    if not condition:
        raise DindHostError(message)


def validate_execution(value: Any) -> dict[str, Any]:
    require(isinstance(value, dict), "execution request must be a JSON object")
    require(value.get("schema") == EXECUTION_SCHEMA, f"schema must be {EXECUTION_SCHEMA}")
    require(isinstance(value.get("execution_id"), str) and value["execution_id"].strip(), "execution_id is required")
    project = value.get("project")
    require(isinstance(project, dict), "project must be an object")
    for field in ("project_id", "title", "fps", "width", "height"):
        require(field in project, f"project.{field} is required")
    require(isinstance(project["fps"], (int, float)) and not isinstance(project["fps"], bool) and 1 <= project["fps"] <= 120, "project.fps must be between 1 and 120")
    require(isinstance(project["width"], int) and 256 <= project["width"] <= 8192, "project.width must be in 256..8192")
    require(isinstance(project["height"], int) and 256 <= project["height"] <= 8192, "project.height must be in 256..8192")
    tasks = value.get("tasks")
    require(isinstance(tasks, list) and tasks, "tasks must be a non-empty array")
    keys: set[str] = set()
    video_sequences: dict[str, list[tuple[int, int, int, int]]] = {}
    image_task_count = 0
    for index, task in enumerate(tasks):
        require(isinstance(task, dict), f"tasks[{index}] must be an object")
        require(task.get("kind") in {"image", "video", "vfx", "audio", "qc", "other"}, f"tasks[{index}].kind is invalid")
        job = task.get("job")
        require(isinstance(job, dict) and job.get("schema") == "dind.job.v1", f"tasks[{index}].job must be dind.job.v1")
        key = job.get("job_key")
        require(isinstance(key, str) and key, f"tasks[{index}].job.job_key is required")
        require(key not in keys, f"duplicate job_key: {key}")
        keys.add(key)
        if task["kind"] == "image":
            image_task_count += 1
        if task["kind"] == "video":
            shot_id = task.get("shot_id")
            chunk_index = task.get("chunk_index")
            require(isinstance(shot_id, str) and shot_id, f"tasks[{index}].shot_id is required for video chunks")
            require(isinstance(chunk_index, int) and not isinstance(chunk_index, bool) and chunk_index >= 0, f"tasks[{index}].chunk_index must be a non-negative integer")
            payload = job.get("payload")
            require(isinstance(payload, dict), f"tasks[{index}].job.payload must be an object")
            frame_range = payload.get("frame_range")
            require(isinstance(frame_range, list) and len(frame_range) == 2, f"tasks[{index}].job.payload.frame_range must be [start,end)")
            start, end = frame_range
            require(isinstance(start, int) and isinstance(end, int) and start >= 0 and end > start, f"tasks[{index}] has an invalid frame_range")
            dependency = task.get("depends_on_chunk", -1)
            require(isinstance(dependency, int) and dependency == chunk_index - 1, f"tasks[{index}] has an invalid chunk dependency")
            video_sequences.setdefault(shot_id, []).append((chunk_index, dependency, start, end))
    require(image_task_count > 0, "execution request has no image-generation jobs")
    require(video_sequences, "execution request has no video-generation chunks")
    for shot_id, chunks in video_sequences.items():
        previous_end = 0
        for expected_index, (chunk_index, _dependency, start, end) in enumerate(chunks):
            require(chunk_index == expected_index, f"shot {shot_id} has a missing or out-of-order video chunk")
            require(start == previous_end, f"shot {shot_id} has a frame gap or overlap in its declared chunk ranges")
            previous_end = end
    approvals = value.get("approvals")
    require(isinstance(approvals, dict), "approvals must be an object authored by Reaper")
    for name in ("image_generation", "video_generation", "master_encode", "external_provider_calls"):
        require(type(approvals.get(name)) is bool, f"approvals.{name} must be an explicit Boolean")
    return value


def check_execution_approval(value: dict[str, Any], execute: bool) -> None:
    require(execute, "external work is disabled; re-run with the explicit --execute flag")
    approvals = value["approvals"]
    for name in ("image_generation", "video_generation", "master_encode", "external_provider_calls"):
        require(approvals.get(name) is True, f"Reaper approval is missing: approvals.{name} must be true")


def sanitize_component(value: str) -> str:
    text = re.sub(r"[^A-Za-z0-9._-]+", "_", value).strip("._-")
    return (text or "dind")[:120]


def ensure_inside(path: Path, root: Path) -> Path:
    resolved = path.expanduser().resolve()
    base = root.expanduser().resolve()
    try:
        resolved.relative_to(base)
    except ValueError as exc:
        raise DindHostError(f"path escapes allowed root: {path}") from exc
    return resolved


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def run_process(arguments: list[str], *, timeout: int = 3600) -> str:
    try:
        result = subprocess.run(arguments, check=False, capture_output=True, text=True, timeout=timeout)
    except FileNotFoundError as exc:
        raise DindHostError(f"required executable not found: {arguments[0]}") from exc
    except subprocess.TimeoutExpired as exc:
        raise DindHostError(f"process timed out: {arguments[0]}") from exc
    if result.returncode != 0:
        details = (result.stderr or result.stdout)[-4000:]
        raise DindHostError(f"command failed ({result.returncode}): {arguments[0]}\n{details}")
    return result.stdout


class ComfyUIClient:
    def __init__(self, base_url: str, api_key: str | None = None, timeout: int = 90) -> None:
        parsed = urllib.parse.urlparse(base_url)
        require(parsed.scheme in {"http", "https"} and bool(parsed.netloc), "DIND_COMFYUI_URL must be an http(s) URL")
        self.base_url = base_url.rstrip("/")
        self.api_key = api_key
        self.timeout = timeout
        self.client_id = str(uuid.uuid4())

    def _request(self, path: str, *, data: bytes | None = None, headers: dict[str, str] | None = None, method: str | None = None) -> bytes:
        request_headers = dict(headers or {})
        if self.api_key:
            request_headers["Authorization"] = f"Bearer {self.api_key}"
        request = urllib.request.Request(self.base_url + path, data=data, headers=request_headers, method=method)
        try:
            with urllib.request.urlopen(request, timeout=self.timeout) as response:
                return response.read()
        except (urllib.error.URLError, TimeoutError) as exc:
            raise DindHostError(f"ComfyUI request failed for {path}: {exc}") from exc

    def health(self) -> dict[str, Any]:
        body = self._request("/system_stats")
        try:
            value = json.loads(body.decode("utf-8"))
        except (UnicodeDecodeError, json.JSONDecodeError) as exc:
            raise DindHostError("ComfyUI /system_stats returned invalid JSON") from exc
        require(isinstance(value, dict), "ComfyUI /system_stats response must be an object")
        return value

    def upload_image(self, path: Path, destination_subfolder: str) -> str:
        require(path.is_file(), f"reference image does not exist: {path}")
        size = path.stat().st_size
        require(size <= MAX_UPLOAD_BYTES, f"reference image exceeds {MAX_UPLOAD_BYTES} bytes: {path}")
        boundary = "----DIND" + uuid.uuid4().hex
        filename = path.name.replace('"', "_").replace("\\", "_")
        parts = [
            f"--{boundary}\r\nContent-Disposition: form-data; name=\"image\"; filename=\"{filename}\"\r\nContent-Type: application/octet-stream\r\n\r\n".encode("utf-8"),
            path.read_bytes(),
            b"\r\n",
            f"--{boundary}\r\nContent-Disposition: form-data; name=\"type\"\r\n\r\ninput\r\n".encode("utf-8"),
            f"--{boundary}\r\nContent-Disposition: form-data; name=\"subfolder\"\r\n\r\n{destination_subfolder}\r\n".encode("utf-8"),
            f"--{boundary}--\r\n".encode("ascii"),
        ]
        body = self._request("/upload/image", data=b"".join(parts), headers={"Content-Type": f"multipart/form-data; boundary={boundary}"}, method="POST")
        try:
            result = json.loads(body.decode("utf-8"))
        except (UnicodeDecodeError, json.JSONDecodeError) as exc:
            raise DindHostError("ComfyUI image upload returned invalid JSON") from exc
        require(isinstance(result, dict) and isinstance(result.get("name"), str), "ComfyUI image upload did not return a filename")
        subfolder = result.get("subfolder") or destination_subfolder
        return f"{subfolder}/{result['name']}" if subfolder else result["name"]

    def queue(self, workflow: dict[str, Any]) -> str:
        body = json.dumps({"prompt": workflow, "client_id": self.client_id}, separators=(",", ":")).encode("utf-8")
        response = self._request("/prompt", data=body, headers={"Content-Type": "application/json"}, method="POST")
        try:
            value = json.loads(response.decode("utf-8"))
        except (UnicodeDecodeError, json.JSONDecodeError) as exc:
            raise DindHostError("ComfyUI /prompt returned invalid JSON") from exc
        if not isinstance(value, dict) or not isinstance(value.get("prompt_id"), str):
            raise DindHostError(f"ComfyUI rejected the workflow: {value}")
        return value["prompt_id"]

    def wait(self, prompt_id: str, timeout_seconds: int, poll_seconds: float) -> dict[str, Any]:
        deadline = time.monotonic() + timeout_seconds
        encoded_id = urllib.parse.quote(prompt_id, safe="")
        while time.monotonic() < deadline:
            body = self._request(f"/history/{encoded_id}")
            try:
                history = json.loads(body.decode("utf-8"))
            except (UnicodeDecodeError, json.JSONDecodeError) as exc:
                raise DindHostError("ComfyUI history response was invalid JSON") from exc
            if isinstance(history, dict) and prompt_id in history:
                record = history[prompt_id]
                status = record.get("status", {}) if isinstance(record, dict) else {}
                if status.get("status_str") == "error":
                    raise DindHostError(f"ComfyUI workflow failed: {status}")
                if status.get("completed") is True or isinstance(record.get("outputs"), dict):
                    return record
            time.sleep(max(0.1, poll_seconds))
        raise DindHostError(f"ComfyUI workflow timed out after {timeout_seconds} seconds: {prompt_id}")

    def download_output(self, item: dict[str, Any], destination: Path) -> Path:
        filename = item.get("filename")
        require(isinstance(filename, str) and filename, "ComfyUI output has no filename")
        query = urllib.parse.urlencode({
            "filename": filename,
            "subfolder": item.get("subfolder", ""),
            "type": item.get("type", "output"),
        })
        request_headers: dict[str, str] = {}
        if self.api_key:
            request_headers["Authorization"] = f"Bearer {self.api_key}"
        request = urllib.request.Request(self.base_url + "/view?" + query, headers=request_headers)
        try:
            with urllib.request.urlopen(request, timeout=self.timeout) as response, destination.open("wb") as stream:
                while True:
                    block = response.read(1024 * 1024)
                    if not block:
                        break
                    stream.write(block)
                stream.flush()
                os.fsync(stream.fileno())
        except (urllib.error.URLError, OSError, TimeoutError) as exc:
            raise DindHostError(f"could not download ComfyUI output {filename}: {exc}") from exc
        require(destination.is_file() and destination.stat().st_size > 0, "ComfyUI returned an empty output file")
        return destination


def workflow_prompt(workflow_value: Any) -> dict[str, Any]:
    require(isinstance(workflow_value, dict), "ComfyUI workflow must be an API-format JSON object")
    candidate = workflow_value.get("prompt", workflow_value)
    require(isinstance(candidate, dict) and candidate, "ComfyUI workflow contains no nodes")
    for node_id, node in candidate.items():
        require(isinstance(node, dict) and isinstance(node.get("inputs"), dict), f"workflow node {node_id} is not an API-format node")
    return json.loads(json.dumps(candidate))


def apply_bindings(workflow: dict[str, Any], input_map: dict[str, Any], values: dict[str, Any]) -> dict[str, Any]:
    for field, target in input_map.items():
        if field not in values or values[field] is None:
            continue
        require(isinstance(target, dict), f"binding for {field} must be an object")
        node_id = str(target.get("node_id", ""))
        input_name = target.get("input")
        require(node_id in workflow, f"workflow binding references missing node {node_id!r} for {field}")
        require(isinstance(input_name, str) and input_name, f"workflow binding for {field} has no input name")
        node_inputs = workflow[node_id].get("inputs")
        require(isinstance(node_inputs, dict) and input_name in node_inputs, f"workflow node {node_id} has no input {input_name!r} for {field}")
        node_inputs[input_name] = values[field]
    return workflow


def output_items(history_record: dict[str, Any], output_spec: dict[str, Any], expected_kind: str) -> list[dict[str, Any]]:
    outputs = history_record.get("outputs")
    require(isinstance(outputs, dict), "ComfyUI completed without output nodes")
    node_id = str(output_spec.get("node_id", ""))
    output_key = output_spec.get("key")
    require(node_id in outputs, f"configured ComfyUI output node {node_id!r} is absent")
    node_output = outputs[node_id]
    require(isinstance(node_output, dict), "ComfyUI output node payload is invalid")
    candidates = node_output.get(output_key, []) if isinstance(output_key, str) else []
    if not candidates and expected_kind == "video":
        candidates = node_output.get("videos", []) or node_output.get("gifs", [])
    if not candidates and expected_kind == "image":
        candidates = node_output.get("images", [])
    require(isinstance(candidates, list) and candidates, f"ComfyUI output node {node_id} returned no {expected_kind} files")
    allowed = VIDEO_EXTENSIONS if expected_kind == "video" else IMAGE_EXTENSIONS
    valid = [item for item in candidates if isinstance(item, dict) and Path(str(item.get("filename", ""))).suffix.lower() in allowed]
    require(valid, f"ComfyUI output node {node_id} returned no supported {expected_kind} media")
    return valid


def task_values(task: dict[str, Any], output_dir: Path, client: ComfyUIClient, reference_root: Path, keyframe_paths: list[Path], previous_frame: Path | None) -> dict[str, Any]:
    job = task["job"]
    payload = job.get("payload", {})
    require(isinstance(payload, dict), "job payload must be an object")
    project = task.get("_project", {})
    resolution = payload.get("resolution", [project.get("width"), project.get("height")])
    require(isinstance(resolution, list) and len(resolution) == 2, "job payload resolution must contain width and height")
    fps = payload.get("fps", project.get("fps"))
    frame_range = payload.get("frame_range", [0, 1])
    require(isinstance(frame_range, list) and len(frame_range) == 2, "video frame_range must contain start and end")
    overlap = int(payload.get("overlap_frames", 0) or 0)
    frame_count = max(1, int(frame_range[1]) - int(frame_range[0]) + (overlap if frame_range[0] > 0 else 0))

    character_lock = payload.get("character_lock", {})
    references = payload.get("references", [])
    if not references and isinstance(character_lock, dict):
        references = character_lock.get("reference_images", [])
    reference_names: list[str] = []
    for reference in references if isinstance(references, list) else []:
        if not isinstance(reference, str):
            continue
        candidate = Path(reference)
        if not candidate.is_absolute():
            candidate = reference_root / candidate
        try:
            safe_reference = ensure_inside(candidate, reference_root)
        except DindHostError:
            continue
        if safe_reference.is_file():
            reference_names.append(client.upload_image(safe_reference, "dind/references"))

    uploaded_keyframes = [client.upload_image(path, "dind/keyframes") for path in keyframe_paths if path.is_file()]
    previous_name = client.upload_image(previous_frame, "dind/handoff") if previous_frame and previous_frame.is_file() else None
    first_reference = reference_names[0] if reference_names else (uploaded_keyframes[0] if uploaded_keyframes else None)
    output_prefix = sanitize_component(job.get("job_key", "dind-output"))
    prompt_parts = [payload.get("prompt", ""), payload.get("frame_intent", ""), payload.get("pose", ""), payload.get("expression", "")]
    if isinstance(character_lock, dict):
        prompt_parts.extend([
            character_lock.get("canonical_design", ""),
            "Face: " + str(character_lock.get("face", "")),
            "Body: " + str(character_lock.get("body", "")),
            "Silhouette: " + str(character_lock.get("silhouette", "")),
            "Costume: " + str(character_lock.get("costume", "")),
            "Palette: " + str(character_lock.get("palette", "")),
            "Signature features: " + ", ".join(map(str, character_lock.get("signature_features", []))),
        ])
    prompt_parts = [str(part).strip() for part in prompt_parts if part and str(part).strip()]
    prompt_text = "\n".join(prompt_parts)
    return {
        "prompt": prompt_text,
        "negative_prompt": payload.get("negative_prompt", ""),
        "seed": int(payload.get("seed", character_lock.get("seed", 1) if isinstance(character_lock, dict) else 1)),
        "width": int(resolution[0]),
        "height": int(resolution[1]),
        "fps": float(fps or 24),
        "frame_count": frame_count,
        "character_bible_json": json.dumps(payload.get("character_locks", []), ensure_ascii=False),
        "character_lock_json": json.dumps(character_lock if isinstance(character_lock, dict) else {}, ensure_ascii=False),
        "keyframes_json": json.dumps(payload.get("keyframes", []), ensure_ascii=False),
        "pose": payload.get("pose"),
        "expression": payload.get("expression"),
        "frame_intent": payload.get("frame_intent"),
        "keyframe_images_json": json.dumps(uploaded_keyframes, ensure_ascii=False),
        "reference_image": first_reference,
        "reference_images_json": json.dumps(reference_names, ensure_ascii=False),
        "previous_frame": previous_name,
        "start_image": previous_name or first_reference,
        "output_prefix": output_prefix,
    }


def run_comfy_task(
    task: dict[str, Any], kind: str, config: dict[str, Any], client: ComfyUIClient,
    output_dir: Path, reference_root: Path, keyframe_paths: list[Path], previous_frame: Path | None,
) -> list[Path]:
    kind_config = config.get(kind)
    require(isinstance(kind_config, dict), f"config.{kind} workflow settings are required")
    workflow_file = Path(str(kind_config.get("workflow_file", "")))
    if not workflow_file.is_absolute():
        workflow_file = Path.cwd() / workflow_file
    workflow_value = read_json(workflow_file)
    workflow = workflow_prompt(workflow_value)
    input_map = kind_config.get("inputs", {})
    require(isinstance(input_map, dict), f"config.{kind}.inputs must be an object")
    values = task_values(task, output_dir, client, reference_root, keyframe_paths, previous_frame)
    apply_bindings(workflow, input_map, values)
    prompt_id = client.queue(workflow)
    history = client.wait(prompt_id, int(config.get("timeout_seconds", 3600)), float(config.get("poll_interval_seconds", 3)))
    output_spec = kind_config.get("output", {})
    require(isinstance(output_spec, dict), f"config.{kind}.output must be an object")
    items = output_items(history, output_spec, kind)
    task_dir = output_dir / sanitize_component(task["job"]["job_key"])
    task_dir.mkdir(parents=True, exist_ok=True)
    downloaded: list[Path] = []
    for index, item in enumerate(items):
        suffix = Path(item["filename"]).suffix.lower()
        destination = task_dir / f"{kind}_{index:03d}{suffix}"
        downloaded.append(client.download_output(item, destination))
    return downloaded


def extract_last_frame(video_path: Path, ffmpeg: str, destination: Path) -> Path:
    run_process([ffmpeg, "-y", "-sseof", "-0.05", "-i", str(video_path), "-frames:v", "1", str(destination)], timeout=300)
    require(destination.is_file() and destination.stat().st_size > 0, "FFmpeg could not extract the previous chunk's last frame")
    return destination


def ffmpeg_escape(path: Path) -> str:
    return str(path.resolve()).replace("'", "'\\''")


def encode_master(
    video_parts: list[tuple[Path, int]], project: dict[str, Any], output_dir: Path,
    ffmpeg: str, audio_file: Path | None, expected_frames: int,
) -> tuple[Path, dict[str, Any]]:
    require(video_parts, "no generated video chunks are available for master encoding")
    fps = float(project["fps"])
    width = int(project["width"])
    height = int(project["height"])
    normalized: list[Path] = []
    for index, (source, overlap) in enumerate(video_parts):
        target = output_dir / "normalized" / f"segment_{index:04d}.mp4"
        target.parent.mkdir(parents=True, exist_ok=True)
        filters = [f"fps={fps:g}", f"scale={width}:{height}:force_original_aspect_ratio=decrease", f"pad={width}:{height}:(ow-iw)/2:(oh-ih)/2", "setsar=1"]
        if index > 0 and overlap > 0:
            filters.append(f"trim=start_frame={overlap}")
            filters.append("setpts=PTS-STARTPTS")
        run_process([ffmpeg, "-y", "-i", str(source), "-vf", ",".join(filters), "-an", "-c:v", "libx264", "-preset", "medium", "-crf", "18", "-pix_fmt", "yuv420p", "-movflags", "+faststart", str(target)])
        require(target.is_file() and target.stat().st_size > 0, f"FFmpeg did not create normalized segment {index}")
        normalized.append(target)

    concat_file = output_dir / "concat.txt"
    concat_file.write_text("".join(f"file '{ffmpeg_escape(path)}'\n" for path in normalized), encoding="utf-8")
    master = output_dir / "anime_master.mp4"
    command = [ffmpeg, "-y", "-f", "concat", "-safe", "0", "-i", str(concat_file)]
    if audio_file:
        require(audio_file.is_file(), f"audio file does not exist: {audio_file}")
        command += ["-i", str(audio_file), "-map", "0:v:0", "-map", "1:a:0", "-c:v", "copy", "-c:a", "aac", "-b:a", "192k", "-ar", "48000", "-af", "apad"]
    else:
        command += ["-map", "0:v:0", "-c:v", "copy", "-an"]
    command += ["-t", f"{expected_frames / fps:.9f}", "-movflags", "+faststart", str(master)]
    run_process(command)
    require(master.is_file() and master.stat().st_size > 0, "FFmpeg did not create the MP4 master")
    probe = shutil.which(os.environ.get("DIND_FFPROBE", "ffprobe"))
    qc: dict[str, Any] = {"file_bytes": master.stat().st_size, "sha256": sha256_file(master), "audio_muxed": bool(audio_file)}
    if probe:
        raw = run_process([probe, "-v", "error", "-count_frames", "-show_entries", "stream=codec_type,codec_name,width,height,r_frame_rate,nb_read_frames,duration", "-show_entries", "format=duration,format_name,size", "-of", "json", str(master)])
        try:
            qc["ffprobe"] = json.loads(raw)
        except json.JSONDecodeError:
            raise DindHostError("ffprobe returned invalid JSON")
        streams = qc["ffprobe"].get("streams", [])
        video_streams = [stream for stream in streams if stream.get("codec_type") == "video"]
        require(video_streams, "MP4 master contains no video stream")
        require(video_streams[0].get("width") == width and video_streams[0].get("height") == height, "MP4 dimensions do not match the Reaper project")
        measured_frames = video_streams[0].get("nb_read_frames")
        if measured_frames is not None:
            require(int(measured_frames) == expected_frames, f"MP4 frame count mismatch: expected {expected_frames}, got {measured_frames}")
        qc["expected_frame_count"] = expected_frames
        audio_streams = [stream for stream in streams if stream.get("codec_type") == "audio"]
        require(bool(audio_streams) == bool(audio_file), "MP4 audio stream presence does not match the requested audio input")
    else:
        qc["ffprobe"] = "not_available"
    return master, qc


def import_evidence(paths: dict[str, Path | None]) -> dict[str, Any]:
    """Read-only subsystem evidence import; never executes peer-repository code."""
    expected = {
        "pytyliki_report": "pytyliki.report.v1",
        "oplage_snapshot": "oplage.device-snapshot.v1",
        "kaskad_evidence": "kaskad.computational-evidence-envelope.v1",
        "motion_clip": "dind.motion-clip.v1",
    }
    result: dict[str, Any] = {}
    for name, path in paths.items():
        if path is None:
            continue
        value = read_json(path)
        wanted = expected.get(name)
        actual = value.get("schema") if isinstance(value, dict) else None
        require(wanted is not None and actual == wanted, f"{name} schema must be {wanted}")
        result[name] = {"path": str(path.resolve()), "sha256": sha256_file(path), "schema": actual, "status": "IMPORTED_READ_ONLY"}
    return result


def expected_frame_count(execution: dict[str, Any]) -> int:
    """Return the sum of Reaper-authored shot frame spans after contiguous-range checks."""
    shot_ends: dict[str, int] = {}
    for task in execution["tasks"]:
        if task["kind"] != "video":
            continue
        shot_id = str(task["shot_id"])
        end_frame = int(task["job"]["payload"]["frame_range"][1])
        shot_ends[shot_id] = max(shot_ends.get(shot_id, 0), end_frame)
    require(bool(shot_ends), "execution request has no video timeline")
    return sum(shot_ends.values())


def preflight_workflows(config: dict[str, Any], execution: dict[str, Any]) -> dict[str, Any]:
    """Validate local ComfyUI API graphs and bindings before any provider call."""
    present = {task["kind"] for task in execution["tasks"]}
    report: dict[str, Any] = {}
    for kind in ("image", "video"):
        if kind not in present:
            continue
        kind_config = config.get(kind)
        require(isinstance(kind_config, dict), f"config.{kind} workflow settings are required")
        workflow_file = Path(str(kind_config.get("workflow_file", "")))
        if not workflow_file.is_absolute():
            workflow_file = Path.cwd() / workflow_file
        workflow = workflow_prompt(read_json(workflow_file))
        input_map = kind_config.get("inputs", {})
        require(isinstance(input_map, dict), f"config.{kind}.inputs must be an object")
        # Bind harmless sentinels to check every referenced node and input name.
        apply_bindings(workflow, input_map, {name: "__DIND_PREFLIGHT__" for name in input_map})
        output_spec = kind_config.get("output", {})
        require(isinstance(output_spec, dict), f"config.{kind}.output must be an object")
        output_node = str(output_spec.get("node_id", ""))
        require(output_node in workflow, f"config.{kind}.output references missing workflow node {output_node!r}")
        report[kind] = {"workflow_file": str(workflow_file), "node_count": len(workflow), "bound_inputs": len(input_map)}
    return report


def render(args: argparse.Namespace) -> int:
    execution_path = Path(args.execution).resolve()
    execution = validate_execution(read_json(execution_path))
    check_execution_approval(execution, args.execute)
    output_dir = Path(args.output_dir).resolve() / sanitize_component(execution["execution_id"])
    output_dir.mkdir(parents=True, exist_ok=True)
    config = read_json(Path(args.bindings).resolve())
    require(isinstance(config, dict) and config.get("schema") == "dind.comfyui-bindings.v1", "bindings file must use dind.comfyui-bindings.v1")
    preflight = preflight_workflows(config, execution)
    require(shutil.which(args.ffmpeg) is not None, f"FFmpeg was not found: {args.ffmpeg}")
    audio_file = Path(args.audio_file).resolve() if args.audio_file else None
    if audio_file is not None:
        require(audio_file.is_file() and audio_file.suffix.lower() == ".wav", "--audio-file must be an existing WAV exported by VentuSample")

    client = ComfyUIClient(args.comfyui_url, os.environ.get("DIND_COMFYUI_API_KEY"))
    health = client.health()
    state_path = output_dir / "execution-state.json"
    state = read_json(state_path) if state_path.exists() else {"schema": "dind.host-state.v1", "execution_id": execution["execution_id"], "jobs": {}}
    require(state.get("execution_id") == execution["execution_id"], "state file belongs to another execution")

    reference_root = Path(args.asset_root).resolve()
    reference_root.mkdir(parents=True, exist_ok=True)
    keyframe_artifacts: dict[str, list[Path]] = {}
    character_artifacts: dict[str, Path] = {}
    video_parts: list[tuple[Path, int]] = []
    last_frame_by_shot: dict[str, Path] = {}
    executed: list[str] = []
    skipped: list[dict[str, str]] = []
    task_list = execution["tasks"]
    for task in task_list:
        kind = task["kind"]
        task = {**task, "_project": execution["project"]}
        job = task["job"]
        job_key = job["job_key"]
        if kind not in {"image", "video"}:
            skipped.append({"job_key": job_key, "reason": "delegated_to_subsystem_or_future_host_adapter"})
            continue
        existing = state["jobs"].get(job_key, {})
        if existing.get("status") == "complete":
            existing_path = Path(existing.get("artifact", ""))
            try:
                existing_path = ensure_inside(existing_path, output_dir)
            except DindHostError:
                existing_path = Path(".")
            if existing_path.is_file() and existing_path.stat().st_size:
                outputs = [existing_path]
            else:
                outputs = []
        else:
            outputs = []
        if not outputs:
            if kind == "image":
                outputs = run_comfy_task(task, "image", config, client, output_dir, reference_root, [], None)
            else:
                shot_id = str(task.get("shot_id", "unknown-shot"))
                frame_paths = list(keyframe_artifacts.get(shot_id, []))
                payload = job.get("payload", {})
                for lock in payload.get("character_locks", []) if isinstance(payload, dict) else []:
                    if isinstance(lock, dict):
                        sheet = character_artifacts.get(str(lock.get("character_id", "")))
                        if sheet:
                            frame_paths.insert(0, sheet)
                previous = last_frame_by_shot.get(shot_id)
                outputs = run_comfy_task(task, "video", config, client, output_dir, reference_root, frame_paths, previous)
            state["jobs"][job_key] = {"status": "complete", "artifact": str(outputs[0]), "prompt_outputs": [str(path) for path in outputs]}
            write_json_atomic(state_path, state)
        executed.append(job_key)
        if kind == "image":
            role = task.get("role")
            if role == "keyframe":
                shot_id = str(task.get("shot_id", "unknown-shot"))
                keyframe_artifacts.setdefault(shot_id, []).append(outputs[0])
            elif role == "character_model_sheet":
                character_id = str(task.get("character_id", "unknown-character"))
                character_artifacts[character_id] = outputs[0]
        else:
            shot_id = str(task.get("shot_id", "unknown-shot"))
            chunk_index = int(task.get("chunk_index", 0))
            overlap = int(job.get("payload", {}).get("overlap_frames", 0) or 0)
            video_parts.append((outputs[0], overlap if chunk_index > 0 else 0))
            last_frame = output_dir / "handoff" / f"{sanitize_component(shot_id)}_{chunk_index:04d}.png"
            last_frame.parent.mkdir(parents=True, exist_ok=True)
            extract_last_frame(outputs[0], args.ffmpeg, last_frame)
            last_frame_by_shot[shot_id] = last_frame

    expected_frames = expected_frame_count(execution)
    master, qc = encode_master(video_parts, execution["project"], output_dir, args.ffmpeg, audio_file, expected_frames)
    evidence = import_evidence({
        "pytyliki_report": Path(args.pytyliki_report).resolve() if args.pytyliki_report else None,
        "oplage_snapshot": Path(args.oplage_snapshot).resolve() if args.oplage_snapshot else None,
        "kaskad_evidence": Path(args.kaskad_evidence).resolve() if args.kaskad_evidence else None,
        "motion_clip": Path(args.motion_clip).resolve() if args.motion_clip else None,
    })
    receipt = {
        "schema": RECEIPT_SCHEMA,
        "version": "1.0.0",
        "execution_id": execution["execution_id"],
        "project_id": execution["project"]["project_id"],
        "status": "MP4_MASTER_ENCODED_QC_REVIEW_REQUIRED",
        "output": str(master),
        "output_sha256": sha256_file(master),
        "output_bytes": master.stat().st_size,
        "executed_job_keys": executed,
        "delegated_job_keys": skipped,
        "character_model_sheets": {key: str(value) for key, value in character_artifacts.items()},
        "host": {"comfyui_url": args.comfyui_url, "health_checked": True, "comfyui_system_stats_keys": sorted(health.keys())},
        "qc": qc,
        "preflight": preflight,
        "subsystem_evidence": evidence,
        "publish_allowed": False,
        "limitations": [
            "A real provider workflow and its model weights must be installed in ComfyUI.",
            "VFX, final color grade, VentuSample DSP/mastering and perceptual continuity sign-off remain delegated stages unless supplied through their own adapters.",
            "The existence of an MP4 is not a visual-quality or identity-consistency pass."
        ]
    }
    receipt_path = output_dir / "render-receipt.json"
    write_json_atomic(receipt_path, receipt)
    print(json.dumps({"status": receipt["status"], "output": str(master), "receipt": str(receipt_path), "sha256": receipt["output_sha256"]}, ensure_ascii=False, indent=2))
    return 0


def doctor(args: argparse.Namespace) -> int:
    client = ComfyUIClient(args.comfyui_url, os.environ.get("DIND_COMFYUI_API_KEY"))
    health = client.health()
    ffmpeg_path = shutil.which(args.ffmpeg)
    require(ffmpeg_path is not None, f"FFmpeg was not found: {args.ffmpeg}")
    print(json.dumps({"comfyui": "reachable", "comfyui_url": args.comfyui_url, "health_keys": sorted(health.keys()), "ffmpeg": ffmpeg_path}, ensure_ascii=False, indent=2))
    return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description=__doc__)
    subparsers = parser.add_subparsers(dest="command", required=True)
    doctor_parser = subparsers.add_parser("doctor", help="check ComfyUI and FFmpeg availability")
    doctor_parser.add_argument("--comfyui-url", default=os.environ.get("DIND_COMFYUI_URL", "http://127.0.0.1:8188"))
    doctor_parser.add_argument("--ffmpeg", default=os.environ.get("DIND_FFMPEG", "ffmpeg"))
    doctor_parser.set_defaults(handler=doctor)

    render_parser = subparsers.add_parser("render", help="execute approved Reaper tasks and encode a real MP4")
    render_parser.add_argument("execution", help="JSON exported by Reaper")
    render_parser.add_argument("--bindings", default="config/comfyui-bindings.json", help="ComfyUI API workflow and input bindings")
    render_parser.add_argument("--output-dir", default=os.environ.get("DIND_OUTPUT_DIR", "output"))
    render_parser.add_argument("--asset-root", default=os.environ.get("DIND_ASSET_ROOT", "assets"))
    render_parser.add_argument("--comfyui-url", default=os.environ.get("DIND_COMFYUI_URL", "http://127.0.0.1:8188"))
    render_parser.add_argument("--ffmpeg", default=os.environ.get("DIND_FFMPEG", "ffmpeg"))
    render_parser.add_argument("--audio-file", help="optional mastered WAV exported by VentuSample")
    render_parser.add_argument("--pytyliki-report")
    render_parser.add_argument("--oplage-snapshot")
    render_parser.add_argument("--kaskad-evidence")
    render_parser.add_argument("--motion-clip")
    render_parser.add_argument("--execute", action="store_true", help="explicitly authorize external generation and MP4 encoding")
    render_parser.set_defaults(handler=render)
    return parser


def main(argv: list[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    try:
        return int(args.handler(args))
    except DindHostError as exc:
        print(f"DIND host error: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
