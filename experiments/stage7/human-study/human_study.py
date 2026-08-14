"""DEVELOPMENT/PREFLIGHT ONLY: deterministic synthetic C8 apparatus."""

from __future__ import annotations

from dataclasses import asdict, dataclass
from datetime import datetime, timezone
import hashlib
import json
import statistics
from typing import Any, Iterable


PERSPECTIVES = ("non_command_user", "engineering_design", "review_quality_change")
TASK_IDS = ("TASK-1", "TASK-2", "TASK-3", "TASK-4")
CONDITIONS = ("BASELINE", "NEXA")
PROHIBITED_ROLES = frozenset({"owner", "truth_author", "evaluation_custodian", "reviewer", "implementation", "scorer", "facilitator"})
ALLOWED_CLARIFICATIONS = frozenset({"CLARIFY-ANSWER-FIELDS", "CLARIFY-TIMER", "CLARIFY-SOURCE-ACCESS", "CLARIFY-WITHDRAWAL"})
PRODUCTION_EFFECTS = frozenset({"LIVE_EQUIPMENT", "PRODUCTION_RELEASE", "SUPPLIER_MESSAGE", "REGULATORY_EFFECT", "EMPLOYER_SYSTEM_WRITE"})


class ProtocolError(ValueError):
    pass


def canonical_json(value: Any) -> str:
    return json.dumps(value, sort_keys=True, separators=(",", ":"), ensure_ascii=False)


def parse_utc(value: str) -> datetime:
    try:
        parsed = datetime.fromisoformat(value.replace("Z", "+00:00"))
    except (AttributeError, ValueError) as exc:
        raise ProtocolError("event time must be ISO-8601 UTC") from exc
    if parsed.tzinfo is None or parsed.utcoffset() != timezone.utc.utcoffset(parsed):
        raise ProtocolError("event time must be UTC")
    return parsed


def validate_roster(payload: Any) -> dict[str, Any]:
    if not isinstance(payload, dict):
        raise ProtocolError("roster must be an object")
    participants = payload.get("participants")
    if not isinstance(participants, list):
        raise ProtocolError("participants must be an array")
    expected_primary = {f"P{i:02d}" for i in range(1, 10)}
    seen: set[str] = set()
    primary_counts = {key: 0 for key in PERSPECTIVES}
    reserve_counts = {key: 0 for key in PERSPECTIVES}
    for item in participants:
        if not isinstance(item, dict):
            raise ProtocolError("participant slot must be an object")
        slot = item.get("slot_id")
        if not isinstance(slot, str) or not slot or slot in seen:
            raise ProtocolError("slot_id must be unique and non-empty")
        seen.add(slot)
        perspectives = item.get("perspectives")
        if not isinstance(perspectives, list) or len(perspectives) != 1 or perspectives[0] not in PERSPECTIVES:
            raise ProtocolError(f"exactly one valid perspective required: {slot}")
        roles = item.get("project_roles")
        if not isinstance(roles, list):
            raise ProtocolError(f"project_roles must be an array: {slot}")
        if PROHIBITED_ROLES & set(roles) or item.get("exposed") is not False:
            raise ProtocolError(f"prohibited role or exposure: {slot}")
        if item.get("synthetic") is not True:
            raise ProtocolError(f"only synthetic slots are permitted in this apparatus: {slot}")
        perspective = perspectives[0]
        if slot in expected_primary:
            primary_counts[perspective] += 1
        elif slot == f"R-{perspective}":
            reserve_counts[perspective] += 1
        else:
            raise ProtocolError(f"unregistered participant/reserve slot: {slot}")
    if not expected_primary.issubset(seen) or primary_counts != {key: 3 for key in PERSPECTIVES}:
        raise ProtocolError("primary enrolment must be exactly P01-P09 in 3+3+3 perspectives")
    if reserve_counts != {key: 1 for key in PERSPECTIVES}:
        raise ProtocolError("exactly one pre-registered same-perspective reserve is required")
    return {"valid": True, "primary_slots": 9, "reserve_slots": 3, "real_candidates": 0}


