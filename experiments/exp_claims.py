"""EXPERIMENT CLM: the five disputed claims, tested properly. THROWAWAY.

METHODOLOGY (direct fix for the 7 Aug failure where I hard-coded `return None`):
every claim gets
  (1) a REAL implementation,
  (2) a POSITIVE control that must succeed,
  (3) a NEGATIVE control that must be rejected,
  (4) a DISCRIMINATOR: the function must produce >= 2 distinct outputs over its inputs.
A constant/hard-coded function CANNOT pass a discriminator. If a discriminator fails,
the harness is broken and the claim is unreportable.
"""
import datetime as dt
import io, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from verify_math import Q, DimensionError, qmax, CYCLE, TIME, CYCLE_RATE, dstr

OUT = []
def emit(s=""):
    print(s); OUT.append(s)
R, VERDICT = {}, {}
D = dt.date


def discriminator(name, outputs):
    """A function that cannot vary cannot be a test."""
    distinct = len({repr(o) for o in outputs})
    ok = distinct >= 2
    emit("    discriminator: %d distinct outputs over %d inputs -> %s"
         % (distinct, len(outputs), "OK" if ok else "HARNESS BROKEN (constant function)"))
    return ok


# ================================================================ CLM-B
emit("=== CLM-B: compound applicability across USAGE and CALENDAR ===")
emit("  Real clause (AD 2018-09-10): initial inspection before the blade accumulates")
emit("  20,000 cycles since new, OR within 113 days of the effective date, WHICHEVER LATER.")

class Condition:
    """A threshold in ONE dimension, projectable to a calendar date when possible."""
    def __init__(self, kind, threshold, dimension):
        self.kind, self.threshold, self.dimension = kind, threshold, dimension

    def due_date(self, ref_date, counter_now=None, rate_per_day=None):
        if self.kind == "calendar":
            return ref_date + dt.timedelta(days=self.threshold), "exact"
        if counter_now is None or rate_per_day is None or rate_per_day <= 0:
            return None, "undetermined: usage rate or current counter unknown"
        remaining = self.threshold - counter_now
        if remaining <= 0:
            return ref_date, "already reached"
        return ref_date + dt.timedelta(days=remaining / rate_per_day), "projected via rate"

C_USAGE = Condition("usage", 20000, CYCLE)
C_CAL = Condition("calendar", 113, TIME)
EFF = D(2018, 5, 14)

def compliance_due(counter_now, rate_per_day):
    d1, b1 = C_USAGE.due_date(EFF, counter_now, rate_per_day)
    d2, b2 = C_CAL.due_date(EFF)
    if d1 is None:
        return None, "UNDETERMINED (%s); calendar leg alone = %s" % (b1, d2)
    return max(d1, d2), "later of usage(%s, %s) and calendar(%s)" % (d1, b1, d2)

emit("")
emit("  positive control -- fleet sweep (real engines differ in usage rate):")
fleet = [("ESN-A", 19400, 6.0), ("ESN-B", 12000, 8.5), ("ESN-C", 19990, 2.0),
         ("ESN-D", 20500, 6.0), ("ESN-E", 5000, 10.0), ("ESN-F", 18000, 0.5)]
outs = []
emit("    engine | cycles | cyc/day | compliance due | basis")
for n, c, r in fleet:
    due, basis = compliance_due(c, r)
    outs.append(due)
    emit("    %-6s | %6d | %7.1f | %s | %s" % (n, c, r, due, basis))
posB = all(o is not None for o in outs)
discB = discriminator("CLM-B", outs)

emit("")
emit("  negative control 1 -- naive max(20,000 cycles, 113 days) must be REJECTED:")
try:
    qmax(Q(20000, CYCLE), Q(113, TIME))
    negB1 = False; emit("    accepted -> HARNESS BROKEN")
except DimensionError:
    negB1 = True; emit("    rejected (dimensions [CYCLE] vs [T] not comparable) -> OK")

emit("  negative control 2 -- unknown usage rate must yield UNDETERMINED, not a guess:")
due_unk, basis_unk = compliance_due(19400, None)
negB2 = due_unk is None
emit("    %s -> %s" % (basis_unk, "OK" if negB2 else "HARNESS BROKEN"))

