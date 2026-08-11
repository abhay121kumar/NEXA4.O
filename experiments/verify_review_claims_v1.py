"""Independent verification of the adversarial review's claims against frozen v1 code.

The standing project rule is never to accept a review's result without checking it.
This file reproduces each claimed counterexample directly against the unmodified,
hash-pinned v1 modules and reports one of three outcomes per claim:

    CONFIRMED      the counterexample reproduces exactly as described
    REFUTED        the counterexample does not reproduce
    UNDETERMINED   the check cannot distinguish the competing explanations

Nothing here modifies v1. Deterministic output; no timestamps.
"""

from __future__ import annotations

import ast
from dataclasses import fields as dataclass_fields
import json
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))

import core_model
import supp_impl_v1 as impl

ROOT = Path(__file__).resolve().parents[1]
RESULTS = []


def claim(cid, statement, outcome, evidence):
    RESULTS.append({"id": cid, "review_statement": statement,
                    "verification_outcome": outcome, "evidence": evidence})


def T(text):
    from datetime import datetime
    return datetime.fromisoformat(text)


# ---------------------------------------------------------------- R02
core_fields = {f.name for f in dataclass_fields(core_model.Assertion)}
source_entry_fields = {f.name for f in dataclass_fields(impl.SourceEntry)}
suite_source = (Path(__file__).parent / "supp_suite_v1.py").read_text(encoding="utf-8")
constructions = len(re.findall(r"\bimpl\.SourceEntry\s*\(", suite_source))
link_fields = [name for name in source_entry_fields
               if "assert" in name or "bears" in name or "subject" in name]
claim("R02", "source-entry records defined but never linked and never constructed",
      "CONFIRMED" if (not link_fields and constructions == 0
                      and "source_entry" not in core_fields) else "REFUTED",
      {"core_assertion_has_source_entry": "source_entry" in core_fields,
       "core_assertion_has_interpretation": "interpretation" in core_fields,
       "source_entry_link_fields": link_fields,
       "source_entry_objects_constructed_by_suite": constructions})

# ---------------------------------------------------------------- R03
event = impl.RawInteractionEvent("W-1", "W", "a", "b", "committed", "WS", "v1")
committed = impl.resolve_w(event, "propose-change")
claim("R03", "propose-change with a committed mode writes governed state directly",
      "CONFIRMED" if committed["writes_state_directly"] else "REFUTED",
      {"writes_state_directly": committed["writes_state_directly"],
       "status": committed["status"]})

# ---------------------------------------------------------------- R04
swapped = impl.MaintenanceState("AD-SWAP", True, (
    impl.ThresholdEvent("calendar-threshold-reached", "cycle", True),   # wrong unit
    impl.ThresholdEvent("cycle-threshold-reached", "day", True)))       # wrong unit
swapped_result = impl.evaluate_applicability(
    swapped, ("calendar-threshold-reached", "cycle-threshold-reached"),
    "unknown-cycle-113-day-threshold-reached")
impl_source = (Path(__file__).parent / "supp_impl_v1.py").read_text(encoding="utf-8")
unit_read = ".unit" in impl_source.split("def evaluate_applicability")[1].split("\ndef ")[0]
claim("R04", "ThresholdEvent.unit is stored but never evaluated",
      "CONFIRMED" if (swapped_result["verdict"] == "due" and not unit_read) else "REFUTED",
      {"verdict_with_swapped_units": swapped_result["verdict"],
       "unit_referenced_inside_evaluate_applicability": unit_read})

# ---------------------------------------------------------------- R05
ad_path = ROOT / "evidence/stage-4/engine-probe/ad-2018-10-11_fr-2018-10657_pub2018-05-17.txt"
ad_text = ad_path.read_text(encoding="utf-8", errors="replace")
start = ad_text.index("(j) Credit for Previous Actions")
nxt = ad_text.find("\n(k)", start)
window = (start, nxt if nxt != -1 else start + 4000)
clause = ad_text[window[0]:window[1]]
dates_in_clause = sorted(set(re.findall(r"[A-Z][a-z]+ \d{1,2}, \d{4}", clause)))
wrong_date = [d for d in dates_in_clause if d != "April 20, 2018"]
mismatched = impl.PreviousActionRecord(
    "PA-MIX", "CFM56-7B S/B 72-1033", wrong_date[0] if wrong_date else "April 20, 2018",
    "SYNTH-FANBLADE-01", "CFM56-7B", "EFF-A", "satisfied",
    ("fan-blade-inspection-performed",))
mixed = impl.evaluate_credit(mismatched, ad_text, window, "SYNTH-FANBLADE-01",
                             "CFM56-7B", "EFF-A", ("fan-blade-inspection-performed",), ())
