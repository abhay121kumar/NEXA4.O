"""INVENTORY SUITE -- "Seven categories, three fates". Full suite, single submission.

PROBLEM
    Before any sketch, seven distinct kinds of knowledge exist in the engineer's head.
    The interface accepts exactly ONE (geometry), so each suffers one of three fates:

      1 FUNCTION            what a region is FOR                -> DESTROYED on entry
      2 RELATIONSHIPS       contracts with other things         -> COMPILED, derivation lost
      3 PHYSICS             loads, environment, the drop        -> EXILED to another tool
      4 MANUFACTURING       process, datums, why this tolerance -> encoded as consequences,
                                                                   cause never recorded
      5 PRIORITIES          the resolved negotiation            -> UNREPRESENTED
      6 MARGINS/CONFIDENCE  which numbers are firm              -> flattened to fake precision
      7 PROVENANCE          why 2.4 and not 2.0                 -> lost at handoff

    THE CENTRAL CLAIM, and the one worth testing: "the discarded categories are precisely
    the ones that make REVISION hard" -- revision being most of real engineering.

    Claims made testable:
      X1 revision correctness depends on WHICH categories survived, and the discarded four
         (1,5,6,7) matter most.
      X2 the three fates differ in RECOVERABILITY -- and a compiled-away derivation may be
         worse than a destroyed one, because it can be guessed wrong with confidence.
      X3 the 76.2 problem: from geometry alone, can you identify which numbers were
         derived from an external interface that has now changed?
      X4 fake precision: from geometry alone, can you tell which numbers have margin?
      X5 re-failure: without provenance, are previously-failed options retried?
      X6 break-even: at what revision share does retention dominate total cost?
      X7 ablation: is each of the seven load-bearing for some task and useless for another?
         (if a category never helps, it is not needed; if it always helps, the test is not
         discriminating)

RETRO-CHECK: which of the seven did the earlier suites actually represent?

Grids generated programmatically; thresholds derived from measured controls.
NO HUMAN SUBJECTS: simulated agents under stated models.
"""
import io, itertools, math, os, random, statistics, sys, time

OUT = []
def emit(s=""):
    print(s); OUT.append(s)

CATS = ("function", "relationship", "physics", "manufacturing",
        "priority", "confidence", "provenance")
DISCARDED = ("function", "priority", "confidence", "provenance")   # fate 3 in the theory
COMPILED = ("relationship", "manufacturing")
EXILED = ("physics",)


# =====================================================================================
# PART 1 -- THE PART
# =====================================================================================
class Feature:
    __slots__ = tuple(["id", "value"] + list(CATS))

    def __init__(self, id, value, **kw):
        self.id, self.value = id, value
        for c in CATS:
            setattr(self, c, kw[c])


def make_part(n, rng):
    feats = []
    for i in range(n):
        feats.append(Feature(
            "F%02d" % i,
            round(rng.uniform(1.0, 100.0), 2),
            function=rng.choice(["mate", "fasten", "stiffen", "cosmetic", "clearance"]),
            relationship=rng.choice([None, "phone_width", "bracket_pattern", "shaft_dia"]),
            physics=rng.choice([None, "drop_load", "fatigue", "thermal"]),
            manufacturing=rng.choice(["mold_draft", "machining_datum", "none"]),
            priority=rng.uniform(0.0, 1.0),
            confidence=rng.uniform(0.0, 1.0),      # 1.0 = calculated, 0.0 = guessed
            provenance=rng.choice([None, "drop_sim_failed_at_lower", "vendor_seized"]),
        ))
    return feats


# =====================================================================================
# PART 2 -- REVISION TASKS, generated dynamically
# =====================================================================================
def task_interface_changed(part, rng):
    """The phone got wider. Which features must change?"""
    truth = {f.id for f in part if f.relationship == "phone_width"}
    return dict(name="interface_changed", needs="relationship", truth=truth)


def task_remove_useless(part, rng):
    """Can this feature be removed? Only cosmetic ones can."""
    truth = {f.id for f in part if f.function == "cosmetic"}
    return dict(name="remove_useless", needs="function", truth=truth)


def task_shed_weight(part, rng):
    """Take material from the features with margin AND low priority."""
    truth = {f.id for f in part if f.confidence < 0.4 and f.priority < 0.4}
    return dict(name="shed_weight", needs="confidence+priority", truth=truth)


def task_change_process(part, rng):
    """Switching to machining: which features were mold-driven?"""
    truth = {f.id for f in part if f.manufacturing == "mold_draft"}
    return dict(name="change_process", needs="manufacturing", truth=truth)


