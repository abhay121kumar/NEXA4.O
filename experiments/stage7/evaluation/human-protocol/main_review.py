"""Resumable, content-blind 75-panel/105-row human-review apparatus.

External panel paths are opaque lexical references. This module never performs
filesystem operations against them. Only public configuration, checkpoints, and
exports inside the project checkout are read or written.
"""

from __future__ import annotations

from dataclasses import asdict, dataclass
from datetime import datetime
import hashlib
import json
import os
from pathlib import Path
import time
from typing import Callable, Iterable

from calibration_interface import _custody_reference, _workspace_path
from review_timing import (
    GateStatus,
    Judgment,
    LIMIT_FIRST_CASES,
    LimitState,
    ReviewIntegrityError,
    ReviewRecorder,
    SessionKind,
    TimingFlagPolicy,
    system_utc_clock,
)


PANEL_COUNT = 75
ROW_COUNT = 105


def _canonical_bytes(value: object) -> bytes:
    return (json.dumps(value, ensure_ascii=False, sort_keys=True, separators=(",", ":")) + "\n").encode("utf-8")


def _digest(value: object) -> str:
    return hashlib.sha256(_canonical_bytes(value)).hexdigest()


@dataclass(frozen=True)
class RowReference:
    row_id: str
    case_id: str
    candidate_boundary_path: str | None = None

    def __post_init__(self) -> None:
        if not self.row_id.strip() or not self.case_id.strip():
            raise ReviewIntegrityError("row_id and case_id are required")
        is_limit = self.case_id in LIMIT_FIRST_CASES
        if is_limit != (self.candidate_boundary_path is not None):
            raise ReviewIntegrityError(
                "candidate boundary path is required only for registered limit-first cases"
            )
        if self.candidate_boundary_path is not None:
            object.__setattr__(
                self,
                "candidate_boundary_path",
                _custody_reference(self.candidate_boundary_path, label="candidate_boundary_path"),
            )


@dataclass(frozen=True)
class PanelDefinition:
    panel_id: str
    neutral_panel_path: str
    rows: tuple[RowReference, ...]

    def __post_init__(self) -> None:
        if not self.panel_id.strip() or not self.rows:
            raise ReviewIntegrityError("panel_id and at least one linked row are required")
        object.__setattr__(
            self,
            "neutral_panel_path",
            _custody_reference(self.neutral_panel_path, label="neutral_panel_path"),
        )


@dataclass(frozen=True)
class MainReviewConfig:
    reviewer_id: str
    panels: tuple[PanelDefinition, ...]
    timing_policy: TimingFlagPolicy

    def __post_init__(self) -> None:
        if not self.reviewer_id.strip():
            raise ReviewIntegrityError("reviewer_id is required")
        if len(self.panels) != PANEL_COUNT:
            raise ReviewIntegrityError("main review requires exactly 75 panels")
        panel_ids = [panel.panel_id for panel in self.panels]
        rows = [row for panel in self.panels for row in panel.rows]
        row_ids = [row.row_id for row in rows]
        if len(rows) != ROW_COUNT:
            raise ReviewIntegrityError("main review requires exactly 105 linked rows")
        if len(set(panel_ids)) != PANEL_COUNT or len(set(row_ids)) != ROW_COUNT:
            raise ReviewIntegrityError("panel IDs and row IDs must be unique")
        cases = [row.case_id for row in rows if row.case_id in LIMIT_FIRST_CASES]
        if sorted(cases) != sorted(LIMIT_FIRST_CASES):
            raise ReviewIntegrityError("both registered limit-first cases must appear exactly once")

    @property
    def ordered_rows(self) -> tuple[tuple[PanelDefinition, RowReference], ...]:
        return tuple((panel, row) for panel in self.panels for row in panel.rows)

    @property
    def public_dict(self) -> dict:
        return {
            "panels": [
                {
                    "neutral_panel_path": panel.neutral_panel_path,
                    "panel_id": panel.panel_id,
                    "rows": [asdict(row) for row in panel.rows],
                }
                for panel in self.panels
            ],
            "reviewer_id": self.reviewer_id,
            "timing_policy": asdict(self.timing_policy),
        }


