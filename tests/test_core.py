from __future__ import annotations

import math
import sys
import unittest
from fractions import Fraction
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from dind_core import frames_to_seconds, seconds_to_frames, validate_project


def sample_project() -> dict:
    return {
        "schema": "dind.project.v1",
        "version": "1.0.0",
        "project": {
            "id": "test-project",
            "name": "Test",
            "width": 1920,
            "height": 1080,
            "fps": {"numerator": 24000, "denominator": 1001},
            "duration_frames": 240,
        },
        "assets": [{"id": "asset-1", "name": "plate.png", "kind": "image", "uri": "assets/plate.png"}],
        "tracks": [{
            "id": "track-1",
            "name": "V1",
            "kind": "video",
            "clips": [{
                "id": "clip-1",
                "media_id": "asset-1",
                "start_frame": 0,
                "duration_frames": 48,
                "keyframes": [{"frame": 0, "opacity": 1.0}],
            }],
        }],
    }


class TimebaseTests(unittest.TestCase):
    def test_24fps_frame_is_exact(self) -> None:
        self.assertEqual(frames_to_seconds(24, 24), Fraction(1, 1))

    def test_fractional_rate_is_exact(self) -> None:
        self.assertEqual(frames_to_seconds(24000, 24000, 1001), Fraction(1001, 1))

    def test_seconds_round_half_up(self) -> None:
        self.assertEqual(seconds_to_frames("0.5", 24), 12)
        self.assertEqual(seconds_to_frames("0.020833333333333333", 24), 1)

    def test_invalid_rate_is_rejected(self) -> None:
        with self.assertRaises(ValueError):
            frames_to_seconds(10, 0)


class ProjectValidationTests(unittest.TestCase):
    def test_valid_project(self) -> None:
        self.assertEqual(validate_project(sample_project()), [])

    def test_missing_asset_reference_is_rejected(self) -> None:
        project = sample_project()
        project["tracks"][0]["clips"][0]["media_id"] = "missing"
        self.assertTrue(any("unknown asset" in error for error in validate_project(project)))

    def test_duplicate_track_id_is_rejected(self) -> None:
        project = sample_project()
        project["tracks"].append({"id": "track-1", "kind": "video", "clips": []})
        self.assertTrue(any("duplicate track id" in error for error in validate_project(project)))

    def test_opacity_is_bounded(self) -> None:
        project = sample_project()
        project["tracks"][0]["clips"][0]["keyframes"][0]["opacity"] = 1.5
        self.assertTrue(any("opacity" in error for error in validate_project(project)))


    def test_boolean_numeric_fields_are_rejected(self) -> None:
        project = sample_project()
        project["project"]["width"] = True
        project["project"]["fps"]["denominator"] = False
        project["tracks"][0]["clips"][0]["start_frame"] = True
        project["tracks"][0]["clips"][0]["duration_frames"] = False
        project["tracks"][0]["clips"][0]["keyframes"][0]["frame"] = True
        errors = validate_project(project)
        self.assertTrue(any("project.width" in error for error in errors))
        self.assertTrue(any("fps.denominator" in error for error in errors))
        self.assertTrue(any("start_frame" in error for error in errors))
        self.assertTrue(any("duration_frames" in error for error in errors))
        self.assertTrue(any("keyframes" in error for error in errors))

    def test_clip_cannot_extend_past_project_duration(self) -> None:
        project = sample_project()
        project["tracks"][0]["clips"][0]["start_frame"] = 200
        project["tracks"][0]["clips"][0]["duration_frames"] = 48
        self.assertTrue(any("extends beyond project.duration_frames" in error
                            for error in validate_project(project)))

    def test_bool_values_are_not_accepted_for_source_and_asset_sizes(self) -> None:
        project = sample_project()
        project["tracks"][0]["clips"][0]["source_in_frame"] = True
        project["assets"][0]["size_bytes"] = True
        errors = validate_project(project)
        self.assertTrue(any("source_in_frame" in error for error in errors))
        self.assertTrue(any("size_bytes" in error for error in errors))

    def test_non_finite_motion_values_are_rejected(self) -> None:
        project = sample_project()
        project["tracks"][0]["clips"][0]["keyframes"][0]["scale_x"] = math.inf
        self.assertTrue(any("scale_x" in error for error in validate_project(project)))

    def test_boolean_and_non_finite_opacity_are_rejected(self) -> None:
        for opacity in (True, math.nan, math.inf, -math.inf):
            project = sample_project()
            project["tracks"][0]["clips"][0]["keyframes"][0]["opacity"] = opacity
            self.assertTrue(any("opacity" in error for error in validate_project(project)))

    def test_timebase_rejects_boolean_and_non_finite_values(self) -> None:
        with self.assertRaises(ValueError):
            frames_to_seconds(True, 24)
        with self.assertRaises(ValueError):
            seconds_to_frames(True, 24)
        with self.assertRaises(ValueError):
            seconds_to_frames(math.inf, 24)
        with self.assertRaises(ValueError):
            frames_to_seconds(10, True)


if __name__ == "__main__":
    unittest.main()
