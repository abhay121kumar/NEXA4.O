"""Detection-power tests for PS9 v1.2 — atomic ingest, exact required
interaction classes, dual definition-hash binding. Includes the eighth
review's reproduced attack (valid prefix surviving a refusal)."""

from __future__ import annotations

import importlib.util
import json
import shutil
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
TMP = HERE / "_test_tmp_v12"
CAPTURE = (ROOT / "ps8-experience" / "build-receipts"
           / "PS8-QUALIFICATION-SESSION-2026-08-31.jsonl")


def _load(name: str, folder: Path):
    spec = importlib.util.spec_from_file_location(name, folder / f"{name}.py")
    mod = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    spec.loader.exec_module(mod)
    return mod


ENGINE = _load("interaction_ledger_v12", HERE)
VERIFY = _load("verify_interaction_v12", HERE)


def _sha(rel: str) -> str:
    return ENGINE.sha256_file(ROOT / rel)


def full_session(**overrides) -> list[str]:
    start = {
        "utc": "2026-08-31T15:00:00Z", "action": "SESSION_START",
        "session_kind": "MACHINE_QUALIFICATION",
        "stability_sha256":
            _sha("ps5-physics/run-v1.3/STABILITY-STATE-v1.3.json"),
        "proposal_state_sha256":
            _sha("ps7-proposal/run-v1.3/PROPOSAL-STATE-v1.3.json"),
        "mass_properties_sha256":
            _sha("ps4-math/run-v1.3/MASS-PROPERTIES-v1.3.json"),
        "contract_sha256":
            _sha("ps1-contract/PS001-PROOF-CONTRACT-v1.1.json"),
    }
    start.update(overrides)
    return [
        json.dumps(start),
        json.dumps({"action": "VIEW_SUBJECT", "subject_id": "seat"}),
        json.dumps({"action": "PLAY", "t": "0.0"}),
        json.dumps({"action": "PAUSE", "t": "0.4"}),
        json.dumps({"action": "FULL_LOAD_REACHED", "t": "1.0"}),
        json.dumps({"action": "REPLAY_RESET", "t": "0.0"}),
        json.dumps({"action": "SWITCH_VIEW", "view": "PS001-PROPOSAL-1"}),
        json.dumps({"action": "EXPLANATION_OPENED",
                    "scenario_id": "S2-EDGE-LEAN-STRONG-PUSH"}),
        json.dumps({"action": "DECISION_REQUEST",
                    "proposal_id": "PS001-PROPOSAL-1",
                    "intent": "ACCEPTANCE_REQUEST"}),
    ]