def load_main_review_config(config_path: str | Path) -> MainReviewConfig:
    source = _workspace_path(config_path, label="config_path")
    with source.open("r", encoding="utf-8") as handle:
        raw = json.load(handle)
    panels = tuple(
        PanelDefinition(
            panel_id=item["panel_id"],
            neutral_panel_path=item["neutral_panel_path"],
            rows=tuple(RowReference(**row) for row in item["rows"]),
        )
        for item in raw["panels"]
    )
    return MainReviewConfig(
        reviewer_id=raw["reviewer_id"],
        panels=panels,
        timing_policy=TimingFlagPolicy(**raw["timing_policy"]),
    )


class PanelTransaction:
    """One all-or-nothing panel segment containing all linked row decisions."""

    def __init__(self, *, config: MainReviewConfig, panel: PanelDefinition,
                 session_id: str, clock: Callable = system_utc_clock) -> None:
        self.panel = panel
        self._recorder = ReviewRecorder(
            config.reviewer_id, config.timing_policy, clock=clock,
            gate_status=GateStatus(fresh_workload_consent=True, calibration_passed=True),
        )
        self._recorder.start_session(SessionKind.HUMAN_REVIEW, session_id)
        self._recorder.open_panel(panel.panel_id)
        self._neutral_opened = False
        self._row_index = 0
        self._row_active = False
        self._decisions: list[dict] = []
        self._candidate_opened = False
        self._candidate_revealed = False
        self._finished = False

    @property
    def events(self):
        return self._recorder.events

    @property
    def current_row(self) -> RowReference | None:
        return None if self._row_index == len(self.panel.rows) else self.panel.rows[self._row_index]

    def launch_neutral(self, launcher: Callable[[str], None]) -> None:
        self._ensure_live()
        launcher(self.panel.neutral_panel_path)
        self._recorder.mark_original_source_opened()
        self._neutral_opened = True

    def open_next_row(self) -> RowReference:
        self._ensure_live()
        if not self._neutral_opened:
            raise ReviewIntegrityError("successful neutral-panel launch is required")
        if self._row_active:
            raise ReviewIntegrityError("current row must lock before opening the next row")
        row = self.current_row
        if row is None:
            raise ReviewIntegrityError("all linked rows are already decided")
        self._recorder.open_row(row.row_id, row.case_id)
        self._row_active = True
        return row

    def pause(self, reason: str) -> None:
        self._ensure_live()
        self._recorder.pause(reason)

    def resume(self) -> None:
        self._ensure_live()
        self._recorder.resume()

    def lock_limit_first(self, *, establishes: str, does_not_establish: str,
                         state: LimitState) -> None:
        row = self._require_active_row()
        if row.case_id not in LIMIT_FIRST_CASES:
            raise ReviewIntegrityError("limit-first locking is reserved for registered cases")
        self._recorder.lock_limit_first_response(
            establishes=establishes, does_not_establish=does_not_establish, state=state
        )

    def reveal_and_launch_candidate(self, launcher: Callable[[str], None]) -> None:
        row = self._require_active_row()
        if row.case_id not in LIMIT_FIRST_CASES:
            raise ReviewIntegrityError("candidate reveal is reserved for limit-first cases")
        if not self._candidate_revealed:
            self._recorder.reveal_author_wording()
            self._candidate_revealed = True
        assert row.candidate_boundary_path is not None
        launcher(row.candidate_boundary_path)
        self._recorder.mark_original_source_opened()
        self._candidate_opened = True

    def finish_row(self, judgment: Judgment, reason: str) -> dict | None:
        row = self._require_active_row()
        if row.case_id in LIMIT_FIRST_CASES and not self._candidate_opened:
            raise ReviewIntegrityError("successful candidate-boundary launch is required")
        decision = self._recorder.decide_row(judgment, reason)
        value = asdict(decision)
        value["judgment"] = decision.judgment.value
        self._decisions.append(value)
        self._row_index += 1
        self._row_active = False
        self._candidate_opened = False
        self._candidate_revealed = False
        if self.current_row is not None:
            return None
        self._recorder.close_panel()
        self._recorder.end_session()
        self._finished = True
        result = {
            "decisions": list(self._decisions),
            "events": [asdict(event) for event in self.events],
            "panel_id": self.panel.panel_id,
            "session_id": decision.session_id,
        }
        _validate_panel_segment(result, self.panel)
        return result

    def _ensure_live(self) -> None:
        if self._finished:
            raise ReviewIntegrityError("locked panel transaction is immutable")

    def _require_active_row(self) -> RowReference:
        self._ensure_live()
        if not self._row_active or self.current_row is None:
            raise ReviewIntegrityError("open the next linked row first")
        return self.current_row


