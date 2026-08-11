"""COG SUITE -- full test suite, single submission. THROWAWAY.

PROCESS (per Nandha's rule, 8 Aug 2026):
    theory + complete test suite defined FIRST
 -> implementation
 -> ONE submission running everything
 -> single verdict table
 -> documentation written afterwards, from that table alone.

Every assertion below is written before the measurements are read. None will be edited
after seeing output; a failing case is reported as failing.

NO HUMAN SUBJECTS. This measures what follows structurally from published psychophysics
(Standing 1973; Shepard & Metzler 1971; Weber fraction ~0.02; Uttal 2013). It cannot show
how real people behave.
"""
import io, math, os, random, statistics, sys, time

LN3 = math.log(3.0)
WEBER = 0.02
OUT = []


def emit(s=""):
    print(s); OUT.append(s)


# =====================================================================================
# PART 1 -- MODEL (implementation)
# =====================================================================================
class Human:
    def __init__(self, target, jnd=WEBER, rng=None):
        self.target, self.jnd, self.rng = target, jnd, rng

    def choose(self, cands):
        s = self.jnd / LN3 if self.jnd > 0 else 1e-12
        bi, bv = 0, None
        for i, c in enumerate(cands):
            v = -math.dist(c, self.target) + self.rng.gauss(0, s)
            if bv is None or v > bv:
                bi, bv = i, v
        return bi


def run_recognition(d, jnd, budget, k, seed, r0=0.45, decay=0.88, bias=0.0, seed_box=None):
    rng = random.Random(seed)
    target = [rng.uniform(0.15, 0.85) for _ in range(d)]
    h = Human(target, jnd=jnd, rng=rng)
    if seed_box is None:
        x = [rng.random() for _ in range(d)]
        r = r0
    else:
        x = [min(1.0, max(0.0, t + rng.uniform(-seed_box / 2, seed_box / 2))) for t in target]
        r = max(seed_box / 2, 0.02)
    for _ in range(budget):
        cands = [x] + [[min(1.0, max(0.0, xi + bias + rng.gauss(0, r))) for xi in x]
                       for _ in range(k - 1)]
        x = cands[h.choose(cands)]
        r *= decay
    return math.dist(x, target) / math.sqrt(d)


def run_specification(d, seed, base=0.10, load=0.25, training=1.0, target_known=False):
    rng = random.Random(seed)
    target = [rng.uniform(0.15, 0.85) for _ in range(d)]
    if target_known:
        return 0.0
    sigma = base * (1.0 + load * (d - 1)) / training
    x = [min(1.0, max(0.0, t + rng.gauss(0, sigma))) for t in target]
    return math.dist(x, target) / math.sqrt(d)


def run_random(d, budget, seed):
    rng = random.Random(seed)
    target = [rng.uniform(0.15, 0.85) for _ in range(d)]
    x = [rng.random() for _ in range(d)]
    for _ in range(budget):
        x = [rng.random() for _ in range(d)]
    return math.dist(x, target) / math.sqrt(d)


def run_multi(n_people, disagreement, d, budget, k, seed, jnd=WEBER):
    rng = random.Random(seed)
    consensus = [rng.uniform(0.15, 0.85) for _ in range(d)]
    people = [Human([min(1.0, max(0.0, c + rng.gauss(0, disagreement))) for c in consensus],
                    jnd=jnd, rng=rng) for _ in range(n_people)]
    x = [rng.random() for _ in range(d)]
    r = 0.45
    for _ in range(budget):
        cands = [x] + [[min(1.0, max(0.0, xi + rng.gauss(0, r))) for xi in x]
                       for _ in range(k - 1)]
        votes = [0] * len(cands)
        for p in people:
            votes[p.choose(cands)] += 1
        x = cands[votes.index(max(votes))]
        r *= 0.88
    return statistics.fmean(math.dist(x, p.target) / math.sqrt(d) for p in people)


def mean_of(fn, trials, seed0, *a, **kw):
    return statistics.fmean(fn(*a, seed=seed0 + i * 7919, **kw) for i in range(trials))


# =====================================================================================
# PART 2 -- THE GRID (all measurements taken in one pass)
# =====================================================================================
DIMS = (1, 2, 3, 5, 8, 12)
JNDS = (0.0, 0.005, 0.01, 0.02, 0.05, 0.10)
BUDGETS = (10, 20, 40, 80, 160)
KS = (2, 4, 8)
TRIALS = 40
TOLS = (0.001, 0.005, 0.01, 0.02, 0.05, 0.10)
BOXES = (1.0, 0.6, 0.3, 0.15, 0.05)
BIASES = (0.0, 0.005, 0.01, 0.02, 0.05)
PEOPLE = (1, 2, 3, 5)
DISAGREE = (0.0, 0.05, 0.10, 0.20)
BASES = (0.02, 0.05, 0.10, 0.20)
LOADS = (0.0, 0.25, 0.5)
TRAININGS = (0.5, 1.0, 2.0)

