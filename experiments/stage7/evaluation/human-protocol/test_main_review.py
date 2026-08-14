import importlib.util
import json
import sys
import unittest
from datetime import datetime, timedelta, timezone
from pathlib import Path
from unittest import mock

HERE = Path(__file__).absolute().parent


def load_module(name, filename):
    spec = importlib.util.spec_from_file_location(name, HERE / filename)
    module = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    sys.modules[name] = module
    spec.loader.exec_module(module)
    return module


review_timing = load_module("review_timing", "review_timing.py")
load_module("calibration_interface", "calibration_interface.py")
load_module("calibration_cli", "calibration_cli.py")
main_review = load_module("main_review", "main_review.py")

CONFIG_PATH = HERE / "fixtures" / "synthetic-main-review-75x105-v0.1.json"
CHECKPOINT = HERE / "fixtures" / "_synthetic-main-review-checkpoint.json"
EXPORT = HERE / "fixtures" / "_synthetic-main-review-export.json"


class FakeClock:
    def __init__(self, start=0):
        self._next = start

    def __call__(self):
        value = datetime(2026, 8, 14, tzinfo=timezone.utc) + timedelta(seconds=self._next)
        self._next += 1
        return value


def clean_outputs():
    for path in (CHECKPOINT, CHECKPOINT.with_name(CHECKPOINT.name + ".tmp"), EXPORT):
        if path.exists():
            path.unlink()


def finish_panel(store, launcher=lambda _path: None):
    transaction = store.begin_next_panel(
        f"SYNTHETIC-SESSION-{store.locked_panel_count + 1:03d}",
        clock=FakeClock(store.locked_panel_count * 100),
    )
    transaction.launch_neutral(launcher)
    segment = None
    for _ in transaction.panel.rows:
        row = transaction.open_next_row()
        if row.case_id in review_timing.LIMIT_FIRST_CASES:
            transaction.lock_limit_first(
                establishes="synthetic established boundary",
                does_not_establish="synthetic unestablished boundary",
                state=review_timing.LimitState.HOLD,
            )
            transaction.reveal_and_launch_candidate(launcher)
        segment = transaction.finish_row(review_timing.Judgment.HOLD, "synthetic reason")
    assert segment is not None
    store.commit_panel(segment)
    return transaction, segment


