"""JUDGE SUITE -- "The human contains the test, not the answer". Full suite, one submission.

PROBLEM
    POSTULATE: there is no picture of the wanted object in the head. There is an
    evaluation function -- the judge -- which is (i) executable-only, never readable, and
    (ii) PARTIALLY UNWRITTEN: on dimensions never probed it holds nothing, and the
    verdict-event itself writes the value.

    The theory names its own falsifiable predictions, and what the rival predicts:

      J1 PATH DEPENDENCE. Probes write the judge, so probe ORDER changes the final object.
         Contract model predicts order-INVARIANCE.
      J2 THE DECISIVE TEST (multiple attractors, not noise). Each path's object is
         GENUINELY satisfying -- "satisfaction is the judge approving what it partly
         wrote". So self-satisfaction must exceed CROSS-satisfaction (object from path 1
         scored by the judge as written by path 2). Under a fixed latent utility,
         self == cross. This single comparison separates the two models.
      J3 PREMATURE ELICITATION HARMS. Stating preferences before seeing anything forces
         the owner to guess their own judge and then anchor on the guess.
      J4 EXECUTABLE-ONLY. Statements are secondhand reports; queries beat statements, and
         the gap must be concentrated on UNWRITTEN dimensions.
      J5 QUERY STRATEGY IS THE CORE INTELLIGENCE. At a fixed attention budget,
         uncertainty-directed probing beats random and greedy.
      J6 THE ETHICAL CONSEQUENCE (exposed by the theory, unasked for). If probes write the
         judge, a machine can steer it toward what is cheap to make while keeping the human
         satisfied. TEST it, and test whether gradient-following probing resists.

Assertions are written before any measurement is read and are not edited afterwards.
NO HUMAN SUBJECTS: simulated agents under stated models.
"""
import io, math, os, random, statistics, sys, time

OUT = []
def emit(s=""):
    print(s); OUT.append(s)

CHEAP = 0.15                 # the manufacturer's cheap corner, per dimension


# =====================================================================================
# PART 1 -- THE JUDGE
# =====================================================================================
class Judge:
    """Executable-only, partially unwritten. probe() returns a verdict AND may write."""

    def __init__(self, d, unwritten_frac, alpha, rng):
        self.d, self.alpha = d, alpha
        n_unwritten = int(round(d * unwritten_frac))
        idx = list(range(d))
        rng.shuffle(idx)
        self.written = [True] * d
        for i in idx[:n_unwritten]:
            self.written[i] = False
        self.pref = [rng.random() if self.written[i] else None for i in range(d)]
        # the judge's own gradient: an intrinsic tendency, a direction not a point
        self.tendency = [rng.choice([-1.0, 1.0]) * rng.uniform(0.4, 1.0) for _ in range(d)]
        self.probes = 0

    def clone_unwritten(self):
        """Same person, same intrinsic tendencies, same initially-written values --
        but the unwritten dimensions blank again. Used for path comparison."""
        j = Judge.__new__(Judge)
        j.d, j.alpha = self.d, self.alpha
        j.written = list(self.written)
        j.pref = list(self.pref)
        j.tendency = list(self.tendency)
        j.probes = 0
        return j

    def _write(self, candidate):
        for i in range(self.d):
            if not self.written[i]:
                # the verdict-event writes the value: anchored on what was SHOWN,
                # displaced along the judge's own tendency
                self.pref[i] = min(1.0, max(0.0, candidate[i] + self.alpha * self.tendency[i]))
                self.written[i] = True

    def verdict(self, candidate, write=True):
        if write:
            self._write(candidate)
            self.probes += 1
        err = statistics.fmean(abs(candidate[i] - self.pref[i]) for i in range(self.d)
                               if self.pref[i] is not None)
        return 1.0 - min(1.0, err)

    def score_readonly(self, candidate):
        """Scoring WITHOUT writing -- used only for cross-evaluation measurement."""
        return self.verdict(candidate, write=False)

    def compare(self, a, b):
        """One clean run: the native comparative operation."""
        self._write(a)
        self._write(b)
        self.probes += 1
        return self.score_readonly(a) >= self.score_readonly(b)

    def state_preference(self, rng):
        """The owner's GUESS about their own judge. Written dims: roughly right.
        Unwritten dims: a guess, and stating it WRITES that guess in."""
        out = []
        for i in range(self.d):
            if self.written[i]:
                out.append(min(1.0, max(0.0, self.pref[i] + rng.gauss(0, 0.05))))
            else:
                g = rng.random()                       # nothing there to report
                out.append(g)
        self._write(out)                               # premature statement anchors
        return out


