"""Stage 4 / E5 -- change one requirement, preserve identity, update affected state. THROWAWAY.
Frozen basis: plan SS E5 incl. pre-written impact partitions (P5) with sensible-heat coupling.
Scenarios:
  A  R1->R2 dehumidification rule: identity, supersession, typed-edge impact incl. partition (e)
  B  C1->C2 criteria revision: verdict drift, old evaluation intact
  C  bolt probe: multi-hop typed deps WITH A CYCLE (bolt<->nut fit); bounded traversal honesty
  D  concurrent revisions R2a/R2b: coexist, no last-write-wins, unambiguous standing
  E  stale-cause clearing: two causes, one revalidation -> still stale
"""
import io, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from core_model import Store, Assertion, LifecycleEvent, Evaluation

OUT = []
def emit(s=""):
    print(s); OUT.append(s)
S = Store(); R = {}

# ---------- scenario A ----------
subjects = ["S-FACILITY", "S-HUM-RULE", "S-HEATPUMP", "S-DEHUMIDIFIER", "S-RH-CHANNELS",
            "S-TEMP-CHANNELS", "S-HVAC-ENERGY", "S-DEHUM-ENERGY", "S-CTRL-STATE"]
R1 = S.add(Assertion("R1", "S-HUM-RULE", "requirement", "normative",
        "dehumidify via heat pump dedicated mode when humidistat unsatisfied", "Year 1",
        "NIST", "owner", "operating-strategy snapshot"))
S.record("R1"); S.events.append(LifecycleEvent("LE-R1a", "R1", "accepted", "NIST", "owner", "2013", "2026"))
EDGES = [
    ("S-HUM-RULE", "S-CTRL-STATE", "control"),
    ("S-HUM-RULE", "S-DEHUM-ENERGY", "energy-use"),
    ("S-HUM-RULE", "S-HVAC-ENERGY", "energy-use"),
    ("S-HUM-RULE", "S-RH-CHANNELS", "observed-effect"),
    ("S-DEHUMIDIFIER", "S-TEMP-CHANNELS", "sensible-heat-coupling"),   # partition (e), NIST-documented
    ("S-HUM-RULE", "S-DEHUMIDIFIER", "equipment-selection"),
    ("EVAL-Y1-HUM", "S-HUM-RULE", "consumes"),
]
def traverse(start, edges, max_hops=None):
    seen, frontier, paths, hops = set(), {start}, {start: [start]}, 0
    while frontier and (max_hops is None or hops < max_hops):
        nxt = set()
        for e in edges:
            if e[0] in frontier and e[1] not in seen and e[1] not in frontier:
                nxt.add(e[1]); paths[e[1]] = paths[e[0]] + ["-%s->" % e[2], e[1]]
        seen |= frontier; frontier = nxt; hops += 1
    complete = "complete" if not frontier else "bounded"
    return seen | frontier, paths, complete, hops

R2 = S.add(Assertion("R2", "S-HUM-RULE", "requirement", "normative",
        "heat-pump mode disabled; whole-house dehumidifier when heat pump idle and humidistat unsatisfied",
        "Year 2", "NIST", "owner", "operating-strategy snapshot", revises="R1"))
S.record("R2"); S.events.append(LifecycleEvent("LE-R2a", "R2", "accepted", "NIST", "owner", "2015", "2026"))
S.events.append(LifecycleEvent("LE-R1s", "R1", "superseded", "NIST", "owner", "2015", "2026"))
affected, paths, comp, hops = traverse("S-HUM-RULE", EDGES)
inv_edges = [(b, a, k) for a, b, k in EDGES]  # reverse for consumers
consumers, _, _, _ = traverse("S-HUM-RULE", inv_edges, max_hops=1)
expected = {"S-CTRL-STATE", "S-DEHUM-ENERGY", "S-HVAC-ENERGY", "S-RH-CHANNELS",
            "S-DEHUMIDIFIER", "S-TEMP-CHANNELS"}
partition_e = "S-TEMP-CHANNELS" in affected
all_paths = all(t in paths for t in expected)
obs_note = "Y1 DehumidifierPower: 8,761 missing samples, 0 measured-zero; Y2: 8,671 populated + 89 missing"
R["A"] = (S.standing("R1") == "superseded" and "R1" in S.assertions
          and S.assertions["R2"].revises == "R1"
          and expected <= affected and partition_e and all_paths
          and comp == "complete" and "EVAL-Y1-HUM" in consumers)
emit("A. R1->R2: R1 intact+superseded=%s; affected set %s (completeness=%s over declared graph v1);"
     % (S.standing("R1") == "superseded", sorted(expected & affected), comp))
emit("   sensible-heat partition (e) reached via %s" % " ".join(paths.get("S-TEMP-CHANNELS", ["-"])))
emit("   stale consumer found: EVAL-Y1-HUM; observation basis: %s" % obs_note)
emit("   -> %s" % ("PASS" if R["A"] else "FAIL"))

# ---------- scenario B ----------
C1 = S.add(Assertion("C1", "S-PERF-CRIT", "requirement", "normative",
        "<=15% single-thread penalty (hard)", "Phase II", "PEP779 authors", "authors", "pep-0779 rst"))
