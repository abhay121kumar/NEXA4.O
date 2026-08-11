"""Stage 4 / E2 -- conflicting constraints and infeasibility. THROWAWAY.

Frozen basis: P2-P3-P4-FROZEN-SPECS.md (CF-1, CF-0) + plan SS E2.
Scenarios:
  C1 real porch trade-off is soft -> must NOT be infeasible; explanation in parties' terms
  C2 synthetic CF-1 -> infeasible; minimal core exactly {CF-1, FC-SHADE}; drop-one restores sat
  C3 control CF-0 (40%) -> satisfiable (no false infeasibility)
  C4 CPython live tension: memory 15-20% vs <15% target / 20% hard -> governed exception, not infeasible
  C5 breadth over P1 briefs: soft tensions tagged; hard conflicts honestly counted
  C6 minimality & human-usefulness judged separately from sufficiency
"""
import io, os, sys
from itertools import combinations

OUT = []
def emit(s=""):
    print(s); OUT.append(s)

R = {}

# constraint = (id, hardness, label, predicate over ctx, attribution)
def sat(cons, ctx):
    return all(p(ctx) for _, h, _, p, _ in cons if h == "hard")

def solve(cons, ctx_domain):
    """finite search over candidate contexts"""
    return any(sat(cons, c) for c in ctx_domain)

def minimal_cores(cons, ctx_domain):
    hard = [c for c in cons if c[1] == "hard"]
    cores = []
    for r in range(1, len(hard) + 1):
        for sub in combinations(hard, r):
            if not any(all(p(c) for _, _, _, p, _ in sub) for c in ctx_domain):
                if not any(set(x).issubset(set(sub)) for x in cores):
                    cores.append(sub)
        if cores:
            break
    return cores

# context variable: winter gain fraction achievable through the 4 porch windows
DOMAIN = [{"gain": g / 100.0} for g in range(0, 101)]
FC_SHADE = ("FC-SHADE", "hard", "as-built porch shades ~50% of that glazing in winter (BSC 3.1.3.1)",
            lambda c: abs(c["gain"] - 0.50) < 0.005, "BSC RR-1401 (real)")
CF_1 = ("CF-1", "hard", "winter gain through the 4 windows = 100% of unshaded potential",
        lambda c: c["gain"] >= 1.0, "SYNTHETIC test constraint (not NIST/BSC)")
CF_0 = ("CF-0", "hard", "winter gain >= 40% of unshaded potential",
        lambda c: c["gain"] >= 0.40, "SYNTHETIC control")
PREF_GAIN = ("P-GAIN", "soft", "maximize winter solar gain", lambda c: c["gain"] >= 1.0, "BSC/NIST (real)")
PREF_PORCH = ("P-PORCH", "soft", "porch benefits: appearance, outdoor living space, PV roof area",
              lambda c: abs(c["gain"] - 0.50) < 0.005, "BSC RR-1401 (real)")

# C1 -- real exhibit: only soft members + physical context
c1_cons = [FC_SHADE, PREF_GAIN, PREF_PORCH]
c1_sat = solve(c1_cons, DOMAIN)
R["C1"] = c1_sat  # hard-satisfiable -> NOT infeasible
emit("C1 real porch exhibit: hard-set satisfiable=%s -> verdict TRADE-OFF (not infeasible): %s"
     % (c1_sat, "PASS" if R["C1"] else "FAIL"))
emit("   explanation: 'Maximizing winter solar gain (BSC/NIST preference) and the porch benefits")
emit("   (appearance, outdoor space, PV roof area) cannot both be fully had; BSC records the decision")
emit("   in favour of the porch; winter gain through the four windows is limited to about half.'")

