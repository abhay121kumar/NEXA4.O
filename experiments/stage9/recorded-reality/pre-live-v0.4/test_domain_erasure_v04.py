"""Detection-power tests for the Stage 9 mechanical domain-erasure gate.

Every named check must be able to turn red for the intended reason, and the clean
policy must stay green, otherwise a passing gate would prove nothing.
All temporary material is created and removed inside the project directory.
"""

from __future__ import annotations

import importlib.util
import json
import shutil
import unittest
import uuid
from pathlib import Path


ROOT = Path(__file__).resolve().parent
PROJECT_ROOT = ROOT.parents[3]
POLICY = ROOT / "DOMAIN-ERASURE-POLICY-v0.4.json"
WORK_PARENT = ROOT / "_domain_erasure_test_work"

SPEC = importlib.util.spec_from_file_location("domain_erasure_v04", ROOT / "domain_erasure_v04.py")
assert SPEC and SPEC.loader
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


class DomainErasureGateTests(unittest.TestCase):
    def setUp(self) -> None:
        WORK_PARENT.mkdir(parents=True, exist_ok=True)
        self.work = WORK_PARENT / f"case-{uuid.uuid4().hex}"
        self.work.mkdir()
        self.policy = json.loads(POLICY.read_text(encoding="utf-8"))

    def tearDown(self) -> None:
        shutil.rmtree(self.work, ignore_errors=True)
        if WORK_PARENT.exists() and not any(WORK_PARENT.iterdir()):
            WORK_PARENT.rmdir()

    def _stage(self, relative: str, text: str) -> None:
        target = self.work / relative
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text(text, encoding="utf-8")

    def test_real_project_policy_passes(self) -> None:
        result = MODULE.check(PROJECT_ROOT, self.policy)
        self.assertEqual("PASS", result["status"], result["failures"])
        self.assertGreaterEqual(result["universal_contract_files_checked"], 10)

    def test_sample_term_in_universal_contract_turns_red(self) -> None:
        self._stage("contract.py", "def grade():\n    return 'the SPIRE case'\n")
        self._stage("sample.py", "SUBJECT = 'a cryogenic harness NCR'\n")
        policy = dict(self.policy, universal_contract_files=["contract.py"], declared_sample_population_files=["sample.py"])
        result = MODULE.check(self.work, policy)
        self.assertEqual("FAIL", result["status"])
        self.assertEqual(
            [{"path": "contract.py", "reason": "UNIVERSAL_CONTRACT_CONTAINS_SAMPLE_TERM", "terms": ["spire"]}],
            result["failures"],
        )

    def test_clean_contract_and_populated_sample_stay_green(self) -> None:
        self._stage("contract.py", "def grade(subject, status):\n    return status\n")
        self._stage("sample.py", "SUBJECT = 'a cryogenic harness NCR'\n")
        policy = dict(self.policy, universal_contract_files=["contract.py"], declared_sample_population_files=["sample.py"])
        result = MODULE.check(self.work, policy)
        self.assertEqual("PASS", result["status"], result["failures"])

    def test_exempted_file_without_sample_vocabulary_turns_red(self) -> None:
        self._stage("contract.py", "def grade(subject, status):\n    return status\n")
        self._stage("sample.py", "SUBJECT = 'a generic assertion with no sample vocabulary'\n")
        policy = dict(self.policy, universal_contract_files=["contract.py"], declared_sample_population_files=["sample.py"])
        result = MODULE.check(self.work, policy)
        self.assertEqual("FAIL", result["status"])
        self.assertEqual([{"path": "sample.py", "reason": "DECLARED_SAMPLE_FILE_HAS_NO_SAMPLE_TERM"}], result["failures"])

    def test_word_boundary_does_not_flag_substring_words(self) -> None:
        self._stage("contract.py", "PINNED_INDEX = 'the pinned derived index is unchanged'\n")
        self._stage("sample.py", "SUBJECT = 'a cryogenic harness NCR'\n")
        policy = dict(self.policy, universal_contract_files=["contract.py"], declared_sample_population_files=["sample.py"])
        result = MODULE.check(self.work, policy)
        self.assertEqual("PASS", result["status"], result["failures"])

    def test_overlapping_lists_are_invalid(self) -> None:
        self._stage("both.py", "SUBJECT = 'a cryogenic harness NCR'\n")
        policy_path = self.work / "policy.json"
        policy_path.write_text(
            json.dumps(dict(self.policy, universal_contract_files=["both.py"], declared_sample_population_files=["both.py"])),
            encoding="utf-8",
        )
        with self.assertRaises(MODULE.DomainErasureError):
            MODULE.load_policy(policy_path)

    def test_malformed_term_list_is_invalid(self) -> None:
        policy_path = self.work / "policy.json"
        policy_path.write_text(json.dumps(dict(self.policy, forbidden_case_insensitive_terms=[])), encoding="utf-8")
        with self.assertRaises(MODULE.DomainErasureError):
            MODULE.load_policy(policy_path)

    def test_missing_declared_file_is_invalid(self) -> None:
        policy = dict(self.policy, universal_contract_files=["absent.py"], declared_sample_population_files=[])
        with self.assertRaises(MODULE.DomainErasureError):
            MODULE.check(self.work, policy)


if __name__ == "__main__":
    unittest.main()