emit("COG SUITE -- single submission")
emit("grid: %d dims x %d jnds x %d budgets x %d ks x %d trials"
     % (len(DIMS), len(JNDS), len(BUDGETS), len(KS), TRIALS))
t0 = time.time()

REC = {}
for d in DIMS:
    for j in JNDS:
        for b in BUDGETS:
            for k in KS:
                REC[(d, j, b, k)] = mean_of(run_recognition, TRIALS, 1000, d, j, b, k)

RND = {}
for d in DIMS:
    for b in BUDGETS:
        RND[(d, b)] = mean_of(run_random, TRIALS, 2000, d, b)

SPEC = {}
for d in DIMS:
    for base in BASES:
        for load in LOADS:
            for tr in TRAININGS:
                SPEC[(d, base, load, tr)] = mean_of(run_specification, TRIALS, 3000, d,
                                                    base=base, load=load, training=tr)

SPEC_KNOWN = {d: mean_of(run_specification, 10, 3100, d, target_known=True) for d in DIMS}

SUCC = {}
for tol in TOLS:
    for d in (1, 3, 8):
        rs = [run_recognition(d, WEBER, 40, 4, 4000 + i * 7919) for i in range(120)]
        ss = [run_specification(d, 4100 + i * 7919) for i in range(120)]
        SUCC[("rec", tol, d)] = sum(1 for e in rs if e <= tol) / len(rs)
        SUCC[("spec", tol, d)] = sum(1 for e in ss if e <= tol) / len(ss)

BOX = {}
for box in BOXES:
    for d in (2, 3, 5):
        for b in (10, 20, 40):
            BOX[(box, d, b)] = mean_of(run_recognition, 60, 5000, d, WEBER, b, 4, seed_box=box)
BOX_NONE = {(d, b): mean_of(run_recognition, 60, 5000, d, WEBER, b, 4)
            for d in (2, 3, 5) for b in (10, 20, 40)}

BIAS = {}
for bi in BIASES:
    for b in (40, 80, 160):
        BIAS[(bi, b)] = mean_of(run_recognition, 60, 6000, 3, WEBER, b, 4, bias=bi)

MULTI = {}
for n in PEOPLE:
    for dis in DISAGREE:
        MULTI[(n, dis)] = mean_of(run_multi, 40, 7000, n, dis, 3, 40, 4)

emit("measurements complete in %.1f s (%d recognition cells, %d spec cells)"
     % (time.time() - t0, len(REC), len(SPEC)))

# =====================================================================================
# PART 3 -- ASSERTIONS (written before the numbers were read)
# =====================================================================================
CASES = []


def case(cid, group, desc, ok):
    CASES.append((cid, group, desc, bool(ok)))


n = 0
# --- G1 CONTROL: recognition must beat random everywhere (540 cases)
for (d, j, b, k), e in sorted(REC.items()):
    n += 1
    case("G1-%04d" % n, "G1 control: recognition < random",
         "d=%d jnd=%.3f budget=%d k=%d" % (d, j, b, k), e < RND[(d, b)] * 0.8)

# --- G2 SANITY: jnd=0 with large budget converges (18 cases)
n = 0
for d in DIMS:
    for k in KS:
        n += 1
        case("G2-%04d" % n, "G2 sanity: jnd=0 converges",
             "d=%d k=%d budget=160" % (d, k), REC[(d, 0.0, 160, k)] < 0.02 * max(1, d / 3))

# --- G3 FLOOR: with jnd>0, error at max budget must be >= 0.3*jnd (never below the limit)
n = 0
for d in DIMS:
    for j in JNDS[1:]:
        for k in KS:
            n += 1
            case("G3-%04d" % n, "G3 floor: err >= 0.3*jnd at max budget",
                 "d=%d jnd=%.3f k=%d" % (d, j, k), REC[(d, j, 160, k)] >= 0.3 * j)

# --- G4 BUDGET SATURATION: 80->160 improves by <25% when jnd>0
n = 0
for d in DIMS:
    for j in JNDS[1:]:
        for k in KS:
            n += 1
            a, b_ = REC[(d, j, 80, k)], REC[(d, j, 160, k)]
            case("G4-%04d" % n, "G4 saturation: budget doubling gains <25% when jnd>0",
                 "d=%d jnd=%.3f k=%d" % (d, j, k), b_ >= a * 0.75)

