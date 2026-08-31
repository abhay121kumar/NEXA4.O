"""PS9 independent verifier — shares no result-producing code with the
engine (its own canonical-JSON hashing and chain walk, its own identity and
binding checks).

Findings it must raise:
- any byte-level edit (recomputed event hash / sequence / chain break);
- an ACCEPTED proposal without a recorded ACCEPT human judgment targeting
  the original request (A-PS9-02), or with a machine-like actor;
- a view/switch/acceptance referencing an identity outside the frozen
  package (A-PS9-03);
- recorded artifact hashes that no longer match the frozen files on disk
  (A-PS9-04 stale calculation retained);
- any release-like event (A-PS9-05) — the kind vocabulary has no RELEASE,
  and an action field saying so is also a finding.
"""

from __future__ import annotations

import hashlib
import json
import math
from pathlib import Path
from typing import Any

MANIFEST_REL = "ps8-experience/PS8-INPUT-MANIFEST-v1.2.json"
PIN_REL = "ps8-experience/PS8-MANIFEST-PIN-v1.1.json"
PS8_FREEZE_REL = "ps8-experience/PS8-CONTROLS-FREEZE-v1.0.json"
DEFINITION_REL = "ps2-article/PS2-ARTICLE-DEFINITION-v1.3.json"
PROPOSAL_STATE_REL = "ps7-proposal/run-v1.3/PROPOSAL-STATE-v1.3.json"
MACHINE_ACTOR_TOKENS = {"", "machine", "auto", "automation", "system",
                        "agent", "bot"}


def _sha_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def _digest(obj: Any) -> str:
    return hashlib.sha256(
        json.dumps(obj, sort_keys=True, separators=(",", ":"),
                   ensure_ascii=False).encode("utf-8")).hexdigest().upper()


def verify_ledger(ledger_path: Path, experiments_root: Path) -> list[str]:
    diffs: list[str] = []
    root = Path(experiments_root)
    try:
        events = json.loads(Path(ledger_path).read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        return [f"ledger unreadable: {exc!r}"]

    # ---- independent chain walk (A-PS9-01) ----
    previous = None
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

    # ---- frozen identity universe ----
    try:
        definition = json.loads(
            (root / DEFINITION_REL).read_text(encoding="utf-8"))
        proposal_state = json.loads(
            (root / PROPOSAL_STATE_REL).read_text(encoding="utf-8"))
        pin = json.loads((root / PIN_REL).read_text(encoding="utf-8"))
        freeze = json.loads(
            (root / PS8_FREEZE_REL).read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError, KeyError) as exc:
        return diffs + [f"frozen evidence unreadable: {exc!r}"]
    identities = (set(definition["components"])
                  | {s["scenario_id"] for s in definition["scenarios"]}
                  | {p["proposal_id"] for p in proposal_state["proposals"]})
    views = {"BASELINE"} | {p["proposal_id"]
                            for p in proposal_state["proposals"]}
    if _sha_file(root / MANIFEST_REL) != pin.get("manifest_sha256"):
        diffs.append("manifest bytes no longer match the pin record")

    records = {e["record"]["record_id"]: e["record"] for e in events
               if isinstance(e.get("record"), dict)}

    for event in events:
        record = event.get("record", {})
        kind = record.get("kind")
        content = record.get("content", {})
        rid = record.get("record_id", "?")
        if kind == "ASSERTION":
            action = content.get("action")
            if action == "VIEW_SUBJECT" \
                    and content.get("subject_id") not in identities:
                diffs.append(f"wrong-part identity in {rid}: "
                             f"{content.get('subject_id')}")
            if action == "SWITCH_VIEW" \
                    and content.get("view") not in views:
                diffs.append(f"unknown view in {rid}")
            if action == "SCRUB":
                t = content.get("t")
                if not (isinstance(t, (int, float)) and math.isfinite(t)
                        and 0.0 <= float(t) <= 1.0):
                    diffs.append(f"invalid scrub value in {rid}")
            if isinstance(action, str) and "RELEASE" in action.upper():
                diffs.append(f"release-like action in {rid} — RELEASE is "
                             f"outside the PS-001 boundary")
            if "ps8_freeze_aggregate" in content:
                if content["ps8_freeze_aggregate"] \
                        != freeze.get("aggregate_sha256"):
                    diffs.append(f"stale session binding in {rid}: PS8 "
                                 f"freeze aggregate drifted")
                if content.get("manifest_sha256") \
                        != _sha_file(root / MANIFEST_REL):
                    diffs.append(f"stale session binding in {rid}: "
                                 f"manifest hash drifted")
        elif kind == "PROPOSAL":
            state = content.get("state")
            if content.get("frozen_proposal_id") is not None \
                    and content["frozen_proposal_id"] not in identities:
                diffs.append(f"acceptance request {rid} names an unknown "
                             f"proposal")
            if "proposal_state_sha256" in content \
                    and content["proposal_state_sha256"] \
                    != _sha_file(root / PROPOSAL_STATE_REL):
                diffs.append(f"stale calculation retained in {rid}: the "
                             f"proposal-state bytes drifted since the "
                             f"request")
            if state == "ACCEPTED":
                judgment_id = content.get("accepted_by_judgment")
                judgment = records.get(judgment_id or "")
                original = content.get("supersedes")
                if (not judgment
                        or judgment.get("kind") != "HUMAN_JUDGMENT"
                        or judgment["content"].get("verdict") != "ACCEPT"
                        or judgment["content"].get("target_record_id")
                        != original):
                    diffs.append(
                        f"ACCEPTED without a recorded ACCEPT human "
                        f"judgment targeting the request: {rid}")
                elif (str(judgment["content"].get("actor", ""))
                      .strip().lower()) in MACHINE_ACTOR_TOKENS:
                    diffs.append(
                        f"ACCEPTED by a machine-like actor: {rid}")
        elif kind == "HUMAN_JUDGMENT":
            if content.get("verdict") == "ACCEPT" \
                    and content.get("target_record_id") not in records:
                diffs.append(f"judgment {rid} targets a missing record")
    return diffs