def generate_schedule(seed: str, roster: Any) -> dict[str, Any]:
    if not isinstance(seed, str) or not seed.strip():
        raise ProtocolError("declared public seed is required")
    validate_roster(roster)
    salt = int(hashlib.sha256(seed.encode("utf-8")).hexdigest(), 16)
    trials: list[dict[str, Any]] = []
    for number in range(1, 10):
        participant = f"P{number:02d}"
        first = CONDITIONS[(number - 1 + salt) % 2]
        condition_order = (first, CONDITIONS[1 - CONDITIONS.index(first)])
        base_rotation = (number - 1 + salt) % len(TASK_IDS)
        for condition_index, condition in enumerate(condition_order):
            rotation = (base_rotation + condition_index * 2) % len(TASK_IDS)
            tasks = TASK_IDS[rotation:] + TASK_IDS[:rotation]
            for order, task_id in enumerate(tasks, start=1):
                trials.append({"participant_id":participant,"condition":condition,"condition_order":condition_index + 1,"task_id":task_id,"task_order":order})
    first_counts = {condition: sum(1 for trial in trials if trial["condition"] == condition and trial["condition_order"] == 1 and trial["task_order"] == 1) for condition in CONDITIONS}
    if len(trials) != 72 or sorted(first_counts.values()) != [4, 5]:
        raise ProtocolError("schedule invariant failed")
    return {"schema_version":"stage7-human-schedule-v0.1","seed":seed,"trial_count":72,"condition_first_counts":first_counts,"trials":trials}


@dataclass(frozen=True)
class ProtocolEvent:
    sequence: int
    event_id: str
    participant_id: str
    event_type: str
    at_utc: str
    reason_code: str


class EventLedger:
    ALLOWED = frozenset({"WITHDRAWAL", "EXCLUSION", "DEVIATION", "INTERVENTION", "RESERVE_ACTIVATED"})

    def __init__(self) -> None:
        self._events: list[ProtocolEvent] = []
        self._ids: set[str] = set()
        self._last_time: datetime | None = None

    @property
    def events(self) -> tuple[ProtocolEvent, ...]:
        return tuple(self._events)

    def append(self, *, event_id: str, participant_id: str, event_type: str, at_utc: str, reason_code: str) -> ProtocolEvent:
        if event_type not in self.ALLOWED or not all(isinstance(value, str) and value.strip() for value in (event_id, participant_id, reason_code)):
            raise ProtocolError("invalid protocol event")
        if event_id in self._ids:
            raise ProtocolError("duplicate event_id")
        now = parse_utc(at_utc)
        if self._last_time is not None and now <= self._last_time:
            raise ProtocolError("protocol event times must strictly increase")
        event = ProtocolEvent(len(self._events) + 1, event_id, participant_id, event_type, at_utc, reason_code)
        self._events.append(event)
        self._ids.add(event_id)
        self._last_time = now
        return event

    def activate_reserve(self, *, reserve_id: str, withdrawn_id: str, reason_code: str, outcome_unblinded: bool, at_utc: str) -> ProtocolEvent:
        if outcome_unblinded:
            raise ProtocolError("outcome-based replacement is forbidden")
        primary_number = int(withdrawn_id[1:]) if isinstance(withdrawn_id, str) and withdrawn_id.startswith("P") and withdrawn_id[1:].isdigit() else 0
        if 1 <= primary_number <= 3:
            expected = "R-non_command_user"
        elif 4 <= primary_number <= 6:
            expected = "R-engineering_design"
        elif 7 <= primary_number <= 9:
            expected = "R-review_quality_change"
        else:
            raise ProtocolError("withdrawn_id is not a primary pre-registered slot")
        if reserve_id != expected:
            raise ProtocolError("reserve must match the withdrawn slot perspective")
        return self.append(event_id=f"reserve:{reserve_id}:{withdrawn_id}", participant_id=reserve_id, event_type="RESERVE_ACTIVATED", at_utc=at_utc, reason_code=reason_code)


