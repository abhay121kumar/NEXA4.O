"""Independent review of the v0.2 correction.

Standing project rule: never accept a correction on trust. This reproduces the
v0.2 claims against the CURRENT code and reports one of three outcomes each:

    CONFIRMED      the claim reproduces
    REFUTED        the claim does not reproduce
    UNDETERMINED   this harness cannot distinguish the competing explanations

It also probes for gaps the correction did not address.
"""

from __future__ import annotations

import json
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))

import s5_derive
from s5_contracts import SEPARATION_CONSTRAINTS
from s5_engine import Engine

RESULTS = []


def claim(cid, statement, outcome, evidence):
    RESULTS.append({"id": cid, "claim": statement, "outcome": outcome,
                    "evidence": evidence})


# ==========================================================================
# CLAIM 1 -- the "56 mandatory boundaries" figure was wrong
# ==========================================================================
# Decisive test: build a legal packaging by hand that satisfies all five
# DECLARED constraints while co-locating pairs the clustering heuristic
# reported as never co-located. If such a map exists, those 51 pairs were
# never mandatory.

def test_two_package_map():
    declared = [(a, b) for a, b, _i, _w in SEPARATION_CONSTRAINTS]

    # Package A holds the governed record and its analysis plus evaluation.
    # Package B holds ingestion, interpretation, workspace, capability
    # planning/execution, issuance and observability. Authority sits alone.
    package = {
        "R03": "A", "R04": "A", "R05": "A", "R06": "A", "R07": "A", "R09": "A",
        "R12": "A",
        "R01": "B", "R02": "B", "R10": "B", "R11": "B", "R13": "B", "R14": "B",
        "R15": "B",
        "R08": "C",
    }
    violations = [[a, b] for a, b in declared if package[a] == package[b]]

    boundaries = s5_derive.invariant_boundaries()
    never_key = ("never_colocated" if "never_colocated" in boundaries
                 else "forced_apart_emergent" if "forced_apart_emergent" in boundaries
                 else None)
    never_pairs = []
    if never_key:
        for row in boundaries[never_key]:
            never_pairs.append(tuple(row["pair"]))
    else:
        for key in boundaries:
            if isinstance(boundaries[key], list) and boundaries[key] \
                    and isinstance(boundaries[key][0], dict) \
                    and "pair" in boundaries[key][0]:
                never_pairs += [tuple(r["pair"]) for r in boundaries[key]]

    declared_set = {tuple(sorted(p)) for p in declared}
    colocated_despite_heuristic = [
        list(p) for p in never_pairs
        if tuple(sorted(p)) not in declared_set and package[p[0]] == package[p[1]]]

    ok = not violations and bool(colocated_despite_heuristic)
    claim("V1", "the 51 extra separations were a clustering artifact, not mandatory",
          "CONFIRMED" if ok else ("REFUTED" if violations else "UNDETERMINED"),
          {"declared_constraints": len(declared),
           "declared_violated_by_this_map": violations,
           "heuristic_never_colocated_pairs": len(never_pairs),
           "pairs_this_legal_map_co_locates_anyway":
               len(colocated_despite_heuristic),
           "examples": colocated_despite_heuristic[:8],
           "packaging_used": package})


# ==========================================================================
# CLAIM 2 -- producer mismatch refused before any handler runs
# ==========================================================================
def test_producer_mismatch():
    engine = Engine()
    before = len(engine.ledger.records)
    result = engine.call("C07.2", "R13", decision={"release": "permitted"},
                         subject="s", party="workspace")
    after = len(engine.ledger.records)
    baselines = len(engine.baselines)
    claim("V2", "an unauthorized workspace call cannot create a baseline",
          "CONFIRMED" if (result["outcome"] != "ok" and after == before
                          and baselines == 0) else "REFUTED",
          {"outcome": result["outcome"], "reason": result.get("reason"),
           "records_created": after - before, "baselines_created": baselines})


