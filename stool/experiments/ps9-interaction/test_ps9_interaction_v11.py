"""Detection-power tests for PS9 v1.1 — session ingest, rejection path,
identity honesty — plus the carried v1.0 coverage via the composed verifier.
Scratch ledgers only."""

from __future__ import annotations

import importlib.util
import json
import shutil
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
TMP = HERE / "_test_tmp_v11"


def _load(name: str, folder: Path):
    spec = importlib.util.spec_from_file_location(name, folder / f"{name}.py")
    mod = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    spec.loader.exec_module(mod)
    return mod


ENGINE = _load("interaction_ledger_v11", HERE)
VERIFY = _load("verify_interaction_v11", HERE)


def _sha(rel: str) -> str:
    return ENGINE.sha256_file(ROOT / rel)


def session_lines(**overrides) -> list[str]:
    start = {
        "utc": "2026-08-31T12:00:00Z", "action": "SESSION_START",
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
        json.dumps({"action": "FULL_LOAD_REACHED", "t": "1.0"}),
        json.dumps({"action": "SWITCH_VIEW", "view": "PS001-PROPOSAL-1"}),
        json.dumps({"action": "EXPLANATION_OPENED",
                    "scenario_id": "S2-EDGE-LEAN-STRONG-PUSH"}),
        json.dumps({"action": "DECISION_REQUEST",
                    "proposal_id": "PS001-PROPOSAL-1",
                    "intent": "ACCEPTANCE_REQUEST"}),
    ]