class MainReviewTests(unittest.TestCase):
    def setUp(self):
        clean_outputs()

    def tearDown(self):
        clean_outputs()

    def test_fixture_exact_shape_and_opaque_references(self):
        config = main_review.load_main_review_config(CONFIG_PATH)
        self.assertEqual(75, len(config.panels))
        self.assertEqual(105, len(config.ordered_rows))
        self.assertEqual(
            {"NCR-0941", "NCR-0896"},
            {row.case_id for _, row in config.ordered_rows
             if row.case_id in review_timing.LIMIT_FIRST_CASES},
        )
        self.assertEqual(
            "REFERENCE_ONLY_NO_PANEL_CONTENT",
            json.loads(CONFIG_PATH.read_text(encoding="utf-8"))["content_policy"],
        )

    def test_multirow_panel_opens_once_and_links_source_to_each_decision(self):
        config = main_review.load_main_review_config(CONFIG_PATH)
        store = main_review.MainReviewStore(config, CHECKPOINT)
        calls = []
        transaction, segment = finish_panel(store, calls.append)
        self.assertEqual(2, len(transaction.panel.rows))
        neutral = transaction.panel.neutral_panel_path
        # One neutral delivery plus the two explicitly required candidate reveals.
        self.assertEqual(1, calls.count(neutral))
        self.assertEqual(3, len(calls))
        self.assertEqual(1, sum(e["event_type"] == "PANEL_OPENED" for e in segment["events"]))
        self.assertEqual(2, len(segment["decisions"]))
        self.assertTrue(all(d["original_source_opened"] for d in segment["decisions"]))

    def test_failed_neutral_launch_records_nothing_and_cannot_open_row(self):
        config = main_review.load_main_review_config(CONFIG_PATH)
        transaction = main_review.PanelTransaction(
            config=config, panel=config.panels[0], session_id="SYNTHETIC-FAIL",
            clock=FakeClock(),
        )
        received = []

        def failure(path):
            received.append(path)
            raise OSError("synthetic launch failure")

        with mock.patch.object(Path, "open", side_effect=AssertionError("external opened")), \
             mock.patch.object(Path, "read_bytes", side_effect=AssertionError("external read")), \
             mock.patch.object(Path, "stat", side_effect=AssertionError("external stat")), \
             mock.patch.object(Path, "resolve", side_effect=AssertionError("external resolved")):
            with self.assertRaisesRegex(OSError, "synthetic launch failure"):
                transaction.launch_neutral(failure)
        self.assertEqual([transaction.panel.neutral_panel_path], received)
        self.assertNotIn("ORIGINAL_SOURCE_OPENED", [e.event_type for e in transaction.events])
        with self.assertRaisesRegex(review_timing.ReviewIntegrityError, "successful neutral"):
            transaction.open_next_row()

    def test_limit_first_lock_reveal_candidate_then_final(self):
        config = main_review.load_main_review_config(CONFIG_PATH)
        transaction = main_review.PanelTransaction(
            config=config, panel=config.panels[0], session_id="SYNTHETIC-LIMIT",
            clock=FakeClock(),
        )
        calls = []
        transaction.launch_neutral(calls.append)
        row = transaction.open_next_row()
        with self.assertRaisesRegex(review_timing.ReviewIntegrityError, "successful candidate"):
            transaction.finish_row(review_timing.Judgment.HOLD, "too early")
        with self.assertRaisesRegex(review_timing.ReviewIntegrityError, "before first response"):
            transaction.reveal_and_launch_candidate(calls.append)
        transaction.lock_limit_first(
            establishes="synthetic established boundary",
            does_not_establish="synthetic unestablished boundary",
            state=review_timing.LimitState.SUPPORTED,
        )
        transaction.reveal_and_launch_candidate(calls.append)
        self.assertIsNone(transaction.finish_row(review_timing.Judgment.FIX, "synthetic final"))
        types = [e.event_type for e in transaction.events]
        self.assertLess(types.index("LIMIT_FIRST_LOCKED"), types.index("AUTHOR_WORDING_REVEALED"))
        self.assertEqual([transaction.panel.neutral_panel_path, row.candidate_boundary_path], calls)

    def test_interruption_resume_skips_committed_panel_without_duplicate(self):
        config = main_review.load_main_review_config(CONFIG_PATH)
        store = main_review.MainReviewStore(config, CHECKPOINT)
        _, first = finish_panel(store)
        self.assertEqual((1, 2), (store.locked_panel_count, store.locked_count))
        resumed = main_review.MainReviewStore(config, CHECKPOINT)
        self.assertEqual(config.panels[1].panel_id, resumed.next_panel.panel_id)

        # Work on panel two but interrupt before commit: checkpoint remains panel one.
        interrupted = resumed.begin_next_panel("SYNTHETIC-INTERRUPTED", clock=FakeClock(100))
        interrupted.launch_neutral(lambda _path: None)
        interrupted.open_next_row()
        self.assertIsNone(interrupted.finish_row(review_timing.Judgment.PASS, "uncommitted"))
        again = main_review.MainReviewStore(config, CHECKPOINT)
        self.assertEqual(config.panels[1].panel_id, again.next_panel.panel_id)
        self.assertEqual([first["panel_id"]], [s["panel_id"] for s in again._segments])

    def test_atomic_failure_preserves_prior_checkpoint_and_detects_tamper(self):
        config = main_review.load_main_review_config(CONFIG_PATH)
        store = main_review.MainReviewStore(config, CHECKPOINT)
        finish_panel(store)
        before = CHECKPOINT.read_bytes()
        transaction = store.begin_next_panel("SYNTHETIC-ATOMIC", clock=FakeClock(100))
        transaction.launch_neutral(lambda _path: None)
        segment = None
        for _ in transaction.panel.rows:
            transaction.open_next_row()
            segment = transaction.finish_row(review_timing.Judgment.PASS, "synthetic")
        assert segment is not None
        with mock.patch.object(main_review.os, "replace", side_effect=OSError("replace failure")):
            with self.assertRaisesRegex(OSError, "replace failure"):
                store.commit_panel(segment)
        self.assertEqual(before, CHECKPOINT.read_bytes())
        self.assertEqual(1, store.locked_panel_count)

        document = json.loads(CHECKPOINT.read_text(encoding="utf-8"))
        document["payload"]["locked_panel_count"] = 74
        CHECKPOINT.write_text(json.dumps(document), encoding="utf-8")
        with self.assertRaisesRegex(review_timing.ReviewIntegrityError, "digest mismatch"):
            main_review.MainReviewStore(config, CHECKPOINT)

    def test_exact_75_neutral_launches_105_decisions_and_complete_export(self):
        config = main_review.load_main_review_config(CONFIG_PATH)
        store = main_review.MainReviewStore(config, CHECKPOINT)
        calls = []
        with self.assertRaisesRegex(review_timing.ReviewIntegrityError, "0/105"):
            store.export_complete(EXPORT)
        for _ in range(75):
            finish_panel(store, calls.append)
        neutral_paths = {panel.neutral_panel_path for panel in config.panels}
        self.assertEqual(75, sum(path in neutral_paths for path in calls))
        self.assertEqual(77, len(calls))  # 75 neutral plus two candidate reveals.
        self.assertEqual((75, 105), (store.locked_panel_count, store.locked_count))
        self.assertTrue(store.complete)
        with self.assertRaisesRegex(review_timing.ReviewIntegrityError, "already locked"):
            store.begin_next_panel("SYNTHETIC-EXTRA")
        store.export_complete(EXPORT)
        payload = json.loads(EXPORT.read_text(encoding="utf-8"))["payload"]
        self.assertEqual((75, 105), (payload["locked_panel_count"], payload["locked_row_count"]))
        self.assertEqual(75, len(payload["segments"]))
        self.assertEqual(105, sum(len(s["decisions"]) for s in payload["segments"]))


if __name__ == "__main__":
    unittest.main()