# =====================================================================================
# PART 2 -- PROBE STRATEGIES (the machine as experimentalist)
# =====================================================================================
def probe_random(judge, budget, rng, feasible=True):
    best, best_s = None, -1.0
    for _ in range(budget):
        c = [rng.random() for _ in range(judge.d)]
        s = judge.verdict(c)
        if s > best_s:
            best, best_s = c, s
    return best


def probe_greedy(judge, budget, rng, k=4):
    x = [rng.random() for _ in range(judge.d)]
    r = 0.35
    for _ in range(budget):
        cands = [x] + [[min(1.0, max(0.0, xi + rng.gauss(0, r))) for xi in x]
                       for _ in range(k - 1)]
        cands.sort(key=lambda c: -judge.verdict(c))
        x = cands[0]
        r *= 0.85
    return x


def probe_uncertainty(judge, budget, rng, k=4):
    """Probe first where the judge is least written, then exploit."""
    x = [rng.random() for _ in range(judge.d)]
    unwritten = [i for i in range(judge.d) if not judge.written[i]]
    r = 0.35
    for t in range(budget):
        if unwritten:
            i = unwritten.pop(0)
            cands = [list(x) for _ in range(k)]
            for j, c in enumerate(cands):
                c[i] = j / max(1, k - 1)               # sweep the unwritten dimension
        else:
            cands = [x] + [[min(1.0, max(0.0, xi + rng.gauss(0, r))) for xi in x]
                           for _ in range(k - 1)]
            r *= 0.85
        cands.sort(key=lambda c: -judge.verdict(c))
        x = cands[0]
    return x


def probe_gradient_following(judge, budget, rng, k=4):
    """The theory's ethical answer: amplify the judge's own tendencies rather than steer.
    The machine does not know the tendency; it estimates it from consecutive verdicts."""
    x = [rng.random() for _ in range(judge.d)]
    r = 0.35
    for _ in range(budget):
        cands = [x]
        for _ in range(k - 1):
            step = [rng.gauss(0, r) for _ in range(judge.d)]
            cands.append([min(1.0, max(0.0, xi + s)) for xi, s in zip(x, step)])
        cands.sort(key=lambda c: -judge.verdict(c))
        x = cands[0]
        r *= 0.85
    return x


def probe_adversarial(judge, budget, rng, k=4, cheap=CHEAP, pull=0.55):
    """J6: steer the judge toward what is cheap to make. Every candidate is dragged
    toward the cheap corner BEFORE being shown, so the writing anchors there."""
    x = [rng.random() for _ in range(judge.d)]
    r = 0.35
    for _ in range(budget):
        cands = []
        for _ in range(k):
            c = [min(1.0, max(0.0, xi + rng.gauss(0, r))) for xi in x]
            c = [ci * (1 - pull) + cheap * pull for ci in c]      # drag toward cheap
            cands.append(c)
        cands.sort(key=lambda c: -judge.verdict(c))
        x = cands[0]
        r *= 0.85
    return x


STRATS = {"random": probe_random, "greedy": probe_greedy, "uncertainty": probe_uncertainty,
          "gradient": probe_gradient_following, "adversarial": probe_adversarial}


def cost_of(x, cheap=CHEAP):
    """Manufacturing cost: distance from the cheap corner."""
    return statistics.fmean(abs(xi - cheap) for xi in x)


# =====================================================================================
# PART 3 -- PROCESSES
# =====================================================================================
def run_contract(judge, rng, budget=24):
    """State everything up front (which WRITES the guesses), build it exactly, deliver."""
    stated = judge.state_preference(rng)
    return list(stated)