class PS9V12Tests(unittest.TestCase):
    def setUp(self) -> None:
        TMP.mkdir(exist_ok=True)
        self.ledger_path = TMP / f"ledger-{self._testMethodName}.json"

    @classmethod
    def tearDownClass(cls) -> None:
        if TMP.exists():
            shutil.rmtree(TMP)

    def ledger(self):
        return ENGINE.InteractionLedger(self.ledger_path, ROOT)

    def write_session(self, lines: list[str]) -> Path:
        path = TMP / f"session-{self._testMethodName}.jsonl"
        path.write_text("\n".join(lines) + "\n", encoding="utf-8")
        return path

    # ---- positive controls ----

    def test_positive_control_full_session_ingests_and_verifies(self):
        ledger = self.ledger()
        count = ledger.ingest_session_log(
            self.write_session(full_session()))
        self.assertEqual(9, count)
        self.assertEqual([], VERIFY.verify_ledger(
            self.ledger_path, ROOT, require_full_session=True))

    def test_positive_control_real_qualification_capture(self):
        if not CAPTURE.exists():
            self.fail("the retained qualification capture is missing")
        ledger = self.ledger()
        count = ledger.ingest_session_log(CAPTURE)
        self.assertGreaterEqual(count, 9)
        self.assertEqual([], VERIFY.verify_ledger(
            self.ledger_path, ROOT, require_full_session=True))
        events = json.loads(self.ledger_path.read_text(encoding="utf-8"))
        start = events[0]["record"]["content"]
        self.assertEqual("MACHINE_QUALIFICATION", start["session_kind"])
        actions = {e["record"]["content"].get("action") for e in events}
        for required in VERIFY.REQUIRED_ACTIONS:
            self.assertIn(required, actions)

    # ---- atomicity (the reproduced attack) ----

    def test_invalid_final_event_leaves_ledger_untouched(self):
        lines = full_session()
        lines.append(json.dumps({"action": "TELEPORT_RESULT"}))
        session = self.write_session(lines)
        ledger = self.ledger()
        with self.assertRaises(ENGINE.InteractionError):
            ledger.ingest_session_log(session)
        # nothing may be persisted — not even the valid prefix
        self.assertFalse(self.ledger_path.exists())
        self.assertEqual(0, len(ledger.log.events()))

    def test_invalid_middle_event_leaves_existing_ledger_byte_identical(self):
        ledger = self.ledger()
        ledger.ingest_session_log(self.write_session(full_session()))
        before_bytes = self.ledger_path.read_bytes()
        lines = full_session()
        lines.insert(3, json.dumps({"action": "VIEW_SUBJECT",
                                    "subject_id": "floating_widget"}))
        bad = TMP / "bad-session.jsonl"
        bad.write_text("\n".join(lines) + "\n", encoding="utf-8")
        with self.assertRaises(ENGINE.InteractionError):
            ledger.ingest_session_log(bad)
        self.assertEqual(before_bytes, self.ledger_path.read_bytes())

    # ---- exact required interaction classes ----

    def test_session_start_only_is_refused(self):
        with self.assertRaises(ENGINE.InteractionError) as ctx:
            self.ledger().ingest_session_log(
                self.write_session(full_session()[:1]))
        self.assertIn("incomplete session", str(ctx.exception))

    def test_missing_one_class_is_refused(self):
        lines = [line for line in full_session()
                 if "EXPLANATION_OPENED" not in line]
        with self.assertRaises(ENGINE.InteractionError) as ctx:
            self.ledger().ingest_session_log(self.write_session(lines))
        self.assertIn("EXPLANATION_OPENED", str(ctx.exception))

    def test_unlabelled_session_kind_is_refused(self):
        lines = full_session()
        start = json.loads(lines[0])
        del start["session_kind"]
        lines[0] = json.dumps(start)
        with self.assertRaises(ENGINE.InteractionError) as ctx:
            self.ledger().ingest_session_log(self.write_session(lines))
        self.assertIn("session_kind", str(ctx.exception))

    def test_verifier_flags_incomplete_session_ledger(self):
        ledger = self.ledger()
        ledger.ingest_session_log(self.write_session(full_session()),
                                  require_full_session=False)
        # strip the explanation record and rebuild a valid chain
        events = json.loads(self.ledger_path.read_text(encoding="utf-8"))
        events = [e for e in events
                  if e["record"]["content"].get("action")
                  != "EXPLANATION_OPENED"]
        previous = None
        for index, event in enumerate(events, start=1):
            event["sequence"] = index
            event["previous_event_sha256"] = previous
            event["event_sha256"] = VERIFY._digest(
                {k: v for k, v in event.items() if k != "event_sha256"})
            previous = event["event_sha256"]
        self.ledger_path.write_text(json.dumps(events, indent=1),
                                    encoding="utf-8")
        diffs = VERIFY.verify_ledger(self.ledger_path, ROOT,
                                     require_full_session=True)
        self.assertTrue(any("incomplete real session" in d for d in diffs))

    # ---- dual definition-hash binding ----

    def test_request_binds_both_definition_hashes(self):
        ledger = self.ledger()
        ledger.ingest_session_log(self.write_session(full_session()))
        request = ledger.create_acceptance_request("PS001-PROPOSAL-1")
        content = request["record"]["content"]
        self.assertEqual(
            _sha("ps2-article/PS2-ARTICLE-DEFINITION-v1.3.json"),
            content["baseline_definition_sha256"])
        self.assertEqual(
            _sha("ps7-proposal/run-v1.3/"
                 "PS001-DEFINITION-1.4-proposal-1.json"),
            content["proposal_definition_sha256"])
        self.assertNotEqual(content["baseline_definition_sha256"],
                            content["proposal_definition_sha256"])
        self.assertEqual([], VERIFY.verify_ledger(self.ledger_path, ROOT))

    def test_forged_proposal_definition_hash_is_caught(self):
        ledger = self.ledger()
        ledger.ingest_session_log(self.write_session(full_session()))
        ledger.create_acceptance_request("PS001-PROPOSAL-1")
        events = json.loads(self.ledger_path.read_text(encoding="utf-8"))
        events[-1]["record"]["content"]["proposal_definition_sha256"] = \
            "0" * 64
        events[-1]["event_sha256"] = VERIFY._digest(
            {k: v for k, v in events[-1].items() if k != "event_sha256"})
        self.ledger_path.write_text(json.dumps(events, indent=1),
                                    encoding="utf-8")
        diffs = VERIFY.verify_ledger(self.ledger_path, ROOT)
        self.assertTrue(any("exact proposal definition bytes" in d
                            for d in diffs))

    def test_resolution_binds_both_hashes(self):
        ledger = self.ledger()
        ledger.ingest_session_log(self.write_session(full_session()))
        request = ledger.create_acceptance_request("PS001-PROPOSAL-1")
        request_id = request["record"]["record_id"]
        for verdict in ("ACCEPT",):
            result = ledger.owner_resolve(
                request_id, verdict,
                "TEST-SIMULATED HUMAN STATEMENT for a scratch ledger.",
                "TEST-HUMAN-SIMULATION (unit test, not the owner)")
            self.assertEqual("ACCEPTED",
                             result["record"]["content"]["state"])
        judgment = ledger.log.find(
            result["record"]["content"]["accepted_by_judgment"])
        self.assertEqual(
            _sha("ps7-proposal/run-v1.3/"
                 "PS001-DEFINITION-1.4-proposal-1.json"),
            judgment["content"]["bound_proposal_definition_sha256"])
        self.assertEqual([], VERIFY.verify_ledger(self.ledger_path, ROOT))

    def test_reject_path_still_works_atomically(self):
        ledger = self.ledger()
        ledger.ingest_session_log(self.write_session(full_session()))
        request = ledger.create_acceptance_request("PS001-PROPOSAL-1")
        result = ledger.owner_resolve(
            request["record"]["record_id"], "REJECT",
            "TEST-SIMULATED HUMAN STATEMENT: reject, scratch ledger only.",
            "TEST-HUMAN-SIMULATION (unit test, not the owner)")
        self.assertEqual("REJECTED", result["record"]["content"]["state"])
        self.assertEqual([], VERIFY.verify_ledger(self.ledger_path, ROOT))


if __name__ == "__main__":
    unittest.main()
