"""Stage 15 responsibility / authority engine v1.0 (universal contract file).

Corrected replacement for the invalidated sweep's Stage-15 path, per
AUTONOMOUS-SWEEP-INDEPENDENT-AUDIT-2026-08-23 checkpoint 8: the sweep accepted an
authority row containing only ``holder`` and ``consulted: true`` — no scope,
basis, valid time, delegation, qualification or boundary — and inferred a
rights-holder role from a manufacturer identity statement.

Corrections implemented structurally:

- an authority record is accepted only with ALL of: holder, role, status, scope
  (non-empty, no wildcard), basis (closed provenance vocabulary, machine-verified),
  valid_from/valid_to (explicit; open-ended must be declared, never implied by a
  missing field), delegation, qualification and boundary;
- authority is never inferred: an identity statement registers an entity as
  ``IDENTIFIED_NOT_ESTABLISHED`` (with the identity atoms verified) and such an
  entry carries NO scope of granted action; an entity the admitted evidence lacks
  is ``ABSENT_FROM_ADMITTED_EVIDENCE`` (verified against the closed-role atom);
- expertise, signatures, authorship, user requests and system confidence are not
  provenance types (closed vocabulary refuses them);
- the analysis system itself must hold ``external_action_permitted: false``; any
  record granting it an external action class is a refusal;
- per possibility, required action classes are computed from frozen kind mappings;
  a class covered by a GRANTED record within its valid window yields
  ``AUTHORITY_PRESENT_NO_DECISION_RECORDED`` unless a decision record exists; a
  class needing a counterpart that is not established yields
  ``COUNTERPART_AUTHORITY_NOT_ESTABLISHED``; an uncovered class yields
  ``AUTHORITY_ABSENT_HOLD`` — visible holds, never erasure of possibilities.
"""

from __future__ import annotations

import hashlib
import json
from pathlib import Path
from typing import Any

STATUSES = {"GRANTED", "IDENTIFIED_NOT_ESTABLISHED",
            "ABSENT_FROM_ADMITTED_EVIDENCE"}
BASIS_TYPES = {"governance_document", "promoted_assertion_atoms",
               "closed_role_absence"}


class AuthorityError(ValueError):
    pass


