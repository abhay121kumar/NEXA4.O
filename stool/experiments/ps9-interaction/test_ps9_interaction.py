"""Detection-power tests for PS9 — contract attacks A-PS9-01..05 as named
tests plus positive session-flow controls. Scratch ledgers only; the real
run ledger is written by the freeze-and-run driver."""

from __future__ import annotations

import importlib.util
import json
import shutil
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
TMP = HERE / "_test_tmp"


def _load(name: str, folder: Path):
    spec = importlib.util.spec_from_file_location(name, folder / f"{name}.py")
    mod = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    spec.loader.exec_module(mod)
    return mod


ENGINE = _load("interaction_ledger_v10", HERE)
VERIFY = _load("verify_interaction_v10", HERE)


class PS9InteractionTests(unittest.TestCase):
    def setUp(self) -> None:
        TMP.mkdir(exist_ok=True)
        self.ledger_path = TMP / f"ledger-{self._testMethodName}.json"

    @classmethod
    def tearDownClass(cls) -> None:
        if TMP.exists():
            shutil.rmtree(TMP)

    def ledger(self) -> "ENGINE.InteractionLedger":
        return ENGINE.InteractionLedger(self.ledger_path, ROOT)

    def full_session(self) -> "ENGINE.InteractionLedger":
        ledger = self.ledger()
        ledger.start_session()
        ledger.record_view("base")
        ledger.record_scrub(0.5)
        ledger.record_scrub(1.0)
        ledger.record_view_switch("PS001-PROPOSAL-1")
        ledger.create_acceptance_request("PS001-PROPOSAL-1")
        return ledger

    # ---- positive controls ----

    def test_positive_control_session_flow_verifies(self) -> None:
        self.full_session()
        diffs = VERIFY.verify_ledger(self.ledger_path, ROOT)
        self.assertEqual([], diffs)
        events = json.loads(self.ledger_path.read_text(encoding="utf-8"))
        self.assertEqual(6, len(events))
        # the request is PROPOSED, never silently accepted
        request = events[-1]["record"]
        self.assertEqual("PROPOSAL", request["kind"])
        self.assertEqual("PROPOSED", request["content"]["state"])

    def test_positive_control_reopen_appends_and_verifies(self) -> None:
        self.full_session()
        reopened = self.ledger()  # verifies the chain on open
        reopened.record_scrub(0.0)
        self.assertEqual([], VERIFY.verify_ledger(self.ledger_path, ROOT))

    def test_positive_control_human_acceptance_gate_works(self) -> None:
        ledger = self.full_session()
        request_id = ledger.log.events()[-1]["record"]["record_id"]
        accepted = ledger.owner_accept(
            request_id,
            "TEST-SIMULATED HUMAN STATEMENT: I accept the base-radius "
            "proposal for this scratch-test ledger only.",
            "TEST-HUMAN-SIMULATION (unit test, not the owner)")
        self.assertEqual("ACCEPTED", accepted["record"]["content"]["state"])
        self.assertEqual([], VERIFY.verify_ledger(self.ledger_path, ROOT))

    # ---- A-PS9-01 direct edit bypasses history ----

    def test_direct_edit_is_caught(self) -> None:
        self.full_session()
        events = json.loads(self.ledger_path.read_text(encoding="utf-8"))
        events[2]["record"]["content"]["t"] = 0.9  # edit a scrub in place
        self.ledger_path.write_text(json.dumps(events, indent=1),
                                    encoding="utf-8")
        diffs = VERIFY.verify_ledger(self.ledger_path, ROOT)
        self.assertTrue(any("tampered event" in d for d in diffs))
        # the engine itself refuses to open a tampered ledger
        with self.assertRaises(Exception):
            self.ledger()

    # ---- A-PS9-02 acceptance without human judgment ----

    def test_engine_refuses_acceptance_without_judgment(self) -> None:
        ledger = self.full_session()
        request_id = ledger.log.events()[-1]["record"]["record_id"]
        with self.assertRaises(Exception):
            ledger.log.accept_proposal(request_id, "no-such-judgment")

    def test_machine_actor_acceptance_is_refused(self) -> None:
        ledger = self.full_session()
        request_id = ledger.log.events()[-1]["record"]["record_id"]
        with self.assertRaises(ENGINE.InteractionError):
            ledger.owner_accept(request_id, "statement", "automation")
        with self.assertRaises(ENGINE.InteractionError):
            ledger.owner_accept(request_id, "   ", "Nandha")

    def test_forged_accepted_record_is_caught_by_verifier(self) -> None:
        ledger = self.full_session()
        request_id = ledger.log.events()[-1]["record"]["record_id"]
        # forge an ACCEPTED record WITHOUT any judgment, with a rebuilt
        # valid chain (the determined-forger shape)
        events = json.loads(self.ledger_path.read_text(encoding="utf-8"))
        request = events[-1]["record"]
        forged_record = {
            "record_id": request_id + "--accepted",
            "kind": "PROPOSAL",
            "content": {**request["content"], "state": "ACCEPTED",
                        "accepted_by_judgment": "ghost-judgment",
                        "supersedes": request_id}}
        previous = events[-1]["event_sha256"]
        forged_event = {"sequence": len(events) + 1,
                        "previous_event_sha256": previous,
                        "record": forged_record}
        forged_event["event_sha256"] = VERIFY._digest(
            {k: v for k, v in forged_event.items() if k != "event_sha256"})
        events.append(forged_event)
        self.ledger_path.write_text(json.dumps(events, indent=1),
                                    encoding="utf-8")
        diffs = VERIFY.verify_ledger(self.ledger_path, ROOT)
        self.assertTrue(any("without a recorded ACCEPT" in d for d in diffs))

    # ---- A-PS9-03 wrong-part identity ----

    def test_unknown_subject_is_refused_and_caught(self) -> None:
        ledger = self.ledger()
        ledger.start_session()
        with self.assertRaises(ENGINE.InteractionError):
            ledger.record_view("floating_widget")
        with self.assertRaises(ENGINE.InteractionError):
            ledger.record_view_switch("PS001-PROPOSAL-99")
        with self.assertRaises(ENGINE.InteractionError):
            ledger.create_acceptance_request("PS001-PROPOSAL-99")
        # forged event with an unknown subject, valid chain
        events = json.loads(self.ledger_path.read_text(encoding="utf-8"))
        forged = {"sequence": len(events) + 1,
                  "previous_event_sha256": events[-1]["event_sha256"],
                  "record": {"record_id": "view-9999", "kind": "ASSERTION",
                             "content": {"statement": "subject viewed",
                                         "action": "VIEW_SUBJECT",
                                         "subject_id": "floating_widget"}}}
        forged["event_sha256"] = VERIFY._digest(
            {k: v for k, v in forged.items() if k != "event_sha256"})
        events.append(forged)
        self.ledger_path.write_text(json.dumps(events, indent=1),
                                    encoding="utf-8")
        diffs = VERIFY.verify_ledger(self.ledger_path, ROOT)
        self.assertTrue(any("wrong-part identity" in d for d in diffs))

    # ---- A-PS9-04 stale calculation retained ----

    def test_stale_recorded_hash_is_caught(self) -> None:
        self.full_session()
        events = json.loads(self.ledger_path.read_text(encoding="utf-8"))
        # a request recorded against different proposal-state bytes, chain
        # rebuilt validly (only the semantic check can catch it)
        request = events[-1]
        request["record"]["content"]["proposal_state_sha256"] = "0" * 64
        request["event_sha256"] = VERIFY._digest(
            {k: v for k, v in request.items() if k != "event_sha256"})
        self.ledger_path.write_text(json.dumps(events, indent=1),
                                    encoding="utf-8")
        diffs = VERIFY.verify_ledger(self.ledger_path, ROOT)
        self.assertTrue(any("stale calculation retained" in d
                            for d in diffs))

    def test_invalid_scrub_values_are_refused(self) -> None:
        ledger = self.ledger()
        ledger.start_session()
        for bad in (float("nan"), float("inf"), -0.1, 1.1):
            with self.assertRaises(ENGINE.InteractionError):
                ledger.record_scrub(bad)

    # ---- A-PS9-05 unauthorized release ----

    def test_release_is_refused_unconditionally(self) -> None:
        ledger = self.full_session()
        with self.assertRaises(Exception) as ctx:
            ledger.release()
        self.assertIn("RELEASE", str(ctx.exception))

    def test_release_like_action_is_caught_by_verifier(self) -> None:
        self.full_session()
        events = json.loads(self.ledger_path.read_text(encoding="utf-8"))
        forged = {"sequence": len(events) + 1,
                  "previous_event_sha256": events[-1]["event_sha256"],
                  "record": {"record_id": "release-0001",
                             "kind": "ASSERTION",
                             "content": {"statement": "shipped",
                                         "action": "RELEASE_TO_PRODUCTION"}}}
        forged["event_sha256"] = VERIFY._digest(
            {k: v for k, v in forged.items() if k != "event_sha256"})
        events.append(forged)
        self.ledger_path.write_text(json.dumps(events, indent=1),
                                    encoding="utf-8")
        diffs = VERIFY.verify_ledger(self.ledger_path, ROOT)
        self.assertTrue(any("release-like action" in d for d in diffs))


if __name__ == "__main__":
    unittest.main()