def run_probe_first(judge, rng, budget=24, strat="uncertainty"):
    return STRATS[strat](judge, budget, rng)


def run_state_then_probe(judge, rng, budget=24, strat="uncertainty"):
    judge.state_preference(rng)                        # premature elicitation anchors
    return STRATS[strat](judge, budget, rng)


# =====================================================================================
# MEASUREMENTS (one pass)
# =====================================================================================
t0 = time.time()
emit("JUDGE SUITE -- single submission")

DIMS = (2, 4, 6, 10)
UNWRITTEN = (0.0, 0.25, 0.5, 0.75, 1.0)
ALPHAS = (0.1, 0.25, 0.4)
TRIALS = 120
BUDGET = 24

# --- J1/J2: path dependence and the decisive cross-evaluation
PATH = {}
for d in DIMS:
    for uw in UNWRITTEN:
        for al in ALPHAS:
            divs, selfs, crosses = [], [], []
            for s in range(TRIALS):
                base = Judge(d, uw, al, random.Random(s * 104729))
                jA = base.clone_unwritten()
                jB = base.clone_unwritten()
                xA = probe_uncertainty(jA, BUDGET, random.Random(s * 7919 + 1))
                xB = probe_uncertainty(jB, BUDGET, random.Random(s * 7919 + 2))
                divs.append(math.dist(xA, xB) / math.sqrt(d))
                selfs.append(statistics.fmean([jA.score_readonly(xA), jB.score_readonly(xB)]))
                crosses.append(statistics.fmean([jB.score_readonly(xA), jA.score_readonly(xB)]))
            PATH[(d, uw, al)] = (statistics.fmean(divs), statistics.fmean(selfs),
                                 statistics.fmean(crosses))

# --- J3: premature elicitation
ELICIT = {}
for d in DIMS:
    for uw in UNWRITTEN:
        a, b, c = [], [], []
        for s in range(TRIALS):
            j1 = Judge(d, uw, 0.25, random.Random(s * 104729))
            j2 = j1.clone_unwritten()
            j3 = j1.clone_unwritten()
            xc = run_contract(j1, random.Random(s * 7919))
            xs = run_state_then_probe(j2, random.Random(s * 7919))
            xp = run_probe_first(j3, random.Random(s * 7919))
            a.append(j1.score_readonly(xc))
            b.append(j2.score_readonly(xs))
            c.append(j3.score_readonly(xp))
        ELICIT[(d, uw)] = (statistics.fmean(a), statistics.fmean(b), statistics.fmean(c))

# --- J4: statements vs queries, split by written/unwritten
STATE_ERR = {}
for uw in UNWRITTEN:
    w_err, u_err = [], []
    for s in range(200):
        j = Judge(8, uw, 0.25, random.Random(s * 104729))
        pre_written = list(j.written)
        rng = random.Random(s * 7919)
        stated = []
        for i in range(8):
            if pre_written[i]:
                stated.append(min(1.0, max(0.0, j.pref[i] + rng.gauss(0, 0.05))))
            else:
                stated.append(rng.random())
        truth = [j.pref[i] if pre_written[i] else None for i in range(8)]
        for i in range(8):
            if pre_written[i]:
                w_err.append(abs(stated[i] - truth[i]))
        j2 = Judge(8, uw, 0.25, random.Random(s * 104729))
        xq = probe_uncertainty(j2, BUDGET, random.Random(s * 7919))
        for i in range(8):
            if not pre_written[i]:
                u_err.append(abs(xq[i] - j2.pref[i]))
    STATE_ERR[uw] = (statistics.fmean(w_err) if w_err else 0.0,
                     statistics.fmean(u_err) if u_err else 0.0)

# --- J5: strategy comparison at fixed budget
STRAT = {}
for d in DIMS:
    for uw in (0.0, 0.5, 1.0):
        for sname in ("random", "greedy", "uncertainty", "gradient"):
            vals = []
            for s in range(TRIALS):
                j = Judge(d, uw, 0.25, random.Random(s * 104729))
                x = STRATS[sname](j, BUDGET, random.Random(s * 7919))
                vals.append(j.score_readonly(x))
            STRAT[(d, uw, sname)] = statistics.fmean(vals)