R["CLM-B"] = posB and discB and negB1 and negB2
VERDICT["CLM-B"] = ("My 7-Aug claim 'compound deadline is unrepresentable' was WRONG in form and "
                    "RIGHT in substance: max() across dimensions is genuinely ill-formed (neg-1), "
                    "but the clause IS computable as two dimension-typed conditions projected to "
                    "dates via a usage rate. What the design actually lacked is a usage-rate "
                    "projection with an explicit undetermined path -- not 'no representation'.")
emit("  CLM-B: %s" % ("PASS" if R["CLM-B"] else "FAIL"))

# ================================================================ CLM-D
emit("")
emit("=== CLM-D: per-party applicability (the claim I HARD-CODED on 7 Aug) ===")
emit("  Real clause: 'effective June 7, 2018 to all persons EXCEPT those persons to whom it")
emit("  was made immediately effective by Emergency AD 2018-09-51, issued on April 20, 2018.'")

APPLICABILITY = {
    "rule": "AD-2018-09-51",
    "population": {"model_family": "CFM56-7B", "min_cycles_as_of": (30000, D(2018, 4, 20))},
    "party_classes": [
        {"class": "emergency-recipient", "effective_from": D(2018, 4, 20)},
        {"class": "other-us-operator", "effective_from": D(2018, 6, 7)},
    ],
    "default": None,
}

def effective_from(party_class):
    for pc in APPLICABILITY["party_classes"]:
        if pc["class"] == party_class:
            return pc["effective_from"]
    return APPLICABILITY["default"]

def applies_to(engine, party_class, on_date):
    eff = effective_from(party_class)
    if eff is None:
        return "not-determined: party class outside recorded applicability"
    mc, asof = APPLICABILITY["population"]["min_cycles_as_of"]
    if engine["model_family"] != APPLICABILITY["population"]["model_family"]:
        return "not-applicable: model family"
    if engine["cycles_as_of_%s" % asof.isoformat()] < mc:
        return "not-applicable: below %d cycles as of %s" % (mc, asof)
    return "binding from %s" % eff if on_date >= eff else "not-yet-binding (starts %s)" % eff

cases = [
    (dict(model_family="CFM56-7B", **{"cycles_as_of_2018-04-20": 32000}), "emergency-recipient", D(2018, 5, 1)),
    (dict(model_family="CFM56-7B", **{"cycles_as_of_2018-04-20": 32000}), "other-us-operator", D(2018, 5, 1)),
    (dict(model_family="CFM56-7B", **{"cycles_as_of_2018-04-20": 32000}), "other-us-operator", D(2018, 6, 30)),
    (dict(model_family="CFM56-7B", **{"cycles_as_of_2018-04-20": 11000}), "emergency-recipient", D(2018, 5, 1)),
    (dict(model_family="CF6-80",   **{"cycles_as_of_2018-04-20": 40000}), "emergency-recipient", D(2018, 5, 1)),
    (dict(model_family="CFM56-7B", **{"cycles_as_of_2018-04-20": 32000}), "foreign-operator", D(2018, 5, 1)),
]
outs = []
emit("    engine family | cycles@2018-04-20 | party class | on date | result")
for eng, pc, on in cases:
    res = applies_to(eng, pc, on)
    outs.append(res)
    emit("    %-13s | %17d | %-19s | %s | %s"
         % (eng["model_family"], eng["cycles_as_of_2018-04-20"], pc, on, res))
posD = ("binding from 2018-04-20" in outs) and ("not-yet-binding (starts 2018-06-07)" in outs)
negD = any("not-applicable" in o for o in outs) and any("not-determined" in o for o in outs)
discD = discriminator("CLM-D", outs)
R["CLM-D"] = posD and negD and discD
VERDICT["CLM-D"] = ("My 7-Aug claim was FALSE and the failure was MANUFACTURED: I wrote a function "
                    "that returned None unconditionally. Implemented honestly, per-party "
                    "applicability resolves correctly (same rule, two lawful start dates), rejects "
                    "out-of-population engines, and returns not-determined for unrecorded party "
                    "classes. The design needed a COMPUTABLE APPLICABILITY PREDICATE, not a new field.")
emit("  CLM-D: %s" % ("PASS" if R["CLM-D"] else "FAIL"))

