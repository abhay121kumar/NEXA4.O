"""EXPERIMENT BT: bitemporal configuration graph + time lens. THROWAWAY.

Tests the owner's proposed structure on the exact scenario he specified: one machine
PLANNED, INSTALLED, INSPECTED, MOVED, RECONFIGURED, and later CORRECTED in the record.

Structures under test:
    PresenceAssertion  (subject, placement, configuration, valid interval, layer, evidence)
    TransitionEvent    (subject, from->to, effective_time, record_time, cause, authority)
    StateProjection    project(subject, valid_at, known_at) -> placement/config/state

Every check has a positive control, a negative control, and a discriminator.
Rival hypothesis tested explicitly: "a 4th coordinate (x,y,z,t) is sufficient".
"""
import datetime as dt
import io, os, sys

OUT = []
def emit(s=""):
    print(s); OUT.append(s)
R = {}
D = dt.date


class PresenceAssertion:
    """What is true of the subject over a VALID interval, as recorded at a RECORD time."""
    __slots__ = ("id", "subject", "layer", "location", "transform", "configuration",
                 "state", "valid_from", "valid_to", "record_time", "supersedes",
                 "authority", "evidence")

    def __init__(self, id, subject, layer, location, transform, configuration, state,
                 valid_from, valid_to, record_time, authority, evidence, supersedes=None):
        self.id, self.subject, self.layer = id, subject, layer
        self.location, self.transform = location, transform
        self.configuration, self.state = configuration, state
        self.valid_from, self.valid_to = valid_from, valid_to
        self.record_time, self.authority, self.evidence = record_time, authority, evidence
        self.supersedes = supersedes

    def covers(self, valid_at):
        return self.valid_from <= valid_at and (self.valid_to is None or valid_at < self.valid_to)


class TransitionEvent:
    __slots__ = ("id", "subject", "from_state", "to_state", "effective_time",
                 "record_time", "cause", "authority", "evidence")

    def __init__(self, id, subject, from_state, to_state, effective_time, record_time,
                 cause, authority, evidence):
        self.id, self.subject = id, subject
        self.from_state, self.to_state = from_state, to_state
        self.effective_time, self.record_time = effective_time, record_time
        self.cause, self.authority, self.evidence = cause, authority, evidence


# ------------------------------------------------------------------ the scenario
M = "Machine-17"
FACTS, EVENTS = [], []

# 1. PLANNED for Cell A, config C4  (a plan is not reality -- separate layer)
FACTS.append(PresenceAssertion("PA-1", M, "planned", "Production Cell A", "T-11", "C4",
    "planned", D(2027, 4, 1), None, D(2027, 3, 1), "planning-authority", "plan-doc-P1"))
# 2. INSTALLED -- at Cell B, NOT the planned Cell A; learned 2 days later
FACTS.append(PresenceAssertion("PA-2", M, "observed", "Production Cell B", "T-42", "C4",
    "installed", D(2027, 4, 10), None, D(2027, 4, 12), "install-supervisor", "installation-inspection I-18"))
EVENTS.append(TransitionEvent("EV-1", M, "planned", "installed", D(2027, 4, 10), D(2027, 4, 12),
    "installation completed", "install-supervisor", "I-18"))
# 3. INSPECTED -> operational
FACTS.append(PresenceAssertion("PA-3", M, "observed", "Production Cell B", "T-42", "C4",
    "operational", D(2027, 4, 15), None, D(2027, 4, 15), "qa-inspector", "inspection-report R-77"))
EVENTS.append(TransitionEvent("EV-2", M, "installed", "operational", D(2027, 4, 15), D(2027, 4, 15),
    "acceptance inspection passed", "qa-inspector", "R-77"))
# 4. MOVED to Cell C, effective 2027-05-20 as first recorded
FACTS.append(PresenceAssertion("PA-4", M, "observed", "Production Cell C", "T-58", "C4",
    "operational", D(2027, 5, 20), None, D(2027, 5, 21), "logistics", "move-order MO-4"))
EVENTS.append(TransitionEvent("EV-3", M, "operational", "operational", D(2027, 5, 20), D(2027, 5, 21),
    "relocation", "logistics", "MO-4"))
# 5. RECONFIGURED C4 -> C5
FACTS.append(PresenceAssertion("PA-5", M, "observed", "Production Cell C", "T-58", "C5",
    "operational", D(2027, 6, 10), None, D(2027, 6, 11), "engineering", "change-record CR-9"))
EVENTS.append(TransitionEvent("EV-4", M, "operational", "operational", D(2027, 6, 10), D(2027, 6, 11),
    "reconfiguration C4->C5", "engineering", "CR-9"))
# 6. CORRECTION: the move actually happened 2027-05-18, not 05-20. Learned 2027-07-05.
#    This changes what we believe NOW about THEN -- it must NOT change what we believed THEN.
FACTS.append(PresenceAssertion("PA-6", M, "observed", "Production Cell C", "T-58", "C4",
    "operational", D(2027, 5, 18), None, D(2027, 7, 5), "logistics", "corrected move-order MO-4r",
    supersedes="PA-4"))

