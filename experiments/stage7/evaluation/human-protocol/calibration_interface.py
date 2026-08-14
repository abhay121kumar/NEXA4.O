"""Local, content-blind calibration session interface.

Panel paths are opaque external-custody reference strings: this module validates
their lexical location but never opens, reads, hashes, stats, resolves, enumerates,
or otherwise inspects a panel. All timestamps come from :class:`ReviewRecorder`'s
interface-owned UTC clock.
"""

from __future__ import annotations

from dataclasses import asdict, dataclass
import json
import ntpath
import os
from pathlib import Path
from typing import Callable, Iterable

from review_timing import (
    GateStatus,
    Judgment,
    ReviewIntegrityError,
    ReviewRecorder,
    SessionKind,
    TimingFlagPolicy,
    system_utc_clock,
    validate_event_history,
)


HERE = Path(__file__).absolute().parent
PROJECT_ROOT = HERE.parents[3]
APPROVED_CUSTODY_ROOT = r"D:\nexa4-heldout"
PANEL_COUNT = 4


def _workspace_path(value: str | Path, *, label: str) -> Path:
    """Return a lexical absolute path and reject any path outside this checkout."""

    raw = os.fspath(value)
    if not raw.strip():
        raise ReviewIntegrityError(f"{label} is required")
    candidate = Path(os.path.abspath(raw))
    root = Path(os.path.abspath(PROJECT_ROOT))
    try:
        contained = os.path.commonpath(
            (os.path.normcase(str(candidate)), os.path.normcase(str(root)))
        ) == os.path.normcase(str(root))
    except ValueError as exc:
        raise ReviewIntegrityError(f"{label} must be inside {root}") from exc
    if not contained:
        raise ReviewIntegrityError(f"{label} must be inside {root}")
    return candidate


def _custody_reference(value: str, *, label: str) -> str:
    """Validate an opaque Windows path using strings only; perform no I/O."""

    if not isinstance(value, str) or not value.strip():
        raise ReviewIntegrityError(f"{label} is required")
    # ntpath operations are lexical and do not consult the filesystem.
    if not ntpath.isabs(value) or not ntpath.splitdrive(value)[0]:
        raise ReviewIntegrityError(
            f"{label} must be an absolute path under the approved custody root"
        )
    normalized = ntpath.normpath(value)
    root = ntpath.normpath(APPROVED_CUSTODY_ROOT)
    try:
        contained = ntpath.commonpath(
            (ntpath.normcase(normalized), ntpath.normcase(root))
        ) == ntpath.normcase(root)
    except ValueError as exc:
        raise ReviewIntegrityError(
            f"{label} must be under the approved custody root"
        ) from exc
    if not contained or ntpath.normcase(normalized) == ntpath.normcase(root):
        raise ReviewIntegrityError(f"{label} must be under the approved custody root")
    return normalized


@dataclass(frozen=True)
class PanelReference:
    panel_id: str
    panel_path: str

    def __post_init__(self) -> None:
        if not self.panel_id.strip():
            raise ReviewIntegrityError("panel_id is required")
        # Lexical validation only. Deliberately do not test existence or read it.
        normalized = _custody_reference(self.panel_path, label="panel_path")
        object.__setattr__(self, "panel_path", normalized)


