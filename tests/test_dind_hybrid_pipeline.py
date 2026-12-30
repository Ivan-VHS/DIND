from __future__ import annotations

import json

import tempfile
import unittest
from pathlib import Path

from unittest.mock import patch
import urllib.error

from tools.dind_hybrid_pipeline import (
    ComfyClient,
    PipelineError,
    _video_filter,
    build_audio_sources,
    image_outputs,
    safe_child,
    validate_manifest,
    write_json,
)


def sample_manifest():
    return {
        "schema": "dind.hybrid_anime_request.v1",
        "project": {
            "project_id": "test-project",
            "title": "Test Hybrid Anime",
            "fps": 24,
            "width": 1280,
            "height": 720,
            "seed": 1,
            "visual_bible": "hand-drawn anime",
        },
        "characters": [{
            "id": "hero",
            "identity_prompt": "fixed face, hair and costume",
            "invariants": ["red scarf"],
        }],
        "shots": [{
            "id": "shot-01",
            "render_mode": "handdrawn_keyframes",
            "duration_frames": 48,
            "character_ids": ["hero"],
            "keyframes": [
                {"id": "first", "prompt": "neutral pose"},
                {"id": "last", "prompt": "jump pose"},
            ],
        }],
        "audio": {"tracks": [{"path": "audio/master.wav"}]},
        "production_plan": {
            "schema": "dind.hybrid_production_plan.v1",
            "source_language": "Reaper",
            "execution_status": "PLAN_READY_HOST_APPROVAL_REQUIRED",
            "approval": {"required": True, "state": "PENDING"},
            "stage_order": [
                "identity_bible", "image_first_keyframes", "hybrid_motion",
                "temporal_stabilization", "compositing", "sound", "master_delivery_and_qc",
            ],
            "identity_stage": {"jobs": [{
                "character_id": "hero",
                "provider_prompt": "canonical turnaround sheet",
                "provider_negative_prompt": "identity drift",
                "provider_seed": 1,
            }]},
            "shot_cards": [{
                "shot_id": "shot-01",
                "motion_route": {
                    "mode": "handdrawn_keyframes",
                    "provider_operation": "animation",
                    "frame_count": 48,
                    "positive_prompt": "animate approved first and last poses",
                    "negative_prompt": "identity drift",
                },
                "keyframe_jobs": [
                    {"keyframe_id": "first", "provider_prompt": "first frame", "provider_negative_prompt": "drift", "provider_seed": 1},
                    {"keyframe_id": "last", "provider_prompt": "last frame", "provider_negative_prompt": "drift", "provider_seed": 48},
                ],
            }],
            "audio_plan": {"owner": "VentuSample", "tracks": [{"path": "audio/master.wav"}]},
        },
    }


