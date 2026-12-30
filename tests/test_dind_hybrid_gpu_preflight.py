from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from tools.dind_hybrid_gpu_preflight import (
    PreflightError,
    inspect_model_files,
    parse_nvidia_smi_rows,
    safe_asset_path,
)


class HybridGpuPreflightTests(unittest.TestCase):
    def test_parse_nvidia_smi_rows(self):
        rows = parse_nvidia_smi_rows(
            "NVIDIA RTX 4090, 24564, 18120\nNVIDIA RTX 6000 Ada, 49140, 40000\n"
        )
        self.assertEqual(len(rows), 2)
        self.assertEqual(rows[0]["name"], "NVIDIA RTX 4090")
        self.assertEqual(rows[0]["memory_total_mib"], 24564)
        self.assertEqual(rows[1]["memory_free_mib"], 40000)

    def test_model_inventory_hashes_present_files(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            model_file = root / "diffusion_models" / "model.safetensors"
            model_file.parent.mkdir(parents=True)
            model_file.write_bytes(b"actual-model-bytes")
            registry = {
                "models": {
                    "test_model": {
                        "files": ["diffusion_models/model.safetensors"]
                    }
                }
            }
            inspected, missing = inspect_model_files(root, registry, ["test_model"])
            self.assertEqual(missing, [])
            self.assertEqual(inspected[0]["bytes"], len(b"actual-model-bytes"))
            self.assertEqual(len(inspected[0]["sha256"]), 64)

    def test_missing_model_file_is_reported(self):
        with tempfile.TemporaryDirectory() as temp:
            registry = {
                "models": {
                    "test_model": {
                        "files": ["diffusion_models/missing.safetensors"]
                    }
                }
            }
            inspected, missing = inspect_model_files(Path(temp), registry, ["test_model"])
            self.assertEqual(inspected, [])
            self.assertIn("test_model: diffusion_models/missing.safetensors", missing)

    def test_model_path_escape_is_rejected(self):
        with tempfile.TemporaryDirectory() as temp:
            with self.assertRaises(PreflightError):
                safe_asset_path(Path(temp), "../outside.safetensors")


if __name__ == "__main__":
    unittest.main()