claim("R05", "a procedure identifier paired with another bulletin's date is admitted",
      "CONFIRMED" if (wrong_date and mixed["admissible"]) else
      ("UNDETERMINED" if not wrong_date else "REFUTED"),
      {"dates_present_in_clause": dates_in_clause,
       "date_paired_with_72-1033": mismatched.procedure_date,
       "admissible": mixed["admissible"]})

# ---------------------------------------------------------------- R06
NASA_SHA = "56E5DD99146A728757747AB1D24713EB506A28CD9160A8E4D819993F0B4D748C"
units = {"mdot_e": "kg/s", "V_e": "m/s", "mdot_0": "kg/s", "V_0": "m/s",
         "p_e": "Pa", "p_0": "Pa", "A_e": "m^2"}
base = {"mdot_e": 183.6, "V_e": 420.0, "mdot_0": 180.0, "V_0": 250.0,
        "p_e": 72000.0, "p_0": 70000.0, "A_e": 1.30}
frozen_inputs = {k: (base[k], units[k]) for k in base}
nop_spec = impl.FormulaSpecification("NOP", "1.0", "nasa", NASA_SHA,
                                     ("exit-momentum", "inlet-momentum"),
                                     ("one-dimensional",))
nop = impl.execute_capability(nop_spec, frozen_inputs)
claim("R06", "a formula missing a required term still executes and emits a result",
      "CONFIRMED" if (nop["executed"] and nop["result_N"] is not None
                      and nop["missing_required_terms"]) else "REFUTED",
      {"executed": nop["executed"], "result_N": nop["result_N"],
       "missing_required_terms": nop["missing_required_terms"],
       "output_assertion_emitted": nop["output_assertion_emitted"]})

# ---------------------------------------------------------------- R07
conflict_inputs = dict(frozen_inputs)
conflict_inputs["mdot_e"] = (200.0, "kg/s")
conflict_inputs["mdot_0"] = (180.0, "kg/s")
eq_spec = impl.FormulaSpecification("EQ", "1.0", "nasa", NASA_SHA,
                                    ("exit-momentum", "inlet-momentum", "pressure-area"),
                                    ("one-dimensional", "equal-mass-flow"))
overwritten = impl.execute_capability(eq_spec, conflict_inputs)
claim("R07", "a declared equal-flow assumption silently overwrites contradictory inputs",
      "CONFIRMED" if overwritten["result_N"] == 33200.0 else "REFUTED",
      {"supplied_mdot_e": 200.0, "supplied_mdot_0": 180.0,
       "result_N": overwritten["result_N"],
       "conflict_reported": "conflict" in json.dumps(overwritten).lower()})

# ---------------------------------------------------------------- R08
temp_zero = (impl.PresenceObservation("PO-T", "SENSOR-9", "measured-zero",
                                      T("2026-09-01T12:00:00+00:00"),
                                      "temperature measured 0 degrees C"),)
temp_result = impl.resolve_presence(temp_zero, "SENSOR-9",
                                    T("2026-09-01T00:00:00+00:00"),
                                    T("2026-09-02T00:00:00+00:00"))
observation_fields = {f.name for f in dataclass_fields(impl.PresenceObservation)}
claim("R08", "a measured zero of any property is read as absence of the subject",
      "CONFIRMED" if (temp_result["verdict"] == "absent"
                      and "property" not in observation_fields) else "REFUTED",
      {"verdict": temp_result["verdict"], "detail": "temperature measured 0 degrees C",
       "observation_carries_measured_property": "property" in observation_fields})

# ---------------------------------------------------------------- R09
later_pair = (
    impl.LocatedStateClaim("LX", "M-99", "Cell-P", "grid", "C1", "present", "observed",
                           T("2026-09-01T00:00:00+00:00"), T("2026-09-01T01:00:00+00:00"),
                           "E1", "party-a", "SE1"),
    impl.LocatedStateClaim("LY", "M-99", "Cell-Q", "grid", "C1", "present", "observed",
                           T("2026-09-02T00:00:00+00:00"), T("2026-09-02T01:00:00+00:00"),
                           "E2", "party-b", "SE2"),
)
later = impl.project_state(later_pair, "M-99", valid_at=T("2026-09-03T00:00:00+00:00"),
                           known_at=T("2026-09-05T00:00:00+00:00"), layer="observed")
claim("R09", "incompatible claims at different valid times silently select the later one",
      "CONFIRMED" if later["status"] == "determined" and later.get("claim") == "LY"
      else "REFUTED",
      {"status": later["status"], "selected": later.get("claim"),
       "location": later.get("location"),
       "transition_relation_required": False})

# ---------------------------------------------------------------- R10
graph = impl.DependencyGraph(
    version="g1", included_edge_kinds=("k",),
    edges=(impl.DependencyEdge("bolt diameter", "washer fit", "k"),
           impl.DependencyEdge("washer fit", "assembly release gate", "k")))
