"""PS9 independent verifier v1.2 — SELF-CONTAINED (no production-engine
imports, and deliberately not layered on the v1.0/v1.1 verifiers whose
identity rule predates the floor/contact plane).

The identity universe is DERIVED from the frozen artifacts, not hardcoded:
component names + scenario ids + proposal ids from the definition and the
proposal state, plus the floor/contact plane only because the frozen PS1
contract's article_boundary.included declares it part of the article.

Findings raised:
- chain: sequence break, chain break, recomputed-hash mismatch (any direct
  edit), duplicate record ids;
- identity: a view/switch/decision naming anything outside the derived
  universe;
- staleness: recorded artifact hashes that no longer match disk;
- session: no declared session_kind from the closed vocabulary; unknown
  actions; release-like actions; invalid timeline marks; (optionally) a
  ledger that claims a real session without every material interaction
  class;
- decision requests: missing/incorrect baseline OR proposal definition
  hashes (the proposal hash must equal the bytes the PS7 state records);
- resolution: ACCEPTED/REJECTED without a recorded judgment of the right
  verdict/intent targeting the request; machine-like actor; missing
  identity-honesty note; judgments that do not bind both definition hashes.
"""

from __future__ import annotations

import hashlib
import json
import math
from pathlib import Path
from typing import Any

CONTRACT_REL = "ps1-contract/PS001-PROOF-CONTRACT-v1.1.json"
DEFINITION_REL = "ps2-article/PS2-ARTICLE-DEFINITION-v1.3.json"
MASS_REL = "ps4-math/run-v1.3/MASS-PROPERTIES-v1.3.json"
STABILITY_REL = "ps5-physics/run-v1.3/STABILITY-STATE-v1.3.json"
PROPOSAL_STATE_REL = "ps7-proposal/run-v1.3/PROPOSAL-STATE-v1.3.json"
PROPOSAL_DIR = "ps7-proposal/run-v1.3"

MACHINE_ACTOR_TOKENS = {"", "machine", "auto", "automation", "system",
                        "agent", "bot"}
IDENTITY_BASIS_FRAGMENT = "owner-declared local identity"
SESSION_KINDS = {"OWNER_SESSION", "MACHINE_QUALIFICATION"}
REQUIRED_ACTIONS = {"VIEW_SUBJECT", "PLAY", "PAUSE", "FULL_LOAD_REACHED",
                    "REPLAY_RESET", "SWITCH_VIEW", "EXPLANATION_OPENED",
                    "DECISION_REQUEST"}
KNOWN_ACTIONS = REQUIRED_ACTIONS | {"SCRUB"}
FLOOR_SUBJECT = "floor_contact_plane"


def _sha_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def _digest(obj: Any) -> str:
    return hashlib.sha256(
        json.dumps(obj, sort_keys=True, separators=(",", ":"),
                   ensure_ascii=False).encode("utf-8")).hexdigest().upper()


