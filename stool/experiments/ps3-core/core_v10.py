"""PS3 minimum accountable universal core (universal contract file).

Only the minimum universal types PS-001 requires — and nothing domain-specific:
identity/version; human expression and interpreted purpose; assertion with
status; typed quantity with unit and provenance; relationship; assumption and
uncertainty; possibility and consequence holders; a decision/proposal/action
gate; and an append-only hash-chained event history.

Discipline enforced structurally:

- records are immutable once appended; the history is a hash chain and any
  byte-level edit breaks verification;
- every quantity is typed {value, unit, status, provenance}; a DERIVED quantity
  must name its formula identity and operand record identities; a MISSING
  quantity carries no value;
- statuses and record kinds are closed vocabularies;
- the decision gate is fail-closed: nothing is ACCEPTED without a recorded human
  judgment event, and nothing is ever RELEASED in this slice (release is outside
  the PS-001 boundary);
- the module contains no article-domain or engine-platform vocabulary, and the
  test suite proves that mechanically (domain-erasure scan).
"""

from __future__ import annotations

import hashlib
import json
from typing import Any

VALUE_STATUSES = {"OWNER_PROVIDED", "SOURCED", "DECLARED_BENCHMARK_ASSUMPTION",
                  "DERIVED", "MISSING"}
RECORD_KINDS = {"HUMAN_EXPRESSION", "INTERPRETED_PURPOSE", "ASSERTION",
                "QUANTITY", "RELATIONSHIP", "ASSUMPTION", "UNCERTAINTY",
                "POSSIBILITY", "CONSEQUENCE", "PROPOSAL", "HUMAN_JUDGMENT",
                "DECISION", "INFORMATION_REQUEST", "HOLD"}
PROPOSAL_STATES = {"PROPOSED", "ACCEPTED", "REJECTED", "UNRESOLVED"}
JUDGMENT_VERDICTS = {"ACCEPT", "CORRECT", "UNRESOLVED"}


class CoreError(ValueError):
    pass


def canonical(obj: Any) -> bytes:
    return json.dumps(obj, sort_keys=True, separators=(",", ":"),
                      ensure_ascii=False).encode("utf-8")


def digest(obj: Any) -> str:
    return hashlib.sha256(canonical(obj)).hexdigest().upper()


def validate_quantity(quantity: dict[str, Any], name: str = "quantity") -> None:
    for field in ("unit", "status", "provenance"):
        if field not in quantity:
            raise CoreError(f"{name} missing '{field}'")
    if quantity["status"] not in VALUE_STATUSES:
        raise CoreError(f"{name} has unknown status: {quantity['status']}")
    if quantity["status"] == "MISSING":
        if quantity.get("value") is not None:
            raise CoreError(f"{name} is MISSING but carries a value")
    else:
        if quantity.get("value") is None:
            raise CoreError(f"{name} has no value")
    if quantity["status"] == "DERIVED":
        if not quantity.get("formula_id") or not quantity.get("operand_ids"):
            raise CoreError(
                f"{name} is DERIVED without formula_id/operand_ids — an "
                f"unaccounted number")


def validate_record(record: dict[str, Any]) -> None:
    for field in ("record_id", "kind", "content"):
        if field not in record:
            raise CoreError(f"record missing '{field}'")
    if record["kind"] not in RECORD_KINDS:
        raise CoreError(f"unknown record kind: {record['kind']}")
    kind, content = record["kind"], record["content"]
    if kind == "QUANTITY":
        validate_quantity(content, record["record_id"])
    elif kind == "HUMAN_EXPRESSION":
        if not content.get("verbatim"):
            raise CoreError("expression without verbatim text")
    elif kind == "INTERPRETED_PURPOSE":
        if not content.get("interpretation") \
                or not content.get("expression_record_id"):
            raise CoreError("purpose must cite its expression record")
    elif kind == "HUMAN_JUDGMENT":
        if content.get("verdict") not in JUDGMENT_VERDICTS:
            raise CoreError("judgment with unknown verdict")
        if not content.get("target_record_id"):
            raise CoreError("judgment without a target record")
    elif kind == "PROPOSAL":
        if content.get("state") not in PROPOSAL_STATES:
            raise CoreError("proposal with unknown state")
    elif kind == "RELATIONSHIP":
        for field in ("from_record_id", "to_record_id", "relation"):
            if not content.get(field):
                raise CoreError("incomplete relationship")
    elif kind in ("POSSIBILITY", "CONSEQUENCE"):
        if not content.get("derived_from_record_ids"):
            raise CoreError(f"{kind} without derivation basis — an authored "
                            f"item")
    elif kind == "HOLD":
        if not content.get("reason"):
            raise CoreError("HOLD without a typed reason")
    elif kind == "INFORMATION_REQUEST":
        if not content.get("missing_value_name"):
            raise CoreError("information request without the missing name")