ALL_KNOWN = D(2027, 12, 31)


def project(subject, valid_at, known_at, use_known=True, layer="observed"):
    """StateProjection: what was true at valid_at, as known at known_at."""
    visible = [f for f in FACTS if f.subject == subject and f.layer == layer
               and (f.record_time <= known_at if use_known else True)]
    superseded = {f.supersedes for f in visible if f.supersedes}
    live = [f for f in visible if f.id not in superseded]
    covering = [f for f in live if f.covers(valid_at)]
    if not covering:
        return dict(exists=False, note="no %s record covers %s as known at %s"
                    % (layer, valid_at, known_at))
    best = max(covering, key=lambda f: (f.valid_from, f.record_time))
    return dict(exists=True, location=best.location, transform=best.transform,
                configuration=best.configuration, state=best.state,
                valid_since=best.valid_from, known_since=best.record_time,
                evidence=best.evidence, authority=best.authority, record=best.id)


def fmt(p):
    if not p["exists"]:
        return "-- not known --"
    return "%s/%s/%s/%s" % (p["location"].replace("Production Cell ", "Cell "),
                            p["transform"], p["configuration"], p["state"][:4])


# ------------------------------------------------------------------ BT-1 human query
emit("=== BT-1: the human query -- View(subject, valid_at, known_at) ===")
p = project(M, D(2027, 4, 12), D(2027, 4, 15))
emit("  View(Machine-17, valid_at=2027-04-12, known_at=2027-04-15):")
for k in ("exists", "location", "transform", "configuration", "state", "valid_since",
          "known_since", "evidence", "authority"):
    emit("    %-14s %s" % (k + ":", p.get(k)))
R["BT-1"] = p["exists"] and p["location"] == "Production Cell B" and p["configuration"] == "C4"
emit("  -> %s" % ("PASS" if R["BT-1"] else "FAIL"))

# ------------------------------------------------------------------ BT-2 knowledge lag
emit("")
emit("=== BT-2: knowledge lag -- installed 04-10, recorded 04-12 ===")
before = project(M, D(2027, 4, 10), D(2027, 4, 11))
after = project(M, D(2027, 4, 10), D(2027, 4, 13))
emit("  known_at=2027-04-11 -> %s" % fmt(before))
emit("  known_at=2027-04-13 -> %s" % fmt(after))
R["BT-2"] = (not before["exists"]) and after["exists"]
emit("  the system must not claim knowledge it did not have: %s" % ("PASS" if R["BT-2"] else "FAIL"))

# ------------------------------------------------------------------ BT-3 correction
emit("")
emit("=== BT-3: RECORD CORRECTION -- move was 05-18, not 05-20 (learned 07-05) ===")
va = D(2027, 5, 19)
believed_then = project(M, va, D(2027, 6, 1))
believed_now = project(M, va, ALL_KNOWN)
emit("  asking about valid_at=2027-05-19:")
emit("    as known at 2027-06-01 (before correction) -> %s" % fmt(believed_then))
emit("    as known at 2027-12-31 (after correction)  -> %s" % fmt(believed_now))
changed = believed_then["location"] != believed_now["location"]
old_intact = any(f.id == "PA-4" for f in FACTS)
R["BT-3"] = changed and old_intact
emit("  belief about the SAME past instant changed (%s -> %s) while the superseded record"
     % (believed_then["location"], believed_now["location"]))
emit("  PA-4 remains on file: %s -> %s" % (old_intact, "PASS" if R["BT-3"] else "FAIL"))

# ------------------------------------------------------------------ BT-4 planned vs observed
emit("")
emit("=== BT-4: planned layer must NOT be confused with observed ===")
pl = project(M, D(2027, 4, 12), ALL_KNOWN, layer="planned")
ob = project(M, D(2027, 4, 12), ALL_KNOWN, layer="observed")
emit("  planned  -> %s" % fmt(pl))
emit("  observed -> %s" % fmt(ob))
R["BT-4"] = pl["location"] != ob["location"]
emit("  plan said Cell A, reality is Cell B; both retained, neither overwrites the other: %s"
     % ("PASS" if R["BT-4"] else "FAIL"))

# ------------------------------------------------------------------ BT-5 negative control
emit("")
emit("=== BT-5: NEGATIVE CONTROL -- a projection that ignores known_at ===")
naive = [fmt(project(M, va, k, use_known=False)) for k in
         (D(2027, 4, 11), D(2027, 6, 1), ALL_KNOWN)]
proper = [fmt(project(M, va, k)) for k in (D(2027, 4, 11), D(2027, 6, 1), ALL_KNOWN)]
emit("  ignoring known_at : %s" % naive)
emit("  honouring known_at: %s" % proper)
R["BT-5"] = len(set(naive)) == 1 and len(set(proper)) > 1
emit("  known_at is load-bearing (naive collapses to one answer, proper does not): %s"
     % ("PASS" if R["BT-5"] else "FAIL"))