# ================================================================ CLM-E
emit("")
emit("=== CLM-E: deontic modality require / forbid / permit / waive ===")
emit("  Real clause: 'Do NOT install any replacement fan blade unless <20,000 cycles since new")
emit("  or inspected within the last 300 cycles.'")

def evaluate_clause(modality, condition_met, action_performed):
    if modality == "require":
        return "satisfied" if action_performed else "violated"
    if modality == "forbid":
        if not action_performed:
            return "satisfied"
        return "satisfied" if condition_met else "violated"   # 'do not X unless C'
    if modality == "permit":
        return "permitted" if condition_met else "not-permitted"
    if modality == "waive":
        return "waived"
    raise ValueError("unknown modality %s" % modality)

def modality_blind(condition_met, action_performed):
    """Control: a checker that ignores modality and just asks 'was the action done?'"""
    return "satisfied" if action_performed else "violated"

emit("    modality | condition | performed | modality-aware | modality-blind | agree")
outs, disagreements = [], 0
for mod in ("require", "forbid", "permit", "waive"):
    for cond in (True, False):
        for act in (True, False):
            a = evaluate_clause(mod, cond, act)
            b = modality_blind(cond, act)
            outs.append(a)
            agree = (a == b)
            if not agree:
                disagreements += 1
            emit("    %-8s | %9s | %9s | %-14s | %-14s | %s" % (mod, cond, act, a, b, agree))
# the load-bearing case: installing a non-compliant blade must be a VIOLATION
critical = evaluate_clause("forbid", condition_met=False, action_performed=True)
blind_critical = modality_blind(False, True)
posE = critical == "violated"
negE = blind_critical != critical     # blind checker gets the SAFETY case wrong
discE = discriminator("CLM-E", outs)
R["CLM-E"] = posE and negE and discE
emit("    critical safety case (installed a blade that fails the condition):")
emit("      modality-aware = %s ; modality-blind = %s ; blind checker is WRONG: %s"
     % (critical, blind_critical, negE))
VERDICT["CLM-E"] = ("My 7-Aug claim 'prohibition is unrepresentable' OVERSTATED the fix: no new "
                    "assertion KIND is needed. A structured normative clause with an explicit "
                    "modality field is sufficient and testable. But the underlying concern is "
                    "CONFIRMED and safety-critical: a modality-blind checker returns 'satisfied' "
                    "for installing a non-compliant blade, where the correct verdict is 'violated'.")
emit("  CLM-E: %s (modality-aware and blind checkers disagree on %d of %d rows)"
     % ("PASS" if R["CLM-E"] else "FAIL", disagreements, len(outs)))

# ================================================================ CLM-F
emit("")
emit("=== CLM-F: coercive force separated from authority ===")
emit("  NTSB establishes findings and issues recommendations but CANNOT compel; FAA can.")

CLAUSES = [
    dict(id="AD-2018-10-11", issuer="FAA", force="binding", modality="require", adopted=False),
    dict(id="AD-2018-10-11b", issuer="FAA", force="binding", modality="require", adopted=True),
    dict(id="NTSB-R-19-021", issuer="NTSB", force="advisory", modality="require", adopted=False),
    dict(id="NTSB-R-19-022", issuer="NTSB", force="advisory", modality="require", adopted=True),
]

def compliance(clause):
    if clause["force"] == "binding":
        return "compliant" if clause["adopted"] else "VIOLATION"
    return "adopted (voluntary)" if clause["adopted"] else "open recommendation (no violation)"

def force_blind(clause):
    """Control: ignores coercive force, treats every normative clause as binding."""
    return "compliant" if clause["adopted"] else "VIOLATION"

emit("    clause | issuer | force | adopted | force-aware | force-blind | agree")
outs, wrong = [], 0
for c in CLAUSES:
    a, b = compliance(c), force_blind(c)
    outs.append(a)
    if a != b:
        wrong += 1
    emit("    %-15s | %-5s | %-8s | %5s | %-27s | %-10s | %s"
         % (c["id"], c["issuer"], c["force"], c["adopted"], a, b, a == b))