class PS9V11Tests(unittest.TestCase):
    def setUp(self) -> None:
        TMP.mkdir(exist_ok=True)
        self.ledger_path = TMP / f"ledger-{self._testMethodName}.json"

    @classmethod
    def tearDownClass(cls) -> None:
        if TMP.exists():
            shutil.rmtree(TMP)

    def ledger(self) -> "ENGINE.InteractionLedger":
        return ENGINE.InteractionLedger(self.ledger_path, ROOT)

    def write_session(self, lines: list[str]) -> Path:
        path = TMP / f"session-{self._testMethodName}.jsonl"
        path.write_text("\n".join(lines) + "\n", encoding="utf-8")
        return path

    # ---- real-session ingest ----

    def test_positive_control_session_ingest_verifies(self) -> None:
        ledger = self.ledger()
        count = ledger.ingest_session_log(self.write_session(
            session_lines()))
        self.assertEqual(7, count)
        self.assertEqual([], VERIFY.verify_ledger(self.ledger_path, ROOT))

    def test_stale_session_start_is_refused(self) -> None:
        with self.assertRaises(ENGINE.InteractionError) as ctx:
            self.ledger().ingest_session_log(self.write_session(
                session_lines(stability_sha256="0" * 64)))
        self.assertIn("stale session", str(ctx.exception))

    def test_unknown_session_action_is_refused(self) -> None:
        lines = session_lines()
        lines.append(json.dumps({"action": "TELEPORT_RESULT"}))
        with self.assertRaises(ENGINE.InteractionError):
            self.ledger().ingest_session_log(self.write_session(lines))

    def test_unknown_subject_in_session_is_refused(self) -> None:
        lines = session_lines()
        lines.append(json.dumps({"action": "VIEW_SUBJECT",
                                 "subject_id": "floating_widget"}))
        with self.assertRaises(ENGINE.InteractionError):
            self.ledger().ingest_session_log(self.write_session(lines))

    def test_session_must_begin_with_start(self) -> None:
        lines = session_lines()[1:]
        with self.assertRaises(ENGINE.InteractionError):
            self.ledger().ingest_session_log(self.write_session(lines))

    # ---- resolve: accept and reject, identity honesty ----

    def resolved_ledger(self, verdict: str):
        ledger = self.ledger()
        ledger.ingest_session_log(self.write_session(session_lines()))
        request = ledger.create_acceptance_request("PS001-PROPOSAL-1")
        request_id = request["record"]["record_id"]
        result = ledger.owner_resolve(
            request_id, verdict,
            f"TEST-SIMULATED HUMAN STATEMENT: {verdict} for this "
            f"scratch-test ledger only.",
            "TEST-HUMAN-SIMULATION (unit test, not the owner)")
        return ledger, request_id, result

    def test_accept_path_binds_evidence_and_identity_note(self) -> None:
        ledger, request_id, accepted = self.resolved_ledger("ACCEPT")
        self.assertEqual("ACCEPTED", accepted["record"]["content"]["state"])
        self.assertEqual([], VERIFY.verify_ledger(self.ledger_path, ROOT))
        judgment = ledger.log.find(
            accepted["record"]["content"]["accepted_by_judgment"])
        self.assertIn("owner-declared local identity",
                      judgment["content"]["actor_identity_basis"])
        self.assertEqual(
            judgment["content"]["bound_frozen_proposal_id"],
            "PS001-PROPOSAL-1")

    def test_reject_path_is_recorded_and_verifies(self) -> None:
        ledger, request_id, rejected = self.resolved_ledger("REJECT")
        self.assertEqual("REJECTED", rejected["record"]["content"]["state"])
        self.assertEqual([], VERIFY.verify_ledger(self.ledger_path, ROOT))
        judgment = ledger.log.find(
            rejected["record"]["content"]["rejected_by_judgment"])
        self.assertEqual("CORRECT", judgment["content"]["verdict"])
        self.assertEqual("REJECT_PROPOSAL",
                         judgment["content"]["intent"])

    def test_unknown_verdict_is_refused(self) -> None:
        ledger = self.ledger()
        ledger.start_session()
        request = ledger.create_acceptance_request("PS001-PROPOSAL-1")
        with self.assertRaises(ENGINE.InteractionError):
            ledger.owner_resolve(request["record"]["record_id"], "MAYBE",
                                 "statement", "Human")

    def test_forged_rejected_record_is_caught(self) -> None:
        ledger = self.ledger()
        ledger.start_session()
        request = ledger.create_acceptance_request("PS001-PROPOSAL-1")
        request_id = request["record"]["record_id"]
        events = json.loads(self.ledger_path.read_text(encoding="utf-8"))
        forged = {"sequence": len(events) + 1,
                  "previous_event_sha256": events[-1]["event_sha256"],
                  "record": {"record_id": request_id + "--rejected",
                             "kind": "PROPOSAL",
                             "content": {**request["record"]["content"],
                                         "state": "REJECTED",
                                         "rejected_by_judgment": "ghost",
                                         "supersedes": request_id}}}
        forged["event_sha256"] = VERIFY._digest(
            {k: v for k, v in forged.items() if k != "event_sha256"})
        events.append(forged)
        self.ledger_path.write_text(json.dumps(events, indent=1),
                                    encoding="utf-8")
        diffs = VERIFY.verify_ledger(self.ledger_path, ROOT)
        self.assertTrue(any("REJECTED without a recorded" in d
                            for d in diffs))

    def test_missing_identity_note_is_caught(self) -> None:
        ledger, request_id, accepted = self.resolved_ledger("ACCEPT")
        events = json.loads(self.ledger_path.read_text(encoding="utf-8"))
        # strip the identity note from the judgment, rebuild the chain
        previous = None
        for event in events:
            content = event["record"].get("content", {})
            if event["record"]["kind"] == "HUMAN_JUDGMENT":
                content.pop("actor_identity_basis", None)
            event["previous_event_sha256"] = previous
            event["event_sha256"] = VERIFY._digest(
                {k: v for k, v in event.items() if k != "event_sha256"})
            previous = event["event_sha256"]
        self.ledger_path.write_text(json.dumps(events, indent=1),
                                    encoding="utf-8")
        diffs = VERIFY.verify_ledger(self.ledger_path, ROOT)
        self.assertTrue(any("identity-honesty" in d for d in diffs))

    def test_ingest_of_real_capture_log_verifies(self) -> None:
        # the retained capture from the actual rendered run must ingest
        capture = ROOT / "ps8-experience" / "build-receipts" \
            / "PS8-SESSION-EVENTS-capture-2026-08-31.jsonl"
        if not capture.exists():
            self.skipTest("capture receipt not present")
        ledger = self.ledger()
        count = ledger.ingest_session_log(capture)
        self.assertGreaterEqual(count, 1)
        self.assertEqual([], VERIFY.verify_ledger(self.ledger_path, ROOT))


if __name__ == "__main__":
    unittest.main()