# ==========================================================================
# CLAIM 3 -- fabricated grant refused
# ==========================================================================
def test_fabricated_grant():
    engine = Engine()
    forged = {"id": "G-FORGED", "grantor": "nobody", "scope": ["release:x"],
              "consequence_class": "high", "valid_from": "2026-01-01",
              "valid_to": "2026-12-31", "revoked": False}
    decision = engine.call("C09.2", "R08", grant=forged, action="release:x",
                           instant="2026-06-01")
    covers = decision.get("detail", {}).get("covers")
    claim("V3", "a grant dictionary that was never issued is refused",
          "CONFIRMED" if covers is not True else "REFUTED",
          {"outcome": decision["outcome"], "covers": covers,
           "reason": decision.get("reason") or decision.get("detail", {}).get("why")})


# ==========================================================================
# CLAIM 4 -- boolean waiver refused
# ==========================================================================
def test_boolean_waiver():
    engine = Engine()
    result = engine.call("C08.1", "R09", criteria_registry=("a", "b"),
                         dispositions={"a": "satisfied"},
                         waivers={"b": {"authorized": True}})
    readiness = result.get("detail", {}).get("release_readiness")
    claim("V4", "a bare {authorized: true} waiver cannot make a criterion ready",
          "CONFIRMED" if readiness != "ready" else "REFUTED",
          {"outcome": result["outcome"], "release_readiness": readiness,
           "reason": result.get("reason") or result.get("detail", {}).get("reason")})


# ==========================================================================
# CLAIM 5 -- invented source link refused
# ==========================================================================
def test_invented_source_link():
    engine = Engine()
    result = engine.call("C03.1", "R03", subject="s", kind="observation",
                         polarity="factual", content="c", scope="sc", party="p",
                         source_entry={"bears_on": "s",
                                       "interpretation": "invented"})
    claim("V5", "an assertion citing a source entry with no retained source event is refused",
          "CONFIRMED" if result["outcome"] != "ok" else "REFUTED",
          {"outcome": result["outcome"], "reason": result.get("reason")})


# ==========================================================================
# CLAIM 6 -- invalid candidate selection refused
# ==========================================================================
def test_invalid_candidate():
    engine = Engine()
    result = engine.call("C02.1", "R02", event_id="EV-NEVER-RETAINED",
                         candidates=("a", "b"), policy_version="pp-1.0",
                         selected="not-in-the-candidate-set")
    claim("V6", "an interpretation selecting outside its candidate set is refused",
          "CONFIRMED" if result["outcome"] != "ok" else "REFUTED",
          {"outcome": result["outcome"], "reason": result.get("reason")})


# ==========================================================================
# CLAIM 7 -- forged execution authorization refused
# ==========================================================================
def test_forged_execution_auth():
    engine = Engine()
    inputs = {"mdot_e": {"magnitude": 183.6, "unit": "kg/s"},
              "V_e": {"magnitude": 420.0, "unit": "m/s"},
              "mdot_0": {"magnitude": 180.0, "unit": "kg/s"},
              "V_0": {"magnitude": 250.0, "unit": "m/s"},
              "p_e": {"magnitude": 72000.0, "unit": "Pa"},
              "p_0": {"magnitude": 70000.0, "unit": "Pa"},
              "A_e": {"magnitude": 1.30, "unit": "m^2"}}
    terms = ("exit-momentum", "inlet-momentum", "pressure-area")
    result = engine.call("C11.1", "R11", executor="runner",
                         authorization={"covers": True}, required_terms=terms,
                         declared_terms=terms, inputs=inputs)
    claim("V7", "a caller-supplied {covers: true} cannot authorize execution",
          "CONFIRMED" if result["outcome"] != "ok" else "REFUTED",
          {"outcome": result["outcome"], "reason": result.get("reason")})


