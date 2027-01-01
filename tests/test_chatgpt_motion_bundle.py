import hashlib
import json
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts" / "tools"))

from chatgpt_motion_bundle import BundleError, build_chatgpt_prompt, validate_bundle


class ChatGPTMotionBundleTests(unittest.TestCase):
    def make_bundle(self, root: Path, paths=None, indices=None, payloads=None):
        paths = paths or ["frames/frame-000.png", "frames/frame-001.png"]
        indices = indices or list(range(len(paths)))
        payloads = payloads or [b"frame-zero", b"frame-one"]
        frames = []
        for path, index, payload in zip(paths, indices, payloads):
            target = root / path
            if ".." not in Path(path).parts:
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_bytes(payload)
            frames.append({"index": index, "path": path, "sha256": hashlib.sha256(payload).hexdigest()})
        manifest = {
            "schema": "ivhs.chatgpt-motion-bundle.v1",
            "project_id": "demo",
            "sequence_id": "seq-01",
            "fps": {"num": 12, "den": 1},
            "canvas": {"width": 512, "height": 512},
            "loop": True,
            "frames": frames,
        }
        manifest_path = root / "bundle.json"
        manifest_path.write_text(json.dumps(manifest), encoding="utf-8")
        return manifest_path

    def test_accepts_ordered_files_with_matching_sha256(self):
        with tempfile.TemporaryDirectory() as tmp:
            manifest = self.make_bundle(Path(tmp))
            data, frame_paths = validate_bundle(manifest)
            self.assertEqual(data["project_id"], "demo")
            self.assertEqual([p.name for p in frame_paths], ["frame-000.png", "frame-001.png"])

    def test_rejects_path_traversal(self):
        with tempfile.TemporaryDirectory() as tmp:
            manifest = self.make_bundle(Path(tmp), paths=["../escape.png"], indices=[0], payloads=[b"x"])
            with self.assertRaisesRegex(BundleError, "unsafe frame path"):
                validate_bundle(manifest)

    def test_rejects_sha256_mismatch(self):
        with tempfile.TemporaryDirectory() as tmp:
            manifest = self.make_bundle(Path(tmp))
            data = json.loads(manifest.read_text(encoding="utf-8"))
            data["frames"][0]["sha256"] = "0" * 64
            manifest.write_text(json.dumps(data), encoding="utf-8")
            with self.assertRaisesRegex(BundleError, "sha256 mismatch"):
                validate_bundle(manifest)

    def test_rejects_non_contiguous_frame_indices(self):
        with tempfile.TemporaryDirectory() as tmp:
            manifest = self.make_bundle(Path(tmp), indices=[0, 2])
            with self.assertRaisesRegex(BundleError, "contiguous"):
                validate_bundle(manifest)

    def test_prompt_keeps_negative_constraints_separate(self):
        brief = {
            "schema": "ivhs.chatgpt-motion-brief.v1",
            "project": "Demo",
            "target": "gif",
            "duration_seconds": 3,
            "aspect_ratio": "1:1",
            "subject": "A small robot",
            "action": "waves once and returns to its starting pose",
            "scene": "a quiet studio desk",
            "camera": "locked medium shot",
            "visual_style": "clean 2D illustration",
            "palette": "black, white and yellow",
            "continuity_anchor": "same robot silhouette and facial display",
            "preserve": ["same proportions", "same background"],
            "avoid": ["text", "watermarks"],
        }
        prompt = build_chatgpt_prompt(brief)
        self.assertIn("NEGATIVE CONSTRAINTS", prompt)
        self.assertIn("watermarks", prompt)
        self.assertIn("seamless loop", prompt.lower())


if __name__ == "__main__":
    unittest.main()