posF = compliance(CLAUSES[0]) == "VIOLATION" and "no violation" in compliance(CLAUSES[2])
negF = force_blind(CLAUSES[2]) == "VIOLATION"      # blind checker invents a violation
discF = discriminator("CLM-F", outs)
R["CLM-F"] = posF and negF and discF
VERDICT["CLM-F"] = ("My 7-Aug claim was WRONG on its own evidence: my code computed that a "
                    "proposal/recommendation representation works, printed it, then scored FAIL "
                    "anyway. Confirmed here: separating COERCIVE FORCE (binding/advisory) from "
                    "AUTHORITY (who issued it) is sufficient and necessary -- a force-blind checker "
                    "manufactures a violation against NTSB, which legally binds no one.")
emit("  CLM-F: %s (force-blind checker wrong on %d of %d rows)"
     % ("PASS" if R["CLM-F"] else "FAIL", wrong, len(outs)))

# ================================================================ CLM-C
emit("")
emit("=== CLM-C: previous-action compliance credit ===")
emit("  Real clause (AD 2018-10-11): 'Credit for Previous Actions -- you may take credit for")
emit("  the USI required by paragraph (g) if performed before the effective date using CFM SB...'")

ACTIONS = [
    dict(id="USI-1", kind="ultrasonic-inspection", per="CFM SB 72-1033", date=D(2018, 5, 20), subject="ESN-A"),
    dict(id="ECI-9", kind="eddy-current-inspection", per="other-procedure", date=D(2018, 5, 20), subject="ESN-A"),
    dict(id="USI-7", kind="ultrasonic-inspection", per="CFM SB 72-1033", date=D(2018, 5, 20), subject="ESN-Z"),
]
CREDIT_RULE = dict(successor="AD-2018-10-11", accepts_kind="ultrasonic-inspection",
                   accepts_procedure="CFM SB 72-1033", before=D(2018, 6, 1))

def satisfies_by_credit(action, subject):
    if action["subject"] != subject:
        return False, "credit is subject-specific (%s != %s)" % (action["subject"], subject)
    if action["kind"] != CREDIT_RULE["accepts_kind"]:
        return False, "wrong inspection kind (%s)" % action["kind"]
    if action["per"] != CREDIT_RULE["accepts_procedure"]:
        return False, "wrong procedure (%s)" % action["per"]
    if not action["date"] < CREDIT_RULE["before"]:
        return False, "performed after the credit window"
    return True, "credited under the successor AD"

emit("    action | for subject | credited? | reason")
outs = []
for a in ACTIONS:
    ok, why = satisfies_by_credit(a, "ESN-A")
    outs.append(ok)
    emit("    %-6s | %-11s | %9s | %s" % (a["id"], "ESN-A", ok, why))
no_credit_model = False   # with only revises/derives_from, satisfaction does not transfer
posC = outs[0] is True
negC = (outs[1] is False) and (outs[2] is False)
discC = discriminator("CLM-C", outs)
R["CLM-C"] = posC and negC and discC
VERDICT["CLM-C"] = ("My 7-Aug claim was CORRECT and survives review: lineage links (revises/"
                    "derives_from/depends_on) do not carry SATISFACTION. An explicit credit "
                    "relation is required, and it must be narrow -- the controls show it correctly "
                    "REFUSES a different inspection kind, a different procedure, and another "
                    "engine's inspection. Without it the operator must redo completed lawful work.")
emit("  CLM-C: %s" % ("PASS" if R["CLM-C"] else "FAIL"))

# ================================================================ summary
emit("")
emit("=== VERDICT ON EACH 7-AUGUST ASSUMPTION ===")
for k in sorted(VERDICT):
    emit("")
    emit("  %s [%s]" % (k, "harness valid" if R[k] else "HARNESS INVALID"))
    emit("    " + VERDICT[k].replace(". ", ".\n    "))

ok = all(R.values())
emit("")
emit("== CLM RESULT: %s (%s) ==" % ("ALL HARNESSES VALID" if ok else "BROKEN HARNESS",
     ", ".join("%s=%s" % (k, "P" if v else "F") for k, v in sorted(R.items()))))
emit("Every claim carries a positive control, a negative control, and a discriminator;")
emit("a constant or hard-coded function cannot pass a discriminator. Bounded to these fixtures.")

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "CLM-RUN-1-output.txt"), "w", encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if ok else 1)
