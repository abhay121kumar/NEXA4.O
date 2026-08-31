"""PS9 accountable interaction ledger (production side).

Lifts direct interaction into the PS3 hash-chained, append-only history:
every session act (session start, subject view, timeline scrub, view switch,
acceptance request) becomes an immutable typed event, bound to the exact
frozen evidence (PS8 manifest pin, freeze aggregate, artifact hashes).

Discipline per the frozen contract attacks:

- A-PS9-01 direct edit bypasses history: the ledger is a PS3 hash chain —
  any byte edit breaks verification;
- A-PS9-02 interaction becomes accepted without human judgment: acceptance
  runs ONLY through the PS3 fail-closed gate (a recorded HUMAN_JUDGMENT
  with verdict ACCEPT targeting the request); `owner_accept` additionally
  refuses machine actors and empty statements, and the machine process
  never calls it autonomously;
- A-PS9-03 wrong-part identity: a view/accept may reference only the
  stable identities of the frozen package (component names, scenario ids,
  proposal ids); anything else is refused;
- A-PS9-04 stale calculation retained: session starts and acceptance
  requests record the exact artifact hashes they were made against; the
  verifier re-hashes the frozen files and flags any drift;
- A-PS9-05 unauthorized release: release() delegates to the PS3 core and
  is refused unconditionally in this slice.
"""

from __future__ import annotations

import hashlib
import importlib.util
import json
import math
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

HERE = Path(__file__).resolve().parent


def _load(name: str, folder: Path):
    spec = importlib.util.spec_from_file_location(name, folder / f"{name}.py")
    mod = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    spec.loader.exec_module(mod)
    return mod


CORE = _load("core_v10", HERE.parent / "ps3-core")

MANIFEST_REL = "ps8-experience/PS8-INPUT-MANIFEST-v1.2.json"
PIN_REL = "ps8-experience/PS8-MANIFEST-PIN-v1.1.json"
PS8_FREEZE_REL = "ps8-experience/PS8-CONTROLS-FREEZE-v1.0.json"
DEFINITION_REL = "ps2-article/PS2-ARTICLE-DEFINITION-v1.3.json"
PROPOSAL_STATE_REL = "ps7-proposal/run-v1.3/PROPOSAL-STATE-v1.3.json"

MACHINE_ACTOR_TOKENS = {"", "machine", "auto", "automation", "system",
                        "agent", "bot"}


class InteractionError(ValueError):
    pass


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


