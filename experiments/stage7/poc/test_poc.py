import importlib.util
import json
import sys
import threading
import unittest
from datetime import datetime, timezone
from pathlib import Path
from urllib.request import urlopen


HERE = Path(__file__).absolute().parent
SPEC = importlib.util.spec_from_file_location("poc", HERE / "poc.py")
poc = importlib.util.module_from_spec(SPEC)
assert SPEC.loader is not None
sys.modules[SPEC.name] = poc
SPEC.loader.exec_module(poc)
SERVER_SPEC = importlib.util.spec_from_file_location("poc_server", HERE / "server.py")
poc_server = importlib.util.module_from_spec(SERVER_SPEC)
assert SERVER_SPEC.loader is not None
sys.modules[SERVER_SPEC.name] = poc_server
SERVER_SPEC.loader.exec_module(poc_server)
JUDGMENT_PATH = HERE / "runs" / "_test-poc-judgments.jsonl"


class PocTests(unittest.TestCase):
    def setUp(self):
        if JUDGMENT_PATH.exists():
            JUDGMENT_PATH.unlink()
        self.index = poc.PublicDemoIndex()

    def tearDown(self):
        if JUDGMENT_PATH.exists():
            JUDGMENT_PATH.unlink()

    def test_exact_four_cases_and_authoritative_pdf_verification(self):
        self.assertEqual(4, len(self.index.cases))
        self.assertEqual("PASS", self.index.verification["status"])
        self.assertEqual(2, len(self.index.verification["sources"]))
        self.assertEqual(4, len(self.index.verification["cases"]))
        for source in self.index.manifest["sources"]:
            self.assertTrue(source["index_path"].endswith(".txt"))
            self.assertTrue(source["source_path"].endswith(".pdf"))
            self.assertNotEqual(source["index_sha256"], source["source_sha256"])

    def test_each_fixed_question_retrieves_itself_deterministically(self):
        for case in self.index.cases:
            with self.subTest(case_id=case["case_id"]):
                first = self.index.search(case["question"])
                second = self.index.search(case["question"])
                self.assertEqual(first, second)
                self.assertEqual(case["case_id"], first[0]["case_id"])
                self.assertEqual(4, len(first))

    def test_pipeline_and_panel_expose_every_required_field(self):
        stages = ["USER_QUESTION", "INTERPRETATION", "EVIDENCE_SEARCH",
                  "EVIDENCE_ASSEMBLY", "ANSWER_PANEL", "HUMAN_JUDGMENT"]
        for case in self.index.cases:
            result = self.index.run_case(case["case_id"])
            self.assertEqual(stages, [item["stage"] for item in result["pipeline"]])
            panel, evidence = result["panel"], result["panel"]["evidence"]
            self.assertEqual(
                {"answer", "authority_boundary", "evidence", "outcome"}, set(panel)
            )
            for field in ("source", "page", "revision", "time", "excerpt",
                          "limitations", "source_sha256", "authoritative_pdf"):
                self.assertTrue(evidence[field])
            self.assertEqual(
                "DETERMINISTIC_SEARCH_OVER_4_DECLARED_INDEX_ENTRIES",
                result["pipeline"][2]["scope"],
            )

    def test_missing_evidence_case_is_hold_without_false_approval(self):
        result = self.index.run_case("POC-MISSING-EVIDENCE")
        self.assertEqual("HOLD", result["panel"]["outcome"])
        self.assertTrue(result["panel"]["answer"].startswith("HOLD -"))
        self.assertIn("not contain a completed disposition", result["panel"]["answer"])

    def test_source_page_matches_declared_excerpt_and_pdf_page(self):
        for case in self.index.cases:
            page = self.index.source_page(case["case_id"])
            self.assertEqual(case["page"], page["page"])
            self.assertIn(poc._normalized(case["evidence_excerpt"]), poc._normalized(page["text"]))
            pdf_page = self.index._pdf_pages[case["source_id"]][case["page"] - 1]
            self.assertIn(poc._fold(case["evidence_excerpt"]), poc._fold(pdf_page))

    def test_human_judgment_is_project_local_append_only_jsonl(self):
        now = lambda: datetime(2026, 8, 14, 12, 0, tzinfo=timezone.utc)
        first = poc.record_judgment(
            case_id="POC-DIRECT-FACT", judgment="PASS", reason="synthetic check",
            output_path=JUDGMENT_PATH, known_at=now,
        )
        poc.record_judgment(
            case_id="POC-RELATIONSHIP", judgment="FIX", reason="synthetic correction",
            output_path=JUDGMENT_PATH, known_at=now,
        )
        records = [json.loads(line) for line in JUDGMENT_PATH.read_text(encoding="utf-8").splitlines()]
        self.assertEqual(2, len(records))
        self.assertEqual(first, records[0])
        self.assertEqual(["PASS", "FIX"], [item["judgment"] for item in records])
        with self.assertRaisesRegex(poc.PocIntegrityError, "inside"):
            poc.record_judgment(
                case_id="POC-DIRECT-FACT", judgment="PASS", reason="synthetic",
                output_path="D:\\outside-project\\judgments.jsonl", known_at=now,
            )

    def test_local_server_serves_visible_ui_and_verified_case_api(self):
        server = poc_server.ThreadingHTTPServer(
            ("127.0.0.1", 0), poc_server.handler_factory(self.index, JUDGMENT_PATH)
        )
        worker = threading.Thread(target=server.serve_forever)
        worker.start()
        try:
            port = server.server_address[1]
            self.assertGreaterEqual(port, 1024)
            with urlopen(f"http://127.0.0.1:{port}/", timeout=3) as response:
                html = response.read().decode("utf-8")
            with urlopen(f"http://127.0.0.1:{port}/api/run?case_id=POC-DIRECT-FACT", timeout=3) as response:
                result = json.loads(response.read().decode("utf-8"))
            self.assertIn("NON-EVALUATED POC", html)
            self.assertEqual("POC-DIRECT-FACT", result["case_id"])
            self.assertEqual("ANSWER", result["panel"]["outcome"])
        finally:
            server.shutdown()
            server.server_close()
            worker.join(timeout=3)
        self.assertFalse(worker.is_alive())

    def test_port_zero_is_auto_and_explicit_port_bounds_are_enforced(self):
        self.assertEqual(0, poc_server.validate_port(0))
        self.assertEqual(1024, poc_server.validate_port(1024))
        self.assertEqual(65535, poc_server.validate_port(65535))
        for invalid in (-1, 1, 1023, 65536):
            with self.subTest(port=invalid):
                with self.assertRaisesRegex(poc.PocIntegrityError, "automatic"):
                    poc_server.validate_port(invalid)


if __name__ == "__main__":
    unittest.main()
