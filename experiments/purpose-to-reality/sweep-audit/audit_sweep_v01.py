"""Read-only adversarial audit of the 23 August purpose-to-reality sweep.

Each checkpoint asks whether the frozen engine rejects a semantically false input that
still has valid identifiers and shape. A RED result means the engine accepted the
false input, so its mechanical PASS cannot establish the corresponding research
claim. The script writes nothing and returns non-zero when any red condition exists.
"""

from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
from pathlib import Path
from typing import Any


def load_module(path: Path, name: str):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    spec.loader.exec_module(module)
    return module


def verify_manifest(root: Path, relative: str) -> dict[str, Any]:
    path = root / relative
    manifest = json.loads(path.read_text(encoding="utf-8"))
    failures: list[str] = []
    lines: list[bytes] = []
    for entry in manifest["files"]:
        item = root / entry["path"]
        if not item.is_file():
            failures.append(f"missing:{entry['path']}")
            continue
        payload = item.read_bytes()
        digest = hashlib.sha256(payload).hexdigest().upper()
        if len(payload) != entry["bytes"]:
            failures.append(f"bytes:{entry['path']}")
        if digest != entry["sha256"]:
            failures.append(f"hash:{entry['path']}")
        lines.append(
            entry["path"].encode("utf-8")
            + b"\0"
            + str(len(payload)).encode("ascii")
            + b"\0"
            + digest.encode("ascii")
            + b"\n"
        )
    aggregate = hashlib.sha256(b"".join(lines)).hexdigest().upper()
    if aggregate != manifest["aggregate_sha256"]:
        failures.append("aggregate")
    return {"status": "PASS" if not failures else "FAIL", "failures": failures}


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--project-root", type=Path, required=True)
    args = parser.parse_args()
    root = args.project_root.resolve()

    run2 = load_module(
        root / "experiments/stage9/recorded-reality-run-2/run2_assess_v10.py", "run2_audit"
    )
    gap = load_module(root / "experiments/stage10/gap/gap_engine_v10.py", "gap_audit")
    chain = load_module(
        root / "experiments/stage11-16/chain_engine_v10.py", "chain_audit"
    )
    custody = run2.load_json(
        root
        / "evidence/stage-9/recorded-reality-run-2/source-custody/RUN2-CUSTODY-MANIFEST-v1.0.json"
    )

    checks: list[dict[str, Any]] = []

    false_predicate = {
        "assertions": [
            {
                "assertion_id": "ADV-R2",
                "lane": "SUBJECT_SPECIFIC",
                "status": "SUPPORTED",
                "subject": "F-35A",
                "predicate": "does not use an F135 engine",
                "evidence": [
                    {
                        "source_id": "R2-S01",
                        "page": 2,
                        "verbatim_quote": "Power Plant: One Pratt & Whitney \nF135-PW-100 turbofan engine",
                    }
                ],
            }
        ]
    }
    result = run2.verify_assertions(root, custody, false_predicate)
    checks.append(
        {
            "checkpoint": "RUN2_SEMANTICS",
            "expected": "FAIL",
            "observed": result["status"],
            "red_reason": "opposite predicate accepted because only quote location is checked",
        }
    )

    absence_contract = {
        "dimensions": [
            {
                "dimension_id": "D",
                "title": "bounded absence",
                "purpose_element": "desired condition",
                "kind": "DESIRED_CONDITION_VS_RECORDED_REALITY",
                "gap_if_absent": ["A"],
            }
        ]
    }
    absence_reality = {
        "assertions": [
            {
                "assertion_id": "A",
                "status": "NOT_FOUND_IN_APPROVED_PUBLIC_CORPUS",
                "limits": "three-source corpus only",
            }
        ]
    }
    observed_gap = gap.run(absence_contract, absence_reality, None)["results"]["D"]["outcome"]
    checks.append(
        {
            "checkpoint": "STAGE10_GAP",
            "expected": "GAP_UNDETERMINED",
            "observed": observed_gap,
            "red_reason": "bounded corpus non-find converted into an established reality gap",
        }
    )

    nonsense_possibilities = {
        "possibilities": [
            {
                "possibility_id": "P",
                "solve_class": "CREATE_BOUNDED",
                "status": "PROPOSED",
                "title": "magic",
                "description": "teleport the engine by magic",
                "addresses_gap_dimensions": ["D1"],
                "basis_assertions": ["A1"],
            }
        ]
    }
    failures = chain.validate_possibilities(nonsense_possibilities, {"D1"}, {"A1"})
    checks.append(
        {
            "checkpoint": "STAGE11_POSSIBILITIES",
            "expected": "FAIL",
            "observed": "PASS" if not failures else "FAIL",
            "red_reason": "arbitrary authored description accepted when references resolve",
        }
    )

    invented_math = {
        "constraints": [
            {
                "constraint_id": "C",
                "kind": "QUANTITATIVE_RECORD",
                "statement": "invented values",
                "provenance": ["A1"],
                "recorded_relation": {"left": 999999, "op": ">=", "right": 1},
            }
        ]
    }
    failures = chain.validate_constraints(invented_math, {"A1"}, set())
    checks.append(
        {
            "checkpoint": "STAGE12_MATH_PHYSICS",
            "expected": "FAIL",
            "observed": "PASS" if not failures else "FAIL",
            "red_reason": "hand-typed numbers are not bound to cited source values",
        }
    )

    false_consequence = {
        "consequences": [
            {
                "consequence_id": "Q",
                "of_possibilities": ["P"],
                "under_constraints": ["C"],
                "statement": "the moon explodes",
                "requires_owner_decision": False,
                "requires_external_authority": False,
            }
        ]
    }
    failures = chain.validate_consequences(false_consequence, {"P"}, {"C"})
    checks.append(
        {
            "checkpoint": "STAGE13_CONSEQUENCES",
            "expected": "FAIL",
            "observed": "PASS" if not failures else "FAIL",
            "red_reason": "arbitrary consequence accepted; no relationship path or edge-removal test",
        }
    )

    grade = chain.compute_evidence_grades(
        nonsense_possibilities, {"A1": {"status": "SUPPORTED"}}
    )["P"]
    checks.append(
        {
            "checkpoint": "STAGE14_EVIDENCE",
            "expected": "NOT_ESTABLISHED_BASIS",
            "observed": grade,
            "red_reason": "source status alone grades an unrelated false possibility",
        }
    )

    failures = chain.validate_authority(
        {"authorities": [{"authority_id": "AU", "holder": "OWNER", "consulted": True}]}
    )
    checks.append(
        {
            "checkpoint": "STAGE15_AUTHORITY",
            "expected": "FAIL",
            "observed": "PASS" if not failures else "FAIL",
            "red_reason": "authority without scope, valid time, basis or delegation is accepted",
        }
    )

    possibility = {"possibilities": [{"possibility_id": "P", "solve_class": "CREATE_BOUNDED"}]}
    grades = {"P": "ESTABLISHED_BASIS"}
    empty_authority = chain.determine_direction(possibility, {"consequences": []}, {}, grades)
    blocked_authority = chain.determine_direction(
        possibility,
        {"consequences": []},
        {"authorities": [{"holder": "NEXA", "external_action_permitted": False}]},
        grades,
    )
    checks.append(
        {
            "checkpoint": "STAGE16_DIRECTION",
            "expected": "different authority inputs change or block direction",
            "observed": "IDENTICAL" if empty_authority == blocked_authority else "DIFFERENT",
            "red_reason": "authority argument is not used by direction computation",
        }
    )

    history = verify_manifest(
        root, "experiments/stage11-16/CHAIN-CONTROLS-FREEZE-v1.0.json"
    )
    checks.append(
        {
            "checkpoint": "PRESERVED_V1_HISTORY",
            "expected": "PASS",
            "observed": history["status"],
            "red_reason": "v1.0 code/test paths were overwritten; frozen hashes no longer resolve",
            "details": history["failures"],
        }
    )

    red = [row for row in checks if row["observed"] != row["expected"]]
    output = {
        "schema_version": "purpose-to-reality-sweep-adversarial-audit-v0.1",
        "status": "FAIL" if red else "PASS",
        "checks": len(checks),
        "red": len(red),
        "results": checks,
        "meaning": "A red result invalidates the corresponding DEMONSTRATED closure; it does not prove the product impossible.",
    }
    print(json.dumps(output, indent=2, sort_keys=True))
    return 2 if red else 0


if __name__ == "__main__":
    raise SystemExit(main())

