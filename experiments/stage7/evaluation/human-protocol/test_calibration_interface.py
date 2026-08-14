import importlib.util
import json
import sys
import unittest
from unittest import mock
from datetime import datetime, timedelta, timezone
from pathlib import Path


HERE = Path(__file__).absolute().parent


def load_module(name, filename):
    spec = importlib.util.spec_from_file_location(name, HERE / filename)
    module = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    sys.modules[name] = module
    spec.loader.exec_module(module)
    return module


review_timing = load_module("review_timing", "review_timing.py")
calibration = load_module("calibration_interface", "calibration_interface.py")
calibration_cli = load_module("calibration_cli", "calibration_cli.py")


class FakeClock:
    def __init__(self, offsets):
        self._values = iter(offsets)

    def __call__(self):
        return datetime(2026, 8, 12, tzinfo=timezone.utc) + timedelta(
            seconds=next(self._values)
        )


def fixture():
    return json.loads(
        (HERE / "fixtures" / "synthetic-four-panel-calibration-v0.1.json").read_text(
            encoding="utf-8"
        )
    )


def build_session(offsets=range(100)):
    raw = fixture()
    return calibration.CalibrationSession(
        reviewer_id=raw["reviewer_id"],
        session_id=raw["session_id"],
        panels=(calibration.PanelReference(**item) for item in raw["panels"]),
        timing_policy=review_timing.TimingFlagPolicy(**raw["timing_policy"]),
        fresh_workload_consent=raw["fresh_workload_consent"],
        clock=FakeClock(offsets),
    )