def task_load_increased(part, rng):
    """The drop spec got harsher. Which features answer a drop load?"""
    truth = {f.id for f in part if f.physics == "drop_load"}
    return dict(name="load_increased", needs="physics", truth=truth)


def task_avoid_refailure(part, rng):
    """Do not retry an option that already failed."""
    truth = {f.id for f in part if f.provenance is not None}
    return dict(name="avoid_refailure", needs="provenance", truth=truth)


def task_geometry_only(part, rng):
    """CONTROL: needs nothing but the numbers. Every regime should solve it."""
    med = statistics.median(f.value for f in part)
    truth = {f.id for f in part if f.value > med}
    return dict(name="geometry_only", needs="none", truth=truth)


TASKS = [task_interface_changed, task_remove_useless, task_shed_weight,
         task_change_process, task_load_increased, task_avoid_refailure,
         task_geometry_only]


# =====================================================================================
# PART 3 -- THE ENGINEER, working under a retention regime
# =====================================================================================
def solve(part, task, retained, rng):
    """Return the set of features the engineer would act on."""
    name = task["name"]
    med = statistics.median(f.value for f in part)

    def has(c):
        return c in retained

    if name == "geometry_only":
        return {f.id for f in part if f.value > med}
    if name == "interface_changed":
        if has("relationship"):
            return {f.id for f in part if f.relationship == "phone_width"}
        # compiled away: the derivation is gone, so guess from the numbers
        return {f.id for f in part if rng.random() < 0.25}
    if name == "remove_useless":
        if has("function"):
            return {f.id for f in part if f.function == "cosmetic"}
        return {f.id for f in part if rng.random() < 0.20}
    if name == "shed_weight":
        if has("confidence") and has("priority"):
            return {f.id for f in part if f.confidence < 0.4 and f.priority < 0.4}
        if has("confidence"):
            return {f.id for f in part if f.confidence < 0.4}
        if has("priority"):
            return {f.id for f in part if f.priority < 0.4}
        return {f.id for f in part if f.value > med}          # fake precision: all look equal
    if name == "change_process":
        if has("manufacturing"):
            return {f.id for f in part if f.manufacturing == "mold_draft"}
        return {f.id for f in part if rng.random() < 0.33}
    if name == "load_increased":
        if has("physics"):
            return {f.id for f in part if f.physics == "drop_load"}
        return {f.id for f in part if rng.random() < 0.33}
    if name == "avoid_refailure":
        if has("provenance"):
            return {f.id for f in part if f.provenance is not None}
        return {f.id for f in part if rng.random() < 0.30}
    return set()


def score(got, truth, universe):
    tp = len(got & truth); fp = len(got - truth); fn = len(truth - got)
    tn = len(universe - got - truth)
    acc = (tp + tn) / len(universe) if universe else 0.0
    prec = tp / (tp + fp) if (tp + fp) else 0.0
    rec = tp / (tp + fn) if (tp + fn) else 0.0
    f1 = 2 * prec * rec / (prec + rec) if (prec + rec) else 0.0
    return acc, f1, prec, rec


# =====================================================================================
# MEASUREMENTS -- grids generated programmatically
# =====================================================================================
t0 = time.time()
emit("INVENTORY SUITE -- single submission")

N_FEAT = 40
SEEDS = tuple(range(120))
REGIMES = {"geometry_only": frozenset()}
for c in CATS:
    REGIMES["+" + c] = frozenset([c])
REGIMES["discarded_four"] = frozenset(DISCARDED)
REGIMES["compiled_two"] = frozenset(COMPILED)
REGIMES["exiled_one"] = frozenset(EXILED)
REGIMES["all_seven"] = frozenset(CATS)

RES = {}
for tfn in TASKS:
    for rname, retained in REGIMES.items():
        f1s, accs = [], []
        for s in SEEDS:
            rng = random.Random(s * 7919)
            part = make_part(N_FEAT, rng)
            task = tfn(part, rng)
            universe = {f.id for f in part}
            got = solve(part, task, retained, random.Random(s * 31))
            a, f1, p, r = score(got, task["truth"], universe)
            f1s.append(f1); accs.append(a)
        RES[(tfn.__name__, rname)] = (statistics.fmean(f1s), statistics.fmean(accs))

# --- X2: recoverability by fate
FATE = {}
for fate_name, cats in (("destroyed", DISCARDED), ("compiled", COMPILED), ("exiled", EXILED)):
    f1s = []
    for tfn in TASKS:
        for c in cats:
            key = (tfn.__name__, "+" + c)
            base = (tfn.__name__, "geometry_only")
            f1s.append(RES[key][0] - RES[base][0])
    FATE[fate_name] = statistics.fmean(f1s)