class ComfyClientBoundaryTests(unittest.TestCase):
    def test_client_rejects_invalid_timeout_and_poll_budgets(self):
        base = {"comfyui": {"base_url": "http://127.0.0.1:8188"}}
        for timeout in (True, False, 0, -1, 601, 1.5):
            with self.subTest(timeout=timeout):
                with self.assertRaises(PipelineError):
                    ComfyClient(base, Path("."), timeout)
        for interval in (True, 0, -1, 30.1, float("nan"), float("inf"), "2"):
            with self.subTest(interval=interval):
                config = {"comfyui": {"base_url": "http://127.0.0.1:8188",
                                      "poll_interval_seconds": interval}}
                with self.assertRaises(PipelineError):
                    ComfyClient(config, Path("."), 10)
        for duration in (True, 0, -1, 86401, 1.5, "60"):
            with self.subTest(duration=duration):
                config = {"comfyui": {"base_url": "http://127.0.0.1:8188",
                                      "job_timeout_seconds": duration}}
                with self.assertRaises(PipelineError):
                    ComfyClient(config, Path("."), 10)

    def test_remote_http_and_embedded_credentials_are_rejected(self):
        for url in ("http://example.com:8188", "https://user:password@example.com:8188"):
            with self.subTest(url=url):
                config = {"comfyui": {"base_url": url, "allow_remote_http": True}}
                with self.assertRaises(PipelineError):
                    ComfyClient(config, Path("."), 10)
        config = {"comfyui": {"base_url": "https://example.com:8188",
                              "allow_remote_http": True}}
        self.assertTrue(ComfyClient(config, Path("."), 10).base_url.startswith("https://"))

    def test_safe_get_retries_transient_errors_but_post_does_not(self):
        client = ComfyClient({"comfyui": {"base_url": "http://127.0.0.1:8188"}},
                             Path("."), 10)

        class Response:
            headers = {}
            def __enter__(self):
                return self
            def __exit__(self, *args):
                return False
            def read(self, limit):
                return b"ok"

        with patch("tools.dind_hybrid_pipeline.urllib.request.urlopen",
                   side_effect=[urllib.error.URLError("temporary"), Response()]) as opened, \
             patch("tools.dind_hybrid_pipeline.time.sleep"):
            self.assertEqual(client._request("/system_stats", retryable=True), b"ok")
            self.assertEqual(opened.call_count, 2)

        with patch("tools.dind_hybrid_pipeline.urllib.request.urlopen",
                   side_effect=urllib.error.URLError("temporary")) as opened:
            with self.assertRaises(PipelineError):
                client._request("/prompt", data=b"{}", retryable=True)
            self.assertEqual(opened.call_count, 1)

    def test_provider_response_is_bounded(self):
        client = ComfyClient({"comfyui": {"base_url": "http://127.0.0.1:8188"}},
                             Path("."), 10)

        class Response:
            headers = {}
            def __init__(self, payload):
                self.payload = payload
            def __enter__(self):
                return self
            def __exit__(self, *args):
                return False
            def read(self, limit):
                self.limit = limit
                return self.payload[:limit]

        with patch("tools.dind_hybrid_pipeline.MAX_PROVIDER_RESPONSE_BYTES", 4):
            with patch("tools.dind_hybrid_pipeline.urllib.request.urlopen",
                       return_value=Response(b"12345")):
                with self.assertRaisesRegex(PipelineError, "response exceeds"):
                    client._request("/history")
            with patch("tools.dind_hybrid_pipeline.urllib.request.urlopen",
                       return_value=Response(b"1234")):
                self.assertEqual(client._request("/history"), b"1234")

    def test_completed_provider_job_without_outputs_fails_immediately(self):
        client = ComfyClient({"comfyui": {"base_url": "http://127.0.0.1:8188"}},
                             Path("."), 10)
        client.job_timeout = 60
        response = json.dumps({"job-1": {"status": {"completed": True,
                                                       "status_str": "success"},
                                          "outputs": {}}}).encode()
        with patch.object(client, "_request", return_value=response) as request, \
             patch("tools.dind_hybrid_pipeline.time.sleep") as sleep:
            with self.assertRaisesRegex(PipelineError, "completed without output"):
                client._poll("job-1")
            request.assert_called_once()
            sleep.assert_not_called()

    def test_upload_rejects_symlinks_and_size_growth(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            target = root / "image.png"
            target.write_bytes(b"pixels")
            client = ComfyClient({"comfyui": {"base_url": "http://127.0.0.1:8188"}},
                                 root, 10)
            link = root / "link.png"
            try:
                link.symlink_to(target)
            except (OSError, NotImplementedError):
                self.skipTest("symlinks are unavailable on this platform")
            with self.assertRaisesRegex(PipelineError, "regular non-symlink"):
                client.upload_image(link)

    def test_provider_request_path_must_be_origin_relative(self):
        client = ComfyClient({"comfyui": {"base_url": "http://127.0.0.1:8188"}},
                             Path("."), 10)
        for path in ("", "//evil.example/path", "https://evil.example/path", "relative"):
            with self.subTest(path=path):
                with self.assertRaises(PipelineError):
                    client._request(path)


class HybridPipelineTests(unittest.TestCase):
    def test_write_json_preserves_previous_receipt_when_publish_fails(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "receipt.json"
            path.write_text('{"status":"previous"}\n', encoding="utf-8")
            with patch("tools.dind_hybrid_pipeline.os.replace", side_effect=OSError("simulated interruption")):
                with self.assertRaisesRegex(PipelineError, "atomically write"):
                    write_json(path, {"status": "new"})
            self.assertEqual(json.loads(path.read_text(encoding="utf-8")), {"status": "previous"})
            self.assertEqual(list(Path(directory).iterdir()), [path])

    def test_write_json_publishes_complete_document(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "nested" / "receipt.json"
            write_json(path, {"job": "job-1", "status": "verified"})
            self.assertEqual(
                json.loads(path.read_text(encoding="utf-8")),
                {"job": "job-1", "status": "verified"},
            )
            self.assertEqual(list(path.parent.iterdir()), [path])

    def test_valid_manifest_accepts_hybrid_animation_route(self):
        validate_manifest(sample_manifest())

    def test_manifest_rejects_non_reaper_production_source(self):
        manifest = sample_manifest()
        manifest["production_plan"]["source_language"] = "Python"
        with self.assertRaisesRegex(PipelineError, "Reaper-authored"):
            validate_manifest(manifest)

    def test_manifest_rejects_mismatched_shot_route(self):
        manifest = sample_manifest()
        manifest["production_plan"]["shot_cards"][0]["motion_route"]["provider_operation"] = "video_i2v"
        with self.assertRaisesRegex(PipelineError, "motion mode and provider operation disagree"):
            validate_manifest(manifest)

    def test_manifest_rejects_unknown_character_reference(self):
        manifest = sample_manifest()
        manifest["shots"][0]["character_ids"] = ["missing"]
        with self.assertRaisesRegex(PipelineError, "unknown character"):
            validate_manifest(manifest)

    def test_manifest_rejects_missing_first_or_last_keyframe(self):
        manifest = sample_manifest()
        manifest["shots"][0]["keyframes"][0]["id"] = "opening"
        with self.assertRaisesRegex(PipelineError, "first and last"):
            validate_manifest(manifest)

    def test_manifest_rejects_boolean_and_coerced_numeric_values(self):
        for field, value in (("fps", True), ("width", "1280"), ("height", 720.0)):
            with self.subTest(field=field):
                manifest = sample_manifest()
                manifest["project"][field] = value
                with self.assertRaisesRegex(PipelineError, "must be an integer"):
                    validate_manifest(manifest)
        manifest = sample_manifest()
        manifest["shots"][0]["duration_frames"] = True
        with self.assertRaisesRegex(PipelineError, "duration_frames must be an integer"):
            validate_manifest(manifest)

    def test_manifest_rejects_malformed_nested_records(self):
        manifest = sample_manifest()
        manifest["shots"][0]["keyframes"][1] = "not-a-keyframe"
        with self.assertRaisesRegex(PipelineError, "every keyframe must be an object"):
            validate_manifest(manifest)
        manifest = sample_manifest()
        manifest["shots"][0]["character_ids"] = [["hero"]]
        with self.assertRaisesRegex(PipelineError, "array of string IDs"):
            validate_manifest(manifest)
        manifest = sample_manifest()
        manifest["characters"][0]["invariants"] = "red scarf"
        with self.assertRaisesRegex(PipelineError, "invariants must be an array"):
            validate_manifest(manifest)

    def test_manifest_rejects_invalid_motion_mode(self):
        manifest = sample_manifest()
        manifest["shots"][0]["render_mode"] = "text_to_video_only"
        with self.assertRaisesRegex(PipelineError, "render_mode"):
            validate_manifest(manifest)

    def test_safe_child_rejects_path_traversal(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            with self.assertRaises(PipelineError):
                safe_child(root, "../outside.wav")

    def test_audio_paths_are_resolved_inside_project_root(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            audio = root / "audio" / "master.wav"
            audio.parent.mkdir()
            audio.write_bytes(b"wav")
            sources = build_audio_sources(sample_manifest(), {}, root)
            self.assertEqual(sources[0][0], audio.resolve())
            self.assertEqual(sources[0][1:], (1.0, 0))

    def test_audio_path_must_exist(self):
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(PipelineError, "does not exist"):
                build_audio_sources(sample_manifest(), {}, Path(directory))

    def test_comfy_binding_writes_only_declared_node_input(self):
        client = ComfyClient.__new__(ComfyClient)
        graph = {"6": {"inputs": {"text": "old", "clip": ["1", 0]}}}
        operation = {
            "file": "test.json",
            "bindings": {
                "positive_prompt": {"node": "6", "input": "text", "source": "prompt"}
            },
        }
        bound = client._bind(graph, operation, {"prompt": "new prompt"})
        self.assertEqual(bound["6"]["inputs"]["text"], "new prompt")
        self.assertEqual(graph["6"]["inputs"]["text"], "old")
        self.assertEqual(bound["6"]["inputs"]["clip"], ["1", 0])

    def test_comfy_binding_fails_closed_for_missing_context(self):
        client = ComfyClient.__new__(ComfyClient)
        graph = {"6": {"inputs": {"text": "old"}}}
        operation = {
            "file": "test.json",
            "bindings": {
                "prompt": {"node": "6", "input": "text", "source": "prompt"}
            },
        }
        with self.assertRaisesRegex(PipelineError, "missing context"):
            client._bind(graph, operation, {})

    def test_video_filter_includes_temporal_and_glue_layers(self):
        chain = _video_filter({
            "finishing": {
                "deflicker": True,
                "minterpolate": False,
                "eq": {"contrast": 1.04, "saturation": 1.08, "brightness": -0.01},
                "vignette": True,
                "grain": True,
            }
        }, None, 24, 1280, 720)
        self.assertIn("deflicker", chain)
        self.assertIn("fps=24", chain)
        self.assertIn("vignette", chain)
        self.assertIn("noise=alls=2", chain)

    def test_image_outputs_filter_only_still_images(self):
        values = [Path("a.png"), Path("b.mp4"), Path("c.webp")]
        self.assertEqual(image_outputs(values), [Path("a.png"), Path("c.webp")])


if __name__ == "__main__":
    unittest.main()
