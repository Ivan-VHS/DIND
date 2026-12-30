from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
import binascii
import struct
import zlib

from tools.dind_offline_inference import (
    OfflineInferenceError,
    block_network,
    dry_run,
    execute,
    verify_model_lock,
    write_model_lock,
)


def make_model_store(root: Path) -> Path:
    store = root / "models"
    folder = store / "local-anime"
    (folder / "unet").mkdir(parents=True)
    (folder / "model_index.json").write_text('{"_class_name":"DummyPipeline"}', encoding="utf-8")
    (folder / "imageforge.json").write_text(json.dumps({
        "id": "local-anime",
        "name": "Local Anime",
        "tasks": ["text2img", "img2img"],
        "pipeline": "DiffusionPipeline"
    }), encoding="utf-8")
    (folder / "unet" / "diffusion_pytorch_model.safetensors").write_bytes(b"test-local-weights")
    return store


def make_png(width: int, height: int) -> bytes:
    def chunk(kind: bytes, payload: bytes) -> bytes:
        body = kind + payload
        return struct.pack(">I", len(payload)) + body + struct.pack(">I", binascii.crc32(body) & 0xFFFFFFFF)
    raw = b"".join(b"\\x00" + b"\\x00" * (width * 3) for _ in range(height))
    ihdr = struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)
    return b"\\x89PNG\\r\\n\\x1a\\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b"")


def make_manifest(root: Path, model_store: Path) -> dict:
    return {
        "schema": "dind.offline_inference_request.v1",
        "project_id": "offline-test",
        "project_root": str(root),
        "model": {
            "model_id": "local-anime",
            "backend": "reaper.imageforge.diffusers.safetensors",
            "format": "diffusers-safetensors",
            "model_store": str(model_store),
            "lock_file": ".dind-model-lock.json"
        },
        "profile": {
            "device": "cpu",
            "low_vram": False,
            "output_dir": "runs",
            "base_seed": 4000,
            "seed_stride": 7,
            "width": 512,
            "height": 512,
            "steps": 2,
            "guidance_scale": 6.0,
            "scheduler": "euler",
            "strength": 0.5
        },
        "frames": [
            {"frame_index": 0, "frame_id": "key_000", "task": "text2img", "prompt": "first pose", "seed": 4000},
            {"frame_index": 1, "frame_id": "tween_001", "task": "img2img", "prompt": "transition pose", "source_image": "@previous", "seed": 4007}
        ],
        "policy": {
            "network_access": False,
            "outbound_tcp": False,
            "dns": False,
            "telemetry": False,
            "cloud_providers": False,
            "api_keys": False,
            "captcha": False,
            "remote_model_downloads": False,
            "remote_code": False
        },
        "approval_ref": "test-approved"
    }


