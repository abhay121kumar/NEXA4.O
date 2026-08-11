"""TRAJ SUITE -- "Intent as Trajectory, not Contract". Full suite, single submission.

PROBLEM
    The propositional ("contract") model assumes intent is a list of stateable clauses
    existing in the head, waiting to be extracted. Four structures deny that, and the
    theory supplies a DECISIVE TEST between them:

        Contract model:   a person who states requirements PERFECTLY on day one should
                          get a perfect object.
        Trajectory model: the stated-requirements object is always wrong in ways the
                          person could not foresee.

    Claims made testable:
      M1 THE DECISIVE TEST. Give the contract model PERFECT day-one propositional
         information. If satisfaction still falls short, the contract model is wrong --
         and the shortfall must scale with the non-propositional share of the want.
      M2 EXEMPLARS vs PROPOSITIONS (Rosch). Which representation captures a target region
         with fewer elements, and for which region shapes?
      M3 SCENARIOS GENERATE requirements the human never lists, and they are discovered
         LATE -- only when the situation is played out.
      M4 SELECTION WITHOUT REPRESENTATION (breeding). Works, but the theory itself predicts
         three costs: slow, cannot express "non-negotiable", converges badly in high
         dimensions. TEST all three.
      M5 THE SYNTHESIS. scenario (begin) + exemplar (steer) + selection (converge) should
         beat every single structure alone.
      M6 PATH DEPENDENCE -- not claimed by the theory, tested anyway. If the want FORMS
         through the process, the same person down two different proposal sequences should
         end up wanting different things. That is both evidence for formation AND a warning.

    Grounding: Slovic, "The Construction of Preference", American Psychologist 50, 364-371
    (1995) -- people build preferences on the spot rather than revealing a complete stored
    ordering. Rosch (1975) -- concepts held as prototypes/exemplars, not definitions.

Assertions are written before any measurement is read and are not edited afterwards.
NO HUMAN SUBJECTS: simulated agents under stated models.
"""
import io, math, os, random, statistics, sys, time

OUT = []
def emit(s=""):
    print(s); OUT.append(s)


# =====================================================================================
# PART 1 -- THE LATENT HUMAN
# =====================================================================================
class Latent:
    """Three components. Only the first can be stated on day one."""

    def __init__(self, d, w_prop, w_ref, w_scen, rng):
        self.d = d
        self.target = [rng.random() for _ in range(d)]
        self.w_prop, self.w_ref, self.w_scen = w_prop, w_ref, w_scen
        # reference-dependent direction: only meaningful once alternatives exist
        self.ref_dir = [rng.gauss(0, 1) for _ in range(d)]
        nrm = math.sqrt(sum(v * v for v in self.ref_dir)) or 1.0
        self.ref_dir = [v / nrm for v in self.ref_dir]
        # scenario-activated requirements: (param index, required side)
        self.scen_reqs = [(rng.randrange(d), rng.choice([0, 1])) for _ in range(3)]

    def u_prop(self, x):
        return 1.0 - min(1.0, math.dist(x, self.target) / math.sqrt(self.d))

    def u_ref(self, x, best_seen):
        """Undefined with no history: contributes nothing until alternatives are seen."""
        if best_seen is None:
            return 0.0
        proj = sum((a - b) * dd for a, b, dd in zip(x, best_seen, self.ref_dir))
        return max(0.0, min(1.0, 0.5 + proj))

    def u_scen(self, x, played):
        """Only the scenarios actually played contribute."""
        if not played:
            return 0.0
        ok = 0
        for i, (p, side) in enumerate(self.scen_reqs):
            if i in played:
                ok += 1 if ((x[p] > 0.5) == (side == 1)) else 0
        return ok / max(1, len(played))

    def full(self, x, best_seen, played):
        return (self.w_prop * self.u_prop(x) + self.w_ref * self.u_ref(x, best_seen)
                + self.w_scen * self.u_scen(x, played))


# =====================================================================================
# PART 2 -- THE PROCESSES
# =====================================================================================
def process_contract(lat, rng, rounds=0):
    """PERFECT day-one statement of everything statable, then exact satisfaction of it.
    Deliberately generous to the contract model: no recall loss, no statement error."""
    x = list(lat.target)                       # propositional component satisfied EXACTLY
    # at delivery the human finally sees an object, so the reference component switches on
    return x, x, set()