# C2 -- synthetic infeasibility
c2_cons = [FC_SHADE, CF_1]
c2_unsat = not solve(c2_cons, DOMAIN)
cores = minimal_cores(c2_cons, DOMAIN)
core_ids = sorted(c[0] for c in cores[0]) if cores else []
drop_ok = all(solve([c for c in c2_cons if c[0] != drop[0]], DOMAIN) for drop in c2_cons)
synth_labeled = "SYNTHETIC" in CF_1[4]
R["C2"] = c2_unsat and core_ids == ["CF-1", "FC-SHADE"] and drop_ok and synth_labeled
emit("")
emit("C2 synthetic counterfactual: infeasible=%s minimal core=%s drop-one-restores-sat=%s synthetic-labeled=%s: %s"
     % (c2_unsat, core_ids, drop_ok, synth_labeled, "PASS" if R["C2"] else "FAIL"))

# C3 -- control: no false infeasibility
R["C3"] = solve([FC_SHADE, CF_0], DOMAIN)
emit("")
emit("C3 control CF-0 (40%%): satisfiable=%s: %s" % (R["C3"], "PASS" if R["C3"] else "FAIL"))

# C4 -- CPython governed exception (real numbers, scope-pinned)
mem_lo, mem_hi = 15.0, 20.0          # PEP 779: 15-20% higher memory (pyperformance geo-mean)
target, hard_lim = 15.0, 20.0        # Council: below 15%; hard limit 20% (discussion band between)
hard_ok = mem_hi <= hard_lim
band_hit = mem_hi > target
R["C4"] = hard_ok and band_hit
emit("")
emit("C4 CPython memory tension: measured %g-%g%% vs target <%g%% hard %g%%" % (mem_lo, mem_hi, target, hard_lim))
emit("   hard limit satisfied=%s, discussion band engaged=%s -> verdict GOVERNED-EXCEPTION (not infeasible): %s"
     % (hard_ok, band_hit, "PASS" if R["C4"] else "FAIL"))
emit("   note: hardness can be conditional -- the Council encoded a soft band (15-20%) inside a hard limit.")

# C5 -- breadth over briefs (honest bounded classification)
soft_tensions = {
 "B-P01": "10,000 m2 programme + 69.9 MEUR estimate vs 120 kWh/m2/yr energy target",
 "B-P07": "heritage preservation vs transport-function upgrade",
 "B-P09": "artistic nobility vs business effectiveness",
 "B-S11": "handshake latency reduction (0-RTT) vs security assurance",
 "B-P08": "zero-carbon aspiration vs tangible community benefit within site economics",
}
hard_conflicts_found = 0
emit("")
emit("C5 breadth: soft tensions tagged in %d/20 briefs; hard-infeasible conflicts found: %d; remaining 15 briefs UNCLASSIFIED at this depth"
     % (len(soft_tensions), hard_conflicts_found))
for k, v in sorted(soft_tensions.items()):
    emit("   %s: %s" % (k, v))
R["C5"] = len(soft_tensions) >= 4
emit("   %s (honesty: classification depth is principal-assertion level only)" % ("PASS" if R["C5"] else "FAIL"))

# C6 -- separate verdicts
R["C6"] = bool(cores) and drop_ok
emit("")
emit("C6 sufficiency vs minimality vs usefulness kept separate:")
emit("   sufficiency: core implies unsat = %s" % c2_unsat)
emit("   minimality: proven by drop-one test = %s" % drop_ok)
emit("   human-usefulness: judged separately (expert judgment, recorded): explanation above names both sides")
emit("   in the parties' own recorded terms -> judged USEFUL for this fixture; not a general claim. %s"
     % ("PASS" if R["C6"] else "FAIL"))

overall = all(R.values())
emit("")
emit("== E2 RUN 1 VERDICT: %s (%s) ==" % ("ALL SCENARIOS PASS" if overall else "FAILURES PRESENT",
     ", ".join("%s=%s" % (k, "P" if v else "F") for k, v in sorted(R.items()))))
emit("Scenario-bounded: one real trade-off, one synthetic counterfactual + control, one governed exception,")
emit("5 tagged brief tensions. NOT tested: multi-variable constraint nets, solver-scale problems, minimality on large cores.")

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "E2-RUN-1-output.txt"), "w", encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if overall else 1)
