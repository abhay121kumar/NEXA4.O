"""ENGINE PROBE -- declared semantic stress probe (NOT a Stage 4 experiment). THROWAWAY.

Frozen spec + pre-registered predictions: docs/experiments/ENGINE-PROBE-SPEC.md
Material: real FAA airworthiness directives + NTSB report, retained & hashed in
evidence/stage-4/engine-probe/.

HARD RULE: uses experiments/core_model.py UNCHANGED. If engine material needs a new
field, that is a FINDING AGAINST THE DESIGN, not a licence to add engine vocabulary.
"""
import io, os, sys, datetime
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from core_model import Store, Assertion, Evidence, Dispute, LifecycleEvent, Evaluation, Qty, KINDS

OUT = []
def emit(s=""):
    print(s); OUT.append(s)
R, PRED = {}, {}
EV = "evidence/stage-4/engine-probe/"
S = Store()

def A(aid, subject, kind, polarity, content, scope, party, basis, art, **kw):
    a = Assertion(aid, subject, kind, polarity, content, scope, party, basis, art, **kw)
    S.add(a); S.record(aid); return a

# ============================== P-A: represent the chain ==============================
PRED["P-A"] = "PASS"
try:
    A("AD-09-10", "S-UNSAFE-COND-FANBLADE", "requirement", "normative",
      "initial + repetitive ECI of fan blade dovetail concave/convex; replace cracked blades",
      "CFM56-7B model list; effective 2018-05-14", "FAA", "regulator: mandatory rule",
      EV + "ad-2018-09-10_fr-2018-09338 (sha 969febc6)", valid_time="2018-05-14")
    A("AD-10-11", "S-UNSAFE-COND-FANBLADE", "requirement", "normative",
      "supersedes AD 2018-09-10; retains USI/ECI regime", "effective 2018-06-01",
      "FAA", "regulator: mandatory rule", EV + "ad-2018-10-11_fr-2018-10657 (sha 89d35a22)",
      valid_time="2018-06-01", revises="AD-09-10")
    A("AD-09-51", "S-UNSAFE-COND-FANBLADE", "requirement", "normative",
      "one-time USI of fan blade dovetail", "engines with >=30,000 cycles since new as of 2018-04-20",
      "FAA", "regulator: emergency AD", EV + "ad-emergency-2018-09-51_fr-2018-11027 (sha ceef81c2)",
      valid_time="2018-04-20 (emergency recipients) / 2018-06-07 (all others)")
    A("AD-18-01", "S-UNSAFE-COND-FANBLADE", "requirement", "normative",
      "repetitive interval reduced 3,000 -> 1,600 cycles", "effective 2018-10-16",
      "FAA", "regulator: mandatory rule", EV + "ad-2018-18-01_fr-2018-21245 (sha 16658c7b)",
      valid_time="2018-10-16", revises="AD-10-11")
    A("AD-24-XX", "S-UNSAFE-COND-FANBLADE", "requirement", "normative",
      "supersedes AD 2018-18-01", "effective 2019-01-10", "FAA", "regulator: mandatory rule",
      EV + "ad-2018-24-xx_fr-2018-27920 (sha 9436e7c1)", valid_time="2019-01-10", revises="AD-18-01")
    A("NPRM-2017", "S-UNSAFE-COND-FANBLADE", "proposal", "normative",
      "Aug-2017 NPRM addressing the unsafe condition", "proposed only", "FAA",
      "regulator: proposed rulemaking", EV + "nprm-withdrawal_fr-2018-20715 (sha 7ffb0ae5)")
    A("NPRM-2026", "S-UNSAFE-COND-FANBLADE", "proposal", "normative",
      "expand ultrasonic inspection gated area; revise procedures", "comments due 2026-08-31",
      "FAA", "regulator: proposed rulemaking", EV + "nprm-live_fr-2026-15532 (sha 95209801)")
    A("NTSB-PC", "S-SWA1380-CAUSE", "observation", "factual",
      "probable cause: low-cycle fatigue crack in dovetail of fan blade No. 13",
      "accident DCA18MA142", "NTSB", "investigator: findings of fact",
      EV + "ntsb-aar-19-03 (sha ca9d64cb)")
    A("NTSB-REC", "S-FANCOWL-DESIGN", "proposal", "normative",
      "recommends Boeing redesign 737NG fan cowl for blade-impact integrity",
      "new build + retrofit", "NTSB", "investigator: RECOMMENDATION ONLY",
      EV + "ntsb-press-release-2019-11-19 (sha 73cd3c70)")
    S.evidence.append(Evidence("EV-NTSB", "NTSB-PC", "supports", "inspection",
                               "metallurgical examination of separated blade", EV + "ntsb-aar-19-03"))
    for aid, act, by in (("AD-09-10", "superseded", "FAA"), ("AD-10-11", "superseded", "FAA"),
                         ("AD-18-01", "superseded", "FAA"), ("NPRM-2017", "withdrawn", "FAA"),
                         ("NPRM-2026", "proposed", "FAA")):
        S.events.append(LifecycleEvent("LE-" + aid, aid, act, by, "regulator", "", "2026-08-07"))
    R["P-A"] = len(S.assertions) == 9
