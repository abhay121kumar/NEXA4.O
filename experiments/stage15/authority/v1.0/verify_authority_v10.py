"""Independent recomputation verifier for the Stage 15 authority state.

Separate implementation: re-validates every record's required fields and basis,
re-derives per-possibility coverage states, and compares.
"""

from __future__ import annotations

import hashlib
from pathlib import Path
from typing import Any

REQUIRED = ("authority_id", "holder", "role", "status", "scope", "basis",
            "valid_from", "valid_to", "delegation", "qualification", "boundary")


def _atom(assertion: dict[str, Any], role: str) -> str:
    predicate = assertion.get("typed_predicate", {})
    pool = ([predicate.get("operator", {})] + predicate.get("arguments", [])
            + predicate.get("qualifiers", []))
    for item in pool:
        if item.get("role") == role:
            return str(item["value"])
    raise AssertionError(f"role missing: {role}")


def rederive(contract: dict[str, Any], reality_pkg: dict[str, Any],
             register: dict[str, Any], evaluation_date: str,
             root: Path) -> dict[str, Any]:
    reality = {a["assertion_id"]: a for a in reality_pkg.get("assertions", [])}
    records = contract["authority_records"]
    for record in records:
        for field in REQUIRED:
            assert field in record, (record.get("authority_id"), field)
        basis = record["basis"]
        if basis["type"] == "governance_document":
            for doc in basis["documents"]:
                data = (root / doc["path"]).read_bytes()
                assert hashlib.sha256(data).hexdigest().upper() == doc["sha256"]
        elif basis["type"] == "promoted_assertion_atoms":
            assert record["status"] != "GRANTED"
            for ref in basis["atoms"]:
                assert ref["expected_value"] in _atom(
                    reality[ref["assertion_id"]], ref["role"])
        elif basis["type"] == "closed_role_absence":
            assert record["status"] == "ABSENT_FROM_ADMITTED_EVIDENCE"
            ref = basis["atom"]
            assert ref["expected_value"] in _atom(
                reality[ref["assertion_id"]], ref["role"])
        else:
            raise AssertionError(basis["type"])
        if record["status"] == "GRANTED":
            assert record["scope"] and "*" not in record["scope"]
        else:
            assert not record["scope"]
    system = [r for r in records if r.get("is_analysis_system")]
    assert len(system) == 1
    assert system[0].get("external_action_permitted") is False
    assert not set(contract["external_action_classes"]).intersection(
        system[0]["scope"])

    decided = {d["action_class"] for d in contract.get("decision_records", [])}

    def cover(action_class: str):
        for record in records:
            if record["status"] != "GRANTED" or action_class not in record["scope"]:
                continue
            if record["valid_from"] > evaluation_date:
                continue
            if record["valid_to"] != "OPEN_ENDED_BY_OWNER_RECORD" \
                    and record["valid_to"] < evaluation_date:
                continue
            return record
        return None

    coverage = {}
    for possibility in register.get("possibilities", []):
        if possibility["role"] != "candidate":
            continue
        rows = []
        for requirement in contract["kind_action_requirements"][possibility["kind"]]:
            action_class = requirement["action_class"]
            if requirement.get("counterpart"):
                counterpart = next(r for r in records
                                   if r["holder"] == requirement["counterpart"])
                if counterpart["status"] != "GRANTED":
                    rows.append((action_class,
                                 "COUNTERPART_AUTHORITY_NOT_ESTABLISHED"))
                    continue
            record = cover(action_class)
            if record is None:
                rows.append((action_class, "AUTHORITY_ABSENT_HOLD"))
            elif action_class in decided:
                rows.append((action_class, "AUTHORITY_PRESENT_DECISION_RECORDED"))
            else:
                rows.append((action_class,
                             "AUTHORITY_PRESENT_NO_DECISION_RECORDED"))
        coverage[possibility["possibility_id"]] = sorted(rows)
    return coverage


def verify_against(state: dict[str, Any], contract: dict[str, Any],
                   reality_pkg: dict[str, Any], register: dict[str, Any],
                   evaluation_date: str, root: Path) -> list[str]:
    try:
        mine = rederive(contract, reality_pkg, register, evaluation_date, root)
    except (AssertionError, KeyError, StopIteration) as exc:
        return [f"independent rederivation failed: {exc!r}"]
    diffs: list[str] = []
    theirs = {row["possibility_id"]:
              sorted((r["action_class"], r["state"])
                     for r in row["action_requirements"])
              for row in state.get("per_possibility_coverage", [])}
    for pid in sorted(set(theirs) | set(mine)):
        if theirs.get(pid) != mine.get(pid):
            diffs.append(f"coverage differs: {pid}")
    return diffs
