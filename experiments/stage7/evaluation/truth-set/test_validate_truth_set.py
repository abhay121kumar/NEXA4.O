import json
import unittest
from pathlib import Path

from validate_truth_set import validate_document


HERE = Path(__file__).resolve().parent
FIXTURES = HERE / "fixtures"


class TruthSetValidatorTests(unittest.TestCase):
    def load(self, name):
        return json.loads((FIXTURES / name).read_text(encoding="utf-8"))

    def codes(self, name):
        return {item["code"] for item in validate_document(self.load(name))}

    def test_valid_fixture_passes(self):
        self.assertEqual([], validate_document(self.load("valid-basic.json")))

    def test_final_mode_requires_250_rows(self):
        self.assertIn("FINAL_ROW_COUNT", {item["code"] for item in validate_document(self.load("valid-basic.json"), final=True)})

    def test_critical_row_requires_tag(self):
        self.assertIn("CRITICAL_TAGS_EMPTY", self.codes("invalid-critical-empty-tags.json"))

    def test_missing_evidence_status_is_constrained(self):
        self.assertIn("MISSING_STATUS_INVALID", self.codes("invalid-missing-status.json"))

    def test_missing_evidence_requires_search_scope(self):
        self.assertIn("MISSING_SEARCH_SCOPE", self.codes("invalid-missing-no-search-scope.json"))

    def test_source_id_hash_pair_must_match_manifest(self):
        self.assertIn("SOURCE_HASH_MISMATCH", self.codes("invalid-source-hash-pair.json"))

    def test_task_typo_is_rejected(self):
        self.assertIn("TASK_ID_INVALID", self.codes("invalid-task-id.json"))

    def test_exchange_fixture_cannot_establish_truth(self):
        self.assertIn("NON_SEMANTIC_SOURCE", self.codes("invalid-exchange-only-source.json"))


if __name__ == "__main__":
    unittest.main()