def verify_ledger(ledger_path: Path, experiments_root: Path,
                  require_full_session: bool = False) -> list[str]:
    diffs: list[str] = []
    root = Path(experiments_root)
    try:
        events = json.loads(Path(ledger_path).read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        return [f"ledger unreadable: {exc!r}"]

    # ---- independent chain walk ----
    previous = None
    seen_ids: set[str] = set()
    for index, event in enumerate(events, start=1):
        if event.get("sequence") != index:
            diffs.append(f"sequence break at {index}")
        if event.get("previous_event_sha256") != previous:
            diffs.append(f"chain break at {index}")
        expected = _digest({k: v for k, v in event.items()
                            if k != "event_sha256"})
        if event.get("event_sha256") != expected:
            diffs.append(f"tampered event at {index} (direct edit)")
        previous = event.get("event_sha256")
        rid = event.get("record", {}).get("record_id")
        if rid in seen_ids:
            diffs.append(f"duplicate record id: {rid}")
        seen_ids.add(rid)

    # ---- identity universe DERIVED from the frozen artifacts ----
    try:
        contract = json.loads(
            (root / CONTRACT_REL).read_text(encoding="utf-8"))
        definition = json.loads(
            (root / DEFINITION_REL).read_text(encoding="utf-8"))
        proposal_state = json.loads(
            (root / PROPOSAL_STATE_REL).read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError, KeyError) as exc:
        return diffs + [f"frozen evidence unreadable: {exc!r}"]

    components = set(definition["components"])
    scenarios = {s["scenario_id"] for s in definition["scenarios"]}
    proposals = {p["proposal_id"] for p in proposal_state["proposals"]}
    included = " ".join(
        contract.get("article_boundary", {}).get("included", [])).lower()
    identities = components | scenarios | proposals
    if "contact plane" in included or "floor" in included:
        identities.add(FLOOR_SUBJECT)
    views = {"BASELINE"} | proposals

    baseline_sha = _sha_file(root / DEFINITION_REL)
    proposal_definition_sha: dict[str, str] = {}
    for proposal in proposal_state["proposals"]:
        recorded = proposal["proposal_definition_sha256"]
        actual = _sha_file(root / PROPOSAL_DIR
                           / proposal["proposal_definition"])
        if recorded != actual:
            diffs.append(
                f"the PS7 state's recorded hash for "
                f"{proposal['proposal_id']} no longer matches its "
                f"definition bytes")
        proposal_definition_sha[proposal["proposal_id"]] = actual

    records = {e["record"]["record_id"]: e["record"] for e in events
               if isinstance(e.get("record"), dict)}
    present_actions: set[str] = set()
    session_starts = 0

    for event in events:
        record = event.get("record", {})
        kind = record.get("kind")
        content = record.get("content", {})
        rid = record.get("record_id", "?")

        if kind == "ASSERTION":
            action = content.get("action")
            if action:
                present_actions.add(action)
                if action not in KNOWN_ACTIONS:
                    if "RELEASE" in str(action).upper():
                        diffs.append(
                            f"release-like action in {rid} — RELEASE is "
                            f"outside the PS-001 boundary")
                    else:
                        diffs.append(f"unknown session action in {rid}: "
                                     f"'{action}'")
            if action == "VIEW_SUBJECT" \
                    and content.get("subject_id") not in identities:
                diffs.append(f"wrong-part identity in {rid}: "
                             f"{content.get('subject_id')}")
            if action == "SWITCH_VIEW" and content.get("view") not in views:
                diffs.append(f"unknown view in {rid}")
            if action == "EXPLANATION_OPENED" \
                    and content.get("scenario_id") not in scenarios:
                diffs.append(f"explanation event {rid} names an unknown "
                             f"scenario")
            if action == "DECISION_REQUEST":
                if content.get("proposal_id") not in proposals:
                    diffs.append(f"decision request {rid} names an unknown "
                                 f"proposal")
                if content.get("intent") not in ("ACCEPTANCE_REQUEST",
                                                 "REJECTION_REQUEST"):
                    diffs.append(f"decision request {rid} carries an "
                                 f"unknown intent")
            if action in ("PLAY", "PAUSE", "REPLAY_RESET",
                          "FULL_LOAD_REACHED", "SCRUB"):
                t = content.get("t")
                if not (isinstance(t, (int, float)) and math.isfinite(t)
                        and 0.0 <= float(t) <= 1.0):
                    diffs.append(f"invalid timeline mark in {rid}")
            if "session_kind" in content or "captured_from" in content:
                session_starts += 1
                if content.get("session_kind") not in SESSION_KINDS:
                    diffs.append(
                        f"session record {rid} carries no declared "
                        f"session_kind from {sorted(SESSION_KINDS)}")
                for key, rel in (("stability_sha256", STABILITY_REL),
                                 ("proposal_state_sha256",
                                  PROPOSAL_STATE_REL),
                                 ("mass_properties_sha256", MASS_REL),
                                 ("contract_sha256", CONTRACT_REL)):
                    if key in content \
                            and content[key] != _sha_file(root / rel):
                        diffs.append(f"stale session binding in {rid}: "
                                     f"{key} drifted")

        elif kind == "PROPOSAL":
            state = content.get("state")
            proposal_id = content.get("frozen_proposal_id")
            if proposal_id is not None and proposal_id not in proposals:
                diffs.append(f"request {rid} names an unknown proposal")
            if "proposal_state_sha256" in content \
                    and content["proposal_state_sha256"] \
                    != _sha_file(root / PROPOSAL_STATE_REL):
                diffs.append(f"stale calculation retained in {rid}: the "
                             f"proposal-state bytes drifted")
            if state == "PROPOSED":
                if content.get("baseline_definition_sha256") \
                        != baseline_sha:
                    diffs.append(f"request {rid} does not bind the "
                                 f"baseline definition bytes")
                expected = proposal_definition_sha.get(proposal_id or "")
                if content.get("proposal_definition_sha256") != expected:
                    diffs.append(
                        f"request {rid} does not bind the exact proposal "
                        f"definition bytes for '{proposal_id}'")
            elif state in ("ACCEPTED", "REJECTED"):
                key = ("accepted_by_judgment" if state == "ACCEPTED"
                       else "rejected_by_judgment")
                judgment = records.get(content.get(key) or "")
                original = content.get("supersedes")
                verdict_ok = (
                    judgment
                    and judgment.get("kind") == "HUMAN_JUDGMENT"
                    and judgment["content"].get("target_record_id")
                    == original
                    and ((state == "ACCEPTED"
                          and judgment["content"].get("verdict") == "ACCEPT")
                         or (state == "REJECTED"
                             and judgment["content"].get("verdict")
                             == "CORRECT"
                             and judgment["content"].get("intent")
                             == "REJECT_PROPOSAL")))
                if not verdict_ok:
                    diffs.append(
                        f"{state} without a recorded matching human "
                        f"judgment targeting the request: {rid}")
                elif (str(judgment["content"].get("actor", ""))
                      .strip().lower()) in MACHINE_ACTOR_TOKENS:
                    diffs.append(f"{state} by a machine-like actor: {rid}")

        elif kind == "HUMAN_JUDGMENT":
            if content.get("target_record_id") not in records:
                diffs.append(f"judgment {rid} targets a missing record")
            resolving = (content.get("verdict") == "ACCEPT"
                         or content.get("intent") == "REJECT_PROPOSAL")
            if resolving:
                if IDENTITY_BASIS_FRAGMENT not in str(
                        content.get("actor_identity_basis", "")):
                    diffs.append(
                        f"resolving judgment {rid} lacks the identity-"
                        f"honesty note (identity is owner-declared)")
                target = records.get(content.get("target_record_id", ""))
                if target:
                    for bound, source in (
                            ("bound_proposal_state_sha256",
                             "proposal_state_sha256"),
                            ("bound_baseline_definition_sha256",
                             "baseline_definition_sha256"),
                            ("bound_proposal_definition_sha256",
                             "proposal_definition_sha256"),
                            ("bound_frozen_proposal_id",
                             "frozen_proposal_id")):
                        if content.get(bound) \
                                != target["content"].get(source):
                            diffs.append(
                                f"resolving judgment {rid} does not bind "
                                f"the request's {source}")

    if require_full_session:
        if session_starts == 0:
            diffs.append("no session-start record present")
        missing = REQUIRED_ACTIONS - present_actions
        if missing:
            diffs.append(
                f"incomplete real session: missing interaction classes "
                f"{sorted(missing)}")
    return diffs