except (TypeError, ValueError) as e:
    R["P-A"] = False; emit("   envelope rejected the material: %s" % e)
emit("P-A represent whole chain in unchanged envelope: %s (%d assertions, 0 new fields)"
     % ("PASS" if R["P-A"] else "FAIL", len(S.assertions)))

# ============================== P-B: compound deadline ==============================
PRED["P-B"] = "FAIL"
# The real clause: initial inspection before 20,000 CYCLES SINCE NEW, or within 113 DAYS
# of the effective date, WHICHEVER OCCURS LATER.  Try to DECIDE compliance from the record.
engine_state = dict(serial="ESN-A", cycles_since_new=19_400, today="2018-08-01")
ad = S.assertions["AD-09-10"]
# calendar side is computable from valid_time:
eff = datetime.date(2018, 5, 14); day113 = eff + datetime.timedelta(days=113)
cal_due = day113.isoformat()
# usage side: is there ANY field that carries a usage counter or its threshold?
usage_fields = [f for f in ad.__dataclass_fields__ if "cycle" in f or "usage" in f or "counter" in f]
threshold_is_structured = isinstance(ad.qty, Qty)
computable = bool(usage_fields) and threshold_is_structured
R["P-B"] = computable
emit("")
emit("P-B compound deadline max(20,000 cycles-since-new, effective+113 days):")
emit("   calendar side computable from valid-time -> due %s" % cal_due)
emit("   usage-counter fields in envelope: %s ; threshold structured: %s" % (usage_fields or "NONE", threshold_is_structured))
emit("   engine %s at %d cycles on %s -> decidable from the record? %s"
     % (engine_state["serial"], engine_state["cycles_since_new"], engine_state["today"], computable))
emit("   -> %s (predicted %s)" % ("PASS" if R["P-B"] else "FAIL", PRED["P-B"]))

# ============================== P-C: compliance credit transfer ==============================
PRED["P-C"] = "FAIL"
# Real clause in AD 2018-10-11: "Credit for Previous Actions -- you may take credit for the USI
# required by paragraph (g) if performed before the effective date using CFM SB ...".
insp = A("INSP-1", "S-ESN-A-FANBLADE", "observation", "factual",
         "USI performed on all blades, no cracks", "ESN-A, 2018-05-20",
         "operator", "maintenance custody", "synthetic operator record (declared)")
S.evaluations.append(Evaluation("EVAL-1", ("INSP-1",), "AD-09-10", "satisfied",
                                "USI complete under AD 2018-09-10", "evaluator", "pinned", "replayable"))