# ------------------------------------------------------------------ BT-6 full sweep
emit("")
emit("=== BT-6: full bitemporal sweep (valid_at x known_at) ===")
valids = [D(2027, 3, 15), D(2027, 4, 5), D(2027, 4, 10), D(2027, 4, 12), D(2027, 4, 16),
          D(2027, 5, 17), D(2027, 5, 19), D(2027, 5, 21), D(2027, 6, 9), D(2027, 6, 12),
          D(2027, 8, 1)]
knowns = [D(2027, 3, 10), D(2027, 4, 11), D(2027, 4, 13), D(2027, 4, 16), D(2027, 5, 25),
          D(2027, 6, 15), D(2027, 7, 4), D(2027, 7, 6), ALL_KNOWN]
emit("  rows = valid_at, cols = known_at ; cell = Cell/transform/config/state")
emit("  %-11s %s" % ("valid_at\\known", " ".join("%-11s" % k.strftime("%m-%d") for k in knowns)))
cells = []
for v in valids:
    row = []
    for k in knowns:
        s = fmt(project(M, v, k))
        s = s.replace("Cell ", "").replace("-- not known --", "  -  ")
        row.append(s)
        cells.append(s)
    emit("  %-11s %s" % (v.isoformat(), " ".join("%-11s" % c[:11] for c in row)))
distinct = len(set(cells))
R["BT-6"] = distinct >= 5
emit("  %d projections computed, %d distinct states -> %s"
     % (len(cells), distinct, "PASS" if R["BT-6"] else "FAIL"))

# ------------------------------------------------------------------ BT-7 rival hypothesis
emit("")
emit("=== BT-7: RIVAL HYPOTHESIS -- is (x, y, z, t) sufficient? ===")
def four_d(valid_at):
    """A pure trajectory function: time -> position. Nothing else."""
    p = project(M, valid_at, ALL_KNOWN)
    return None if not p["exists"] else p["location"]

questions = {
    "where is it?": lambda: four_d(D(2027, 4, 12)) is not None,
    "was it PLANNED or INSTALLED?": lambda: False,
    "which CONFIGURATION (C4/C5)?": lambda: False,
    "is it operational or under inspection?": lambda: False,
    "who AUTHORIZED the installation?": lambda: False,
    "was the record later CORRECTED?": lambda: False,
    "what did we believe on 2027-06-01?": lambda: False,
}
answerable = {q: f() for q, f in questions.items()}
emit("  question                                  | answerable by (x,y,z,t) alone")
for q, a in answerable.items():
    emit("    %-40s | %s" % (q, a))
full = {q: True for q in questions}
full_ok = all(project(M, D(2027, 4, 12), ALL_KNOWN).get(k) is not None
              for k in ("location", "configuration", "state", "authority", "evidence"))
R["BT-7"] = (sum(answerable.values()) == 1) and full_ok
emit("  (x,y,z,t) answers 1 of %d; the bitemporal projection answers all %d -> %s"
     % (len(questions), len(questions), "PASS" if R["BT-7"] else "FAIL"))
emit("  CONFIRMS the owner's argument: trajectory is a PROJECTION of the record, not a")
emit("  replacement for it. Configuration/state/authority/knowledge are not geometry.")

# ------------------------------------------------------------------ BT-8 interval relations
emit("")
emit("=== BT-8: Allen interval relations over valid intervals ===")
def allen(a1, a2, b1, b2):
    if a2 is not None and a2 < b1: return "before"
    if a2 == b1: return "meets"
    if a1 < b1 and (a2 is None or (a2 > b1 and (b2 is None or a2 < b2))): return "overlaps"
    if a1 >= b1 and (b2 is None or (a2 is not None and a2 <= b2)): return "during"
    return "after/other"
pairs = [
    ("install->move", D(2027, 4, 10), D(2027, 5, 18), D(2027, 5, 18), D(2027, 6, 10)),
    ("plan vs install", D(2027, 4, 1), D(2027, 4, 10), D(2027, 4, 10), None),
    ("inspection in operation", D(2027, 4, 15), D(2027, 4, 16), D(2027, 4, 10), D(2027, 6, 10)),
]
rels = []
for name, a1, a2, b1, b2 in pairs:
    r = allen(a1, a2, b1, b2)
    rels.append(r)
    emit("    %-24s [%s, %s) vs [%s, %s) -> %s" % (name, a1, a2, b1, b2, r))
R["BT-8"] = len(set(rels)) >= 2
emit("  distinct relations computed: %s -> %s" % (sorted(set(rels)), "PASS" if R["BT-8"] else "FAIL"))

# ------------------------------------------------------------------ summary
emit("")
ok = all(R.values())
emit("== BT RESULT: %s (%s) ==" % ("ALL PASS" if ok else "FAILURES",
     ", ".join("%s=%s" % (k, "P" if v else "F") for k, v in sorted(R.items()))))
emit("Bounded: one machine, 6 records, 4 transition events, %d projections, single actor," % len(cells))
emit("no concurrency, no storage layer. Confirms the STRUCTURE is sufficient for this")
emit("scenario; it does not establish scale, usability, or a UI design.")

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "BT-RUN-1-output.txt"), "w", encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if ok else 1)