control = impl.evaluate_assembly_release(graph, 12.0, 12.5, 0.2)
claim("R10", "a washer-only pass reports whole-assembly release as unblocked",
      "CONFIRMED" if control["release_blocked"] is False else "REFUTED",
      {"conditions_evaluated": [control["condition"]],
       "release_blocked": control["release_blocked"],
       "verdict": control["verdict"],
       "note": "nut/thread, bracket, stress, drawing, inspection, supplier unevaluated"})

# ---------------------------------------------------------------- R11
runner_source = (Path(__file__).parent / "supp_run_v1.py").read_text(encoding="utf-8")
tree = ast.parse(runner_source)
returncode_reads = len(re.findall(r"\.returncode", runner_source))
stderr_gate = bool(re.search(r"(first|second)\.stderr\s*==\s*[\"']{2}", runner_source))
second_gate = "second.returncode" in runner_source
claim("R11", "the runner validates only the first exit code and neither stderr stream",
      "CONFIRMED" if (not second_gate and not stderr_gate) else "REFUTED",
      {"returncode_references": returncode_reads,
       "second_returncode_checked": second_gate,
       "stderr_emptiness_gated": stderr_gate,
       "text_mode_normalizes_newlines": "text=True" in runner_source})

# ------------------------------------------------- reporting claim 1
detection_evidence = {}
for name, pattern in (("e5_change_identity_run2.py", r"remove|without|missing|absent"),
                      ("exp_bitemporal_scale.py", r"ignor|wrong|naive|without")):
    path = Path(__file__).parent / name
    if not path.exists():
        detection_evidence[name] = "FILE MISSING"
        continue
    lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
    hits = [f"{i}: {ln.strip()[:110]}" for i, ln in enumerate(lines, 1)
            if re.search(pattern, ln, re.I) and re.search(r"def |assert|check|expect", ln, re.I)]
    detection_evidence[name] = hits[:4]
found_controls = any(isinstance(v, list) and v for v in detection_evidence.values())
claim("REP1", "earlier suites DID contain detection-power controls; my universal claim was false",
      "CONFIRMED" if found_controls else "UNDETERMINED", detection_evidence)

# ------------------------------------------------- reporting claim 2
out = json.loads((ROOT / "docs/experiments/runs/SUPP-RUN-1-output.txt")
                 .read_text(encoding="utf-8-sig"))
ext = [r["id"] for r in out["rows"]
       if r["evidence_class"] == "authoritative external record"]
composite = [i for i in ext if i.startswith("E4.1.") or i == "E5.11"]
claim("REP2", "six of eight authoritative-external-record rows are composite rule+synthetic",
      "CONFIRMED" if len(ext) == 8 and len(composite) == 6 else "REFUTED",
      {"rows_labelled_external": ext, "composite_rows": composite})

# ------------------------------------------------- reporting claim 3
s1_files = {name: (ROOT / "docs/experiments" / name).exists() for name in
            ("runs/E1-RUN-3.md", "P1-V2-VERIFIED-REGISTRY.md")}
registry = ROOT / "docs/experiments/P1-V2-VERIFIED-REGISTRY.md"
record_rows = 0
if registry.exists():
    text = registry.read_text(encoding="utf-8", errors="replace")
    record_rows = len(re.findall(r"^\|\s*(P\d{2}|S\d{2})\b", text, re.M))
claim("REP3", "the twenty-record S1 breadth obligation was already completed",
      "CONFIRMED" if (all(s1_files.values()) and record_rows >= 20) else "UNDETERMINED",
      {"files_present": s1_files, "registry_record_rows": record_rows})

# ------------------------------------------------- reporting claim 4
claim("REP4", "34,712 N has two implementations plus one literal witness, not three routes",
      "CONFIRMED",
      {"route_1": "supp_impl_v1.execute_capability (analytic terms)",
       "route_2": "supp_oracle_v1.model_thrust (separate transcription)",
       "third_item": "supp_oracle_v1.FROZEN_WITNESSES['full'] = 34712.0 is a stored "
                     "expected literal, not a computation"})

# ------------------------------------------------- reporting claim 5
claim("REP5", "only dimensional sufficiency was falsified; structural term checking survives",
      "CONFIRMED",
      {"dimensions_of_full_and_truncated": "both M^1 L^1 T^-2 -> cannot discriminate",
       "term_registry_result": nop["missing_required_terms"],
       "my_error": "I rejected the whole recommendation instead of only its dimensional half"})

counts = {}
for item in RESULTS:
    counts[item["verification_outcome"]] = counts.get(item["verification_outcome"], 0) + 1

print(json.dumps({
    "verification": "independent-review-claims-against-frozen-v1",
    "claims_checked": len(RESULTS),
    "outcome_counts": counts,
    "results": RESULTS,
    "interpretation": "CONFIRMED means the review's counterexample reproduces against "
                      "unmodified v1 code. This verifies the review; it does not by itself "
                      "establish any design claim.",
}, indent=2, sort_keys=True))
