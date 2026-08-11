"""Stage 4 / E3 run 2 -- extended epistemic scenarios beyond run 1. THROWAWAY.
  X1 dispute of EVIDENCE (not of the assertion)
  X2 dispute + supersession simultaneously on one assertion
  X3 'proven' only relative to premises; premise dispute surfaces on the proof
  X4 withdrawal after acceptance, history intact
  X5 bitemporal correction: what-did-we-believe-then vs now
"""
import io, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from core_model import Store, Assertion, Evidence, Dispute, LifecycleEvent, Qty

OUT = []
def emit(s=""):
    print(s); OUT.append(s)
S = Store(); R = {}

# X1: challenge the EVIDENCE for A-CP-020's 14% adjustment, not the assertion
a20 = S.add(Assertion("A-CP-020", "S-CP-OVERHEAD", "observation", "factual",
        "overhead 11%; 14% after cycle-GC adjustment; 15% best estimate", "Cascade Lake",
        "Faster CPython", "own measurement", "discussion-26503"))
S.record("A-CP-020")
ev = Evidence("EV-20", "A-CP-020", "supports", "benchmark", "adjusted figures", "discussion-26503")
S.evidence.append(ev)
S.disputes.append(Dispute("D-EV-01", "EV-20", "hypothetical reviewer",
                          "adjustment method questioned", "", "not-established-in-bounded-corpus"))
ev_disputed = [d for d in S.disputes if d.challenges == "EV-20"]
assertion_not_disputed = not S.disputes_for("A-CP-020")
R["X1"] = bool(ev_disputed) and assertion_not_disputed and S.standing("A-CP-020") == "recorded"
emit("X1 dispute attaches to evidence, assertion untouched: %s" % ("PASS" if R["X1"] else "FAIL"))

# X2: supersede A-CP-014 while its dispute stays open
a14 = S.add(Assertion("A-CP-014", "S-CP-OVERHEAD", "observation", "factual",
        "overhead 6%/5%", "pyperformance 1.0.6 baseline 018be4c", "PEP author", "own measurement", "pep-0703 rst"))
S.record("A-CP-014")
S.disputes.append(Dispute("D-CP-001", "A-CP-014", "Faster CPython", "generality", "A-CP-020",
                          "not-established-in-bounded-corpus"))
rev = S.add(Assertion("A-CP-014-R2", "S-CP-OVERHEAD", "observation", "factual",
        "overhead figures superseded by later measurement round", "later revision", "PEP author",
        "own measurement", "pep-0703 rst", revises="A-CP-014"))
S.record("A-CP-014-R2")
S.events.append(LifecycleEvent("LE-X2", "A-CP-014", "superseded", "PEP author", "authorship", "", "2026-08-06"))
R["X2"] = (S.standing("A-CP-014") == "superseded" and bool(S.disputes_for("A-CP-014"))
           and "A-CP-014" in S.assertions and rev.revises == "A-CP-014")
emit("X2 superseded AND still disputed, both visible, record intact: %s" % ("PASS" if R["X2"] else "FAIL"))

# X3: proof relative to premises; premise is assumed AND disputed
prem = S.add(Assertion("A-PREM", "S-MODEL-WORLD", "assumption", "factual",
        "premise: workload mix W represents production", "formal model", "analyst", "analyst", "note"))
S.record("A-PREM")
proof = S.add(Assertion("A-PROOF", "S-CLAIM", "observation", "factual",
        "under premise A-PREM, property P holds", "formal model", "analyst", "analyst", "note",
        derives_from=("A-PREM",)))
S.record("A-PROOF")
S.evidence.append(Evidence("EV-PF", "A-PROOF", "supports", "formal-proof", "machine-checked", "note"))
S.disputes.append(Dispute("D-PREM", "A-PREM", "reviewer", "not representative", "", "not-established-in-bounded-corpus"))
proofs_with_disputed_premises = [a.id for a in S.assertions.values()
    if any(e.bears_on == a.id and e.method_class == "formal-proof" for e in S.evidence)
    and any(S.disputes_for(d) for d in a.derives_from)]
R["X3"] = proofs_with_disputed_premises == ["A-PROOF"] and not S.disputes_for("A-PROOF")
emit("X3 'proven' stays relative: premise dispute surfaces on the proof via derives-from, proof itself undisputed: %s"
     % ("PASS" if R["X3"] else "FAIL"))

# X4: withdrawal after acceptance
w = S.add(Assertion("A-W", "S-W", "requirement", "normative", "temporary rule", "test", "owner", "owner", "note"))
for act in ("recorded", "accepted", "withdrawn"):
    S.events.append(LifecycleEvent("LE-W-" + act, "A-W", act, "owner", "owner", "", "2026-08-06"))
hist = [e.action for e in S.events if e.assertion == "A-W"]
R["X4"] = S.standing("A-W") == "withdrawn" and hist == ["recorded", "accepted", "withdrawn"] and "A-W" in S.assertions
emit("X4 accepted-then-withdrawn, full history retained: %s" % ("PASS" if R["X4"] else "FAIL"))

# X5: bitemporal correction
o1 = S.add(Assertion("A-OBS-V1", "S-CHAN", "observation", "factual", "value 100 Wh", "hour H",
                     "custodian", "custody", "file", Qty(100, "Wh"), valid_time="2013-07-02T14:00-04:00",
                     record_time="2026-08-05"))
S.record("A-OBS-V1", rec="2026-08-05")
o2 = S.add(Assertion("A-OBS-V2", "S-CHAN", "observation", "factual", "value 90 Wh (corrected: unit fault)",
                     "hour H", "custodian", "custody", "file", Qty(90, "Wh"),
                     valid_time="2013-07-02T14:00-04:00", record_time="2026-08-06", revises="A-OBS-V1"))
S.record("A-OBS-V2", rec="2026-08-06")
S.events.append(LifecycleEvent("LE-X5", "A-OBS-V1", "superseded", "custodian", "custody", "", "2026-08-06"))
def as_of(record_time):
    ids = [a for a in S.assertions.values() if a.subject == "S-CHAN" and a.record_time <= record_time]
    live = [a for a in ids if not any(b.revises == a.id and b.record_time <= record_time for b in ids)]
    return sorted(x.id for x in live)
R["X5"] = as_of("2026-08-05") == ["A-OBS-V1"] and as_of("2026-08-06") == ["A-OBS-V2"] \
          and S.assertions["A-OBS-V1"].qty.magnitude == 100
emit("X5 bitemporal: believed-then=%s, believed-now=%s, old value intact: %s"
     % (as_of("2026-08-05"), as_of("2026-08-06"), "PASS" if R["X5"] else "FAIL"))

overall = all(R.values())
emit("")
emit("== E3 RUN 2 VERDICT: %s (%s) ==" % ("ALL SCENARIOS PASS" if overall else "FAILURES PRESENT",
     ", ".join("%s=%s" % (k, "P" if v else "F") for k, v in sorted(R.items()))))
emit("Scenario-bounded: five targeted edge scenarios on toy records; concurrency and scale untested.")

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "E3-RUN-2-output.txt"), "w", encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if overall else 1)