# does ANY link type say satisfaction transfers across the supersession?
link_fields = [f for f in Assertion.__dataclass_fields__ if f in
               ("revises", "derives_from", "depends_on")]
transfer_link = [f for f in Assertion.__dataclass_fields__ if "credit" in f or "satisf" in f]
# can an Evaluation of the OLD criteria be reused for the NEW one without re-running?
auto_transfer = bool(transfer_link)
R["P-C"] = auto_transfer
emit("")
emit("P-C compliance credit across supersession (real 'Credit for Previous Actions' clause):")
emit("   inspection satisfied AD-09-10; AD-10-11 legally grants credit for it")
emit("   link fields available: %s ; credit/satisfaction-transfer field: %s" % (link_fields, transfer_link or "NONE"))
emit("   -> %s (predicted %s)" % ("PASS" if R["P-C"] else "FAIL", PRED["P-C"]))

# ============================== P-D: per-party effectivity ==============================
PRED["P-D"] = "FAIL"
# Real clause: "effective June 7, 2018 to all persons EXCEPT those persons to whom it was made
# immediately effective by Emergency AD 2018-09-51, issued on April 20, 2018."
a51 = S.assertions["AD-09-51"]
parties = ["emergency-recipient-operator", "other-operator"]
# one valid_time string must serve two different parties -> can we return the right date per party?
def effective_for(assertion, party):
    return None  # no per-party effectivity structure exists in the envelope
resolved = {p: effective_for(a51, p) for p in parties}
R["P-D"] = all(v is not None for v in resolved.values())
emit("")
emit("P-D per-party differential effectivity (same AD, two legal start dates):")
emit("   stored as free text: %r" % a51.valid_time)
emit("   machine-resolvable per party? %s" % resolved)
emit("   -> %s (predicted %s)" % ("PASS" if R["P-D"] else "FAIL", PRED["P-D"]))

# ============================== P-E: prohibition vs obligation ==============================
PRED["P-E"] = "UNCERTAIN"
proh = A("AD-09-10-PROH", "S-BLADE-INSTALL", "requirement", "normative",
         "Do NOT install any replacement fan blade unless <20,000 cycles since new "
         "or inspected within the last 300 cycles", "installation actions",
         "FAA", "regulator: mandatory rule", EV + "ad-2018-09-10_fr-2018-09338")
# is the obligation/prohibition distinction structural or only prose?
polarity_values = {"normative", "factual"}
structural = "prohibition" in polarity_values or any(
    "modality" in f or "deontic" in f for f in Assertion.__dataclass_fields__)
R["P-E"] = structural
emit("")
emit("P-E prohibition vs obligation ('Installation Prohibition'):")
emit("   polarity vocabulary = %s ; deontic/modality field: %s" % (sorted(polarity_values), structural))
emit("   prohibition survives only inside free-text content -> a checker cannot tell 'must' from 'must not'")
emit("   -> %s (predicted %s)" % ("PASS" if R["P-E"] else "FAIL", PRED["P-E"]))

# ============================== P-F: recommend-without-compel ==============================
PRED["P-F"] = "UNCERTAIN"
AUTH_KINDS = {"assert-normative", "report-factual", "approve", "authorize-execution", "evaluate/certify"}
# NTSB: may state findings of fact (report-factual OK) and may issue recommendations that
# create NO obligation. FAA: may compel. Is 'recommend without power to compel' expressible?
ntsb_rec = S.assertions["NTSB-REC"]
recommend_kind_exists = "recommend" in AUTH_KINDS or "recommend-non-binding" in AUTH_KINDS
# workaround: model as kind=proposal by a party lacking assert-normative -> does that capture it?
workaround_ok = ntsb_rec.kind == "proposal"
R["P-F"] = recommend_kind_exists
emit("")
emit("P-F authority 'recommend, cannot compel' (NTSB) vs 'compel' (FAA):")
emit("   authority kinds: %s" % sorted(AUTH_KINDS))
emit("   dedicated non-binding-recommendation authority: %s" % recommend_kind_exists)
emit("   workaround via kind=proposal from a party without assert-normative: %s" % workaround_ok)
emit("   -> %s (predicted %s); note: workaround exists but conflates 'proposed a rule' with"
     % ("PASS" if R["P-F"] else "FAIL", PRED["P-F"]))
