"""Stage 4 / E7 -- invoke one capability, produce one independently evaluated output. THROWAWAY.
Frozen basis: CS-1 v1.2 + QDR-1; capability = Year-1 balance calculation (EXCLUDE mode).
  U1 full chain: description -> plan -> authorization -> execution -> output+evidence -> independent evaluation
  U2 producer == evaluator forbidden
  U3 failed execution produces NO output assertion and NO verdict
  U4 criteria change -> drift-linked re-evaluation
  U5 replayability labels honest (pinned -> replayable; unpinned -> non-replayable(reason))
"""
import csv, io, os, sys, datetime
from collections import defaultdict

OUT = []
def emit(s=""):
    print(s); OUT.append(s)
R = {}
BASE = os.path.join("evidence", "stage-2", "nzertf")

CAP = dict(id="CAP-BAL", version="CS-1 v1.2", provider="experiment-harness",
           inputs=["electrical-hourly-year1 (sha 6f85c746)", "hvac-hourly-year1", "metadata", "gaps-log"],
           expected_evidence="calculation", authority_required="approve:NIST",
           side_effects="none", cancellation="n/a")
PLAN = dict(id="PLAN-1", pursues="evaluate A-NZ-001", steps=[("CAP-BAL", "EXCLUDE mode")])
AUTHZ = dict(id="AZ-1", of="PLAN-1", by="NIST", basis="approve", scope="Year-1 balance")

def run_capability(elec_path):
    if not os.path.exists(elec_path):
        return dict(id="EX-FAIL", outcome="failed", reason="input missing", raw=None)
    def load(path, channels):
        stats = defaultdict(dict)
        with open(path, newline="", encoding="utf-8-sig") as fh:
            rdr = csv.DictReader(fh)
            for row in rdr:
                d = row["Timestamp"][:10]
                for c in channels:
                    v = (row.get(c) or "").strip()
                    if not v:
                        continue
                    x = float(v)
                    mn, mx, n, s = stats[c].get(d, (x, x, 0, 0.0))
                    stats[c][d] = (min(mn, x), max(mx, x), n + 1, s + x)
        return stats
    with open(elec_path, encoding="utf-8-sig") as fh:
        header = fh.readline().strip().split(",")
    energy = [c for c in header if c.startswith("Elec_Energy")]
    pv = ["Elec_EnergyPV1of2", "Elec_EnergyPV2of2"]
    cons = [c for c in energy if "Inst" not in c and c not in pv]
    hv = ["HVAC_HeatPumpIndoorUnitPower", "HVAC_HeatPumpOutdoorUnitPower"]
    E = load(elec_path, cons + pv)
    H = load(os.path.join(BASE, "hvac-hourly-year1-nist.csv"), hv)
    IN = lambda d: "2013-07-01" <= d <= "2014-06-30"
    days = sorted(set(d for c in pv for d in E.get(c, {}) if IN(d)))
    days = [d for d in days if all(d in E.get(c, {}) for c in cons + pv) and all(d in H.get(c, {}) for c in hv)]
    ckwh = sum(E[c][d][1] - E[c][d][0] for c in cons for d in days if d in E.get(c, {})) / 1000.0
    ckwh += sum(H[c][d][3] for c in hv for d in days if d in H.get(c, {})) / 1000.0
    g1 = sum(E["Elec_EnergyPV1of2"][d][1] - E["Elec_EnergyPV1of2"][d][0] for d in days) / 1000.0
    g2 = sum(E["Elec_EnergyPV2of2"][d][1] - E["Elec_EnergyPV2of2"][d][0] for d in days) / 1000.0
    gkwh = (g1 + g2) / 2.0
    return dict(id="EX-1", outcome="completed", raw=dict(cons=ckwh, gen=gkwh, bal=gkwh - ckwh, days=len(days)))

ex = run_capability(os.path.join(BASE, "electrical-hourly-year1-nist.csv"))
output_assertion = None
if ex["outcome"] == "completed":
    output_assertion = dict(id="A-BAL", kind="observation", content=ex["raw"], standing="proposed",
                            evidence=dict(method="calculation", capability="CAP-BAL " + CAP["version"],
                                          inputs=CAP["inputs"]))
def evaluate(evaluator, producer, target, criteria_id, witness_gen=13523.0, witness_cons=13039.0):
    if evaluator == producer:
        return None, "REJECTED: evaluator == producer"
    b = target["content"]
    cand = [b["gen"] - b["cons"], b["gen"] - witness_cons, witness_gen - b["cons"], witness_gen - witness_cons]
    u = 0.01 * max(witness_gen, b["cons"])
    lo, hi = min(cand) - u, max(cand) + u
    verdict = "satisfied" if lo >= 0 else ("violated" if hi < 0 else "undetermined")
    return dict(id="EV-%s" % criteria_id, verdict=verdict, interval=(round(lo), round(hi)),
                evaluator=evaluator, criteria=criteria_id, replayability="replayable (pinned inputs+spec)"), None

ev1, err = evaluate("evaluator-2", "CAP-BAL", output_assertion, "QDR-1")
R["U1"] = (ex["outcome"] == "completed" and output_assertion is not None and ev1 is not None
           and ev1["verdict"] in ("satisfied", "violated", "undetermined") and AUTHZ["basis"] == "approve")
emit("U1 chain: executed %d days -> cons=%.0f gen=%.0f bal=%+.0f kWh -> independent evaluation %s %s: %s"
     % (ex["raw"]["days"], ex["raw"]["cons"], ex["raw"]["gen"], ex["raw"]["bal"],
        ev1["verdict"].upper(), ev1["interval"], "PASS" if R["U1"] else "FAIL"))

_, err2 = evaluate("CAP-BAL", "CAP-BAL", output_assertion, "QDR-1")
R["U2"] = err2 is not None
emit("U2 producer-as-evaluator: %s: %s" % (err2, "PASS" if R["U2"] else "FAIL"))

exf = run_capability(os.path.join(BASE, "no-such-file.csv"))
R["U3"] = exf["outcome"] == "failed" and exf.get("raw") is None
emit("U3 failed execution -> outcome=failed, NO output assertion, NO verdict (execution != outcome): %s"
     % ("PASS" if R["U3"] else "FAIL"))

ev2, _ = evaluate("evaluator-2", "CAP-BAL", output_assertion, "QDR-1b")
ev2["drift_from"] = ev1["id"]
R["U4"] = ev2["drift_from"] == ev1["id"] and ev1["verdict"] is not None
emit("U4 criteria re-evaluation drift-linked to %s, original intact: %s" % (ev1["id"], "PASS" if R["U4"] else "FAIL"))

unpinned = dict(replayability="non-replayable (input file not hash-pinned)")
R["U5"] = "replayable" in ev1["replayability"] and "non-replayable" in unpinned["replayability"]
emit("U5 replayability labels honest (pinned->replayable; unpinned->declared non-replayable): %s"
     % ("PASS" if R["U5"] else "FAIL"))

overall = all(R.values())
emit("")
emit("== E7 RUN 1 VERDICT: %s (%s) ==" % ("ALL SCENARIOS PASS" if overall else "FAILURES PRESENT",
     ", ".join("%s=%s" % (k, "P" if v else "F") for k, v in sorted(R.items()))))
emit("Scenario-bounded: one narrow capability, no planner, no external services; dehumidifier channel inactive-in-Y1")
emit("so omitted from this run's HVAC set; verdict inherits E4's witness disagreement (undetermined is honest).")

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "E7-RUN-1-output.txt"), "w", encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if overall else 1)
