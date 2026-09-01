"""PS9 accountable interaction ledger v1.1 (supersedes v1.0).

Seventh-review corrections:

1. REAL SESSION CAPTURE: `ingest_session_log` lifts the Unreal application's
   material-event log (Saved/PS8-SESSION-EVENTS.jsonl — session start,
   subject selections, play/pause/replay marks, view switches, explanation
   opens, decision-request intents) into the hash-chained ledger, validating
   every event against the frozen identities and re-verifying every recorded
   artifact hash against disk. The chain is now:
     Unreal input -> validated interaction event -> hash-chained ledger.
   Orbit motion is deliberately not material and is never recorded.

2. EXPLICIT REJECTION PATH + IDENTITY HONESTY: `owner_resolve` records
   ACCEPT or REJECT. Both bind the owner's verbatim words, the exact request,
   the exact proposal-state and definition hashes from the request, and an
   explicit honesty note: local identity is OWNER-DECLARED — no stronger
   authentication exists in this slice, so the gate proves a recorded,
   attributable act, not cryptographic identity. REJECT is recorded through
   the frozen PS3 vocabulary as HUMAN_JUDGMENT{verdict: CORRECT,
   intent: REJECT_PROPOSAL} plus a REJECTED proposal record superseding the
   request (the core's closed verdict set has no REJECT word; the intent
   field disambiguates and the verifier enforces the full trace).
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
InteractionError = V10.InteractionError
sha256_file = V10.sha256_file

IDENTITY_BASIS = ("owner-declared local identity; no stronger "
                  "authentication exists in this slice")


class InteractionLedger(V10.InteractionLedger):
    """v1.1: session ingest + resolve (accept/reject) with identity honesty."""

    # ---- real-session capture ----
    def ingest_session_log(self, session_log_path: Path) -> int:
        """Lifts the application's material-event log into the ledger.
        Every event is validated (identity, hash bindings, value ranges);
        an invalid line refuses the whole ingest (fail closed)."""
        lines = [line for line in
                 Path(session_log_path).read_text(encoding="utf-8")
                 .splitlines() if line.strip()]
        if not lines:
            raise InteractionError("empty session log — nothing to ingest")
        parsed = [json.loads(line) for line in lines]
        if parsed[0].get("action") != "SESSION_START":
            raise InteractionError(
                "session log must begin with SESSION_START")
        ingested = 0
        for event in parsed:
            action = event.get("action")
            if action == "SESSION_START":
                # the app recorded the hashes it ran against; they must
                # still match the frozen files (stale sessions refused)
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
                self._append({
                    "record_id": self._next_id("session-start"),
                    "kind": "ASSERTION",
                    "content": {
                        "statement": "application session opened against "
                                     "the verified PS8 evidence",
                        "utc": event.get("utc"),
                        "captured_from": "PS8-SESSION-EVENTS",
                        **{k: event[k] for k in
                           ("stability_sha256", "proposal_state_sha256",
                            "mass_properties_sha256", "contract_sha256")
                           if k in event}}})
            elif action == "VIEW_SUBJECT":
                self.record_view(event.get("subject_id", ""))
            elif action == "SWITCH_VIEW":
                self.record_view_switch(event.get("view", ""))
            elif action in ("PLAY", "PAUSE", "REPLAY_RESET",
                            "FULL_LOAD_REACHED"):
                t = float(event.get("t", "nan"))
                if not (math.isfinite(t) and 0.0 <= t <= 1.0):
                    raise InteractionError(
                        f"invalid timeline mark in session log: {t!r}")
                self._append({
                    "record_id": self._next_id("timeline"),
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
                self._append({
                    "record_id": self._next_id("explanation"),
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
                self._append({
                    "record_id": self._next_id("decision-intent"),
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
            ingested += 1
        return ingested

    # ---- the decision gate, both verdicts, with identity honesty ----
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

        expression = self._append({
            "record_id": self._next_id("owner-expression"),
            "kind": "HUMAN_EXPRESSION",
            "content": {"verbatim": verbatim_statement, "actor": actor,
                        "actor_identity_basis": IDENTITY_BASIS}})
        judgment_content = {
            "target_record_id": request_record_id,
            "expression_record_id": expression["record"]["record_id"],
            "actor": actor,
            "actor_identity_basis": IDENTITY_BASIS,
            # bind the exact evidence the request was made against
            "bound_proposal_state_sha256":
                request["content"].get("proposal_state_sha256"),
            "bound_definition_sha256":
                request["content"].get("definition_sha256"),
            "bound_frozen_proposal_id":
                request["content"].get("frozen_proposal_id"),
        }
        if verdict == "ACCEPT":
            judgment_content["verdict"] = "ACCEPT"
            judgment = self._append({
                "record_id": self._next_id("owner-judgment"),
                "kind": "HUMAN_JUDGMENT", "content": judgment_content})
            accepted = self.log.accept_proposal(
                request_record_id, judgment["record"]["record_id"])
            self._save()
            return accepted
        # REJECT: core vocabulary carries it as CORRECT + explicit intent
        judgment_content["verdict"] = "CORRECT"
        judgment_content["intent"] = "REJECT_PROPOSAL"
        judgment = self._append({
            "record_id": self._next_id("owner-judgment"),
            "kind": "HUMAN_JUDGMENT", "content": judgment_content})
        rejected = self._append({
            "record_id": request_record_id + "--rejected",
            "kind": "PROPOSAL",
            "content": {**request["content"], "state": "REJECTED",
                        "rejected_by_judgment":
                            judgment["record"]["record_id"],
                        "supersedes": request_record_id}})
        return rejected

    def owner_accept(self, request_record_id: str, verbatim_statement: str,
                     actor: str) -> dict[str, Any]:
        return self.owner_resolve(request_record_id, "ACCEPT",
                                  verbatim_statement, actor)
