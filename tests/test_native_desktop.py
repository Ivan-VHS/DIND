from __future__ import annotations
import unittest
from tools.dind_core import validate_project
from native_gui.visuals import mix_colour, rounded_points


def sample_project():
    return {
        "schema": "dind.project.v1", "version": "1.0.0",
        "project": {"id": "test-project", "name": "Test", "width": 1920, "height": 1080,
                    "fps": {"numerator": 24, "denominator": 1}, "duration_frames": 240},
        "assets": [{"id": "asset-1", "name": "still.png", "kind": "image", "uri": "file:///tmp/still.png"}],
        "tracks": [{"id": "track-1", "name": "V1", "kind": "video", "clips": [
            {"id": "clip-1", "media_id": "asset-1", "name": "Shot", "kind": "video",
             "start_frame": 0, "duration_frames": 48, "source_in_frame": 0,
             "keyframes": [{"frame": 0, "opacity": 1.0}]}
        ]}]
    }


class NativeDesktopTests(unittest.TestCase):
    def test_valid_manifest_passes_dind_core(self):
        self.assertEqual(validate_project(sample_project()), [])

    def test_unknown_media_reference_is_rejected(self):
        project = sample_project()
        project["tracks"][0]["clips"][0]["media_id"] = "missing"
        self.assertTrue(any("unknown asset" in error for error in validate_project(project)))

    def test_emboss_colour_is_deterministic(self):
        self.assertEqual(mix_colour("#000000", "#ffffff", 0.5), "#808080")

    def test_rounded_control_geometry_is_stable(self):
        points = rounded_points(0, 0, 100, 32, 7)
        self.assertEqual(len(points), 16)
        self.assertTrue(all(0 <= value <= 100 for value in points))


if __name__ == "__main__":
    unittest.main()