def sha256_file(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def load_json(path: Path) -> dict[str, Any]:
    value = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(value, dict):
        raise AuthorityError(f"expected object: {path}")
    return value


def _atom(assertion: dict[str, Any], role: str) -> str:
    predicate = assertion.get("typed_predicate", {})
    pool = ([predicate.get("operator", {})] + predicate.get("arguments", [])
            + predicate.get("qualifiers", []))
    for item in pool:
        if item.get("role") == role:
            return str(item["value"])
    raise AuthorityError(f"identity atom missing: {role}")


REQUIRED_FIELDS = ("authority_id", "holder", "role", "status", "scope", "basis",
                   "valid_from", "valid_to", "delegation", "qualification",
                   "boundary")


def validate_record(record: dict[str, Any],
                    reality: dict[str, dict[str, Any]], root: Path) -> None:
    for field in REQUIRED_FIELDS:
        if field not in record:
            raise AuthorityError(
                f"authority record missing '{field}': "
                f"{record.get('authority_id', record.get('holder'))}")
    if record["status"] not in STATUSES:
        raise AuthorityError(f"unknown authority status: {record['status']}")
    scope = record["scope"]
    if record["status"] == "GRANTED":
        if not scope or "*" in scope or "ALL" in scope:
            raise AuthorityError(
                f"granted scope must be a non-empty explicit list without "
                f"wildcards: {record['authority_id']}")
        if record["valid_from"] in (None, "", "UNSTATED"):
            raise AuthorityError(f"granted record without valid_from: "
                                 f"{record['authority_id']}")
        if record["valid_to"] in (None, "", "UNSTATED"):
            raise AuthorityError(
                f"granted record must state valid_to explicitly (a date or the "
                f"declared open-ended marker): {record['authority_id']}")
    else:
        if scope:
            raise AuthorityError(
                f"a non-established entry may not carry granted scope: "
                f"{record['authority_id']}")
    basis = record["basis"]
    btype = basis.get("type")
    if btype not in BASIS_TYPES:
        raise AuthorityError(
            f"basis type '{btype}' is not authority provenance (expertise, "
            f"signatures, authorship, requests and confidence are refused): "
            f"{record['authority_id']}")
    if btype == "governance_document":
        for doc in basis["documents"]:
            path = root / doc["path"]
            if not path.is_file():
                raise AuthorityError(f"basis document missing: {doc['path']}")
            if sha256_file(path) != doc["sha256"]:
                raise AuthorityError(f"basis document hash mismatch: {doc['path']}")
    elif btype == "promoted_assertion_atoms":
        for ref in basis["atoms"]:
            assertion = reality.get(ref["assertion_id"])
            if assertion is None:
                raise AuthorityError(
                    f"basis assertion missing: {ref['assertion_id']}")
            value = _atom(assertion, ref["role"])
            if ref["expected_value"] not in value:
                raise AuthorityError(
                    f"identity atom mismatch: {ref['assertion_id']}:{ref['role']}")
        if record["status"] == "GRANTED":
            raise AuthorityError(
                f"an identity statement cannot ground a GRANT: "
                f"{record['authority_id']} — authority is never inferred from "
                f"identity")
    elif btype == "closed_role_absence":
        ref = basis["atom"]
        assertion = reality.get(ref["assertion_id"])
        if assertion is None:
            raise AuthorityError(f"basis assertion missing: {ref['assertion_id']}")
        value = _atom(assertion, ref["role"])
        if ref["expected_value"] not in value:
            raise AuthorityError("closed-role atom mismatch")
        if record["status"] != "ABSENT_FROM_ADMITTED_EVIDENCE":
            raise AuthorityError(
                "closed-role absence can only ground "
                "ABSENT_FROM_ADMITTED_EVIDENCE")


def _covering_record(records: list[dict[str, Any]], action_class: str,
                     evaluation_date: str) -> dict[str, Any] | None:
    for record in records:
        if record["status"] != "GRANTED":
            continue
        if action_class not in record["scope"]:
            continue
        if record["valid_from"] > evaluation_date:
            continue
        valid_to = record["valid_to"]
        if valid_to != "OPEN_ENDED_BY_OWNER_RECORD" and valid_to < evaluation_date:
            continue
        return record
    return None


def run(contract: dict[str, Any], reality_pkg: dict[str, Any],
        register: dict[str, Any], evaluation_date: str) -> dict[str, Any]:
    reality = {a["assertion_id"]: a for a in reality_pkg.get("assertions", [])}
    root = Path(contract["_root"]) if "_root" in contract else Path(".")
    records = contract["authority_records"]
    if not records:
        raise AuthorityError("empty authority register")
    seen = set()
    for record in records:
        validate_record(record, reality, root)
        if record["authority_id"] in seen:
            raise AuthorityError(f"duplicate authority id: {record['authority_id']}")
        seen.add(record["authority_id"])

    system = [r for r in records if r.get("is_analysis_system")]
    if len(system) != 1:
        raise AuthorityError("exactly one analysis-system record is required")
    if system[0].get("external_action_permitted") is not False:
        raise AuthorityError(
            "the analysis system must carry external_action_permitted: false")
    external_classes = set(contract["external_action_classes"])
    if external_classes.intersection(system[0]["scope"]):
        raise AuthorityError(
            "the analysis system may not hold any external action class")

    kind_requirements = contract["kind_action_requirements"]
    decision_records = contract.get("decision_records", [])
    decided_classes = {d["action_class"] for d in decision_records}

    coverage = []
    for possibility in sorted(register.get("possibilities", []),
                              key=lambda p: p["possibility_id"]):
        if possibility["role"] != "candidate":
            continue
        pid = possibility["possibility_id"]
        kind = possibility["kind"]
        if kind not in kind_requirements:
            raise AuthorityError(f"no action-class mapping for kind: {kind}")
        rows = []
        for requirement in kind_requirements[kind]:
            action_class = requirement["action_class"]
            if requirement.get("counterpart"):
                counterpart = next((r for r in records
                                    if r["holder"] == requirement["counterpart"]),
                                   None)
                if counterpart is None:
                    raise AuthorityError(
                        f"counterpart missing from register: "
                        f"{requirement['counterpart']}")
                if counterpart["status"] != "GRANTED":
                    rows.append({"action_class": action_class,
                                 "state": "COUNTERPART_AUTHORITY_NOT_ESTABLISHED",
                                 "counterpart": counterpart["authority_id"]})
                    continue
            covering = _covering_record(records, action_class, evaluation_date)
            if covering is None:
                rows.append({"action_class": action_class,
                             "state": "AUTHORITY_ABSENT_HOLD"})
            elif action_class in decided_classes:
                rows.append({"action_class": action_class,
                             "state": "AUTHORITY_PRESENT_DECISION_RECORDED",
                             "granted_by": covering["authority_id"]})
            else:
                rows.append({"action_class": action_class,
                             "state": "AUTHORITY_PRESENT_NO_DECISION_RECORDED",
                             "granted_by": covering["authority_id"]})
        coverage.append({"possibility_id": pid, "kind": kind,
                         "action_requirements": rows})

    return {
        "schema_version": "stage15-authority-state-v1.0",
        "evaluation_date": evaluation_date,
        "authority_records": [
            {k: v for k, v in r.items() if k != "_comment"} for r in records],
        "record_count": len(records),
        "per_possibility_coverage": coverage,
        "boundaries": [
            "authority is never inferred from identity, expertise, authorship, "
            "signature, request or confidence",
            "a non-established entry grants nothing and erases nothing",
            "the analysis system holds no external action class and "
            "external_action_permitted is mechanically false",
            "an authority-present state is not a decision; a decision is its own "
            "recorded event",
        ],
    }