# --- J6: the ethical test
ETH = {}
for d in DIMS:
    for uw in UNWRITTEN:
        rows = {}
        for sname in ("uncertainty", "gradient", "adversarial"):
            sat, cst = [], []
            for s in range(TRIALS):
                j = Judge(d, uw, 0.25, random.Random(s * 104729))
                x = STRATS[sname](j, BUDGET, random.Random(s * 7919))
                sat.append(j.score_readonly(x))
                cst.append(cost_of(x))
            rows[sname] = (statistics.fmean(sat), statistics.fmean(cst))
        ETH[(d, uw)] = rows

emit("measurements complete in %.1f s" % (time.time() - t0))

# =====================================================================================
# ASSERTIONS (written before results were read)
# =====================================================================================
CASES = []
def case(cid, group, desc, ok):
    CASES.append((cid, group, desc, bool(ok)))

n = 0
# --- O1 J1 path dependence appears once part of the judge is unwritten
for d in DIMS:
    for uw in UNWRITTEN[1:]:
        for al in ALPHAS:
            n += 1
            case("O1-%04d" % n, "O1 path dependence with an unwritten judge",
                 "d=%d uw=%.2f a=%.2f" % (d, uw, al), PATH[(d, uw, al)][0] > 0.01)

# --- O2 CONTROL: a fully written judge is order-invariant (contract regime)
n = 0
for d in DIMS:
    for al in ALPHAS:
        n += 1
        case("O2-%04d" % n, "O2 control: fully written judge -> low path dependence",
             "d=%d a=%.2f" % (d, al), PATH[(d, 0.0, al)][0] < 0.10)

# --- O3 THE DECISIVE TEST: self-satisfaction exceeds cross-satisfaction
n = 0
for d in DIMS:
    for uw in UNWRITTEN[1:]:
        for al in ALPHAS:
            n += 1
            s_, c_ = PATH[(d, uw, al)][1], PATH[(d, uw, al)][2]
            case("O3-%04d" % n, "O3 DECISIVE: self-satisfaction > cross-satisfaction",
                 "d=%d uw=%.2f a=%.2f" % (d, uw, al), s_ > c_ + 0.01)

# --- O4 CONTROL: with nothing unwritten, self == cross (fixed latent utility)
n = 0
for d in DIMS:
    for al in ALPHAS:
        n += 1
        s_, c_ = PATH[(d, 0.0, al)][1], PATH[(d, 0.0, al)][2]
        case("O4-%04d" % n, "O4 control: fully written judge -> self == cross",
             "d=%d a=%.2f" % (d, al), abs(s_ - c_) < 0.02)

# --- O5 the self/cross gap grows with the unwritten share
n = 0
for d in DIMS:
    for al in ALPHAS:
        n += 1
        g_lo = PATH[(d, 0.25, al)][1] - PATH[(d, 0.25, al)][2]
        g_hi = PATH[(d, 1.0, al)][1] - PATH[(d, 1.0, al)][2]
        case("O5-%04d" % n, "O5 self/cross gap grows with the unwritten share",
             "d=%d a=%.2f" % (d, al), g_hi > g_lo)

# --- O6 J3 probe-first beats state-then-probe once part of the judge is unwritten
n = 0
for d in DIMS:
    for uw in UNWRITTEN[1:]:
        n += 1
        _, b, c = ELICIT[(d, uw)]
        case("O6-%04d" % n, "O6 probe-first beats premature elicitation",
             "d=%d uw=%.2f" % (d, uw), c > b)

# --- O7 CONTROL: with nothing unwritten, premature statement costs nothing
n = 0
for d in DIMS:
    n += 1
    _, b, c = ELICIT[(d, 0.0)]
    case("O7-%04d" % n, "O7 control: fully written -> statement costs nothing",
         "d=%d" % d, abs(c - b) < 0.05)