class MainReviewStore:
    def __init__(self, config: MainReviewConfig, checkpoint_path: str | Path) -> None:
        self.config = config
        self.checkpoint_path = _workspace_path(checkpoint_path, label="checkpoint_path")
        self._segments: list[dict] = []
        if self.checkpoint_path.exists():
            self._segments = self._load_checkpoint()

    @property
    def locked_count(self) -> int:
        return sum(len(segment["decisions"]) for segment in self._segments)

    @property
    def locked_panel_count(self) -> int:
        return len(self._segments)

    @property
    def complete(self) -> bool:
        return self.locked_panel_count == PANEL_COUNT and self.locked_count == ROW_COUNT

    @property
    def next_panel(self) -> PanelDefinition | None:
        return None if self.complete else self.config.panels[self.locked_panel_count]

    def begin_next_panel(self, session_id: str, *, clock: Callable = system_utc_clock) -> PanelTransaction:
        panel = self.next_panel
        if panel is None:
            raise ReviewIntegrityError("all 75 panels and 105 rows are already locked")
        return PanelTransaction(
            config=self.config, panel=panel, session_id=session_id, clock=clock
        )

    def commit_panel(self, segment: dict) -> None:
        panel = self.next_panel
        if panel is None:
            raise ReviewIntegrityError("completed review is immutable")
        _validate_panel_segment(segment, panel)
        if segment["panel_id"] != panel.panel_id:
            raise ReviewIntegrityError("only the next declared panel can be committed")
        candidate = [*self._segments, segment]
        _validate_aggregate(candidate)
        self._write_checkpoint(candidate)
        self._segments = candidate

    def export_complete(self, output_path: str | Path) -> Path:
        if not self.complete:
            raise ReviewIntegrityError(
                f"completeness gate closed: {self.locked_count}/{ROW_COUNT} rows locked"
            )
        target = _workspace_path(output_path, label="output_path")
        payload = self._payload(self._segments, completed=True)
        self._atomic_write(target, {"digest_sha256": _digest(payload), "payload": payload})
        return target

    def _payload(self, segments: list[dict], *, completed: bool | None = None) -> dict:
        count = sum(len(segment["decisions"]) for segment in segments)
        return {
            "artifact_type": "PUBLIC_CONTENT_BLIND_MAIN_REVIEW",
            "completed": count == ROW_COUNT if completed is None else completed,
            "config_digest_sha256": _digest(self.config.public_dict),
            "locked_row_count": count,
            "locked_panel_count": len(segments),
            "required_panel_count": PANEL_COUNT,
            "required_row_count": ROW_COUNT,
            "schema_version": "0.1",
            "segments": segments,
        }

    def _write_checkpoint(self, segments: list[dict]) -> None:
        payload = self._payload(segments)
        self._atomic_write(
            self.checkpoint_path,
            {"digest_sha256": _digest(payload), "payload": payload},
        )

    @staticmethod
    def _atomic_write(target: Path, document: dict) -> None:
        target.parent.mkdir(parents=True, exist_ok=True)
        temporary = target.with_name(target.name + ".tmp")
        try:
            with temporary.open("wb") as handle:
                handle.write(_canonical_bytes(document))
                handle.flush()
                os.fsync(handle.fileno())
            # Windows file filters can briefly retain a just-closed handle. Retry
            # only access-denied replacement; every other failure remains immediate.
            for attempt in range(3):
                try:
                    os.replace(temporary, target)
                    break
                except PermissionError:
                    if attempt == 2:
                        raise
                    time.sleep(0.01 * (attempt + 1))
        finally:
            if temporary.exists():
                temporary.unlink()

    def _load_checkpoint(self) -> list[dict]:
        with self.checkpoint_path.open("r", encoding="utf-8") as handle:
            document = json.load(handle)
        payload = document.get("payload")
        if not isinstance(payload, dict) or document.get("digest_sha256") != _digest(payload):
            raise ReviewIntegrityError("checkpoint digest mismatch")
        if payload.get("config_digest_sha256") != _digest(self.config.public_dict):
            raise ReviewIntegrityError("checkpoint was created for a different configuration")
        segments = payload.get("segments")
        if not isinstance(segments, list) or len(segments) > PANEL_COUNT:
            raise ReviewIntegrityError("invalid checkpoint segments")
        for index, segment in enumerate(segments):
            panel = self.config.panels[index]
            _validate_panel_segment(segment, panel)
            if segment["panel_id"] != panel.panel_id:
                raise ReviewIntegrityError("checkpoint panels are not the declared immutable prefix")
        _validate_aggregate(segments)
        row_count = sum(len(segment["decisions"]) for segment in segments)
        if payload.get("locked_row_count") != row_count:
            raise ReviewIntegrityError("checkpoint locked-row count mismatch")
        if payload.get("locked_panel_count") != len(segments):
            raise ReviewIntegrityError("checkpoint locked-panel count mismatch")
        return segments