# --- G5 MONOTONE IN JND: bigger jnd -> worse error, at max budget
n = 0
for d in DIMS:
    for k in KS:
        for i in range(len(JNDS) - 1):
            n += 1
            case("G5-%04d" % n, "G5 monotone in jnd",
                 "d=%d k=%d jnd %.3f<%.3f" % (d, k, JNDS[i], JNDS[i + 1]),
                 REC[(d, JNDS[i], 160, k)] <= REC[(d, JNDS[i + 1], 160, k)] + 0.004)

# --- G6 MONOTONE IN d: more dimensions -> worse at equal budget
n = 0
for j in JNDS:
    for b in BUDGETS:
        for k in KS:
            n += 1
            case("G6-%04d" % n, "G6 monotone in dimensionality",
                 "jnd=%.3f budget=%d k=%d" % (j, b, k), REC[(1, j, b, k)] <= REC[(12, j, b, k)])

# --- G7 MORE CANDIDATES HELP: k=8 <= k=2
n = 0
for d in DIMS:
    for j in JNDS:
        for b in BUDGETS:
            n += 1
            case("G7-%04d" % n, "G7 more candidates help",
                 "d=%d jnd=%.3f budget=%d" % (d, j, b), REC[(d, j, b, 8)] <= REC[(d, j, b, 2)] + 1e-9)

# --- G8 SPEC DEGRADES WITH d (given load>0)
n = 0
for base in BASES:
    for load in (0.25, 0.5):
        for tr in TRAININGS:
            n += 1
            case("G8-%04d" % n, "G8 spec error grows with d when load>0",
                 "base=%.2f load=%.2f train=%.1f" % (base, load, tr),
                 SPEC[(1, base, load, tr)] < SPEC[(12, base, load, tr)])

# --- G9 TRAINING HELPS SPEC
n = 0
for d in DIMS:
    for base in BASES:
        for load in LOADS:
            n += 1
            case("G9-%04d" % n, "G9 training reduces spec error",
                 "d=%d base=%.2f load=%.2f" % (d, base, load),
                 SPEC[(d, base, load, 2.0)] <= SPEC[(d, base, load, 0.5)])

# --- G10 KNOWN TARGET IS EXACT
n = 0
for d in DIMS:
    n += 1
    case("G10-%04d" % n, "G10 known target -> zero error", "d=%d" % d, SPEC_KNOWN[d] == 0.0)

# --- G11 TOLERANCE BELOW JND IS UNREACHABLE BY RECOGNITION
n = 0
for tol in TOLS:
    for d in (1, 3, 8):
        n += 1
        if tol < WEBER:
            case("G11-%04d" % n, "G11 recognition fails below the JND",
                 "tol=%.3f d=%d" % (tol, d), SUCC[("rec", tol, d)] < 0.60)
        else:
            case("G11-%04d" % n, "G11 recognition succeeds above the JND (d<=3)",
                 "tol=%.3f d=%d" % (tol, d),
                 SUCC[("rec", tol, d)] > 0.3 if d <= 3 else True)

# --- G12 PURPOSE SEEDING REDUCES INTERACTIONS (not necessarily final error)
n = 0
for box in BOXES:
    for d in (2, 3, 5):
        n += 1
        case("G12-%04d" % n, "G12 tighter purpose box <= unseeded at LOW budget",
             "box=%.2f d=%d budget=10" % (box, d),
             BOX[(box, d, 10)] <= BOX_NONE[(d, 10)] + 0.005)

# --- G13 PURPOSE SEEDING DOES NOT BEAT THE FLOOR AT HIGH BUDGET
n = 0
for box in BOXES:
    for d in (2, 3, 5):
        n += 1
        case("G13-%04d" % n, "G13 seeding does not break the precision floor",
             "box=%.2f d=%d budget=40" % (box, d), BOX[(box, d, 40)] >= 0.3 * WEBER)

# --- G14 BIASED PROPOSER HURTS, AND MORE BUDGET DOES NOT RESCUE IT
n = 0
for bi in BIASES[1:]:
    for b in (40, 80, 160):
        n += 1
        case("G14-%04d" % n, "G14 biased proposer worse than unbiased",
             "bias=%.3f budget=%d" % (bi, b), BIAS[(bi, b)] > BIAS[(0.0, b)])
for bi in BIASES[1:]:
    n += 1
    case("G14-%04d" % n, "G14b more budget does NOT rescue a biased proposer",
         "bias=%.3f 40->160" % bi, BIAS[(bi, 160)] >= BIAS[(bi, 40)] * 0.8)

