import importlib.util
import json
import sys
import unittest
from dataclasses import FrozenInstanceError
from datetime import datetime, timedelta, timezone
from pathlib import Path


HERE = Path(__file__).resolve().parent
SPEC = importlib.util.spec_from_file_location("review_timing", HERE / "review_timing.py")
review_timing = importlib.util.module_from_spec(SPEC)
assert SPEC.loader is not None
sys.modules[SPEC.name] = review_timing
SPEC.loader.exec_module(review_timing)


class FakeClock:
    def __init__(self, values):
        self.values = iter(values)

    def __call__(self):
        return next(self.values)


def at(seconds):
    return datetime(2026, 8, 12, tzinfo=timezone.utc) + timedelta(seconds=seconds)


def policy():
    raw = json.loads((HERE / "fixtures" / "timing-flag-policy-v0.1.json").read_text())
    return review_timing.TimingFlagPolicy(
        policy_id=raw["policy_id"],
        frozen_at_utc=raw["frozen_at_utc"],
        rapid_active_seconds_below=raw["rapid_active_seconds_below"],
        uniform_window_size=raw["uniform_window_size"],
        uniform_range_seconds_at_most=raw["uniform_range_seconds_at_most"],
    )


class ReviewTimingTests(unittest.TestCase):
    def test_fixture_keeps_c4_closed_although_backup_is_qualified(self):
        gate = json.loads((HERE / "fixtures" / "c4-gate-status-v0.1.json").read_text())
        self.assertEqual("C4 CLOSED", gate["status"])
        self.assertTrue(gate["fresh_workload_consent"])
        self.assertTrue(gate["calibration_passed"])
        self.assertEqual("POOJA", gate["backup_reviewer"])
        self.assertEqual("QUALIFIED_TIMED_PASS_3_OF_4", gate["backup_reviewer_qualification"])
        self.assertFalse(gate["evaluation_execution_authorized"])
        recorder = review_timing.ReviewRecorder(
            "reviewer",
            policy(),
            gate_status=review_timing.GateStatus(
                fresh_workload_consent=gate["fresh_workload_consent"],
                calibration_passed=gate["calibration_passed"],
                backup_reviewer_id=None,
            ),
        )
        with self.assertRaisesRegex(
            review_timing.GateClosedError, "qualified_backup_reviewer"
        ):
            recorder.start_session(review_timing.SessionKind.EVALUATION, "eval-1")

    def test_consent_precedes_calibration_and_evaluation_still_needs_backup(self):
        recorder = review_timing.ReviewRecorder("reviewer", policy())
        with self.assertRaises(review_timing.GateClosedError):
            recorder.record_calibration_result(True)
        recorder.record_fresh_workload_consent(True)
        recorder.record_calibration_result(True)
        self.assertFalse(recorder.gate_status.c4_open)
        self.assertEqual(("qualified_backup_reviewer",), recorder.gate_status.missing_for_evaluation)

    def test_active_time_excludes_pause_and_records_source_open(self):
        recorder = review_timing.ReviewRecorder(
            "reviewer", policy(), clock=FakeClock(map(at, [0, 1, 3, 13, 15, 16, 26, 27, 28]))
        )
        recorder.start_session(review_timing.SessionKind.PREFLIGHT, "preflight-1")
        recorder.open_panel("panel-public-1")
        recorder.open_row("row-public-1", "PUBLIC-NORMAL")
        recorder.pause("break")
        recorder.resume()
        recorder.mark_original_source_opened()
        decision = recorder.decide_row(review_timing.Judgment.PASS, "synthetic fixture reason")
        recorder.close_panel()
        recorder.end_session()
        self.assertEqual(21.0, decision.active_seconds)
        self.assertTrue(decision.original_source_opened)
        self.assertEqual("2026-08-12T00:00:03.000000Z", decision.opened_at_utc)
        self.assertEqual("2026-08-12T00:00:26.000000Z", decision.decided_at_utc)
        self.assertIn("RAPID_REVIEW", decision.flags)
        review_timing.validate_event_history(recorder.events)

    def test_limit_first_blocks_reveal_and_decision_until_lock_for_both_cases(self):
        for case_id in ("NCR-0941", "NCR-0896"):
            with self.subTest(case_id=case_id):
                recorder = review_timing.ReviewRecorder(
                    "reviewer", policy(), clock=FakeClock(map(at, [0, 1, 2, 3, 4, 5]))
                )
                recorder.start_session(review_timing.SessionKind.PREFLIGHT, f"preflight-{case_id}")
                recorder.open_panel("panel-neutral")
                recorder.open_row("row-limit", case_id)
                with self.assertRaisesRegex(
                    review_timing.ReviewIntegrityError, "before first response"
                ):
                    recorder.reveal_author_wording()
                with self.assertRaisesRegex(review_timing.ReviewIntegrityError, "before lock"):
                    recorder.decide_row(review_timing.Judgment.HOLD, "not yet revealable")
                recorder.lock_limit_first_response(
                    establishes="synthetic established boundary",
                    does_not_establish="synthetic missing boundary",
                    state=review_timing.LimitState.HOLD,
                )
                recorder.reveal_author_wording()
                decision = recorder.decide_row(
                    review_timing.Judgment.HOLD, "synthetic comparison"
                )
                self.assertEqual(case_id, decision.case_id)
                types = [event.event_type for event in recorder.events]
                self.assertLess(
                    types.index("LIMIT_FIRST_LOCKED"),
                    types.index("AUTHOR_WORDING_REVEALED"),
                )
                self.assertLess(
                    types.index("AUTHOR_WORDING_REVEALED"), types.index("ROW_DECIDED")
                )

    def test_one_decision_per_row_and_one_active_row(self):
        recorder = review_timing.ReviewRecorder(
            "reviewer", policy(), clock=FakeClock(map(at, [0, 1, 2, 3, 4]))
        )
        recorder.start_session(review_timing.SessionKind.PREFLIGHT, "preflight-one-row")
        recorder.open_panel("panel-public")
        recorder.open_row("row-1", "PUBLIC-NORMAL")
        with self.assertRaisesRegex(review_timing.ReviewIntegrityError, "active row"):
            recorder.open_row("row-2", "PUBLIC-NORMAL")
        recorder.decide_row(review_timing.Judgment.FIX, "synthetic correction")
        with self.assertRaisesRegex(review_timing.ReviewIntegrityError, "already decided"):
            recorder.open_row("row-1", "PUBLIC-NORMAL")

    def test_duplicate_timestamp_is_rejected_as_synthetic(self):
        recorder = review_timing.ReviewRecorder(
            "reviewer", policy(), clock=FakeClock([at(0), at(0)])
        )
        recorder.start_session(review_timing.SessionKind.PREFLIGHT, "preflight-time")
        with self.assertRaises(review_timing.TimestampIntegrityError):
            recorder.open_panel("panel-public")

    def test_events_and_decisions_are_immutable(self):
        recorder = review_timing.ReviewRecorder(
            "reviewer", policy(), clock=FakeClock(map(at, [0, 1, 2, 40]))
        )
        recorder.start_session(review_timing.SessionKind.PREFLIGHT, "preflight-immutable")
        recorder.open_panel("panel-public")
        recorder.open_row("row-public", "PUBLIC-NORMAL")
        decision = recorder.decide_row(review_timing.Judgment.PASS, "synthetic reason")
        with self.assertRaises(FrozenInstanceError):
            recorder.events[0].event_type = "ALTERED"
        with self.assertRaises(FrozenInstanceError):
            decision.reason = "altered"

    def test_uniform_flag_uses_frozen_window(self):
        # Five rows each have a 10-second active duration.
        times = [0, 1]
        current = 2
        for _ in range(5):
            times.extend([current, current + 10])
            current += 11
        recorder = review_timing.ReviewRecorder(
            "reviewer", policy(), clock=FakeClock(map(at, times))
        )
        recorder.start_session(review_timing.SessionKind.PREFLIGHT, "preflight-uniform")
        recorder.open_panel("panel-public")
        final = None
        for number in range(5):
            recorder.open_row(f"row-{number}", "PUBLIC-NORMAL")
            final = recorder.decide_row(review_timing.Judgment.PASS, "synthetic reason")
        assert final is not None
        self.assertIn("UNIFORM_REVIEW", final.flags)


if __name__ == "__main__":
    unittest.main()