# ==========================================================================
# GAP PROBES -- things the correction may not have covered
# ==========================================================================
def probe_gaps():
    gaps = []

    # G1 -- is the v0.1 apparatus reproducible from source?
    stage5 = Path(__file__).resolve().parent
    versioned = sorted(p.name for p in stage5.glob("*v0_1*")) + \
        sorted(p.name for p in stage5.glob("*v01*"))
    snapshot_dirs = [p.name for p in stage5.iterdir() if p.is_dir()
                     and "v0.1" in p.name.lower()]
    custody = (Path(__file__).resolve().parents[2] / "docs" / "architecture" /
               "stage-5" / "STAGE-5-V0.1-CUSTODY-STATUS.md")
    custody_text = custody.read_text(encoding="utf-8", errors="replace").lower() \
        if custody.exists() else ""
    custody_documented = ("source set is absent" in custody_text
                          and "cannot be replayed" in custody_text)
    gaps.append({
        "gap": "G1 historic v0.1 apparatus is unrecoverable",
        "present": not custody_documented,
        "historical_limitation": not versioned and not snapshot_dirs,
        "detail": {"versioned_v0_1_files": versioned,
                   "version_snapshot_dirs": snapshot_dirs,
                   "custody_documented": custody_documented,
                   "why_it_matters": "the six v0.1 defects cannot be reproduced from "
                                     "the v0.1 apparatus. The limitation is not repaired "
                                     "by falsely calling corrected v0.2 source v0.1."}})

    # G2 -- do superseded v0.1 documents carry an in-file notice?
    docs = Path(__file__).resolve().parents[2] / "docs/architecture/stage-5"
    stale = []
    for name in ("ARCHITECTURE-BASELINE-v0.1.md", "STAGE-5-REVIEW.md",
                 "STAGE-5-PLAN.md", "FINDINGS-AND-FAILED-ASSUMPTIONS.md",
                 "TRACEABILITY-MATRIX.md", "OPEN-RISK-REGISTER.md",
                 "CONTRACT-CATALOG-v0.1.md", "BENCHMARK-QUESTION-LIST.md"):
        path = docs / name
        if not path.exists():
            continue
        head = path.read_text(encoding="utf-8", errors="replace")[:1200].lower()
        if "supersed" not in head and "not the current" not in head \
                and "corrected" not in head and "v0.2" not in head:
            stale.append(name)
    gaps.append({
        "gap": "G2 superseded v0.1 documents carry no in-file supersession notice",
        "present": bool(stale),
        "detail": {"documents_without_notice": stale,
                   "why_it_matters": "opening ARCHITECTURE-BASELINE-v0.1.md directly "
                                     "shows the refuted 56-boundary claim as the "
                                     "headline result; Stage 4 precedent appended a "
                                     "LATER REVIEW NOTICE into the superseded file"}})

    # G3 -- does the 56-boundary figure still appear anywhere as a live claim?
    hits = []
    for path in docs.rglob("*.md"):
        text = path.read_text(encoding="utf-8", errors="replace")
        if "56 mandatory" in text or "56 responsibility pairs" in text \
                or "56 boundaries" in text:
            rel = str(path.relative_to(docs))
            corrected = ("artifact" in text.lower() or "corrected" in text.lower()
                         or "not mandatory" in text.lower())
            hits.append({"file": rel, "carries_correction_in_same_file": corrected})
    gaps.append({
        "gap": "G3 the refuted 56-boundary figure still present in documents",
        "present": any(not h["carries_correction_in_same_file"] for h in hits),
        "detail": {"files": hits}})

    return gaps


def main() -> int:
    test_two_package_map()
    test_producer_mismatch()
    test_fabricated_grant()
    test_boolean_waiver()
    test_invented_source_link()
    test_invalid_candidate()
    test_forged_execution_auth()
    gaps = probe_gaps()

    counts = {}
    for row in RESULTS:
        counts[row["outcome"]] = counts.get(row["outcome"], 0) + 1
    print(json.dumps({
        "review": "independent-review-of-v0.2",
        "claims_checked": len(RESULTS),
        "outcome_counts": counts,
        "results": RESULTS,
        "gap_probes": gaps,
        "gaps_found": [g["gap"] for g in gaps if g["present"]],
    }, indent=2, sort_keys=True, default=str))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
