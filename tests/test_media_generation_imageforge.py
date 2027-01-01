import sys
import unittest
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "media_generation"))
from dind_openai_imageforge import build_payload


class ImageForgePayloadTests(unittest.TestCase):
    def test_png_final_uses_high_quality(self):
        payload = build_payload("image", "Cinematic key art", "gpt-image-2.6-sunburst",
                                "max", "1536x1024", 16, 80)
        self.assertEqual(payload["output_format"], "png")
        self.assertEqual(payload["quality"], "max")
        self.assertNotIn("frame_count", payload)

    def test_gif_has_frame_controls(self):
        payload = build_payload("gif", "A seamless loop", "gpt-image-2.6-sunburst",
                                "xhigh", "1536x1024", 16, 80)
        self.assertEqual((payload["frame_count"], payload["frame_duration_ms"]), (16, 80))

    def test_gif_rejects_more_than_sixteen_frames(self):
        with self.assertRaises(ValueError):
            build_payload("gif", "loop", "gpt-image-2.6-sunburst", "high",
                          "1536x1024", 17, 80)

    def test_invalid_custom_dimensions_are_rejected(self):
        with self.assertRaises(ValueError):
            build_payload("image", "x", "gpt-image-2.6-sunburst", "high",
                          "500x500", 9, 200)


if __name__ == "__main__":
    unittest.main()
