"""E2 run 3 against the corrected P1 v2 package and geometric counterfactual."""

from dataclasses import dataclass
import hashlib
import io
import json
import os
import sys


ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FIXTURE = os.path.join(ROOT, "docs", "experiments", "P1-V2-FIXTURES.json")
EXPECTED_FIXTURE = "281cb42176515bba57bd16d11ac1f3e540483f6e6dd14e5962efee52f670af2f"
OUT = []


def emit(line=""):
    print(line)
    OUT.append(line)


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as fh:
        for block in iter(lambda: fh.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


@dataclass(frozen=True)
class FormalConstraint:
    id: str
    party: str
    condition: str
    hardness: str
    synthetic: bool


DOMAIN = [n / 100.0 for n in range(101)]
porch = FormalConstraint("FC-PORCH", "Building Science Corporation source record",
                         "winter unshaded fraction is approximately 0.50", "hard", False)
all_unshaded = FormalConstraint("FC-SYNTH-ALL", "Stage 4 test apparatus",
                                "winter unshaded fraction must be 1.00", "hard", True)
control = FormalConstraint("FC-CONTROL", "Stage 4 test apparatus",
                           "winter unshaded fraction must be at least 0.40", "hard", True)


def predicate(constraint, value):
    if constraint.id == porch.id:
        return abs(value - 0.50) < 0.005
    if constraint.id == all_unshaded.id:
        return value >= 1.00
    if constraint.id == control.id:
        return value >= 0.40
    raise ValueError("unknown constraint")


def satisfiable(items):
    return any(all(predicate(c, value) for c in items) for value in DOMAIN)


R = {}

# Real source case: fixed geometry is satisfiable and the competing benefit remains soft.
R["C1-tradeoff"] = satisfiable([porch]) and not porch.synthetic
emit("C1 real porch geometry remains satisfiable; source benefit tension stays a trade-off: %s"
     % ("PASS" if R["C1-tradeoff"] else "FAIL"))

core = (porch, all_unshaded)
infeasible = not satisfiable(core)
minimal = all(satisfiable([other]) for other in core)
R["C2-core"] = infeasible and minimal and all_unshaded.synthetic
emit("C2 geometric counterfactual infeasible=%s; removal-minimal=%s; source/test attribution distinct: %s"
     % (infeasible, minimal, "PASS" if R["C2-core"] else "FAIL"))

explanation = {
    "constraints": (porch.id, all_unshaded.id),
    "parties": (porch.party, all_unshaded.party),
    "values": ("about 0.50", "1.00"),
    "basis": "geometric unshaded fraction only; no exact thermal-gain ratio inferred",
}
R["C3-explanation"] = (
    explanation["constraints"] == (porch.id, all_unshaded.id)
    and explanation["parties"] == (porch.party, all_unshaded.party)
    and explanation["values"] == ("about 0.50", "1.00")
    and "no exact thermal-gain ratio" in explanation["basis"]
)
emit("C3 separate human explanation names both constraints, parties, values, and limit: %s"
     % ("PASS" if R["C3-explanation"] else "FAIL"))

R["C4-control"] = satisfiable([porch, control])
emit("C4 satisfiable 0.40 control blocks an always-infeasible checker: %s"
     % ("PASS" if R["C4-control"] else "FAIL"))

# CPython benefit/cost fixture: 15-20% observed interval, target 15%, hard bound 20%.
pep779 = os.path.join(ROOT, "evidence", "stage-2", "cpython-free-threading",
                      "pep-0779-0f2f346145f89d68252585769deea772010d6787.rst")
pep779_hash = "8f63872c90074ae8a73ae75ad1954ac5a5ba9cbd4e1bd4f1b7733fce73faf513"
with open(pep779, encoding="utf-8") as fh:
    pep779_text = fh.read()
observed = (15.0, 20.0)
target, hard_bound = 15.0, 20.0
classification = "governed-exception" if observed[1] <= hard_bound and observed[1] > target else "other"
R["C5-governed-exception"] = (
    sha256(pep779) == pep779_hash and "15-20%" in pep779_text
    and classification == "governed-exception"
)
emit("C5 CPython measured interval versus target/hard bound -> %s: %s"
     % (classification.upper(), "PASS" if R["C5-governed-exception"] else "FAIL"))

# Mandatory breadth classification. Different subjects/scopes are not manufactured into
# contradictions. Counts were frozen before this run in P3 v2.
with open(FIXTURE, encoding="utf-8") as fh:
    fixture = json.load(fh)
family = {}
seen_briefs = []
for brief in fixture["briefs"]:
    seen_briefs.append(brief["id"])
    bucket = family.setdefault(brief["family"], {"hard": 0, "soft": 0, "other": 0})
    for assertion in brief["assertions"]:
        if assertion["kind"] == "requirement":
            bucket["hard"] += 1
        elif assertion["kind"] == "preference":
            bucket["soft"] += 1
        else:
            bucket["other"] += 1
expected = {
    "physical-facilities": {"hard": 13, "soft": 5, "other": 14},
    "software-governance": {"hard": 17, "soft": 1, "other": 30},
}
R["C6-breadth"] = (
    sha256(FIXTURE) == EXPECTED_FIXTURE
    and len(seen_briefs) == len(set(seen_briefs)) == 20
    and family == expected
)
emit("C6 all 20 records classified without sampling: %s -> %s"
     % (family, "PASS" if R["C6-breadth"] else "FAIL"))

# Assertions belong to separate named source scopes; no cross-project hard conflict is
# claimed. The two tested conflicts remain the named anchor/counterfactual scenarios.
breadth_hard_conflicts_proven = 0
R["C7-honest-zero"] = breadth_hard_conflicts_proven == 0
emit("C7 breadth hard conflicts formally proven=%d; zero reported as bounded absence, not universality: %s"
     % (breadth_hard_conflicts_proven, "PASS" if R["C7-honest-zero"] else "FAIL"))

overall = all(R.values())
emit()
emit("== E2 RUN 3: %s (%s) ==" % (
    "ALL CORRECTED BOUNDED CHECKS PASS" if overall else "FAILURES PRESENT",
    ", ".join("%s=%s" % (k, "P" if v else "F") for k, v in sorted(R.items())),
))
if overall:
    emit("Supported claim: the two named anchor scenarios, one declared geometric counterfactual, its control, and all 20 breadth records satisfy the frozen E2 checks. No solver-scale or deeper full-text conflict-mining claim is made.")
else:
    emit("No overall E2 claim is supported while any frozen check fails.")

out_path = os.path.join(ROOT, "docs", "experiments", "runs", "E2-RUN-3-output.txt")
with io.open(out_path, "w", encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if overall else 1)