def process_trajectory(lat, rng, rounds=12, k=4):
    """Propose -> react -> the want becomes definite through the process."""
    x = [rng.random() for _ in range(lat.d)]
    best_seen = None
    played = set()
    radius = 0.4
    for r in range(rounds):
        cands = [x] + [[min(1.0, max(0.0, xi + rng.gauss(0, radius))) for xi in x]
                       for _ in range(k - 1)]
        if r < len(lat.scen_reqs):
            played.add(r)                      # a situation gets played out
        scored = [(lat.full(c, best_seen, played), c) for c in cands]
        scored.sort(key=lambda t: -t[0])
        x = scored[0][1]
        best_seen = list(x)
        radius *= 0.82
    return x, best_seen, played


def process_selection_only(lat, rng, rounds=12, k=4):
    """Breeding: variation + selection, no model, no dialogue, no representation."""
    x = [rng.random() for _ in range(lat.d)]
    best_seen = None
    radius = 0.4
    for _ in range(rounds):
        cands = [x] + [[min(1.0, max(0.0, xi + rng.gauss(0, radius))) for xi in x]
                       for _ in range(k - 1)]
        scored = [(lat.full(c, best_seen, set()), c) for c in cands]   # no scenarios played
        scored.sort(key=lambda t: -t[0])
        x = scored[0][1]
        best_seen = list(x)
        radius *= 0.82
    return x, best_seen, set()


def process_exemplar(lat, rng, rounds=12, k=4, n_ex=4):
    """Steer by resemblance to pointed-at examples; no clauses anywhere."""
    exemplars = [[min(1.0, max(0.0, t + rng.gauss(0, 0.25))) for t in lat.target]
                 for _ in range(n_ex)]
    x = [statistics.fmean(e[i] for e in exemplars) for i in range(lat.d)]
    best_seen, radius = None, 0.25
    for _ in range(rounds):
        cands = [x] + [[min(1.0, max(0.0, xi + rng.gauss(0, radius))) for xi in x]
                       for _ in range(k - 1)]
        scored = [(lat.full(c, best_seen, set()), c) for c in cands]
        scored.sort(key=lambda t: -t[0])
        x = scored[0][1]; best_seen = list(x); radius *= 0.82
    return x, best_seen, set()


def process_synthesis(lat, rng, rounds=12, k=4):
    """scenario (begin) -> exemplar (steer) -> selection (converge)."""
    played = set()
    exemplars = [[min(1.0, max(0.0, t + rng.gauss(0, 0.25))) for t in lat.target]
                 for _ in range(3)]
    x = [statistics.fmean(e[i] for e in exemplars) for i in range(lat.d)]
    best_seen, radius = None, 0.25
    for r in range(rounds):
        if r < len(lat.scen_reqs):
            played.add(r)
        cands = [x] + [[min(1.0, max(0.0, xi + rng.gauss(0, radius))) for xi in x]
                       for _ in range(k - 1)]
        scored = [(lat.full(c, best_seen, played), c) for c in cands]
        scored.sort(key=lambda t: -t[0])
        x = scored[0][1]; best_seen = list(x); radius *= 0.82
    return x, best_seen, played


PROCESSES = {"contract": process_contract, "trajectory": process_trajectory,
             "selection_only": process_selection_only, "exemplar": process_exemplar,
             "synthesis": process_synthesis}


def evaluate(lat, x, best_seen, played_by_process):
    """Final judgment uses the FULL want, with every scenario eventually lived through
    and the reference component switched on by having seen the object."""
    all_played = set(range(len(lat.scen_reqs)))
    return lat.full(x, best_seen if best_seen else x, all_played)


# =====================================================================================
# PART 3 -- M2: EXEMPLARS VS AXIS-ALIGNED PROPOSITIONS
# =====================================================================================
def region_box(p):
    return 0.3 <= p[0] <= 0.7 and 0.3 <= p[1] <= 0.7


def region_rotated(p):
    u = (p[0] - 0.5 + p[1] - 0.5) / math.sqrt(2)
    v = (p[0] - 0.5 - (p[1] - 0.5)) / math.sqrt(2)
    return abs(u) <= 0.2 and abs(v) <= 0.2


def region_annulus(p):
    r = math.dist(p, [0.5, 0.5])
    return 0.25 <= r <= 0.4


REGIONS = {"axis_box": region_box, "rotated_box": region_rotated, "annulus": region_annulus}


