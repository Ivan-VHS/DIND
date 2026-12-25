from __future__ import annotations

import importlib.util
import json
import tempfile
import unittest
from pathlib import Path

MODULE_PATH = Path(__file__).resolve().parents[1] / "host" / "dind_host.py"
SPEC = importlib.util.spec_from_file_location("dind_host", MODULE_PATH)
dind_host = importlib.util.module_from_spec(SPEC)
assert SPEC and SPEC.loader
SPEC.loader.exec_module(dind_host)


class ExecutionContractTests(unittest.TestCase):
    def execution(self):
        return {
            "schema": "dind.execution_request.v1",
            "execution_id": "anime_test_01",
            "project": {"project_id": "anime_test", "title": "Test", "fps": 24, "width": 1280, "height": 720},
            "tasks": [
                {"kind": "image", "role": "keyframe", "shot_id": "shot_01",
                 "job": {"schema": "dind.job.v1", "job_type": "image.generate_keyframe", "job_key": "anime:shot:key:0", "payload": {}}},
                {"kind": "video", "role": "video_chunk", "shot_id": "shot_01", "chunk_index": 0, "depends_on_chunk": -1,
                 "job": {"schema": "dind.job.v1", "job_type": "video.generate_shot_chunk", "job_key": "anime:shot:video:0", "payload": {"frame_range": [0, 24]}}}
            ],
            "approvals": {"image_generation": True, "video_generation": True, "master_encode": True, "external_provider_calls": True}
        }

    def test_accepts_valid_execution(self):
        result = dind_host.validate_execution(self.execution())
        self.assertEqual(result["execution_id"], "anime_test_01")

    def test_rejects_duplicate_jobs(self):
        value = self.execution()
        value["tasks"].append(value["tasks"][0])
        with self.assertRaises(dind_host.DindHostError):
            dind_host.validate_execution(value)

    def test_rejects_out_of_order_video_chunks(self):
        value = self.execution()
        first = value["tasks"][1]
        second = {**first, "chunk_index": 2, "depends_on_chunk": 1,
                  "job": {**first["job"], "job_key": "anime:shot:video:2",
                          "payload": {"frame_range": [24, 48]}}}
        value["tasks"].append(second)
        with self.assertRaises(dind_host.DindHostError):
            dind_host.validate_execution(value)

    def test_rejects_video_frame_gap(self):
        value = self.execution()
        first = value["tasks"][1]
        second = {**first, "chunk_index": 1, "depends_on_chunk": 0,
                  "job": {**first["job"], "job_key": "anime:shot:video:1",
                          "payload": {"frame_range": [25, 48]}}}
        value["tasks"].append(second)
        with self.assertRaises(dind_host.DindHostError):
            dind_host.validate_execution(value)

    def test_rejects_wrong_schema(self):
        value = self.execution()
        value["schema"] = "dind.execution_request.v0"
        with self.assertRaises(dind_host.DindHostError):
            dind_host.validate_execution(value)

    def test_execution_requires_both_reaper_and_cli_approval(self):
        value = self.execution()
        with self.assertRaises(dind_host.DindHostError):
            dind_host.check_execution_approval(value, False)
        value["approvals"]["video_generation"] = False
        with self.assertRaises(dind_host.DindHostError):
            dind_host.check_execution_approval(value, True)

    def test_expected_frame_count_uses_reaper_shot_ranges(self):
        value = self.execution()
        value["tasks"].append({
            "kind": "video", "role": "video_chunk", "shot_id": "shot_01",
            "chunk_index": 1, "depends_on_chunk": 0,
            "job": {"schema": "dind.job.v1", "job_type": "video.generate_shot_chunk",
                    "job_key": "anime:shot:video:1", "payload": {"frame_range": [24, 48]}}
        })
        value["tasks"].append({
            "kind": "video", "role": "video_chunk", "shot_id": "shot_02",
            "chunk_index": 0, "depends_on_chunk": -1,
            "job": {"schema": "dind.job.v1", "job_type": "video.generate_shot_chunk",
                    "job_key": "anime:shot2:video:0", "payload": {"frame_range": [0, 12]}}
        })
        self.assertEqual(dind_host.expected_frame_count(value), 60)


class WorkflowBindingTests(unittest.TestCase):
    def workflow(self):
        return {"1": {"class_type": "CLIPTextEncode", "inputs": {"text": "default"}},
                "2": {"class_type": "KSampler", "inputs": {"seed": 1}}}

    def test_binding_updates_only_declared_inputs(self):
        graph = self.workflow()
        mapping = {"prompt": {"node_id": "1", "input": "text"}, "seed": {"node_id": "2", "input": "seed"}}
        result = dind_host.apply_bindings(graph, mapping, {"prompt": "anime", "seed": 42})
        self.assertEqual(result["1"]["inputs"]["text"], "anime")
        self.assertEqual(result["2"]["inputs"]["seed"], 42)

    def test_missing_workflow_input_fails_closed(self):
        with self.assertRaises(dind_host.DindHostError):
            dind_host.apply_bindings(self.workflow(), {"prompt": {"node_id": "1", "input": "missing"}}, {"prompt": "x"})

    def test_missing_node_fails_closed(self):
        with self.assertRaises(dind_host.DindHostError):
            dind_host.apply_bindings(self.workflow(), {"prompt": {"node_id": "99", "input": "text"}}, {"prompt": "x"})

    def test_workflow_requires_api_format(self):
        with self.assertRaises(dind_host.DindHostError):
            dind_host.workflow_prompt({"nodes": []})

    def test_preflight_checks_workflow_and_bindings_before_execution(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "image.json").write_text(json.dumps(self.workflow()), encoding="utf-8")
            (root / "video.json").write_text(json.dumps(self.workflow()), encoding="utf-8")
            config = {
                "schema": "dind.comfyui-bindings.v1",
                "image": {"workflow_file": str(root / "image.json"), "inputs": {"prompt": {"node_id": "1", "input": "text"}}, "output": {"node_id": "1", "key": "images"}},
                "video": {"workflow_file": str(root / "video.json"), "inputs": {"seed": {"node_id": "2", "input": "seed"}}, "output": {"node_id": "2", "key": "videos"}}
            }
            report = dind_host.preflight_workflows(config, self._execution_for_preflight())
            self.assertEqual(report["image"]["node_count"], 2)
            self.assertEqual(report["video"]["bound_inputs"], 1)

    @staticmethod
    def _execution_for_preflight():
        return {"tasks": [{"kind": "image"}, {"kind": "video"}]}


class MediaSafetyTests(unittest.TestCase):
    def test_component_sanitization(self):
        self.assertEqual(dind_host.sanitize_component("project/shot:video 01"), "project_shot_video_01")

    def test_path_escape_is_rejected(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp) / "assets"
            root.mkdir()
            with self.assertRaises(dind_host.DindHostError):
                dind_host.ensure_inside(root.parent / "outside.png", root)

    def test_output_selection_rejects_still_when_video_expected(self):
        history = {"outputs": {"30": {"images": [{"filename": "frame.png"}]}}}
        with self.assertRaises(dind_host.DindHostError):
            dind_host.output_items(history, {"node_id": "30", "key": "images"}, "video")

    def test_receipt_json_is_atomically_written(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "nested" / "receipt.json"
            dind_host.write_json_atomic(path, {"schema": "dind.render_receipt.v1", "ok": True})
            self.assertEqual(json.loads(path.read_text(encoding="utf-8"))["ok"], True)


if __name__ == "__main__":
    unittest.main()