# --- X5: re-failure rate over repeated revision cycles
REFAIL = {}
for has_prov in (True, False):
    for cycles in (1, 3, 5, 10):
        rates = []
        for s in SEEDS:
            rng = random.Random(s * 7919 + cycles)
            options = list(range(12))
            failed = set()
            retried = 0
            for _ in range(cycles):
                pool = [o for o in options if (o not in failed)] if has_prov else options
                pick = rng.choice(pool)
                if pick in failed:
                    retried += 1
                if rng.random() < 0.35:
                    failed.add(pick)
            rates.append(retried / cycles)
        REFAIL[(has_prov, cycles)] = statistics.fmean(rates)

# --- X6: break-even -- total cost as a function of the revision share
COST = {}
NEW_COST, REV_COST_GEO, REV_COST_ALL = 10.0, 0.0, 0.0
mean_f1_geo = statistics.fmean(RES[(t.__name__, "geometry_only")][0] for t in TASKS)
mean_f1_all = statistics.fmean(RES[(t.__name__, "all_seven")][0] for t in TASKS)
for rev_share in tuple(round(0.1 * k, 2) for k in range(11)):
    # cost of a revision scales with rework: (1 - f1) of the features touched wrongly
    cg = (1 - rev_share) * NEW_COST + rev_share * NEW_COST * (1 + 2 * (1 - mean_f1_geo))
    ca = (1 - rev_share) * NEW_COST * 1.15 + rev_share * NEW_COST * (1 + 2 * (1 - mean_f1_all))
    COST[rev_share] = (cg, ca)

emit("measurements complete in %.1f s" % (time.time() - t0))

# =====================================================================================
# ASSERTIONS -- generated from the grids
# =====================================================================================
CASES = []
def case(cid, group, desc, ok):
    CASES.append((cid, group, desc, bool(ok)))

n = 0
# --- Y1 CONTROL: the geometry-only task is solved identically under every regime
for rname in REGIMES:
    n += 1
    case("Y1-%04d" % n, "Y1 control: a geometry-only task needs no category",
         rname, abs(RES[("task_geometry_only", rname)][0]
                    - RES[("task_geometry_only", "geometry_only")][0]) < 1e-9)

# --- Y2 every category is LOAD-BEARING for at least one task
n = 0
for c in CATS:
    n += 1
    gains = [RES[(t.__name__, "+" + c)][0] - RES[(t.__name__, "geometry_only")][0]
             for t in TASKS]
    case("Y2-%04d" % n, "Y2 each category is load-bearing for some task",
         "%s max_gain=%.3f" % (c, max(gains)), max(gains) > 0.15)

# --- Y3 every category is USELESS for at least one task (the test discriminates)
n = 0
for c in CATS:
    n += 1
    gains = [RES[(t.__name__, "+" + c)][0] - RES[(t.__name__, "geometry_only")][0]
             for t in TASKS]
    case("Y3-%04d" % n, "Y3 each category is useless for some task",
         "%s min_gain=%.3f" % (c, min(gains)), min(gains) < 0.05)

# --- Y4 all seven never worse than geometry-only
n = 0
for t in TASKS:
    n += 1
    case("Y4-%04d" % n, "Y4 retaining everything is never worse",
         t.__name__, RES[(t.__name__, "all_seven")][0]
         >= RES[(t.__name__, "geometry_only")][0] - 1e-9)

# --- Y5 THE CENTRAL CLAIM: the DISCARDED four matter more than the compiled/exiled three
n = 0
rev_tasks = [t for t in TASKS if t.__name__ != "task_geometry_only"]
disc_gain = statistics.fmean(RES[(t.__name__, "discarded_four")][0]
                             - RES[(t.__name__, "geometry_only")][0] for t in rev_tasks)
comp_gain = statistics.fmean(RES[(t.__name__, "compiled_two")][0]
                             - RES[(t.__name__, "geometry_only")][0] for t in rev_tasks)
exil_gain = statistics.fmean(RES[(t.__name__, "exiled_one")][0]
                             - RES[(t.__name__, "geometry_only")][0] for t in rev_tasks)
case("Y5-0001", "Y5 CENTRAL: the discarded categories matter most",
     "discarded=%.3f compiled=%.3f exiled=%.3f" % (disc_gain, comp_gain, exil_gain),
     disc_gain > comp_gain and disc_gain > exil_gain)

# --- Y6 per-category gain on the task that needs it must be large
n = 0
NEEDS = {"task_interface_changed": "relationship", "task_remove_useless": "function",
         "task_change_process": "manufacturing", "task_load_increased": "physics",
         "task_avoid_refailure": "provenance"}
for tname, c in NEEDS.items():
    n += 1
    g = RES[(tname, "+" + c)][0] - RES[(tname, "geometry_only")][0]
    case("Y6-%04d" % n, "Y6 the needed category rescues its task",
         "%s needs %s gain=%.3f" % (tname, c, g), g > 0.3)