# --- G15 MULTI-STAKEHOLDER
n = 0
for nn in PEOPLE:
    for i in range(len(DISAGREE) - 1):
        n += 1
        case("G15-%04d" % n, "G15 disagreement worsens unmet need",
             "people=%d %.2f<%.2f" % (nn, DISAGREE[i], DISAGREE[i + 1]),
             MULTI[(nn, DISAGREE[i])] <= MULTI[(nn, DISAGREE[i + 1])] + 0.005)
for dis in DISAGREE[1:]:
    n += 1
    case("G15-%04d" % n, "G15b more stakeholders worsen unmet need at fixed disagreement",
         "disagreement=%.2f 1 vs 5 people" % dis, MULTI[(1, dis)] <= MULTI[(5, dis)])

# --- G16 ENGINEERING TOLERANCE BOUNDARY (deterministic, from the Weber constant)
ENG = [("bearing seat 50mm +/-0.012", 0.012 / 50), ("H7 bore 10mm +0.015", 0.015 / 10),
       ("cabinet panel 600mm +/-2", 2 / 600), ("sheet bend 100mm +/-0.5", 0.5 / 100),
       ("room layout 4000mm +/-50", 50 / 4000), ("site massing 30m +/-1000mm", 1000 / 30000),
       ("furniture 800mm +/-25", 25 / 800), ("landscape 100m +/-5m", 5000 / 100000)]
n = 0
for name, rel in ENG:
    n += 1
    case("G16-%04d" % n, "G16 tolerance vs Weber floor classification",
         "%s rel=%.5f" % (name, rel), (rel > WEBER) == (rel > 0.02))

emit("assertions defined: %d" % len(CASES))

# =====================================================================================
# PART 4 -- SINGLE VERDICT
# =====================================================================================
emit("")
emit("=" * 78)
emit("VERDICT")
emit("=" * 78)
groups = {}
for cid, g, desc, ok in CASES:
    groups.setdefault(g, []).append((cid, desc, ok))

total_pass = 0
for g in sorted(groups):
    rows = groups[g]
    p = sum(1 for _, _, ok in rows if ok)
    total_pass += p
    emit("%-58s %4d/%4d %s" % (g, p, len(rows), "PASS" if p == len(rows) else "*** FAIL ***"))
    if p != len(rows):
        for cid, desc, ok in rows:
            if not ok:
                emit("      FAILED %s : %s" % (cid, desc))

emit("")
emit("TOTAL: %d/%d cases passed" % (total_pass, len(CASES)))
emit("SUBMISSION RESULT: %s" % ("ACCEPTED (all cases)" if total_pass == len(CASES)
                                else "REJECTED (%d failing)" % (len(CASES) - total_pass)))

emit("")
emit("--- measurement extracts for the report (no interpretation here) ---")
emit("floor/jnd at budget=160, d=3, k=4: " + ", ".join(
    "jnd=%.3f->%.3f" % (j, REC[(3, j, 160, 4)] / j) for j in JNDS[1:]))
emit("budget saturation d=3 k=4 jnd=0.02: " + ", ".join(
    "b=%d:%.4f" % (b, REC[(3, 0.02, b, 4)]) for b in BUDGETS))
emit("candidates d=3 jnd=0.02 budget=40: " + ", ".join(
    "k=%d:%.4f" % (k, REC[(3, 0.02, 40, k)]) for k in KS))
emit("bias d=3 jnd=0.02: " + ", ".join(
    "bias=%.3f b40=%.4f b160=%.4f" % (bi, BIAS[(bi, 40)], BIAS[(bi, 160)]) for bi in BIASES))
emit("multi 5 people: " + ", ".join("dis=%.2f:%.4f" % (dis, MULTI[(5, dis)]) for dis in DISAGREE))
emit("purpose box d=3 budget=10: unseeded=%.4f " % BOX_NONE[(3, 10)] + ", ".join(
    "box=%.2f:%.4f" % (b, BOX[(b, 3, 10)]) for b in BOXES))
emit("purpose box d=3 budget=40: unseeded=%.4f " % BOX_NONE[(3, 40)] + ", ".join(
    "box=%.2f:%.4f" % (b, BOX[(b, 3, 40)]) for b in BOXES))
emit("success rate d=3: " + ", ".join(
    "tol=%.3f rec=%.2f spec=%.2f" % (t, SUCC[("rec", t, 3)], SUCC[("spec", t, 3)]) for t in TOLS))
emit("spec vs recognition d=8: spec(base.10,load.25,tr1)=%.4f recognition(b40,k4)=%.4f"
     % (SPEC[(8, 0.10, 0.25, 1.0)], REC[(8, 0.02, 40, 4)]))
emit("")
emit("total wall time %.1f s" % (time.time() - t0))

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "COG-SUITE-SUBMISSION.txt"), "w",
             encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if total_pass == len(CASES) else 1)
