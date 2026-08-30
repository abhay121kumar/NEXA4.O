"""Stages 11-16 register builder (sample-population file: subject vocabulary).

Authors the possibility, constraint, consequence, authority and direction registers
for the approved purpose, validates every trace through the generic chain engine, and
computes evidence grades and the final direction rather than typing them. Fails closed.
"""

from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
from pathlib import Path
from typing import Any


HERE = Path(__file__).resolve().parent
SPEC = importlib.util.spec_from_file_location("chain_engine_v10", HERE / "chain_engine_v10.py")
E = importlib.util.module_from_spec(SPEC)
assert SPEC.loader is not None
SPEC.loader.exec_module(E)

POSSIBILITIES = {"schema_version": "stage11-possibilities-v1.0", "possibilities": [
    {"possibility_id": "POS-00", "solve_class": "NO_CHANGE", "status": "PROPOSED",
     "title": "No action on subject identity",
     "description": "Dimension D2 is already satisfied: the purpose subject's engine identity (F135 family; F135-PW-100 for the A-variant) is established by record. Nothing needs changing there.",
     "addresses_gap_dimensions": ["D2"], "basis_assertions": ["R2A-001", "R2A-004", "R2A-005"]},
    {"possibility_id": "POS-01", "solve_class": "BUY_OR_LICENSE", "status": "PROPOSED",
     "title": "Locate or license an existing model",
     "description": "An existing virtual engine model may exist outside the admitted corpus; locating or licensing one would close D1 without new creation. Existence and terms are unknown, and the legal status of detailed data is undetermined.",
     "addresses_gap_dimensions": ["D1"], "basis_assertions": ["R2A-010", "R2A-011"]},
    {"possibility_id": "POS-02", "solve_class": "COMMISSION", "status": "PROPOSED",
     "title": "Owner-initiated rights-holder engagement",
     "description": "Engage the manufacturer or rights holder for licensed data or a licensed model. External contact and legal determination are owner-only actions.",
     "addresses_gap_dimensions": ["D1", "D3"], "basis_assertions": ["R2A-007", "R2A-011"]},
    {"possibility_id": "POS-03", "solve_class": "CREATE_BOUNDED", "status": "PROPOSED",
     "title": "Build a public-boundary model",
     "description": "Build a variant-faithful model bounded to lawful public record: recorded identity, published thrust figures and family structure, with internals explicitly labeled generic. Cannot reach design-grade physics or manufacturability without data the corpus lacks.",
     "addresses_gap_dimensions": ["D1"], "basis_assertions": ["R2A-001", "R2A-003", "R2A-005", "R2A-006", "R2A-008", "R2A-009"]},
    {"possibility_id": "POS-04", "solve_class": "CREATE_GENERIC", "status": "PROPOSED",
     "title": "Build a generic educational turbofan model",
     "description": "A generic (non-subject-specific) turbofan model would demonstrate visual completeness and motion but abandons the subject named by the purpose; it requires an explicit purpose change.",
     "addresses_gap_dimensions": ["D1"], "basis_assertions": ["R2A-010"]},
    {"possibility_id": "POS-05", "solve_class": "REFINE_PURPOSE", "status": "PROPOSED",
     "title": "Owner refines the meaning of full working",
     "description": "The owner refines the unresolved 'full working' scope to what lawful public evidence supports, converting D3's undetermined dependency into an explicit bounded target.",
     "addresses_gap_dimensions": ["D3"], "basis_assertions": ["R2A-009", "R2A-011"]},
    {"possibility_id": "POS-06", "solve_class": "CREATE_PRODUCT_CAPABILITY", "status": "PROPOSED",
     "title": "Build the Point-5 distinctive behaviours",
     "description": "Build NEXA's inspect/ask/modify/assess/explain behaviours (D4) on the existing research foundations; independent of engine-data availability.",
     "addresses_gap_dimensions": ["D4"], "basis_assertions": ["R2A-010"]},
]}

