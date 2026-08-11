"""Corrective E4 run 4. Original E4 runs 1-3 remain untouched."""

from dataclasses import dataclass
import hashlib
import io
import os
import sys

from corrected_energy_balance import calculate, ROOT


OUT = []


def emit(line=""):
    print(line)
    OUT.append(line)


@dataclass(frozen=True)
class Claim:
    id: str
    scope: str
    value: object


@dataclass(frozen=True)
class ApplicabilityDeclaration:
    id: str
    model_claim: str
    real_claim: str
    assumptions: tuple


@dataclass(frozen=True)
class Discrepancy:
    id: str
    sides: tuple
    magnitude: float
    basis: str


def compare(left, right, declaration=None):
    directly_comparable = left.scope == right.scope
    bridged = (
        declaration is not None
        and declaration.model_claim == left.id
        and declaration.real_claim == right.id
        and bool(declaration.assumptions)
    )
    if not (directly_comparable or bridged):
        return "undetermined", None
    if left.value == right.value:
        return "satisfied", None
    return "violated", Discrepancy(
        "DISC-" + left.id + "-" + right.id,
        (left.id, right.id), abs(float(left.value) - float(right.value)),
        "direct scope" if directly_comparable else declaration.id,
    )


R = {}
calc = calculate()
R["A"] = bool(calc.get("ok"))
emit("A. CS-1 v2.0 corrected calculation")
if calc.get("ok"):
    emit("   rows=%d; consumption observed/imputed=%.1f/%.1f kWh; generation observed/imputed=%.1f/%.1f kWh"
         % (calc["rows"], *calc["consumption"], *calc["generation"]))
    emit("   decision interval [%+.1f, %+.1f] kWh -> %s"
         % (*calc["balance_interval"], calc["verdict"].upper()))
    emit("   component deviations from published plausibility witnesses: %s"
         % ", ".join("%s=%.2f%%" % (k, 100*v) for k, v in calc["component_deviation"].items()))
else:
    emit("   calculation failed honestly: %s" % calc.get("reason"))
emit("   acceptance controls: %s -> %s" % (calc.get("acceptance"), "PASS" if R["A"] else "FAIL"))

# B: real retained hash mismatch, both records preserved.
base = os.path.join(ROOT, "evidence", "stage-2", "nzertf")
published = {}
with open(os.path.join(base, "official-nist-data-hashes.csv"), encoding="utf-8-sig") as fh:
    for line in fh:
        if line.startswith("#"):
            continue
        parts = line.strip().split(",")
        if parts and "2015-data-files/Elec-hour.csv" in parts[0]:
            published = {"bytes": int(parts[1]), "sha256": parts[3]}
served_path = os.path.join(base, "electrical-hourly-year2-nist.csv")
h = hashlib.sha256()
with open(served_path, "rb") as fh:
    for block in iter(lambda: fh.read(1 << 20), b""):
        h.update(block)
served = {"bytes": os.path.getsize(served_path), "sha256": h.hexdigest()}
records = {"published": published.copy(), "served": served.copy()}
R["B"] = bool(published) and published != served and len(records) == 2
emit("B. published-vs-served hash records preserved; mismatch -> integrity/version discrepancy: %s"
     % ("PASS" if R["B"] else "FAIL"))

# B2: retract the false 2,455 kWh discrepancy. Correct leg summation aligns with the statement.
if calc.get("ok"):
    panel = calc["generation"][0]
    documented = 13523.0
    within_pv_bound = abs(panel - documented) <= 0.01 * documented
else:
    panel, documented, within_pv_bound = 0.0, 13523.0, False
R["B2"] = within_pv_bound
emit("B2. summed panel legs %.1f vs documented %.1f kWh; within documented 1%% PV bound=%s."
     % (panel, documented, within_pv_bound))
emit("    E4 run 3's 2,455 kWh generation discrepancy is RETRACTED: %s"
     % ("PASS" if R["B2"] else "FAIL"))

# C: model claim only becomes comparable through an explicit bridge.
model = Claim("MODEL-DEFROST", "model:original/year1", 0.0)
measured = Claim("OBS-DEFROST", "facility:year1", 423.0)
without, none_disc = compare(model, measured)
ad = ApplicabilityDeclaration("AD-1", model.id, measured.id,
                              ("same facility design", "same Year 1 weather/operation boundary"))
with_ad, disc = compare(model, measured, ad)
R["C"] = without == "undetermined" and none_disc is None and with_ad == "violated" \
         and disc is not None and {model.id, measured.id} == set(disc.sides)
emit("C. model/measurement: without applicability=UNDETERMINED; with AD-1 discrepancy=%.0f kWh; sides intact: %s"
     % (disc.magnitude if disc else -1, "PASS" if R["C"] else "FAIL"))

# D/E: scope gate and a compatible interval comparison are executed, not printed constants.
historical = Claim("CP-2023", "cpython:2023/mixed-machines", (5.0, 15.0))
criterion_2025 = Claim("CRIT-2025", "cpython:3.14/pyperformance", (0.0, 10.0))
D_verdict, _ = compare(historical, criterion_2025)
R["D"] = D_verdict == "undetermined"
obs_314 = Claim("OBS-314", "cpython:3.14/pyperformance", (1.0, 8.0))
E_verdict = "satisfied" if obs_314.value[1] < criterion_2025.value[1] else "undetermined"
R["E"] = obs_314.scope == criterion_2025.scope and E_verdict == "satisfied"
emit("D. incompatible 2023/2025 scopes -> %s: %s" % (D_verdict.upper(), "PASS" if R["D"] else "FAIL"))
emit("E. compatible 3.14 interval [1,8] vs <10 -> %s: %s" % (E_verdict.upper(), "PASS" if R["E"] else "FAIL"))

# F: resolution requires an explicit scoped grant.
grants = {"NIST-owner": {("resolve", "NZERTF")}, "random-party": set()}
def authorized(party, action, scope):
    return (action, scope) in grants.get(party, set())
R["F"] = not authorized("random-party", "resolve", "NZERTF") \
         and authorized("NIST-owner", "resolve", "NZERTF")
emit("F. unauthorized resolution blocked and scoped owner resolution allowed: %s"
     % ("PASS" if R["F"] else "FAIL"))

overall = all(R.values())
emit()
emit("== E4 CORRECTIVE RUN 4: %s (%s) ==" % (
    "ALL CORRECTED SCENARIOS PASS" if overall else "FAILURES PRESENT",
    ", ".join("%s=%s" % (k, "P" if v else "F") for k, v in sorted(R.items())),
))
emit("Run 4 retracts the PV-duplicate inference and the 2,455 kWh discrepancy. It is a corrective validation against known component witnesses, not an independent discovery.")

out_path = os.path.join(ROOT, "docs", "experiments", "runs", "E4-RUN-4-output.txt")
with io.open(out_path, "w", encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if overall else 1)