class CalibrationInterfaceTests(unittest.TestCase):
    def test_four_judgments_lock_before_completion_and_export_canonical_json(self):
        offsets = [0, 1, 2, 3, 4, 9, 12, 13, 14, 15, 18, 19,
                   20, 21, 24, 25, 26, 27, 30, 31, 32]
        session = build_session(offsets)
        judgments = [
            review_timing.Judgment.PASS,
            review_timing.Judgment.FIX,
            review_timing.Judgment.HOLD,
            review_timing.Judgment.PASS,
        ]
        for index, (panel, judgment) in enumerate(zip(session.panels, judgments)):
            session.open_panel(panel.panel_id)
            if index == 0:
                session.mark_source_opened()
                session.pause("synthetic break")
                session.resume()
            session.lock_judgment(judgment, f"synthetic reason {index + 1}")
            if index < 3:
                with self.assertRaisesRegex(
                    review_timing.ReviewIntegrityError, "all four judgments"
                ):
                    session.complete()

        session.complete()
        self.assertTrue(session.completed)
        self.assertEqual(4, len(session.decisions))
        self.assertEqual(4, len({item.panel_id for item in session.decisions}))
        self.assertTrue(session.decisions[0].original_source_opened)
        self.assertEqual(5.0, session.decisions[0].active_seconds)
        review_timing.validate_event_history(session.events)
        parsed_times = [
            datetime.fromisoformat(item.at_utc.replace("Z", "+00:00"))
            for item in session.events
        ]
        self.assertTrue(all(a < b for a, b in zip(parsed_times, parsed_times[1:])))

        target = HERE / "fixtures" / "_synthetic-calibration-export-test.json"
        try:
            session.export(target)
            first = target.read_bytes()
            session.export(target)
            self.assertEqual(first, target.read_bytes())
            self.assertTrue(first.endswith(b"\n"))
            exported = json.loads(first)
            self.assertTrue(exported["completed"])
            self.assertEqual("REFERENCE_ONLY_NO_PANEL_CONTENT", exported["content_policy"])
            self.assertEqual(
                ["PASS", "FIX", "HOLD", "PASS"],
                [item["judgment"] for item in exported["decisions"]],
            )
        finally:
            if target.exists():
                target.unlink()

    def test_locked_panel_and_completed_session_cannot_be_edited(self):
        session = build_session()
        first = session.panels[0]
        session.open_panel(first.panel_id)
        session.lock_judgment(review_timing.Judgment.PASS, "synthetic locked reason")
        with self.assertRaisesRegex(review_timing.ReviewIntegrityError, "locked panel"):
            session.open_panel(first.panel_id)

        for panel in session.panels[1:]:
            session.open_panel(panel.panel_id)
            session.lock_judgment(review_timing.Judgment.HOLD, "synthetic locked reason")
        session.complete()
        with self.assertRaisesRegex(review_timing.ReviewIntegrityError, "immutable"):
            session.pause("attempted edit")
        with self.assertRaisesRegex(review_timing.ReviewIntegrityError, "immutable"):
            session.open_panel(first.panel_id)
        with self.assertRaisesRegex(review_timing.ReviewIntegrityError, "inside"):
            session.export("D:\\not-the-project\\calibration.json")

    def test_panel_sequence_count_consent_and_workspace_boundaries_fail_closed(self):
        raw = fixture()
        refs = [calibration.PanelReference(**item) for item in raw["panels"]]
        with self.assertRaisesRegex(review_timing.ReviewIntegrityError, "exactly four"):
            calibration.CalibrationSession(
                reviewer_id="SYNTHETIC",
                session_id="SYNTHETIC",
                panels=refs[:3],
                timing_policy=review_timing.TimingFlagPolicy(**raw["timing_policy"]),
                fresh_workload_consent=True,
            )
        with self.assertRaisesRegex(review_timing.ReviewIntegrityError, "consent"):
            calibration.CalibrationSession(
                reviewer_id="SYNTHETIC",
                session_id="SYNTHETIC",
                panels=refs,
                timing_policy=review_timing.TimingFlagPolicy(**raw["timing_policy"]),
                fresh_workload_consent=False,
            )
        rejected_paths = (
            "relative\\panel.reference",
            "C:\\nexa4-heldout\\panel.reference",
            "D:\\another-root\\panel.reference",
            "D:\\nexa4-heldout\\..\\escape\\panel.reference",
            "D:\\nexa4-heldout",
        )
        for rejected in rejected_paths:
            with self.subTest(path=rejected):
                with self.assertRaisesRegex(
                    review_timing.ReviewIntegrityError, "approved custody root"
                ):
                    calibration.PanelReference("OUTSIDE", rejected)

        session = build_session()
        with self.assertRaisesRegex(review_timing.ReviewIntegrityError, "declared order"):
            session.open_panel(session.panels[1].panel_id)

        with mock.patch.object(Path, "open", side_effect=AssertionError("config opened")):
            with self.assertRaisesRegex(review_timing.ReviewIntegrityError, "inside"):
                calibration.load_public_config("D:\\another-root\\config.json")

    def test_fixture_is_reference_only_and_contains_no_panel_payload(self):
        raw = fixture()
        self.assertEqual(4, len(raw["panels"]))
        self.assertEqual("REFERENCE_ONLY_NO_PANEL_CONTENT", raw["content_policy"])
        # Any filesystem inspection of the opaque custody references is a defect.
        with mock.patch.object(Path, "open", side_effect=AssertionError("panel opened")), \
             mock.patch.object(Path, "exists", side_effect=AssertionError("panel inspected")), \
             mock.patch.object(Path, "stat", side_effect=AssertionError("panel inspected")), \
             mock.patch.object(Path, "resolve", side_effect=AssertionError("panel resolved")):
            references = [calibration.PanelReference(**panel) for panel in raw["panels"]]
        for panel, reference in zip(raw["panels"], references):
            self.assertEqual({"panel_id", "panel_path"}, set(panel))
            self.assertTrue(reference.panel_path.startswith("D:\\nexa4-heldout\\"))

    def test_launcher_gets_opaque_path_and_records_only_after_success(self):
        session = build_session()
        panel = session.open_panel(session.panels[0].panel_id)
        received = []

        def launcher(path):
            received.append(path)

        with mock.patch.object(Path, "open", side_effect=AssertionError("PDF opened")), \
             mock.patch.object(Path, "read_bytes", side_effect=AssertionError("PDF read")), \
             mock.patch.object(Path, "stat", side_effect=AssertionError("PDF inspected")), \
             mock.patch.object(Path, "resolve", side_effect=AssertionError("PDF resolved")):
            calibration_cli.launch_and_record_source(
                session, panel.panel_path, launcher=launcher
            )

        self.assertEqual([panel.panel_path], received)
        self.assertEqual(
            1,
            sum(event.event_type == "ORIGINAL_SOURCE_OPENED" for event in session.events),
        )
        decision = session.lock_judgment(
            review_timing.Judgment.PASS, "synthetic successful launch"
        )
        self.assertTrue(decision.original_source_opened)

    def test_failed_launch_is_not_recorded_and_retry_can_succeed(self):
        session = build_session()
        panel = session.open_panel(session.panels[0].panel_id)

        def failure(_path):
            raise OSError("synthetic viewer failure")

        with self.assertRaisesRegex(calibration_cli.PanelLaunchError, "synthetic viewer"):
            calibration_cli.launch_and_record_source(
                session, panel.panel_path, launcher=failure
            )
        self.assertNotIn("ORIGINAL_SOURCE_OPENED", [event.event_type for event in session.events])
        self.assertEqual(0, len(session.decisions))

        calibration_cli.launch_and_record_source(
            session, panel.panel_path, launcher=lambda _path: None
        )
        calibration_cli.launch_and_record_source(
            session, panel.panel_path, launcher=lambda _path: None
        )
        self.assertEqual(
            2,
            sum(event.event_type == "ORIGINAL_SOURCE_OPENED" for event in session.events),
        )

    def test_cli_failed_launch_blocks_judgment_and_abort_writes_nothing(self):
        output = HERE / "fixtures" / "_failed-launch-must-not-export.json"

        def failure(_path):
            raise OSError("synthetic viewer failure")

        try:
            with mock.patch("builtins.input", side_effect=["", "PASS premature", "abort"]), \
                 mock.patch("builtins.print") as printed:
                status = calibration_cli.run(
                    str(HERE / "fixtures" / "synthetic-four-panel-calibration-v0.1.json"),
                    str(output),
                    launcher=failure,
                )
            self.assertEqual(3, status)
            self.assertFalse(output.exists())
            messages = "\n".join(" ".join(map(str, call.args)) for call in printed.call_args_list)
            self.assertIn("no source-open event recorded", messages)
            self.assertIn("required before judgment lock", messages)
            self.assertIn("no output was written", messages)
        finally:
            if output.exists():
                output.unlink()


if __name__ == "__main__":
    unittest.main()