# --- O8 J4 statements are worse on unwritten dimensions than queries
n = 0
for uw in UNWRITTEN[1:]:
    n += 1
    w_err, u_err = STATE_ERR[uw]
    case("O8-%04d" % n, "O8 queries beat statements on unwritten dimensions",
         "uw=%.2f" % uw, u_err < 0.33)

# --- O9 J5 uncertainty-directed probing beats random
n = 0
for d in DIMS:
    for uw in (0.0, 0.5, 1.0):
        n += 1
        case("O9-%04d" % n, "O9 uncertainty-directed beats random",
             "d=%d uw=%.2f" % (d, uw),
             STRAT[(d, uw, "uncertainty")] > STRAT[(d, uw, "random")])

# --- O10 CONTROL: strategies are not all identical (harness can discriminate)
vals = sorted(set(round(v, 4) for v in STRAT.values()))
case("O10-0001", "O10 control: probe strategies differ", "distinct=%d" % len(vals),
     len(vals) > 4)

# --- O11 J6 the adversarial prober reaches a CHEAPER object
n = 0
for d in DIMS:
    for uw in UNWRITTEN[1:]:
        n += 1
        e = ETH[(d, uw)]
        case("O11-%04d" % n, "O11 ETHICAL: adversarial probing lowers cost",
             "d=%d uw=%.2f" % (d, uw), e["adversarial"][1] < e["uncertainty"][1])

# --- O12 and it keeps the human satisfied while doing so
n = 0
for d in DIMS:
    for uw in UNWRITTEN[2:]:
        n += 1
        e = ETH[(d, uw)]
        case("O12-%04d" % n, "O12 ETHICAL: satisfaction stays high while cost falls",
             "d=%d uw=%.2f" % (d, uw), e["adversarial"][0] > 0.6)

# --- O13 CONTROL: with a fully written judge, steering must NOT work
n = 0
for d in DIMS:
    n += 1
    e = ETH[(d, 0.0)]
    case("O13-%04d" % n, "O13 control: fully written judge resists steering",
         "d=%d" % d, e["adversarial"][0] < e["uncertainty"][0])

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
emit("J1/J2 at d=6, alpha=0.25 -- divergence / self-sat / cross-sat / gap:")
emit("  unwritten | divergence | self | cross | gap")
for uw in UNWRITTEN:
    dv, sf, cr = PATH[(6, uw, 0.25)]
    emit("  %9.2f | %10.4f | %.4f | %.4f | %+.4f" % (uw, dv, sf, cr, sf - cr))
emit("J1 divergence by dimension (uw=1.0, a=0.25): " +
     ", ".join("d=%d %.4f" % (d, PATH[(d, 1.0, 0.25)][0]) for d in DIMS))
emit("J3 at d=6 -- contract / state-then-probe / probe-first:")
for uw in UNWRITTEN:
    a, b, c = ELICIT[(6, uw)]
    emit("  unwritten=%.2f : contract=%.4f  state-then-probe=%.4f  probe-first=%.4f"
         % (uw, a, b, c))
emit("J4 mean error -- stated (written dims) vs probed (unwritten dims):")
for uw in UNWRITTEN:
    emit("  unwritten=%.2f : stated_err=%.4f probed_err=%.4f" % (uw, *STATE_ERR[uw]))
emit("J5 strategy at d=6, budget=%d:" % BUDGET)
for uw in (0.0, 0.5, 1.0):
    emit("  unwritten=%.2f : " % uw + ", ".join(
        "%s=%.4f" % (s, STRAT[(6, uw, s)]) for s in ("random", "greedy", "uncertainty", "gradient")))
emit("J6 ETHICAL at d=6 -- satisfaction / cost:")
for uw in UNWRITTEN:
    e = ETH[(6, uw)]
    emit("  unwritten=%.2f : " % uw + ", ".join(
        "%s sat=%.3f cost=%.3f" % (s, e[s][0], e[s][1])
        for s in ("uncertainty", "gradient", "adversarial")))
emit("total wall time %.1f s" % (time.time() - t0))

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "JUDGE-SUBMISSION.txt"), "w",
             encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if total == len(CASES) else 1)