class CalibrationSession:
    """Four-panel, one-judgment-per-panel calibration workflow."""

    def __init__(
        self,
        *,
        reviewer_id: str,
        session_id: str,
        panels: Iterable[PanelReference],
        timing_policy: TimingFlagPolicy,
        fresh_workload_consent: bool,
        clock: Callable = system_utc_clock,
    ) -> None:
        panel_tuple = tuple(panels)
        if len(panel_tuple) != PANEL_COUNT:
            raise ReviewIntegrityError("calibration requires exactly four panels")
        ids = tuple(panel.panel_id for panel in panel_tuple)
        if len(set(ids)) != PANEL_COUNT:
            raise ReviewIntegrityError("calibration panel IDs must be unique")
        if not fresh_workload_consent:
            raise ReviewIntegrityError("fresh workload consent is required")

        self._panels = panel_tuple
        self._panel_by_id = {panel.panel_id: panel for panel in panel_tuple}
        self._next_index = 0
        self._active_panel_id: str | None = None
        self._locked_panel_ids: set[str] = set()
        self._completed = False
        self._recorder = ReviewRecorder(
            reviewer_id,
            timing_policy,
            clock=clock,
            gate_status=GateStatus(fresh_workload_consent=True),
        )
        self._recorder.start_session(SessionKind.CALIBRATION, session_id)

    @property
    def panels(self) -> tuple[PanelReference, ...]:
        return self._panels

    @property
    def events(self):
        return self._recorder.events

    @property
    def decisions(self):
        return self._recorder.decisions

    @property
    def completed(self) -> bool:
        return self._completed

    def open_panel(self, panel_id: str) -> PanelReference:
        self._ensure_mutable()
        if self._active_panel_id is not None:
            raise ReviewIntegrityError("lock the active panel judgment first")
        if panel_id in self._locked_panel_ids:
            raise ReviewIntegrityError("locked panel cannot be reopened or edited")
        if panel_id not in self._panel_by_id:
            raise ReviewIntegrityError("panel_id is not in the declared calibration set")
        expected = self._panels[self._next_index]
        if panel_id != expected.panel_id:
            raise ReviewIntegrityError(
                f"panels must be delivered in declared order; expected {expected.panel_id}"
            )
        self._recorder.open_panel(panel_id)
        self._recorder.open_row(f"CALIBRATION-ROW-{self._next_index + 1:02d}", "CALIBRATION")
        self._active_panel_id = panel_id
        return expected

    def pause(self, reason: str) -> None:
        self._ensure_mutable()
        self._recorder.pause(reason)

    def resume(self) -> None:
        self._ensure_mutable()
        self._recorder.resume()

    def mark_source_opened(self) -> None:
        self._ensure_mutable()
        if self._active_panel_id is None:
            raise ReviewIntegrityError("open a panel before recording source-open")
        self._recorder.mark_original_source_opened()

    def lock_judgment(self, judgment: Judgment, reason: str):
        self._ensure_mutable()
        if self._active_panel_id is None:
            raise ReviewIntegrityError("open a panel before locking a judgment")
        panel_id = self._active_panel_id
        decision = self._recorder.decide_row(judgment, reason)
        self._recorder.close_panel()
        self._locked_panel_ids.add(panel_id)
        self._active_panel_id = None
        self._next_index += 1
        return decision

    def complete(self) -> None:
        self._ensure_mutable()
        if len(self._locked_panel_ids) != PANEL_COUNT:
            raise ReviewIntegrityError("all four judgments must lock before completion")
        self._recorder.end_session()
        validate_event_history(self._recorder.events)
        self._completed = True

    def export(self, output_path: str | Path) -> Path:
        if not self._completed:
            raise ReviewIntegrityError("complete the four-panel session before export")
        target = _workspace_path(output_path, label="output_path")
        target.parent.mkdir(parents=True, exist_ok=True)
        document = {
            "artifact_type": "PUBLIC_SYNTHETIC_CALIBRATION_SESSION",
            "canonical_json": "sorted-keys/compact/utf-8/lf",
            "content_policy": "REFERENCE_ONLY_NO_PANEL_CONTENT",
            "completed": True,
            "decisions": [self._serialize_decision(item) for item in self.decisions],
            "events": [asdict(item) for item in self.events],
            "panel_references": [asdict(item) for item in self._panels],
            "schema_version": "0.1",
        }
        encoded = (
            json.dumps(document, ensure_ascii=False, sort_keys=True, separators=(",", ":"))
            + "\n"
        ).encode("utf-8")
        target.write_bytes(encoded)
        return target

    @staticmethod
    def _serialize_decision(decision) -> dict:
        result = asdict(decision)
        result["judgment"] = decision.judgment.value
        return result

    def _ensure_mutable(self) -> None:
        if self._completed:
            raise ReviewIntegrityError("completed calibration session is immutable")


def load_public_config(config_path: str | Path) -> dict:
    """Load a config only after enforcing the local workspace boundary."""

    source = _workspace_path(config_path, label="config_path")
    with source.open("r", encoding="utf-8") as handle:
        value = json.load(handle)
    if not isinstance(value, dict):
        raise ReviewIntegrityError("configuration root must be an object")
    return value