class InteractionLedger:
    """Persistent, hash-chained interaction history over the PS3 core."""

    def __init__(self, ledger_path: Path, experiments_root: Path) -> None:
        self.path = Path(ledger_path)
        self.root = Path(experiments_root)
        self.log = CORE.EventLog()
        if self.path.exists():
            events = json.loads(self.path.read_text(encoding="utf-8"))
            CORE.EventLog.verify_serialized(events)  # A-PS9-01
            self.log._events = events
        self._identities = self._load_identities()

    # ---- frozen identity universe (A-PS9-03) ----
    def _load_identities(self) -> dict[str, set[str]]:
        pin = json.loads((self.root / PIN_REL).read_text(encoding="utf-8"))
        manifest_path = self.root / MANIFEST_REL
        actual = sha256_file(manifest_path)
        if actual != pin["manifest_sha256"]:
            raise InteractionError(
                "stale evidence: the manifest bytes do not match the pin — "
                "no interaction may be recorded against unverified evidence")
        definition = json.loads(
            (self.root / DEFINITION_REL).read_text(encoding="utf-8"))
        proposal_state = json.loads(
            (self.root / PROPOSAL_STATE_REL).read_text(encoding="utf-8"))
        return {
            "components": set(definition["components"].keys()),
            "scenarios": {s["scenario_id"]
                          for s in definition["scenarios"]},
            "proposals": {p["proposal_id"]
                          for p in proposal_state["proposals"]},
            "views": {"BASELINE"} | {p["proposal_id"]
                                     for p in proposal_state["proposals"]},
        }

    def _save(self) -> None:
        self.path.parent.mkdir(parents=True, exist_ok=True)
        self.path.write_text(json.dumps(self.log.events(), indent=1),
                             encoding="utf-8")

    def _next_id(self, stem: str) -> str:
        return f"{stem}-{len(self.log.events()) + 1:04d}"

    def _append(self, record: dict[str, Any]) -> dict[str, Any]:
        event = self.log.append(record)
        self._save()
        return event

    # ---- session acts ----
    def start_session(self) -> dict[str, Any]:
        """Binds the session to the exact frozen evidence (A-PS9-04)."""
        freeze_path = self.root / PS8_FREEZE_REL
        freeze = json.loads(freeze_path.read_text(encoding="utf-8"))
        return self._append({
            "record_id": self._next_id("session-start"),
            "kind": "ASSERTION",
            "content": {
                "statement": "interaction session opened against the "
                             "verified PS8 evidence",
                "utc": datetime.now(timezone.utc).isoformat(),
                "ps8_freeze_aggregate": freeze["aggregate_sha256"],
                "ps8_freeze_sha256": sha256_file(freeze_path),
                "manifest_sha256": sha256_file(self.root / MANIFEST_REL),
            }})

    def record_view(self, subject_id: str) -> dict[str, Any]:
        known = (self._identities["components"]
                 | self._identities["scenarios"]
                 | self._identities["proposals"])
        if subject_id not in known:
            raise InteractionError(
                f"wrong-part identity refused: '{subject_id}' is not a "
                f"stable identity of the frozen package")
        return self._append({
            "record_id": self._next_id("view"),
            "kind": "ASSERTION",
            "content": {"statement": "subject viewed",
                        "action": "VIEW_SUBJECT",
                        "subject_id": subject_id}})

    def record_scrub(self, t: float) -> dict[str, Any]:
        if not (isinstance(t, (int, float)) and math.isfinite(t)
                and 0.0 <= float(t) <= 1.0):
            raise InteractionError(
                f"scrub position must be a finite value in [0,1], got {t!r}")
        return self._append({
            "record_id": self._next_id("scrub"),
            "kind": "ASSERTION",
            "content": {"statement": "timeline scrubbed",
                        "action": "SCRUB", "t": float(t)}})

    def record_view_switch(self, view: str) -> dict[str, Any]:
        if view not in self._identities["views"]:
            raise InteractionError(
                f"wrong-part identity refused: unknown view '{view}'")
        return self._append({
            "record_id": self._next_id("switch"),
            "kind": "ASSERTION",
            "content": {"statement": "article view switched",
                        "action": "SWITCH_VIEW", "view": view}})

    # ---- the decision gate ----
    def create_acceptance_request(self, proposal_id: str) -> dict[str, Any]:
        """An in-ledger PROPOSAL referencing the frozen PS7 proposal by
        identity AND by exact bytes; state stays PROPOSED until a recorded
        human judgment (A-PS9-02, A-PS9-04)."""
        if proposal_id not in self._identities["proposals"]:
            raise InteractionError(
                f"wrong-part identity refused: unknown proposal "
                f"'{proposal_id}'")
        return self._append({
            "record_id": self._next_id("acceptance-request"),
            "kind": "PROPOSAL",
            "content": {
                "state": "PROPOSED",
                "frozen_proposal_id": proposal_id,
                "proposal_state_sha256":
                    sha256_file(self.root / PROPOSAL_STATE_REL),
                "definition_sha256":
                    sha256_file(self.root / DEFINITION_REL),
                "note": "acceptance requires a recorded human judgment; "
                        "nothing is accepted by interaction alone"}})

    def owner_accept(self, request_record_id: str, verbatim_statement: str,
                     actor: str) -> dict[str, Any]:
        """THE OWNER'S ACT. The machine process must never call this
        autonomously; it refuses machine-like actors and empty statements,
        and runs through the PS3 fail-closed gate."""
        if not verbatim_statement or not verbatim_statement.strip():
            raise InteractionError(
                "acceptance refused: no verbatim human statement")
        if not actor or actor.strip().lower() in MACHINE_ACTOR_TOKENS:
            raise InteractionError(
                f"acceptance refused: '{actor}' is not a human actor")
        request = self.log.find(request_record_id)
        if request["kind"] != "PROPOSAL":
            raise InteractionError("acceptance target is not a request")
        expression = self._append({
            "record_id": self._next_id("owner-expression"),
            "kind": "HUMAN_EXPRESSION",
            "content": {"verbatim": verbatim_statement, "actor": actor}})
        judgment = self._append({
            "record_id": self._next_id("owner-judgment"),
            "kind": "HUMAN_JUDGMENT",
            "content": {"verdict": "ACCEPT",
                        "target_record_id": request_record_id,
                        "expression_record_id":
                            expression["record"]["record_id"],
                        "actor": actor}})
        accepted = self.log.accept_proposal(
            request_record_id, judgment["record"]["record_id"])
        self._save()
        return accepted

    def release(self, *args: Any, **kwargs: Any) -> None:
        """A-PS9-05: refused unconditionally, via the core."""
        self.log.release(*args, **kwargs)
