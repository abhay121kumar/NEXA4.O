"""PS9 accountable interaction ledger v1.2 (supersedes v1.1).

Eighth-review corrections:

1. ATOMIC INGEST. v1.1 appended-and-saved each event while still validating
   later lines, so a refused session left its valid prefix persisted
   (reproduced: 2 events survived a refusal). v1.2 parses and validates the
   WHOLE session first, builds the complete candidate event batch in
   memory, verifies the resulting chain independently, and persists exactly
   once — or writes nothing at all. `ingest_session_log` also demands the
   EXACT required action classes, so a session-start-only log can no longer
   pass as a real session.

2. BOTH DEFINITION HASHES ON A DECISION REQUEST. v1.1 recorded only the
   baseline definition hash, which is misleading for a proposal decision.
   v1.2 records `baseline_definition_sha256` AND
   `proposal_definition_sha256`, resolves the named proposal to its exact
   proposal-definition bytes from the PS7 proposal state, and binds both
   into the eventual owner judgment.
"""

from __future__ import annotations

import importlib.util
import json
import math
from pathlib import Path
from typing import Any

HERE = Path(__file__).resolve().parent


def _load(name: str, folder: Path):
    spec = importlib.util.spec_from_file_location(name, folder / f"{name}.py")
    mod = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    spec.loader.exec_module(mod)
    return mod


V10 = _load("interaction_ledger_v10", HERE)
V11 = _load("interaction_ledger_v11", HERE)
CORE = V10.CORE
InteractionError = V10.InteractionError
sha256_file = V10.sha256_file
IDENTITY_BASIS = V11.IDENTITY_BASIS

# a real session must exercise every material interaction class
REQUIRED_ACTIONS = {"SESSION_START", "VIEW_SUBJECT", "PLAY", "PAUSE",
                    "FULL_LOAD_REACHED", "REPLAY_RESET", "SWITCH_VIEW",
                    "EXPLANATION_OPENED", "DECISION_REQUEST"}
KNOWN_ACTIONS = REQUIRED_ACTIONS | {"SCRUB"}
SESSION_KINDS = {"OWNER_SESSION", "MACHINE_QUALIFICATION"}