CONSTRAINTS = {"schema_version": "stage12-constraints-v1.0", "constraints": [
    {"constraint_id": "CON-01", "kind": "EVIDENCE_BOUNDARY",
     "statement": "No design-grade data (drawings, CAD/3D models, tolerances) exists in the approved corpus; any fidelity beyond public record is unsupported.",
     "provenance": ["R2A-009"]},
    {"constraint_id": "CON-02", "kind": "LEGAL_UNDETERMINED",
     "statement": "The legal/export status of detailed engine data is undetermined; no acquisition or external engagement may presume it.",
     "provenance": ["R2A-011"]},
    {"constraint_id": "CON-03", "kind": "PROGRAMME_RULE",
     "statement": "No new evidence acquisition or internet research without explicit owner approval of an exact source list.",
     "provenance": ["RULE:owner-approved Run-2 admission discipline"]},
    {"constraint_id": "CON-04", "kind": "CAPABILITY_BOUNDARY",
     "statement": "Point-5 distinctive behaviours are undemonstrated (P5-A 1/3, P5-B 1/3, P5-C 1/5, P5-E 2/5); product claims must stay token-bounded.",
     "provenance": ["P5-A", "P5-B", "P5-C", "P5-E"]},
    {"constraint_id": "CON-05", "kind": "QUANTITATIVE_RECORD",
     "statement": "The only quantitative engine content permitted is the recorded figures: official 43,000 lb thrust and manufacturer 'more than 40,000 lbs'; their consistency (43,000 >= 40,000) is verified; no derivation, simulation or physics programme is performed.",
     "provenance": ["R2A-003", "R2A-008"],
     "recorded_relation": {"left": 43000, "op": ">=", "right": 40000}},
    {"constraint_id": "CON-06", "kind": "AUTHORITY_BOUNDARY",
     "statement": "No external action, contact, procurement or release authority exists inside the programme; such actions are owner-only.",
     "provenance": ["RULE:vision guardrail - decision and release require sufficient basis; owner sweep direction excludes external action"]},
]}

CONSEQUENCES = {"schema_version": "stage13-consequences-v1.0", "consequences": [
    {"consequence_id": "CQ-01", "of_possibilities": ["POS-01"], "under_constraints": ["CON-02", "CON-03", "CON-06"],
     "statement": "Locating/licensing an existing model cannot proceed until the owner approves a search boundary and a legal determination; until then its dependency stays undetermined.",
     "requires_owner_decision": True, "requires_external_authority": True},
    {"consequence_id": "CQ-02", "of_possibilities": ["POS-02"], "under_constraints": ["CON-02", "CON-06"],
     "statement": "Rights-holder engagement is an external act with legal implications; it is executable only by the owner after a legal determination.",
     "requires_owner_decision": True, "requires_external_authority": True},
    {"consequence_id": "CQ-03", "of_possibilities": ["POS-03"], "under_constraints": ["CON-01", "CON-05"],
     "statement": "A public-boundary model can satisfy viewing and labeled-motion expectations but cannot satisfy design-grade physics or manufacturability; accepting that bounded fidelity is a purpose-scope decision the owner must make (with POS-05).",
     "requires_owner_decision": True, "requires_external_authority": False},
    {"consequence_id": "CQ-04", "of_possibilities": ["POS-04"], "under_constraints": ["CON-01"],
     "statement": "A generic model abandons the named subject; it requires an explicit owner purpose change and would not close D1 as stated.",
     "requires_owner_decision": True, "requires_external_authority": False},
    {"consequence_id": "CQ-05", "of_possibilities": ["POS-05"], "under_constraints": ["CON-01", "CON-02"],
     "statement": "Refining 'full working' is itself an owner purpose decision; it cannot be made by the programme.",
     "requires_owner_decision": True, "requires_external_authority": False},
    {"consequence_id": "CQ-06", "of_possibilities": ["POS-06"], "under_constraints": ["CON-04"],
     "statement": "Building Point-5 behaviours is product implementation beyond the research programme's authorized scope; starting it is an owner build decision (the map's post-IR-C choice).",
     "requires_owner_decision": True, "requires_external_authority": False},
    {"consequence_id": "CQ-07", "of_possibilities": ["POS-00"], "under_constraints": [],
     "statement": "No action needed on D2; the identity record stands on three independent official sources at zero cost. Recorded as executable-now context, though it changes nothing.",
     "requires_owner_decision": False, "requires_external_authority": False},
]}

