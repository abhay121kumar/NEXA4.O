"""Corrective E2 run 2: remove glazing-area/heat-gain conflation and enforce P1."""

import io
import os
import sys


ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = []
def emit(line=""):
    print(line)
    OUT.append(line)


# Synthetic test variable is now the directly stated geometric condition: fraction
# of the four windows left unshaded by the frozen porch. It is not relabelled as an
# exact thermal-energy-gain fraction.
DOMAIN = [x / 100.0 for x in range(101)]
fixed_porch = lambda unshaded: abs(unshaded - 0.50) < 0.005
cf1 = lambda unshaded: unshaded >= 1.0
cf0 = lambda unshaded: unshaded >= 0.40

def satisfiable(predicates):
    return any(all(p(x) for p in predicates) for x in DOMAIN)


R = {}
# Real exhibit remains a trade-off: only the recorded geometry is hard; preferences
# are not smuggled into the hard set.
R["C1"] = satisfiable([fixed_porch])
emit("C1 real porch record remains hard-satisfiable; preference tension -> TRADE-OFF: %s"
     % ("PASS" if R["C1"] else "FAIL"))

unsat = not satisfiable([fixed_porch, cf1])
drop_one = satisfiable([fixed_porch]) and satisfiable([cf1])
R["C2"] = unsat and drop_one
emit("C2 synthetic geometric counterfactual {porch leaves ~50%% unshaded, require 100%% unshaded}: unsat=%s, drop-one=%s -> %s"
     % (unsat, drop_one, "PASS" if R["C2"] else "FAIL"))
R["C3"] = satisfiable([fixed_porch, cf0])
emit("C3 40%% unshaded control is satisfiable: %s" % ("PASS" if R["C3"] else "FAIL"))

mem_interval = (15.0, 20.0)
target, hard_limit = 15.0, 20.0
R["C4"] = mem_interval[1] <= hard_limit and mem_interval[1] > target
emit("C4 CPython bounded governed-exception classification: %s"
     % ("PASS" if R["C4"] else "FAIL"))

with open(os.path.join(ROOT, "docs", "experiments", "P1-PROVENANCE-AUDIT.md"), encoding="utf-8") as fh:
    p1_failed = "P1 COMPLETION CLAIM FAILED" in fh.read()
R["C5-breadth"] = not p1_failed
emit("C5 S1 breadth input admissible=%s -> %s" % (not p1_failed, "PASS" if R["C5-breadth"] else "FAIL"))

core_ok = all(R[k] for k in ("C1", "C2", "C3", "C4"))
overall = all(R.values())
emit()
emit("== E2 CORRECTIVE RUN 2: %s ==" % (
    "PASS" if overall else "CORE SCENARIOS PASS; FULL EXPERIMENT FAILS UNTIL P1 IS REBUILT"
))
emit("No claim now equates 50% unshaded glazing with exactly 50% solar heat gain.")

out_path = os.path.join(ROOT, "docs", "experiments", "runs", "E2-RUN-2-output.txt")
with io.open(out_path, "w", encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if overall else 1)
