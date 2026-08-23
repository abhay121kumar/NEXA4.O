from __future__ import annotations

import json
import shutil
import unittest
import uuid
from pathlib import Path

from validate_pre_live_package import PACKAGE_ROOT, PackageError, validate


TEST_PARENT = PACKAGE_ROOT.parent / "_validation_test_work"


class PackageValidationTests(unittest.TestCase):
    def setUp(self) -> None:
        TEST_PARENT.mkdir(parents=True, exist_ok=True)
        self.work = TEST_PARENT / f"case-{uuid.uuid4().hex}"
        shutil.copytree(PACKAGE_ROOT, self.work, ignore=shutil.ignore_patterns("__pycache__", "PACKAGE-MANIFEST-v0.1.json"))

    def tearDown(self) -> None:
        if self.work.exists():
            shutil.rmtree(self.work)
        if TEST_PARENT.exists() and not any(TEST_PARENT.iterdir()):
            TEST_PARENT.rmdir()

    def test_clean_unsealed_package_passes(self) -> None:
        self.assertEqual("PASS", validate(self.work)["status"])

    def test_sample_term_in_semantic_contract_fails(self) -> None:
        path = self.work / "INTERPRETATION-PROMPT-CONTRACT-v0.1.md"
        path.write_text(path.read_text(encoding="utf-8") + "\nCATIA\n", encoding="utf-8")
        with self.assertRaises(PackageError):
            validate(self.work)

    def test_prefilled_expression_fails(self) -> None:
        path = self.work / "SESSION-TEMPLATE-v0.1.json"
        data = json.loads(path.read_text(encoding="utf-8"))
        data["events"] = [{"event_type": "EXPRESSION_RECEIVED"}]
        path.write_text(json.dumps(data), encoding="utf-8")
        with self.assertRaises(PackageError):
            validate(self.work)

    def test_prefilled_runtime_identity_fails(self) -> None:
        path = self.work / "SESSION-TEMPLATE-v0.1.json"
        data = json.loads(path.read_text(encoding="utf-8"))
        data["runtime"]["interpreter_identity"] = "preselected"
        path.write_text(json.dumps(data), encoding="utf-8")
        with self.assertRaises(PackageError):
            validate(self.work)

    def test_missing_contract_fails(self) -> None:
        (self.work / "HUMAN-JUDGMENT-CONTRACT-v0.1.md").unlink()
        with self.assertRaises(PackageError):
            validate(self.work)


if __name__ == "__main__":
    unittest.main()