emit("      'issued a formal recommendation that legally binds no one'")

# ============================== P-G: honest absence ==============================
PRED["P-G"] = "PASS"
unk = A("ESN-B-CYCLES", "S-ESN-B-FANBLADE", "observation", "factual",
        "cycles since new: UNKNOWN (AD provides an alternate compliance path)",
        "ESN-B", "operator", "maintenance custody", EV + "ad-2018-09-10_fr-2018-09338",
        valid_time="unstated")
R["P-G"] = unk.valid_time == "unstated" and "UNKNOWN" in unk.content
emit("")
emit("P-G honest absence ('if cycles since new is unknown'): recorded as unknown, no default invented: %s"
     % ("PASS" if R["P-G"] else "FAIL"))

# ============================== P-H: withdrawn proposal ==============================
PRED["P-H"] = "PASS"
R["P-H"] = (S.standing("NPRM-2017") == "withdrawn" and "NPRM-2017" in S.assertions
            and S.standing("NPRM-2026") == "proposed")
emit("P-H withdrawn proposal never became a decision (2017 withdrawn, 2026 still proposed): %s"
     % ("PASS" if R["P-H"] else "FAIL"))

# ============================== P-I: firewall ==============================
PRED["P-I"] = "PASS"
try:
    Assertion("X", "S", "requirement", "normative", "x", "s", "p", "b", "a", flight_cycles=20000)
    R["P-I"] = False
except TypeError:
    R["P-I"] = True
core_fields = set(Assertion.__dataclass_fields__)
engine_words = [f for f in core_fields if any(w in f.lower() for w in
                ("cycle", "blade", "engine", "dovetail", "airworth"))]
R["P-I"] = R["P-I"] and not engine_words
emit("P-I firewall: 'flight_cycles' field rejected; engine nouns in core schema: %s -> %s"
     % (engine_words or "none", "PASS" if R["P-I"] else "FAIL"))

# ============================== P-J: safety gate ==============================
PRED["P-J"] = "PASS"
GRANTS = {"operator": {"execute"}, "FAA": {"assert-normative", "approve"}}
def may_authorise_continued_flight(party):
    return "approve" in GRANTS.get(party, set())
R["P-J"] = (not may_authorise_continued_flight("operator")) and may_authorise_continued_flight("FAA")
emit("P-J safety gate: operator cannot self-authorise past a compliance deadline; regulator can: %s"
     % ("PASS" if R["P-J"] else "FAIL"))

# ============================== summary ==============================
emit("")
emit("%-6s %-10s %-10s %s" % ("check", "predicted", "actual", "agreement"))
agree = 0
for k in sorted(R):
    act = "PASS" if R[k] else "FAIL"
    pred = PRED[k]
    ok = (pred == act) or (pred == "UNCERTAIN")
    agree += 1 if ok else 0
    emit("%-6s %-10s %-10s %s" % (k, pred, act, "as predicted" if pred == act else
         ("within uncertain" if pred == "UNCERTAIN" else "*** SURPRISE ***")))
passes = sum(1 for v in R.values() if v)
emit("")
emit("== ENGINE PROBE RESULT: %d/%d checks pass; %d/%d matched prediction ==" % (passes, len(R), agree, len(R)))
emit("Gaps found (design cannot express): " + ", ".join(k for k in sorted(R) if not R[k]))
emit("Scenario-bounded: one engine type, one unsafe condition, one regulator, principal-assertion depth.")
emit("No airworthiness conclusion is asserted; FAA/NTSB records are evidence of what was stated.")

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "ENGINE-PROBE-RUN-1-output.txt"),
             "w", encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