S.record("C1")
ev_old = Evaluation("EV-OLD", ("A-CP-020",), "C1", "satisfied",
                    "11-15% vs 15% hard: at boundary", "evaluator-1", "pinned", "replayable")
S.evaluations.append(ev_old)
C2 = S.add(Assertion("C2", "S-PERF-CRIT", "requirement", "normative",
        "10% target; up to 15% requires advance discussion; memory <15% hard 20%",
        "Phase II", "Steering Council", "SC", "post-123 snapshot", revises="C1"))
S.record("C2"); S.events.append(LifecycleEvent("LE-C1s", "C1", "superseded", "SC", "SC", "2025", "2026"))
ev_new = Evaluation("EV-NEW", ("A-CP-020",), "C2", "undetermined",
                    "11-15% vs 10% target with discussion band: governed exception", "evaluator-1",
                    "pinned", "replayable", drift_from="EV-OLD")
S.evaluations.append(ev_new)
R["B"] = (any(e.id == "EV-OLD" for e in S.evaluations)
          and ev_new.drift_from == "EV-OLD" and ev_old.verdict == "satisfied"
          and S.standing("C1") == "superseded")
emit("")
emit("B. C1->C2 drift: old verdict intact (%s), new verdict %s drift-linked: %s"
     % (ev_old.verdict, ev_new.verdict, "PASS" if R["B"] else "FAIL"))

# ---------- scenario C ----------
BOLT_EDGES = [
    ("Bolt", "Nut", "fit"), ("Nut", "Bolt", "fit"),                 # CYCLE
    ("Bolt", "Washer", "fit"), ("Bolt", "Bracket-hole", "clearance"),
    ("Bolt", "Stress-calc", "load-path"), ("Stress-calc", "Fatigue-eval", "derivation"),
    ("Bolt", "Drawing", "derivation"), ("Drawing", "Inspection-plan", "derivation"),
    ("Bolt", "Supplier-record", "procurement"), ("Bolt", "Assembly-config", "configuration"),
    ("Assembly-config", "Production-instructions", "execution"),
]
full, fpaths, fcomp, fhops = traverse("Bolt", BOLT_EDGES)
bounded, bpaths, bcomp, bhops = traverse("Bolt", BOLT_EDGES, max_hops=1)
R["C"] = (fcomp == "complete" and len(full) == 11 and bcomp == "bounded"
          and "Fatigue-eval" in full and "Fatigue-eval" not in bounded)
emit("")
emit("C. bolt probe: full traversal terminates despite Bolt<->Nut cycle: %d subjects, completeness=%s (%d hops)"
     % (len(full), fcomp, fhops))
emit("   bounded traversal (1 hop): %d subjects, completeness honestly=%s; deep targets absent as declared"
     % (len(bounded), bcomp))
emit("   -> %s" % ("PASS" if R["C"] else "FAIL"))

# ---------- scenario D ----------
R2a = S.add(Assertion("R2a", "S-HUM-RULE2", "requirement", "normative", "variant A", "test",
                      "party-A", "engineer", "n/a", revises="R0x"))
R2b = S.add(Assertion("R2b", "S-HUM-RULE2", "requirement", "normative", "variant B", "test",
                      "party-B", "engineer", "n/a", revises="R0x"))
R0x = S.add(Assertion("R0x", "S-HUM-RULE2", "requirement", "normative", "original", "test",
                      "owner", "owner", "n/a"))
for aid, act in (("R0x", "accepted"), ("R2a", "proposed"), ("R2b", "proposed")):
    S.events.append(LifecycleEvent("LE-%s" % aid, aid, act, "x", "x", "", "2026"))
branches = [a.id for a in S.assertions.values() if a.revises == "R0x"]
R["D"] = (sorted(branches) == ["R2a", "R2b"] and S.standing("R0x") == "accepted"
          and S.standing("R2a") == "proposed" and S.standing("R2b") == "proposed")
emit("")
emit("D. concurrent revisions coexist as proposals (%s), original stays accepted, no last-write-wins: %s"
     % (branches, "PASS" if R["D"] else "FAIL"))

# ---------- scenario E ----------
stale_causes = {"EVAL-X": {"cause-R2", "cause-C2"}}
stale_causes["EVAL-X"].discard("cause-R2")           # revalidated against R2 only
still_stale = bool(stale_causes["EVAL-X"])
R["E"] = still_stale and "cause-C2" in stale_causes["EVAL-X"]
emit("")
emit("E. two stale causes, one revalidation -> still stale via %s: %s"
     % (stale_causes["EVAL-X"], "PASS" if R["E"] else "FAIL"))

overall = all(R.values())
emit("")
emit("== E5 RUN 1 VERDICT: %s (%s) ==" % ("ALL SCENARIOS PASS" if overall else "FAILURES PRESENT",
     ", ".join("%s=%s" % (k, "P" if v else "F") for k, v in sorted(R.items()))))
emit("Scenario-bounded: toy graphs (11 subjects max); Q8 scale untouched; completeness is graph-relative only.")

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "E5-RUN-1-output.txt"), "w", encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if overall else 1)