def score_timings(payload: Any) -> dict[str, Any]:
    if not isinstance(payload, dict) or not isinstance(payload.get("pairs"), list):
        raise ProtocolError("timing input requires pairs array")
    pairs = payload["pairs"]
    if len(pairs) != 36:
        raise ProtocolError("exactly 36 pre-registered participant-task pairs required")
    keys: set[tuple[str, str]] = set()
    reductions: list[float] = []
    preserved: list[dict[str, Any]] = []
    for item in pairs:
        if not isinstance(item, dict):
            raise ProtocolError("timing pair must be an object")
        key = (item.get("participant_id"), item.get("task_id"))
        if key in keys or key[0] not in {f"P{i:02d}" for i in range(1,10)} or key[1] not in TASK_IDS:
            raise ProtocolError("timing pair identity must be unique and pre-registered")
        keys.add(key)
        disposition = item.get("disposition")
        if disposition not in {"COMPLETE", "FAILED", "WITHDRAWN", "INTERVENTION"}:
            raise ProtocolError("invalid timing disposition")
        baseline = item.get("baseline_seconds")
        nexa = item.get("nexa_seconds")
        correct = item.get("outputs_passed_required_gates")
        eligible = disposition == "COMPLETE" and correct is True and isinstance(baseline, (int,float)) and not isinstance(baseline,bool) and baseline > 0 and isinstance(nexa,(int,float)) and not isinstance(nexa,bool) and nexa >= 0
        if eligible:
            reductions.append((baseline - nexa) / baseline)
        else:
            preserved.append({"participant_id":key[0],"task_id":key[1],"disposition":disposition,"reason_code":item.get("reason_code") or "FAST_WRONG_OR_INCOMPLETE"})
    median = statistics.median(reductions) if len(reductions) == 36 else None
    return {"pair_count":36,"eligible_pair_count":len(reductions),"median_reduction":round(median,12) if median is not None else None,"pass":median is not None and median >= 0.80,"preserved_nonpassing":preserved}


def validate_facilitator_events(events: Any) -> dict[str, Any]:
    if not isinstance(events, list):
        raise ProtocolError("facilitator events must be an array")
    for event in events:
        if not isinstance(event, dict) or event.get("event_type") not in {"TASK_REVEALED", "SCRIPTED_CLARIFICATION", "ANSWER_SUBMITTED", "STOP"}:
            raise ProtocolError("invalid facilitator event type")
        if event.get("free_text") not in (None, "") or event.get("coaching") is True or event.get("task_replacement") is True:
            raise ProtocolError("coaching, free-text substitution, and task replacement are forbidden")
        if event.get("production_effect") in PRODUCTION_EFFECTS:
            raise ProtocolError("production-effect action is forbidden")
        if event["event_type"] == "SCRIPTED_CLARIFICATION" and event.get("clarification_id") not in ALLOWED_CLARIFICATIONS:
            raise ProtocolError("clarification_id is not in the frozen script")
    return {"valid":True,"event_count":len(events)}


def validate_gates(gates: Any) -> dict[str, Any]:
    if not isinstance(gates, dict):
        raise ProtocolError("gates must be an object")
    required_false = ("recruitment_authorized", "human_run_authorized", "private_record_authorized", "private_record_eligible", "c9_passed")
    if any(gates.get(key) is not False for key in required_false):
        raise ProtocolError("current public authorization gates must remain false")
    checklist = gates.get("sandbox_no_effect")
    if not isinstance(checklist, dict) or set(checklist) != PRODUCTION_EFFECTS or not all(value is True for value in checklist.values()):
        raise ProtocolError("sandbox no-effect checklist is incomplete")
    if gates.get("consent_required") is not True or gates.get("consent_collected") is not False:
        raise ProtocolError("consent is required but must not be collected in synthetic preflight")
    blockers = gates.get("blockers")
    required_blockers = {"owner_authorization_absent","no_real_enrolment","private_permissions_absent","custodians_unassigned","c9_not_passed"}
    if not isinstance(blockers,list) or set(blockers) != required_blockers:
        raise ProtocolError("honest C8 blocker set is incomplete")
    return {"apparatus_preflight":True,"c8_ready":False,"status":"NOT READY","blockers":sorted(blockers)}