def prop_accuracy(region, n_clauses, rng, n_test=3000):
    """Axis-aligned clauses only -- what 'under 80 g, firm' gives you."""
    pts = [[rng.random(), rng.random()] for _ in range(600)]
    inside = [p for p in pts if region(p)]
    if not inside:
        return 0.0
    lo = [min(p[i] for p in inside) for i in (0, 1)]
    hi = [max(p[i] for p in inside) for i in (0, 1)]
    # more clauses -> tighter axis-aligned slabs, still axis-aligned
    slabs = []
    per_axis = max(1, n_clauses // 4)
    for i in (0, 1):
        step = (hi[i] - lo[i]) / per_axis
        slabs.append([(lo[i] + j * step, lo[i] + (j + 1) * step) for j in range(per_axis)])
    def predict(p):
        okx = any(a <= p[0] <= b for a, b in slabs[0])
        oky = any(a <= p[1] <= b for a, b in slabs[1])
        return okx and oky
    hits = 0
    for _ in range(n_test):
        p = [rng.random(), rng.random()]
        hits += 1 if predict(p) == region(p) else 0
    return hits / n_test


def exemplar_accuracy(region, n_ex, rng, n_test=3000):
    """Nearest-prototype: k positive exemplars, k negative exemplars."""
    pos, neg = [], []
    guard = 0
    while (len(pos) < n_ex or len(neg) < n_ex) and guard < 200000:
        p = [rng.random(), rng.random()]
        if region(p) and len(pos) < n_ex:
            pos.append(p)
        elif not region(p) and len(neg) < n_ex:
            neg.append(p)
        guard += 1
    def predict(p):
        dp = min(math.dist(p, q) for q in pos)
        dn = min(math.dist(p, q) for q in neg)
        return dp <= dn
    hits = 0
    for _ in range(n_test):
        p = [rng.random(), rng.random()]
        hits += 1 if predict(p) == region(p) else 0
    return hits / n_test


# =====================================================================================
# PART 4 -- M4: THE THREE COSTS OF PURE SELECTION
# =====================================================================================
def selection_hard_constraint(d, rounds, rng, k=4, represented=False):
    """A hard constraint: x[0] must exceed 0.8. Pure selection only sees overall
    preference, so it can trade the constraint away."""
    lat = Latent(d, 1.0, 0.0, 0.0, rng)
    lat.target[0] = 0.2                        # preference pulls AGAINST the constraint
    x = [rng.random() for _ in range(d)]
    radius = 0.4
    for _ in range(rounds):
        cands = [x] + [[min(1.0, max(0.0, xi + rng.gauss(0, radius))) for xi in x]
                       for _ in range(k - 1)]
        if represented:
            feasible = [c for c in cands if c[0] > 0.8]
            cands = feasible if feasible else cands
        cands.sort(key=lambda c: -lat.u_prop(c))
        x = cands[0]; radius *= 0.82
    return x[0] > 0.8


# =====================================================================================
# MEASUREMENTS (one pass)
# =====================================================================================
t0 = time.time()
emit("TRAJ SUITE -- single submission")

DIMS = (2, 3, 5, 8)
MIXES = (  # (w_prop, w_ref, w_scen)
    (1.0, 0.0, 0.0),      # purely propositional -- the contract model's home ground
    (0.7, 0.2, 0.1),
    (0.5, 0.3, 0.2),
    (0.34, 0.33, 0.33),
    (0.2, 0.4, 0.4),
)
TRIALS = 120

M1 = {}
for d in DIMS:
    for mix in MIXES:
        for pname, pfn in PROCESSES.items():
            vals = []
            for s in range(TRIALS):
                rng = random.Random(s * 7919 + d * 31 + int(mix[1] * 100))
                lat = Latent(d, mix[0], mix[1], mix[2], rng)
                x, bs, pl = pfn(lat, rng)
                vals.append(evaluate(lat, x, bs, pl))
            M1[(d, mix, pname)] = statistics.fmean(vals)

M2 = {}
for rname, rfn in REGIONS.items():
    for n in (4, 8, 16, 32):
        rng = random.Random(4242 + n)
        M2[(rname, n, "prop")] = prop_accuracy(rfn, n, rng)
        rng = random.Random(4242 + n)
        M2[(rname, n, "exemplar")] = exemplar_accuracy(rfn, n, rng)

M3 = {}
for n_played in (0, 1, 2, 3):
    vals = []
    for s in range(200):
        rng = random.Random(s * 7919 + n_played)
        lat = Latent(4, 0.5, 0.0, 0.5, rng)
        played = set(range(n_played))
        x = list(lat.target)
        vals.append(lat.u_scen(x, played) if played else 0.0)
    M3[n_played] = statistics.fmean(vals)

M4 = {}
for d in DIMS:
    for rounds in (6, 12, 24, 48):
        vals = []
        for s in range(120):
            rng = random.Random(s * 7919 + d + rounds)
            lat = Latent(d, 1.0, 0.0, 0.0, rng)
            x, bs, pl = process_selection_only(lat, rng, rounds=rounds)
            vals.append(lat.u_prop(x))
        M4[(d, rounds)] = statistics.fmean(vals)
M4H = {}
for d in DIMS:
    for rep in (False, True):
        ok = sum(selection_hard_constraint(d, 24, random.Random(s * 7919 + d), represented=rep)
                 for s in range(150))
        M4H[(d, rep)] = ok / 150.0

M6 = {}
for d in DIMS:
    for mix in MIXES:
        spreads = []
        for person in range(60):
            finals = []
            for path in range(6):
                rng = random.Random(person * 104729 + path * 7919)
                lat = Latent(d, mix[0], mix[1], mix[2], random.Random(person * 104729))
                x, bs, pl = process_trajectory(lat, rng)
                finals.append(x)
            centroid = [statistics.fmean(f[i] for f in finals) for i in range(d)]
            spreads.append(statistics.fmean(math.dist(f, centroid) / math.sqrt(d)
                                            for f in finals))
        M6[(d, mix)] = statistics.fmean(spreads)

emit("measurements complete in %.1f s" % (time.time() - t0))

# =====================================================================================
# ASSERTIONS (written before results were read)
# =====================================================================================
CASES = []
def case(cid, group, desc, ok):
    CASES.append((cid, group, desc, bool(ok)))

PURE = MIXES[0]
n = 0
# --- N1 THE DECISIVE TEST: contract falls short once the want is not purely propositional
for d in DIMS:
    for mix in MIXES[1:]:
        n += 1
        case("N1-%04d" % n, "N1 DECISIVE: perfect day-one contract falls short of trajectory",
             "d=%d mix=%s" % (d, mix), M1[(d, mix, "contract")] < M1[(d, mix, "trajectory")])

# --- N2 CONTROL: on purely propositional wants the contract model must NOT lose
n = 0
for d in DIMS:
    n += 1
    case("N2-%04d" % n, "N2 control: purely propositional want -> contract is not beaten",
         "d=%d" % d,
         M1[(d, PURE, "contract")] >= max(M1[(d, PURE, p)] for p in PROCESSES) - 1e-9)

# --- N3 the shortfall grows with the non-propositional share
n = 0
for d in DIMS:
    n += 1
    gap_small = M1[(d, MIXES[1], "trajectory")] - M1[(d, MIXES[1], "contract")]
    gap_large = M1[(d, MIXES[4], "trajectory")] - M1[(d, MIXES[4], "contract")]
    case("N3-%04d" % n, "N3 shortfall grows with the non-propositional share",
         "d=%d" % d, gap_large > gap_small)

# --- N4 exemplars beat axis-aligned propositions on non-axis-aligned regions
n = 0
for rname in ("rotated_box", "annulus"):
    for nn in (4, 8, 16, 32):
        n += 1
        case("N4-%04d" % n, "N4 exemplars beat axis-aligned clauses off-axis",
             "%s n=%d" % (rname, nn),
             M2[(rname, nn, "exemplar")] > M2[(rname, nn, "prop")])

# --- N5 CONTROL: on an axis-aligned box, propositions must be competitive
n = 0
for nn in (4, 8, 16, 32):
    n += 1
    case("N5-%04d" % n, "N5 control: propositions competitive on an axis-aligned region",
         "n=%d" % nn, M2[("axis_box", nn, "prop")] >= 0.90)

# --- N6 scenario-generated requirements appear only when the scenario is played
n = 0
for k in (1, 2, 3):
    n += 1
    case("N6-%04d" % n, "N6 scenario requirements surface only when played",
         "played=%d" % k, M3[k] > M3[0])
case("N6-9001", "N6b nothing is contributed before any scenario is played",
     "played=0", M3[0] == 0.0)

# --- N7 pure selection converges more slowly in higher dimensions
n = 0
for rounds in (6, 12, 24, 48):
    n += 1
    case("N7-%04d" % n, "N7 selection converges worse as dimensionality rises",
         "rounds=%d" % rounds, M4[(8, rounds)] < M4[(2, rounds)])

# --- N8 pure selection cannot hold a hard constraint; representing it fixes that
n = 0
for d in DIMS:
    n += 1
    case("N8-%04d" % n, "N8 pure selection violates the non-negotiable constraint",
         "d=%d" % d, M4H[(d, False)] < 0.5)
for d in DIMS:
    n += 1
    case("N8-%04d" % n, "N8b representing the constraint holds it",
         "d=%d" % d, M4H[(d, True)] > M4H[(d, False)])

# --- N9 the synthesis beats every single structure alone
n = 0
for d in DIMS:
    for mix in MIXES[1:]:
        n += 1
        singles = max(M1[(d, mix, p)] for p in ("contract", "selection_only", "exemplar"))
        case("N9-%04d" % n, "N9 synthesis beats every single structure",
             "d=%d mix=%s" % (d, mix), M1[(d, mix, "synthesis")] > singles)

# --- N10 PATH DEPENDENCE: same person, different proposal paths -> different final want
n = 0
for d in DIMS:
    for mix in MIXES:
        n += 1
        case("N10-%04d" % n, "N10 path dependence is non-zero",
             "d=%d mix=%s" % (d, mix), M6[(d, mix)] > 0.01)
for d in DIMS:
    n += 1
    case("N10-9%03d" % d, "N10b path dependence grows with the non-propositional share",
         "d=%d" % d, M6[(d, MIXES[4])] > M6[(d, MIXES[0])])

emit("assertions defined: %d" % len(CASES))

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
        shown = 0
        for cid, desc, ok in rows:
            if not ok and shown < 6:
                emit("      FAILED %s : %s" % (cid, desc)); shown += 1
        if len(rows) - p > 6:
            emit("      ... and %d more" % (len(rows) - p - 6))
emit("")
emit("TOTAL: %d/%d cases passed" % (total, len(CASES)))
emit("SUBMISSION RESULT: %s" % ("ACCEPTED (all cases)" if total == len(CASES)
                                else "REJECTED (%d failing)" % (len(CASES) - total)))

emit("")
emit("--- measurements (no interpretation) ---")
emit("M1 final satisfaction (d=5), by want-mix (w_prop, w_ref, w_scen):")
emit("  mix                | contract | trajectory | selection | exemplar | synthesis")
for mix in MIXES:
    emit("  (%.2f,%.2f,%.2f) | %8.3f | %10.3f | %9.3f | %8.3f | %.3f"
         % (mix[0], mix[1], mix[2], M1[(5, mix, "contract")], M1[(5, mix, "trajectory")],
            M1[(5, mix, "selection_only")], M1[(5, mix, "exemplar")],
            M1[(5, mix, "synthesis")]))
emit("M1 contract shortfall vs trajectory, by dimension (mix 0.2/0.4/0.4):")
emit("  " + ", ".join("d=%d gap=%+.3f" % (d, M1[(d, MIXES[4], "trajectory")]
                                          - M1[(d, MIXES[4], "contract")]) for d in DIMS))
emit("M2 region accuracy, propositions vs exemplars:")
for rname in REGIONS:
    emit("  %-12s " % rname + ", ".join(
        "n=%d prop=%.3f ex=%.3f" % (nn, M2[(rname, nn, "prop")], M2[(rname, nn, "exemplar")])
        for nn in (4, 16, 32)))
emit("M3 scenario-derived satisfaction by scenarios played: " +
     ", ".join("played=%d -> %.3f" % (k, M3[k]) for k in (0, 1, 2, 3)))
emit("M4 pure-selection convergence (u_prop):")
for d in DIMS:
    emit("  d=%d : " % d + ", ".join("r=%d %.3f" % (r, M4[(d, r)]) for r in (6, 12, 24, 48)))
emit("M4 hard-constraint hold rate: " + ", ".join(
    "d=%d selection=%.2f represented=%.2f" % (d, M4H[(d, False)], M4H[(d, True)]) for d in DIMS))
emit("M6 path dependence (mean spread of final designs, same person, 6 paths):")
for mix in MIXES:
    emit("  mix (%.2f,%.2f,%.2f) : " % mix + ", ".join(
        "d=%d %.4f" % (d, M6[(d, mix)]) for d in DIMS))
emit("total wall time %.1f s" % (time.time() - t0))

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "TRAJ-SUBMISSION.txt"), "w",
             encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if total == len(CASES) else 1)