class InteractionLedger(V11.InteractionLedger):
    """v1.2: atomic batch ingest and dual definition-hash binding."""

    # ---- atomic persistence ----
    def _append_batch(self, records: list[dict[str, Any]]) -> int:
        """Validates and chains every record in memory, verifies the whole
        resulting chain, then writes ONCE. Any failure leaves the ledger
        byte-identical."""
        if not records:
            raise InteractionError("empty batch refused")
        existing = self.log.events()
        known_ids = {e["record"]["record_id"] for e in existing}
        candidate = list(existing)
        previous = (existing[-1]["event_sha256"] if existing else None)
        for record in records:
            CORE.validate_record(record)
            if record["record_id"] in known_ids:
                raise InteractionError(
                    f"duplicate record id in batch: {record['record_id']}")
            known_ids.add(record["record_id"])
            event = {"sequence": len(candidate) + 1,
                     "previous_event_sha256": previous,
                     "record": record}
            event["event_sha256"] = CORE.digest(
                {k: v for k, v in event.items() if k != "event_sha256"})
            candidate.append(event)
            previous = event["event_sha256"]
        # independent chain verification BEFORE anything is persisted
        CORE.EventLog.verify_serialized(candidate)
        self.log._events = candidate
        self._save()
        return len(records)

    def _batch_id(self, stem: str, offset: int) -> str:
        return f"{stem}-{len(self.log.events()) + offset + 1:04d}"

    # ---- real-session capture, atomically ----
    def ingest_session_log(self, session_log_path: Path,
                           require_full_session: bool = True) -> int:
        lines = [line for line in
                 Path(session_log_path).read_text(encoding="utf-8")
                 .splitlines() if line.strip()]
        if not lines:
            raise InteractionError("empty session log — nothing to ingest")
        try:
            parsed = [json.loads(line) for line in lines]
        except json.JSONDecodeError as exc:
            raise InteractionError(f"malformed session log: {exc!r}")
        if parsed[0].get("action") != "SESSION_START":
            raise InteractionError(
                "session log must begin with SESSION_START")
        kind = parsed[0].get("session_kind")
        if kind not in SESSION_KINDS:
            raise InteractionError(
                f"session_kind must be one of {sorted(SESSION_KINDS)}, "
                f"got {kind!r} — an unlabelled session is refused")
        present = {event.get("action") for event in parsed}
        unknown = present - KNOWN_ACTIONS
        if unknown:
            raise InteractionError(
                f"unknown session actions refused: {sorted(unknown)}")
        if require_full_session:
            missing = REQUIRED_ACTIONS - present
            if missing:
                raise InteractionError(
                    f"incomplete session: missing required interaction "
                    f"classes {sorted(missing)} — a session-start-only log "
                    f"is not a real session")

        records: list[dict[str, Any]] = []

        def next_id(stem: str) -> str:
            return self._batch_id(stem, len(records))

        for event in parsed:
            action = event.get("action")
            if action == "SESSION_START":
                for key, rel in (
                        ("stability_sha256",
                         "ps5-physics/run-v1.3/STABILITY-STATE-v1.3.json"),
                        ("proposal_state_sha256",
                         "ps7-proposal/run-v1.3/PROPOSAL-STATE-v1.3.json"),
                        ("mass_properties_sha256",
                         "ps4-math/run-v1.3/MASS-PROPERTIES-v1.3.json"),
                        ("contract_sha256",
                         "ps1-contract/PS001-PROOF-CONTRACT-v1.1.json")):
                    if event.get(key) != sha256_file(self.root / rel):
                        raise InteractionError(
                            f"stale session: recorded {key} does not match "
                            f"the frozen artifact")
                records.append({
                    "record_id": next_id("session-start"),
                    "kind": "ASSERTION",
                    "content": {
                        "statement": "application session opened against "
                                     "the verified PS8 evidence",
                        "session_kind": kind,
                        "utc": event.get("utc"),
                        "captured_from": "PS8-SESSION-EVENTS",
                        **{k: event[k] for k in
                           ("stability_sha256", "proposal_state_sha256",
                            "mass_properties_sha256", "contract_sha256")
                           if k in event}}})
            elif action == "VIEW_SUBJECT":
                subject = event.get("subject_id", "")
                known = (self._identities["components"]
                         | self._identities["scenarios"]
                         | self._identities["proposals"]
                         | {"floor_contact_plane"})
                if subject not in known:
                    raise InteractionError(
                        f"wrong-part identity refused: '{subject}'")
                records.append({
                    "record_id": next_id("view"),
                    "kind": "ASSERTION",
                    "content": {"statement": "subject viewed",
                                "action": "VIEW_SUBJECT",
                                "subject_id": subject,
                                "utc": event.get("utc")}})
            elif action == "SWITCH_VIEW":
                view = event.get("view", "")
                if view not in self._identities["views"]:
                    raise InteractionError(
                        f"wrong-part identity refused: unknown view "
                        f"'{view}'")
                records.append({
                    "record_id": next_id("switch"),
                    "kind": "ASSERTION",
                    "content": {"statement": "article view switched",
                                "action": "SWITCH_VIEW", "view": view,
                                "utc": event.get("utc")}})
            elif action in ("PLAY", "PAUSE", "REPLAY_RESET",
                            "FULL_LOAD_REACHED", "SCRUB"):
                try:
                    t = float(event.get("t", "nan"))
                except (TypeError, ValueError):
                    raise InteractionError("non-numeric timeline mark")
                if not (math.isfinite(t) and 0.0 <= t <= 1.0):
                    raise InteractionError(
                        f"invalid timeline mark in session log: {t!r}")
                records.append({
                    "record_id": next_id("timeline"),
                    "kind": "ASSERTION",
                    "content": {"statement": "timeline mark",
                                "action": action, "t": t,
                                "utc": event.get("utc")}})
            elif action == "EXPLANATION_OPENED":
                scenario = event.get("scenario_id", "")
                if scenario not in self._identities["scenarios"]:
                    raise InteractionError(
                        f"unknown scenario in explanation event: "
                        f"'{scenario}'")
                records.append({
                    "record_id": next_id("explanation"),
                    "kind": "ASSERTION",
                    "content": {"statement": "explanation opened",
                                "action": "EXPLANATION_OPENED",
                                "scenario_id": scenario,
                                "utc": event.get("utc")}})
            elif action == "DECISION_REQUEST":
                proposal = event.get("proposal_id", "")
                if proposal not in self._identities["proposals"]:
                    raise InteractionError(
                        f"unknown proposal in decision request: "
                        f"'{proposal}'")
                intent = event.get("intent", "")
                if intent not in ("ACCEPTANCE_REQUEST",
                                  "REJECTION_REQUEST"):
                    raise InteractionError(
                        f"unknown decision intent: '{intent}'")
                records.append({
                    "record_id": next_id("decision-intent"),
                    "kind": "ASSERTION",
                    "content": {"statement": "decision request expressed "
                                             "in the application",
                                "action": "DECISION_REQUEST",
                                "proposal_id": proposal,
                                "intent": intent,
                                "utc": event.get("utc")}})
            else:
                raise InteractionError(
                    f"unknown session action refused: '{action}'")
        return self._append_batch(records)

    # ---- decision request with BOTH definition hashes ----
    def _proposal_definition_sha(self, proposal_id: str) -> tuple[str, str]:
        state = json.loads(
            (self.root / V10.PROPOSAL_STATE_REL).read_text(
                encoding="utf-8"))
        for proposal in state["proposals"]:
            if proposal["proposal_id"] == proposal_id:
                name = proposal["proposal_definition"]
                recorded = proposal["proposal_definition_sha256"]
                actual = sha256_file(
                    self.root / "ps7-proposal" / "run-v1.3" / name)
                if actual != recorded:
                    raise InteractionError(
                        f"proposal definition bytes differ from the hash "
                        f"recorded in the proposal state ({proposal_id})")
                return name, actual
        raise InteractionError(f"unknown proposal '{proposal_id}'")

    def create_acceptance_request(self, proposal_id: str) -> dict[str, Any]:
        if proposal_id not in self._identities["proposals"]:
            raise InteractionError(
                f"wrong-part identity refused: unknown proposal "
                f"'{proposal_id}'")
        definition_name, definition_sha = \
            self._proposal_definition_sha(proposal_id)
        return self._append_batch([{
            "record_id": self._batch_id("acceptance-request", 0),
            "kind": "PROPOSAL",
            "content": {
                "state": "PROPOSED",
                "frozen_proposal_id": proposal_id,
                "proposal_state_sha256":
                    sha256_file(self.root / V10.PROPOSAL_STATE_REL),
                # BOTH hashes: the baseline the proposal departs from AND
                # the exact proposed article definition (eighth review)
                "baseline_definition_sha256":
                    sha256_file(self.root / V10.DEFINITION_REL),
                "proposal_definition": definition_name,
                "proposal_definition_sha256": definition_sha,
                "note": "acceptance requires a recorded human judgment; "
                        "nothing is accepted by interaction alone"}}]) \
            and self.log.events()[-1]

    # ---- resolution binds both hashes ----
    def owner_resolve(self, request_record_id: str, verdict: str,
                      verbatim_statement: str, actor: str) -> dict[str, Any]:
        if verdict not in ("ACCEPT", "REJECT"):
            raise InteractionError(
                f"resolution verdict must be ACCEPT or REJECT, got "
                f"'{verdict}'")
        if not verbatim_statement or not verbatim_statement.strip():
            raise InteractionError(
                "resolution refused: no verbatim human statement")
        if not actor or actor.strip().lower() in V10.MACHINE_ACTOR_TOKENS:
            raise InteractionError(
                f"resolution refused: '{actor}' is not a human actor")
        request = self.log.find(request_record_id)
        if request["kind"] != "PROPOSAL":
            raise InteractionError("resolution target is not a request")

        expression_id = self._batch_id("owner-expression", 0)
        judgment_id = self._batch_id("owner-judgment", 1)
        judgment_content = {
            "target_record_id": request_record_id,
            "expression_record_id": expression_id,
            "actor": actor,
            "actor_identity_basis": IDENTITY_BASIS,
            "bound_proposal_state_sha256":
                request["content"].get("proposal_state_sha256"),
            "bound_baseline_definition_sha256":
                request["content"].get("baseline_definition_sha256"),
            "bound_proposal_definition_sha256":
                request["content"].get("proposal_definition_sha256"),
            "bound_frozen_proposal_id":
                request["content"].get("frozen_proposal_id"),
        }
        records = [{
            "record_id": expression_id, "kind": "HUMAN_EXPRESSION",
            "content": {"verbatim": verbatim_statement, "actor": actor,
                        "actor_identity_basis": IDENTITY_BASIS}}]
        if verdict == "ACCEPT":
            judgment_content["verdict"] = "ACCEPT"
            records.append({"record_id": judgment_id,
                            "kind": "HUMAN_JUDGMENT",
                            "content": judgment_content})
            records.append({
                "record_id": request_record_id + "--accepted",
                "kind": "PROPOSAL",
                "content": {**request["content"], "state": "ACCEPTED",
                            "accepted_by_judgment": judgment_id,
                            "supersedes": request_record_id}})
        else:
            judgment_content["verdict"] = "CORRECT"
            judgment_content["intent"] = "REJECT_PROPOSAL"
            records.append({"record_id": judgment_id,
                            "kind": "HUMAN_JUDGMENT",
                            "content": judgment_content})
            records.append({
                "record_id": request_record_id + "--rejected",
                "kind": "PROPOSAL",
                "content": {**request["content"], "state": "REJECTED",
                            "rejected_by_judgment": judgment_id,
                            "supersedes": request_record_id}})
        self._append_batch(records)
        return self.log.events()[-1]
