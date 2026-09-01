"""PS9 independent verifier v1.1 — composes the v1.0 verification (chain
walk, identity, stale hashes, acceptance gate, release refusal) and adds the
seventh-review rules:

- a REJECTED proposal must trace to a recorded HUMAN_JUDGMENT with verdict
  CORRECT and explicit intent REJECT_PROPOSAL, targeting the original
  request, by a non-machine actor;
- every resolving judgment (ACCEPT or REJECT_PROPOSAL intent) must carry
  the identity-honesty note (owner-declared local identity) and the bound
  evidence hashes copied from the request;
- ingested session events must carry known actions only; EXPLANATION_OPENED
  must name a frozen scenario; DECISION_REQUEST must name a frozen proposal
  and a known intent.
"""

from __future__ import annotations

import importlib.util
import json
from pathlib import Path
from typing import Any

HERE = Path(__file__).resolve().parent


def _load(name: str, folder: Path):
    spec = importlib.util.spec_from_file_location(name, folder / f"{name}.py")
    mod = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    spec.loader.exec_module(mod)
    return mod


V10 = _load("verify_interaction_v10", HERE)
_digest = V10._digest  # test helpers reuse the canonical digest

KNOWN_ACTIONS = {"VIEW_SUBJECT", "SWITCH_VIEW", "SCRUB", "PLAY", "PAUSE",
                 "REPLAY_RESET", "FULL_LOAD_REACHED", "EXPLANATION_OPENED",
                 "DECISION_REQUEST"}
IDENTITY_BASIS_FRAGMENT = "owner-declared local identity"


def verify_ledger(ledger_path: Path, experiments_root: Path) -> list[str]:
    diffs = V10.verify_ledger(ledger_path, experiments_root)
    root = Path(experiments_root)
    try:
        events = json.loads(Path(ledger_path).read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError):
        return diffs

    try:
        definition = json.loads(
            (root / V10.DEFINITION_REL).read_text(encoding="utf-8"))
        proposal_state = json.loads(
            (root / V10.PROPOSAL_STATE_REL).read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError):
        return diffs
    scenarios = {s["scenario_id"] for s in definition["scenarios"]}
    proposals = {p["proposal_id"] for p in proposal_state["proposals"]}

    records = {e["record"]["record_id"]: e["record"] for e in events
               if isinstance(e.get("record"), dict)}

    for event in events:
        record = event.get("record", {})
        kind = record.get("kind")
        content = record.get("content", {})
        rid = record.get("record_id", "?")
        if kind == "ASSERTION":
            action = content.get("action")
            if action is not None and action not in KNOWN_ACTIONS:
                # v1.0 already flags release-like actions; anything else
                # unknown is refused here
                if "RELEASE" not in str(action).upper():
                    diffs.append(f"unknown session action in {rid}: "
                                 f"'{action}'")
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
        elif kind == "PROPOSAL" and content.get("state") == "REJECTED":
            judgment_id = content.get("rejected_by_judgment")
            judgment = records.get(judgment_id or "")
            original = content.get("supersedes")
            if (not judgment
                    or judgment.get("kind") != "HUMAN_JUDGMENT"
                    or judgment["content"].get("verdict") != "CORRECT"
                    or judgment["content"].get("intent")
                    != "REJECT_PROPOSAL"
                    or judgment["content"].get("target_record_id")
                    != original):
                diffs.append(
                    f"REJECTED without a recorded REJECT_PROPOSAL human "
                    f"judgment targeting the request: {rid}")
            elif (str(judgment["content"].get("actor", "")).strip().lower()
                  in V10.MACHINE_ACTOR_TOKENS):
                diffs.append(f"REJECTED by a machine-like actor: {rid}")
        elif kind == "HUMAN_JUDGMENT":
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
                            ("bound_definition_sha256",
                             "definition_sha256"),
                            ("bound_frozen_proposal_id",
                             "frozen_proposal_id")):
                        if content.get(bound) \
                                != target["content"].get(source):
                            diffs.append(
                                f"resolving judgment {rid} does not bind "
                                f"the request's exact evidence ({bound})")
    return diffs