AUTHORITY = {"schema_version": "stage15-authority-v1.0", "authorities": [
    {"authority_id": "AUTH-01", "holder": "OWNER",
     "scope": "purpose refinement, source-list approvals, procurement, external contact, legal inquiry, build decision, release",
     "consulted": True, "basis": "founding charter and stage records: the owner is the decider"},
    {"authority_id": "AUTH-02", "holder": "NEXA",
     "scope": "bounded analysis, drafting, verification under approved boundaries",
     "external_action_permitted": False, "consulted": True,
     "basis": "vision guardrail: decision and release require sufficient basis; sweep direction excludes external action"},
    {"authority_id": "AUTH-03", "holder": "EXTERNAL_RIGHTS_HOLDER",
     "scope": "licensing of detailed engine data or models", "consulted": False,
     "basis": "R2A-007 identifies the manufacturer; no contact has occurred"},
    {"authority_id": "AUTH-04", "holder": "EXTERNAL_LEGAL_AUTHORITY",
     "scope": "export/control determination for detailed engine data", "consulted": False,
     "basis": "R2A-011: status undetermined; no authority source admitted and none consulted"},
    {"authority_id": "AUTH-05", "holder": "INDEPENDENT_REVIEWER_ABHAY",
     "scope": "acceptance-independent recheck at the final gate", "consulted": False,
     "basis": "owner sweep direction defers human rechecks to the final gate"},
]}


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--project-root", type=Path, required=True)
    parser.add_argument("--out-dir", type=Path, required=True)
    args = parser.parse_args()
    root = args.project_root.resolve()
    out = args.out_dir.resolve()
    out.relative_to(root)
    out.mkdir(parents=True, exist_ok=True)

    gap_state = E.load_json(root / "experiments/stage10/gap/run-v1.0/GAP-STATE-v1.0.json")
    reality = E.load_json(root / "experiments/stage9/recorded-reality-run-2/run-v1.0/RUN2-ASSERTIONS-v1.0.json")
    capability = E.load_json(root / "experiments/stage9/recorded-reality/run-v0.6/LANE-B-TOKEN-PRESENTATION-v0.6.json")
    gap_dims = set(gap_state["results"])
    assertions = {a["assertion_id"]: a for a in reality["assertions"]}
    capability_claims = set(capability["revised_entries"])

    failures = []
    failures += E.validate_possibilities(POSSIBILITIES, gap_dims, set(assertions))
    failures += E.validate_constraints(CONSTRAINTS, set(assertions), capability_claims)
    pos_ids = {p["possibility_id"] for p in POSSIBILITIES["possibilities"]}
    con_ids = {c["constraint_id"] for c in CONSTRAINTS["constraints"]}
    failures += E.validate_consequences(CONSEQUENCES, pos_ids, con_ids)
    failures += E.validate_authority(AUTHORITY)
    if failures:
        raise SystemExit(f"fail-closed: {json.dumps(failures)}")

    grades = E.compute_evidence_grades(POSSIBILITIES, assertions)
    evidence = {"schema_version": "stage14-evidence-evaluation-v1.0",
                "computed_from": "basis-assertion statuses in the promoted Run-2 record",
                "grades": grades,
                "uncertainty_note": "UNDETERMINED_DEPENDENT marks a route resting on the undetermined legal/access status; NO_ASSERTION_BASIS marks a route grounded only in gap/absence rather than positive record."}
    direction = E.determine_direction(POSSIBILITIES, CONSEQUENCES, AUTHORITY, grades)
    direction_register = {"schema_version": "stage16-direction-v1.0", **direction,
                          "boundary": "This is the accountable next-direction result, not a decision; the decision is the owner's at the programme's hard stop."}

    artifacts = {"STAGE11-POSSIBILITIES-v1.0.json": POSSIBILITIES,
                 "STAGE12-CONSTRAINTS-v1.0.json": CONSTRAINTS,
                 "STAGE13-CONSEQUENCES-v1.0.json": CONSEQUENCES,
                 "STAGE14-EVIDENCE-EVALUATION-v1.0.json": evidence,
                 "STAGE15-AUTHORITY-v1.0.json": AUTHORITY,
                 "STAGE16-DIRECTION-v1.0.json": direction_register}
    report = {}
    for name, payload in artifacts.items():
        data = (json.dumps(payload, indent=2, sort_keys=True) + "\n").encode("utf-8")
        (out / name).write_bytes(data)
        report[name] = hashlib.sha256(data).hexdigest().upper()
    print(json.dumps({"status": "BUILT_AND_VALIDATED", "direction": direction["direction"],
                      "grades": grades, "artifacts": report}, indent=1, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
