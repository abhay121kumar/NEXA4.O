from __future__ import annotations

import importlib.util
import unittest
from pathlib import Path
from unittest.mock import patch


HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
SPEC = importlib.util.spec_from_file_location("inventory_v02", HERE / "lane_b_inventory_v02.py")
assert SPEC and SPEC.loader
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)
FIXTURE = HERE / "pre-live-v0.2/fixtures/inventory-complete-synthetic.jsonl"
ROW = {"bytes": 1, "path": "synthetic/a.txt", "sha256": "A" * 64}


class InventoryV02Tests(unittest.TestCase):
    def test_matching_enumeration_computes_complete(self) -> None:
        with patch.object(MODULE, "collect_records", return_value=[ROW]):
            result = MODULE.verify_inventory(ROOT, FIXTURE)
        self.assertTrue(result["inventory_complete"])
        self.assertEqual([], result["missing_paths"])
        self.assertEqual([], result["unexpected_paths"])

    def test_missing_observed_path_computes_incomplete(self) -> None:
        with patch.object(MODULE, "collect_records", return_value=[]):
            result = MODULE.verify_inventory(ROOT, FIXTURE)
        self.assertFalse(result["inventory_complete"])
        self.assertEqual(["synthetic/a.txt"], result["missing_paths"])

    def test_identity_mismatch_computes_incomplete(self) -> None:
        changed = dict(ROW, bytes=2)
        with patch.object(MODULE, "collect_records", return_value=[changed]):
            result = MODULE.verify_inventory(ROOT, FIXTURE)
        self.assertFalse(result["inventory_complete"])
        self.assertEqual(["synthetic/a.txt"], result["identity_mismatches"])


if __name__ == "__main__":
    unittest.main()