def _validate_panel_segment(segment: dict, panel: PanelDefinition) -> None:
    if not isinstance(segment, dict) or not isinstance(segment.get("events"), list):
        raise ReviewIntegrityError("invalid panel segment")
    decisions = segment.get("decisions")
    if not isinstance(decisions, list):
        raise ReviewIntegrityError("panel decisions are required")
    if [decision.get("row_id") for decision in decisions] != [row.row_id for row in panel.rows]:
        raise ReviewIntegrityError("panel decisions do not match every linked row in order")
    if any(decision.get("panel_id") != panel.panel_id for decision in decisions):
        raise ReviewIntegrityError("panel decision attribution mismatch")
    events = segment["events"]
    previous: datetime | None = None
    decided = 0
    for expected, event in enumerate(events, start=1):
        if event.get("sequence") != expected:
            raise ReviewIntegrityError("segment event sequence is not contiguous")
        try:
            at = datetime.fromisoformat(event["at_utc"].replace("Z", "+00:00"))
        except (KeyError, TypeError, ValueError) as exc:
            raise ReviewIntegrityError("invalid segment UTC event") from exc
        if previous is not None and at <= previous:
            raise ReviewIntegrityError("segment UTC events must strictly increase")
        previous = at
        decided += event.get("event_type") == "ROW_DECIDED"
    panel_opens = sum(event.get("event_type") == "PANEL_OPENED" for event in events)
    if decided != len(panel.rows) or panel_opens != 1 or events[-1].get("event_type") != "SESSION_ENDED":
        raise ReviewIntegrityError("segment must open one panel, decide every linked row, and close")


def _validate_aggregate(segments: list[dict]) -> None:
    event_ids: set[str] = set()
    session_ids: set[str] = set()
    previous: datetime | None = None
    for segment in segments:
        session_id = segment.get("session_id")
        if not isinstance(session_id, str) or session_id in session_ids:
            raise ReviewIntegrityError("session IDs must be unique")
        session_ids.add(session_id)
        for event in segment["events"]:
            event_id = event.get("event_id")
            if not isinstance(event_id, str) or event_id in event_ids:
                raise ReviewIntegrityError("event IDs must be unique across checkpoints")
            event_ids.add(event_id)
            at = datetime.fromisoformat(event["at_utc"].replace("Z", "+00:00"))
            if previous is not None and at <= previous:
                raise ReviewIntegrityError(
                    "UTC events must strictly increase across resumed sessions"
                )
            previous = at
