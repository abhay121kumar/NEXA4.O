"""Public C4 reviewer timing and blind-sequence preflight apparatus.

This module contains no truth, expected answer, reviewer answer, evaluated output, or
NEXA execution/scoring logic.  It records one interactive action at a time using an
interface-owned clock.  Evaluation sessions remain closed unless every opening gate
is explicitly satisfied.
"""

from __future__ import annotations

from dataclasses import dataclass, field
from datetime import datetime, timezone
from enum import Enum
from typing import Callable, Iterable, Optional, Union
from uuid import uuid4


class ReviewIntegrityError(ValueError):
    """Raised when an action would make the review history invalid."""


class GateClosedError(ReviewIntegrityError):
    """Raised when a session is requested before its mandatory gates pass."""


class TimestampIntegrityError(ReviewIntegrityError):
    """Raised for a non-UTC, repeated, or non-increasing interface timestamp."""


class SessionKind(str, Enum):
    CALIBRATION = "CALIBRATION"
    PREFLIGHT = "PREFLIGHT"
    HUMAN_REVIEW = "HUMAN_REVIEW"
    EVALUATION = "EVALUATION"


class Judgment(str, Enum):
    PASS = "PASS"
    FIX = "FIX"
    HOLD = "HOLD"


class LimitState(str, Enum):
    SUPPORTED = "SUPPORTED"
    CONTRADICTED = "CONTRADICTED"
    HOLD = "HOLD"


LIMIT_FIRST_CASES = frozenset({"NCR-0941", "NCR-0896"})


@dataclass(frozen=True)
class TimingFlagPolicy:
    """Thresholds that must be frozen before a reviewer session starts."""

    policy_id: str
    frozen_at_utc: str
    rapid_active_seconds_below: float
    uniform_window_size: int
    uniform_range_seconds_at_most: float

    def __post_init__(self) -> None:
        _parse_utc(self.frozen_at_utc)
        if not self.policy_id.strip():
            raise ReviewIntegrityError("timing policy requires a policy_id")
        if self.rapid_active_seconds_below <= 0:
            raise ReviewIntegrityError("rapid threshold must be positive")
        if self.uniform_window_size < 3:
            raise ReviewIntegrityError("uniform window must contain at least 3 rows")
        if self.uniform_range_seconds_at_most < 0:
            raise ReviewIntegrityError("uniform range cannot be negative")


Payload = tuple[tuple[str, object], ...]


@dataclass(frozen=True)
class SessionEvent:
    event_id: str
    sequence: int
    session_id: str
    reviewer_id: str
    event_type: str
    at_utc: str
    payload: Payload = field(default_factory=tuple)


@dataclass(frozen=True)
class PanelEvent:
    event_id: str
    sequence: int
    session_id: str
    reviewer_id: str
    panel_id: str
    event_type: str
    at_utc: str
    payload: Payload = field(default_factory=tuple)


@dataclass(frozen=True)
class RowEvent:
    event_id: str
    sequence: int
    session_id: str
    reviewer_id: str
    panel_id: str
    row_id: str
    case_id: str
    event_type: str
    at_utc: str
    payload: Payload = field(default_factory=tuple)


ReviewEvent = Union[SessionEvent, PanelEvent, RowEvent]


@dataclass(frozen=True)
class GateStatus:
    fresh_workload_consent: bool = False
    calibration_passed: bool = False
    backup_reviewer_id: Optional[str] = None

    @property
    def c4_open(self) -> bool:
        return bool(
            self.fresh_workload_consent
            and self.calibration_passed
            and self.backup_reviewer_id
        )

    @property
    def missing_for_evaluation(self) -> tuple[str, ...]:
        missing: list[str] = []
        if not self.fresh_workload_consent:
            missing.append("fresh_workload_consent")
        if not self.calibration_passed:
            missing.append("calibration_pass")
        if not self.backup_reviewer_id:
            missing.append("qualified_backup_reviewer")
        return tuple(missing)


@dataclass(frozen=True)
class DecisionRecord:
    session_id: str
    panel_id: str
    row_id: str
    case_id: str
    opened_at_utc: str
    decided_at_utc: str
    active_seconds: float
    original_source_opened: bool
    judgment: Judgment
    reason: str
    flags: tuple[str, ...]


def _parse_utc(value: str) -> datetime:
    try:
        parsed = datetime.fromisoformat(value.replace("Z", "+00:00"))
    except ValueError as exc:
        raise TimestampIntegrityError(f"invalid ISO-8601 timestamp: {value}") from exc
    if parsed.tzinfo is None or parsed.utcoffset() != timezone.utc.utcoffset(parsed):
        raise TimestampIntegrityError("timestamp must be timezone-aware UTC")
    return parsed.astimezone(timezone.utc)