class OfflineModelLockTests(unittest.TestCase):
    def test_lock_and_verify_local_safetensors(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            store = make_model_store(root)
            lock = write_model_lock(store, store / ".dind-model-lock.json")
            self.assertEqual(lock["schema"], "dind.local_model_lock.v1")
            self.assertEqual(verify_model_lock(store, "local-anime", store / ".dind-model-lock.json").model_id, "local-anime")

    def test_model_weight_tampering_is_rejected(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            store = make_model_store(root)
            lock_path = store / ".dind-model-lock.json"
            write_model_lock(store, lock_path)
            weight = store / "local-anime" / "unet" / "diffusion_pytorch_model.safetensors"
            weight.write_bytes(b"modified weights")
            with self.assertRaisesRegex(OfflineInferenceError, "size changed|checksum mismatch"):
                verify_model_lock(store, "local-anime", lock_path)

    def test_lock_does_not_overwrite_existing_file(self):
        with tempfile.TemporaryDirectory() as temporary:
            store = make_model_store(Path(temporary))
            lock_path = store / ".dind-model-lock.json"
            lock_path.write_text("existing", encoding="utf-8")
            with self.assertRaisesRegex(OfflineInferenceError, "Refusing to overwrite"):
                write_model_lock(store, lock_path)


class OfflinePolicyTests(unittest.TestCase):
    def test_network_guard_blocks_tcp_and_udp(self):
        import socket
        with block_network():
            client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            try:
                with self.assertRaisesRegex(OfflineInferenceError, "blocked a TCP"):
                    client.connect(("203.0.113.10", 443))
            finally:
                client.close()
            datagram = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
            try:
                with self.assertRaisesRegex(OfflineInferenceError, "blocked a UDP"):
                    datagram.sendto(b"probe", ("203.0.113.10", 53))
            finally:
                datagram.close()

    def test_manifest_rejects_remote_policy(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            store = make_model_store(root)
            write_model_lock(store, store / ".dind-model-lock.json")
            manifest = make_manifest(root, store)
            manifest["policy"]["network_access"] = True
            with self.assertRaisesRegex(OfflineInferenceError, "strict-offline"):
                dry_run(manifest)

    def test_manifest_rejects_secret_fields(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            store = make_model_store(root)
            write_model_lock(store, store / ".dind-model-lock.json")
            manifest = make_manifest(root, store)
            manifest["api_key"] = "must-not-be-stored"
            with self.assertRaisesRegex(OfflineInferenceError, "Forbidden remote/secret"):
                dry_run(manifest)

    def test_seed_schedule_must_be_exact(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            store = make_model_store(root)
            write_model_lock(store, store / ".dind-model-lock.json")
            manifest = make_manifest(root, store)
            manifest["frames"][1]["seed"] += 1
            with self.assertRaisesRegex(OfflineInferenceError, "deterministic seed schedule"):
                dry_run(manifest)

    def test_previous_frame_is_not_valid_for_first_frame(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            store = make_model_store(root)
            write_model_lock(store, store / ".dind-model-lock.json")
            manifest = make_manifest(root, store)
            manifest["frames"][0] = {
                "frame_index": 0, "frame_id": "first", "task": "img2img",
                "prompt": "first pose", "source_image": "@previous", "seed": 4000
            }
            with self.assertRaisesRegex(OfflineInferenceError, "first frame"):
                dry_run(manifest)


class OfflineExecutionTests(unittest.TestCase):
    def test_execute_generates_a_hashed_local_frame_sequence(self):
        class FakeEngine:
            calls = []
            def __init__(self, **kwargs):
                self.output_dir = Path(kwargs["output_dir"])
                self.output_dir.mkdir(parents=True)
            def generate(self, request):
                self.calls.append(request)
                width, height = request["width"], request["height"]
                png = b"\x89PNG\r\n\x1a\n" + b"\x00\x00\x00\x0dIHDR"
                png += width.to_bytes(4, "big") + height.to_bytes(4, "big")
                png += b"\x08\x02\x00\x00\x00" + b"\x00\x00\x00\x00"
                output = self.output_dir / f"frame_{request['seed']}.png"
                output.write_bytes(png)
                return SimpleNamespace(
                    image_path=str(output),
                    metadata_path=str(output.with_suffix(".json")),
                    seed=request["seed"],
                    width=width,
                    height=height
                )

        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            store = make_model_store(root)
            write_model_lock(store, store / ".dind-model-lock.json")
            result = execute(make_manifest(root, store), "run-001", engine_factory=FakeEngine)
            self.assertEqual(result["status"], "LOCAL_INFERENCE_COMPLETED_REVIEW_REQUIRED")
            self.assertEqual(result["frame_count"], 2)
            self.assertEqual([item["seed"] for item in result["frames"]], [4000, 4007])
            self.assertTrue((root / "runs" / "run-001" / "frames").is_dir())
            self.assertEqual(len(FakeEngine.calls), 2)
            self.assertTrue(all(len(item["sha256"]) == 64 for item in result["frames"]))

    def test_run_folder_is_never_overwritten(self):
        class FakeEngine:
            def __init__(self, **kwargs):
                self.output_dir = Path(kwargs["output_dir"])
                self.output_dir.mkdir(parents=True)

        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            store = make_model_store(root)
            write_model_lock(store, store / ".dind-model-lock.json")
            (root / "runs" / "run-001").mkdir(parents=True)
            with self.assertRaisesRegex(OfflineInferenceError, "refusing to overwrite"):
                execute(make_manifest(root, store), "run-001", engine_factory=FakeEngine)


if __name__ == "__main__":
    unittest.main()