class EventLog:
    """Append-only, hash-chained record history."""

    def __init__(self) -> None:
        self._events: list[dict[str, Any]] = []

    def append(self, record: dict[str, Any]) -> dict[str, Any]:
        validate_record(record)
        if any(e["record"]["record_id"] == record["record_id"]
               for e in self._events):
            raise CoreError(f"duplicate record id: {record['record_id']}")
        previous = self._events[-1]["event_sha256"] if self._events else None
        event = {"sequence": len(self._events) + 1,
                 "previous_event_sha256": previous,
                 "record": record}
        event["event_sha256"] = digest(
            {k: v for k, v in event.items() if k != "event_sha256"})
        self._events.append(event)
        return event

    def events(self) -> list[dict[str, Any]]:
        return json.loads(json.dumps(self._events))  # defensive deep copy

    def verify_chain(self) -> None:
        previous = None
        for i, event in enumerate(self._events, start=1):
            if event["sequence"] != i:
                raise CoreError(f"sequence break at {i}")
            if event["previous_event_sha256"] != previous:
                raise CoreError(f"chain break at {i}")
            expected = digest({k: v for k, v in event.items()
                               if k != "event_sha256"})
            if event["event_sha256"] != expected:
                raise CoreError(f"tampered event at {i}")
            previous = event["event_sha256"]

    @staticmethod
    def verify_serialized(events: list[dict[str, Any]]) -> None:
        log = EventLog()
        log._events = events
        log.verify_chain()

    def find(self, record_id: str) -> dict[str, Any]:
        for event in self._events:
            if event["record"]["record_id"] == record_id:
                return event["record"]
        raise CoreError(f"record not found: {record_id}")

    def accept_proposal(self, proposal_id: str,
                        judgment_id: str) -> dict[str, Any]:
        """Fail-closed decision gate: acceptance requires a recorded human
        judgment targeting the proposal with verdict ACCEPT. Acceptance is a
        NEW record; the original proposal event is never edited."""
        proposal = self.find(proposal_id)
        if proposal["kind"] != "PROPOSAL":
            raise CoreError("acceptance target is not a proposal")
        judgment = self.find(judgment_id)
        if judgment["kind"] != "HUMAN_JUDGMENT" \
                or judgment["content"].get("target_record_id") != proposal_id \
                or judgment["content"].get("verdict") != "ACCEPT":
            raise CoreError(
                "no recorded ACCEPT human judgment targets this proposal — "
                "acceptance refused")
        accepted = {"record_id": proposal_id + "--accepted",
                    "kind": "PROPOSAL",
                    "content": {**proposal["content"], "state": "ACCEPTED",
                                "accepted_by_judgment": judgment_id,
                                "supersedes": proposal_id}}
        return self.append(accepted)

    def release(self, *_args: Any, **_kwargs: Any) -> None:
        raise CoreError(
            "RELEASE is outside the PS-001 boundary and is refused "
            "unconditionally in this slice")


def roundtrip(events: list[dict[str, Any]]) -> list[dict[str, Any]]:
    serialized = json.dumps(events, sort_keys=True)
    restored = json.loads(serialized)
    EventLog.verify_serialized(restored)
    return restored