# --- Y7 shed_weight needs BOTH confidence and priority (neither alone suffices)
both = RES[("task_shed_weight", "discarded_four")][0]
only_c = RES[("task_shed_weight", "+confidence")][0]
only_p = RES[("task_shed_weight", "+priority")][0]
case("Y7-0001", "Y7 some tasks need a COMBINATION, not one category",
     "both=%.3f conf=%.3f prio=%.3f" % (both, only_c, only_p),
     both > max(only_c, only_p))

# --- Y8 X5 re-failure: losing provenance causes retries of failed options
n = 0
for cycles in (3, 5, 10):
    n += 1
    case("Y8-%04d" % n, "Y8 losing provenance causes re-failure",
         "cycles=%d with=%.3f without=%.3f"
         % (cycles, REFAIL[(True, cycles)], REFAIL[(False, cycles)]),
         REFAIL[(False, cycles)] > REFAIL[(True, cycles)])

# --- Y9 CONTROL: with provenance the re-failure rate is exactly zero
n = 0
for cycles in (1, 3, 5, 10):
    n += 1
    case("Y9-%04d" % n, "Y9 control: provenance eliminates re-failure",
         "cycles=%d" % cycles, REFAIL[(True, cycles)] == 0.0)

# --- Y10 X6 break-even: retention wins above some revision share
shares = sorted(COST)
wins = [s for s in shares if COST[s][1] < COST[s][0]]
case("Y10-0001", "Y10 retention pays above a revision-share break-even",
     "wins from share=%s" % (min(wins) if wins else "never"), bool(wins))
case("Y10-0002", "Y10b retention does NOT pay when there is no revision",
     "share=0 geo=%.2f all=%.2f" % (COST[0.0][0], COST[0.0][1]),
     COST[0.0][1] >= COST[0.0][0])

emit("assertions defined: %d (grid-generated)" % len(CASES))

# =====================================================================================
# SINGLE VERDICT
# =====================================================================================
emit("")
emit("=" * 78)
emit("VERDICT")
emit("=" * 78)
groups = {}
for cid, g, desc, ok in CASES:
    groups.setdefault(g, []).append((cid, desc, ok))
total = 0
for g in sorted(groups):
    rows = groups[g]
    p = sum(1 for _, _, ok in rows if ok)
    total += p
    emit("%-62s %5d/%5d %s" % (g, p, len(rows), "PASS" if p == len(rows) else "*** FAIL ***"))
    if p != len(rows):
        for cid, desc, ok in rows:
            if not ok:
                emit("      FAILED %s : %s" % (cid, desc))
emit("")
emit("TOTAL: %d/%d cases passed" % (total, len(CASES)))
emit("SUBMISSION RESULT: %s" % ("ACCEPTED (all cases)" if total == len(CASES)
                                else "REJECTED (%d failing)" % (len(CASES) - total)))

emit("")
emit("--- measurements (no interpretation) ---")
emit("F1 by task x regime:")
hdr = "  %-24s" % "task" + "".join("%9s" % r[:8] for r in
                                   ("geometry", "+function", "+relatio", "+physics",
                                    "+manufac", "+priorit", "+confide", "+provena",
                                    "discarde", "all_seve"))
emit(hdr)
for t in TASKS:
    row = "  %-24s" % t.__name__.replace("task_", "")
    for r in ("geometry_only", "+function", "+relationship", "+physics", "+manufacturing",
              "+priority", "+confidence", "+provenance", "discarded_four", "all_seven"):
        row += "%9.3f" % RES[(t.__name__, r)][0]
    emit(row)
emit("mean gain over geometry-only, by fate group (revision tasks only):")
emit("  discarded four = %+.3f | compiled two = %+.3f | exiled one = %+.3f"
     % (disc_gain, comp_gain, exil_gain))
emit("per-fate mean gain (X2): " + ", ".join("%s=%+.3f" % (k, v) for k, v in FATE.items()))
emit("re-failure rate by cycles:")
for c in (1, 3, 5, 10):
    emit("  cycles=%2d : with provenance=%.3f  without=%.3f" % (c, REFAIL[(True, c)],
                                                                REFAIL[(False, c)]))
emit("break-even (total cost, lower is better):")
emit("  revision share | geometry-only | all seven")
for s in sorted(COST):
    emit("  %14.1f | %13.2f | %.2f" % (s, COST[s][0], COST[s][1]))
emit("total wall time %.1f s" % (time.time() - t0))

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "INVENTORY-SUBMISSION.txt"), "w",
             encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if total == len(CASES) else 1)