def _format_utc(value: datetime) -> str:
    if value.tzinfo is None or value.utcoffset() != timezone.utc.utcoffset(value):
        raise TimestampIntegrityError("interface clock must return timezone-aware UTC")
    return value.astimezone(timezone.utc).isoformat(timespec="microseconds").replace(
        "+00:00", "Z"
    )


def system_utc_clock() -> datetime:
    return datetime.now(timezone.utc)


class ReviewRecorder:
    """Append-only, one-action-at-a-time reviewer event recorder."""

    def __init__(
        self,
        reviewer_id: str,
        timing_policy: TimingFlagPolicy,
        *,
        clock: Callable[[], datetime] = system_utc_clock,
        gate_status: GateStatus = GateStatus(),
    ) -> None:
        if not reviewer_id.strip():
            raise ReviewIntegrityError("reviewer_id is required")
        self.reviewer_id = reviewer_id
        self.timing_policy = timing_policy
        self._clock = clock
        self._gate_status = gate_status
        self._events: list[ReviewEvent] = []
        self._last_time: Optional[datetime] = None
        self._session_id: Optional[str] = None
        self._session_kind: Optional[SessionKind] = None
        self._session_started: Optional[datetime] = None
        self._session_ended = False
        self._paused_at: Optional[datetime] = None
        self._pause_intervals: list[tuple[datetime, datetime]] = []
        self._panel_id: Optional[str] = None
        self._panel_opened: Optional[datetime] = None
        self._panel_source_opened = False
        self._row_id: Optional[str] = None
        self._row_case_id: Optional[str] = None
        self._row_opened: Optional[datetime] = None
        self._limit_locked = False
        self._author_revealed = False
        self._decisions: dict[str, DecisionRecord] = {}
        self._active_durations: list[float] = []

    @property
    def events(self) -> tuple[ReviewEvent, ...]:
        return tuple(self._events)

    @property
    def decisions(self) -> tuple[DecisionRecord, ...]:
        return tuple(self._decisions.values())

    @property
    def gate_status(self) -> GateStatus:
        return self._gate_status

    def record_fresh_workload_consent(self, accepted: bool) -> None:
        if self._session_id is not None:
            raise ReviewIntegrityError("workload consent must be recorded before a session")
        self._gate_status = GateStatus(
            fresh_workload_consent=accepted,
            calibration_passed=self._gate_status.calibration_passed,
            backup_reviewer_id=self._gate_status.backup_reviewer_id,
        )

    def record_calibration_result(self, passed: bool) -> None:
        if not self._gate_status.fresh_workload_consent:
            raise GateClosedError("calibration cannot be accepted before fresh workload consent")
        if self._session_id is not None and not self._session_ended:
            raise ReviewIntegrityError("finish the calibration session before recording its result")
        self._gate_status = GateStatus(
            fresh_workload_consent=True,
            calibration_passed=passed,
            backup_reviewer_id=self._gate_status.backup_reviewer_id,
        )

    def start_session(self, kind: SessionKind, session_id: str) -> None:
        if self._session_id is not None:
            raise ReviewIntegrityError("recorder supports exactly one session")
        if not session_id.strip():
            raise ReviewIntegrityError("session_id is required")
        if kind is SessionKind.CALIBRATION and not self._gate_status.fresh_workload_consent:
            raise GateClosedError("fresh workload consent is required before calibration")
        if kind is SessionKind.EVALUATION and not self._gate_status.c4_open:
            missing = ", ".join(self._gate_status.missing_for_evaluation)
            raise GateClosedError(f"C4 CLOSED; missing: {missing}")
        now, at_utc = self._stamp()
        self._session_id = session_id
        self._session_kind = kind
        self._session_started = now
        self._append_session("SESSION_STARTED", at_utc, (("kind", kind.value),))

    def pause(self, reason: str) -> None:
        self._require_live_session()
        if self._paused_at is not None:
            raise ReviewIntegrityError("session is already paused")
        if not reason.strip():
            raise ReviewIntegrityError("pause reason is required")
        now, at_utc = self._stamp()
        self._paused_at = now
        self._append_session("SESSION_PAUSED", at_utc, (("reason", reason),))

    def resume(self) -> None:
        self._require_live_session()
        if self._paused_at is None:
            raise ReviewIntegrityError("session is not paused")
        now, at_utc = self._stamp()
        self._pause_intervals.append((self._paused_at, now))
        self._paused_at = None
        self._append_session("SESSION_RESUMED", at_utc)

    def open_panel(self, panel_id: str) -> None:
        self._require_active()
        if self._panel_id is not None:
            raise ReviewIntegrityError("close the active panel before opening another")
        if not panel_id.strip():
            raise ReviewIntegrityError("panel_id is required")
        now, at_utc = self._stamp()
        self._panel_id = panel_id
        self._panel_opened = now
        self._panel_source_opened = False
        self._append_panel("PANEL_OPENED", at_utc)

    def mark_original_source_opened(self) -> None:
        self._require_panel()
        self._require_active()
        _, at_utc = self._stamp()
        self._panel_source_opened = True
        # Each successful viewer launch is a distinct observed action. The boolean
        # retained on DecisionRecord means at least one such action occurred.
        self._append_panel("ORIGINAL_SOURCE_OPENED", at_utc)

    def open_row(self, row_id: str, case_id: str) -> None:
        self._require_panel()
        self._require_active()
        if self._row_id is not None:
            raise ReviewIntegrityError("decide the active row before opening another")
        if not row_id.strip() or not case_id.strip():
            raise ReviewIntegrityError("row_id and case_id are required")
        if row_id in self._decisions:
            raise ReviewIntegrityError(f"row already decided: {row_id}")
        now, at_utc = self._stamp()
        self._row_id = row_id
        self._row_case_id = case_id
        self._row_opened = now
        self._limit_locked = False
        self._author_revealed = False
        self._append_row("ROW_OPENED", at_utc)

    def lock_limit_first_response(
        self,
        *,
        establishes: str,
        does_not_establish: str,
        state: LimitState,
    ) -> None:
        self._require_row()
        self._require_active()
        if self._row_case_id not in LIMIT_FIRST_CASES:
            raise ReviewIntegrityError("limit-first locking is reserved for registered cases")
        if self._limit_locked:
            raise ReviewIntegrityError("first response is already locked")
        if not establishes.strip() or not does_not_establish.strip():
            raise ReviewIntegrityError("both independent evidence boundaries are required")
        _, at_utc = self._stamp()
        self._limit_locked = True
        self._append_row(
            "LIMIT_FIRST_LOCKED",
            at_utc,
            (
                ("establishes", establishes),
                ("does_not_establish", does_not_establish),
                ("state", state.value),
            ),
        )

    def reveal_author_wording(self) -> None:
        self._require_row()
        self._require_active()
        if self._row_case_id not in LIMIT_FIRST_CASES:
            raise ReviewIntegrityError("author reveal is reserved for limit-first cases")
        if not self._limit_locked:
            raise ReviewIntegrityError("author wording cannot be revealed before first response lock")
        if self._author_revealed:
            raise ReviewIntegrityError("author wording has already been revealed")
        _, at_utc = self._stamp()
        self._author_revealed = True
        # The event proves reveal order; this public apparatus never stores wording.
        self._append_row("AUTHOR_WORDING_REVEALED", at_utc)

    def decide_row(self, judgment: Judgment, reason: str) -> DecisionRecord:
        self._require_row()
        self._require_active()
        if not reason.strip():
            raise ReviewIntegrityError("every row decision requires a reason")
        if self._row_case_id in LIMIT_FIRST_CASES and not self._author_revealed:
            raise ReviewIntegrityError(
                "limit-first row cannot be decided before lock and author-wording reveal"
            )
        row_id = self._row_id
        assert row_id is not None and self._row_opened is not None
        if row_id in self._decisions:
            raise ReviewIntegrityError(f"row already decided: {row_id}")
        now, at_utc = self._stamp()
        active_seconds = self._active_between(self._row_opened, now)
        flags = self._timing_flags(active_seconds)
        record = DecisionRecord(
            session_id=self._session_id or "",
            panel_id=self._panel_id or "",
            row_id=row_id,
            case_id=self._row_case_id or "",
            opened_at_utc=_format_utc(self._row_opened),
            decided_at_utc=at_utc,
            active_seconds=active_seconds,
            original_source_opened=self._panel_source_opened,
            judgment=judgment,
            reason=reason,
            flags=flags,
        )
        self._decisions[row_id] = record
        self._active_durations.append(active_seconds)
        self._append_row(
            "ROW_DECIDED",
            at_utc,
            (
                ("judgment", judgment.value),
                ("reason", reason),
                ("active_seconds", active_seconds),
                ("original_source_opened", self._panel_source_opened),
                ("flags", flags),
            ),
        )
        self._row_id = None
        self._row_case_id = None
        self._row_opened = None
        self._limit_locked = False
        self._author_revealed = False
        return record

    def close_panel(self) -> None:
        self._require_panel()
        self._require_active()
        if self._row_id is not None:
            raise ReviewIntegrityError("active row must be decided before panel close")
        now, at_utc = self._stamp()
        assert self._panel_opened is not None
        self._append_panel(
            "PANEL_CLOSED",
            at_utc,
            (("active_seconds", self._active_between(self._panel_opened, now)),),
        )
        self._panel_id = None
        self._panel_opened = None
        self._panel_source_opened = False

    def end_session(self) -> None:
        self._require_live_session()
        if self._paused_at is not None:
            raise ReviewIntegrityError("resume before ending the session")
        if self._row_id is not None or self._panel_id is not None:
            raise ReviewIntegrityError("close active row and panel before ending session")
        now, at_utc = self._stamp()
        assert self._session_started is not None
        self._append_session(
            "SESSION_ENDED",
            at_utc,
            (("active_seconds", self._active_between(self._session_started, now)),),
        )
        self._session_ended = True

    def _stamp(self) -> tuple[datetime, str]:
        now = self._clock()
        at_utc = _format_utc(now)
        normalized = _parse_utc(at_utc)
        if self._last_time is not None and normalized <= self._last_time:
            raise TimestampIntegrityError(
                "batch/synthetic timestamp rejected: event time must strictly increase"
            )
        self._last_time = normalized
        return normalized, at_utc

    def _active_between(self, start: datetime, end: datetime) -> float:
        paused = 0.0
        for pause_start, pause_end in self._pause_intervals:
            overlap_start = max(start, pause_start)
            overlap_end = min(end, pause_end)
            if overlap_end > overlap_start:
                paused += (overlap_end - overlap_start).total_seconds()
        return round((end - start).total_seconds() - paused, 6)

    def _timing_flags(self, active_seconds: float) -> tuple[str, ...]:
        flags: list[str] = []
        if active_seconds < self.timing_policy.rapid_active_seconds_below:
            flags.append("RAPID_REVIEW")
        window = self._active_durations[-(self.timing_policy.uniform_window_size - 1) :]
        candidate = [*window, active_seconds]
        if (
            len(candidate) == self.timing_policy.uniform_window_size
            and max(candidate) - min(candidate)
            <= self.timing_policy.uniform_range_seconds_at_most
        ):
            flags.append("UNIFORM_REVIEW")
        return tuple(flags)

    def _append_session(self, event_type: str, at_utc: str, payload: Payload = ()) -> None:
        assert self._session_id is not None
        self._events.append(
            SessionEvent(
                event_id=str(uuid4()),
                sequence=len(self._events) + 1,
                session_id=self._session_id,
                reviewer_id=self.reviewer_id,
                event_type=event_type,
                at_utc=at_utc,
                payload=payload,
            )
        )

    def _append_panel(self, event_type: str, at_utc: str, payload: Payload = ()) -> None:
        assert self._session_id is not None and self._panel_id is not None
        self._events.append(
            PanelEvent(
                event_id=str(uuid4()),
                sequence=len(self._events) + 1,
                session_id=self._session_id,
                reviewer_id=self.reviewer_id,
                panel_id=self._panel_id,
                event_type=event_type,
                at_utc=at_utc,
                payload=payload,
            )
        )

    def _append_row(self, event_type: str, at_utc: str, payload: Payload = ()) -> None:
        assert self._session_id is not None and self._panel_id is not None
        assert self._row_id is not None and self._row_case_id is not None
        self._events.append(
            RowEvent(
                event_id=str(uuid4()),
                sequence=len(self._events) + 1,
                session_id=self._session_id,
                reviewer_id=self.reviewer_id,
                panel_id=self._panel_id,
                row_id=self._row_id,
                case_id=self._row_case_id,
                event_type=event_type,
                at_utc=at_utc,
                payload=payload,
            )
        )

    def _require_live_session(self) -> None:
        if self._session_id is None or self._session_ended:
            raise ReviewIntegrityError("a live session is required")

    def _require_active(self) -> None:
        self._require_live_session()
        if self._paused_at is not None:
            raise ReviewIntegrityError("review actions are disabled while paused")

    def _require_panel(self) -> None:
        self._require_live_session()
        if self._panel_id is None:
            raise ReviewIntegrityError("an open panel is required")

    def _require_row(self) -> None:
        self._require_panel()
        if self._row_id is None:
            raise ReviewIntegrityError("an open row is required")


def validate_event_history(events: Iterable[ReviewEvent]) -> None:
    """Validate exported ordering and reject repeated synthetic timestamps."""

    seen_event_ids: set[str] = set()
    seen_timestamps: set[str] = set()
    previous: Optional[datetime] = None
    for expected_sequence, event in enumerate(events, start=1):
        if event.sequence != expected_sequence:
            raise ReviewIntegrityError("event sequence is not contiguous")
        if event.event_id in seen_event_ids:
            raise ReviewIntegrityError("duplicate event_id")
        parsed = _parse_utc(event.at_utc)
        if event.at_utc in seen_timestamps or (previous is not None and parsed <= previous):
            raise TimestampIntegrityError("batch/synthetic timestamps are invalid")
        seen_event_ids.add(event.event_id)
        seen_timestamps.add(event.at_utc)
        previous = parsed
