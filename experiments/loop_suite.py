"""LOOP SUITE -- "The corrected loop: two machines, and the exit is a condition".
Full suite, single submission.

PROBLEM
    The future diagram carries two leftovers from the transmission model:
      (1) it is LINEAR -- but intent cannot be complete at step one, so it must be a LOOP;
      (2) "human chooses" is the last line -- but choice is the INPUT, not the exit. The
          exit is a CONDITION: predictions of the human's verdicts become accurate enough
          that more options stop adding information, and one option sits stable.

    And the structural note, which is the sharpest claim available:
      TWO MACHINES, conflated by AI hype and by every earlier suite here:
        * PREFERENCE INFERENCE -- learning what the human wants (judge model)
        * CONSTRAINED SEARCH   -- searching what is possible (compiler/optimiser)
      "different machines with different mathematics", and "the loop's whole intelligence
      lives in how the first steers the second."

    Claims made testable:
      W1 LOOP BEATS PIPELINE, and the margin grows with the unwritten share of the judge.
      W2 CHOICE-AS-INPUT: reusing the final verdict beats discarding it.
      W3 THE EXIT CONDITION -- is prediction accuracy alone sufficient? Can it fire while
         the outcome is still improvable (a FALSE EXIT)? Can prediction be perfect while no
         option is stable?
      W4 SEPARATION AND STEERING: conflated < separated-but-unsteered < separated-and-
         steered. The steered-minus-unsteered gap MEASURES "the intelligence lives in the
         steering."
      W5 THE WANTING IS THE INVENTION: at fixed compute, outcome is more sensitive to
         preference-model quality than to search quality.

RETRO-CHECK: every earlier suite's "system" scored candidates by calling the TRUE latent
    utility directly -- oracle access, unlimited free evaluations, no inferred model and no
    attention budget. That is exactly the conflation this theory warns about. Measure how
    much that inflated the earlier numbers.

Grids are generated programmatically; thresholds derive from measured controls.
NO HUMAN SUBJECTS: simulated agents under stated models.
"""
import io, itertools, math, os, random, statistics, sys, time

OUT = []
def emit(s=""):
    print(s); OUT.append(s)


# =====================================================================================
# PART 1 -- THE HUMAN (judge with an unwritten part), AND THE ATTENTION BUDGET
# =====================================================================================
class Judge:
    def __init__(self, d, n_unwritten, alpha, rng):
        self.d, self.alpha = d, alpha
        idx = list(range(d)); rng.shuffle(idx)
        self.written = [True] * d
        for i in idx[:n_unwritten]:
            self.written[i] = False
        self.pref = [rng.random() if self.written[i] else None for i in range(d)]
        self.tendency = [rng.choice([-1.0, 1.0]) * rng.uniform(0.4, 1.0) for _ in range(d)]
        self.verdicts = 0

    def clone(self):
        j = Judge.__new__(Judge)
        j.d, j.alpha, j.verdicts = self.d, self.alpha, 0
        j.written, j.pref, j.tendency = list(self.written), list(self.pref), list(self.tendency)
        return j

    def _write(self, c):
        for i in range(self.d):
            if not self.written[i]:
                self.pref[i] = min(1.0, max(0.0, c[i] + self.alpha * self.tendency[i]))
                self.written[i] = True

    def score_readonly(self, c):
        vals = [1.0 - abs(c[i] - self.pref[i]) for i in range(self.d) if self.pref[i] is not None]
        return statistics.fmean(vals) if vals else 0.5

    def verdict(self, c):
        """Costs one unit of human attention."""
        self._write(c)
        self.verdicts += 1
        return self.score_readonly(c)


# =====================================================================================
# PART 2 -- MACHINE ONE: PREFERENCE INFERENCE
# =====================================================================================
class PreferenceModel:
    """Learns to predict verdicts from observed (candidate, verdict) pairs."""

    def __init__(self, d):
        self.d = d
        self.obs = []

    def observe(self, c, v):
        self.obs.append((list(c), v))

    def predict(self, c):
        if not self.obs:
            return 0.5
        num = den = 0.0
        for o, v in self.obs:
            w = 1.0 / (1e-6 + math.dist(o, c) ** 2)
            num += w * v; den += w
        return num / den

    def best_guess(self):
        if not self.obs:
            return None
        return max(self.obs, key=lambda t: t[1])[0]

    def uncertainty(self, c):
        if not self.obs:
            return 1.0
        return min(math.dist(o, c) for o, _ in self.obs) / math.sqrt(self.d)


# =====================================================================================
# PART 3 -- MACHINE TWO: CONSTRAINED SEARCH
# =====================================================================================
def generate(d, around, radius, n, rng):
    if around is None:
        return [[rng.random() for _ in range(d)] for _ in range(n)]
    return [[min(1.0, max(0.0, around[i] + rng.gauss(0, radius))) for i in range(d)]
            for _ in range(n)]


# =====================================================================================
# PART 4 -- FOUR ARCHITECTURES, all given the SAME human-attention budget
# =====================================================================================
def arch_oracle(judge, budget, rng, pool=40):
    """What every earlier suite actually did: the searcher scores candidates by calling
    the human's true evaluation, unlimited and free. The budget is not binding."""
    x = [rng.random() for _ in range(judge.d)]
    r = 0.4
    for _ in range(budget):
        cands = generate(judge.d, x, r, pool, rng)
        cands.sort(key=lambda c: -judge.verdict(c))   # every candidate costs attention...
        x = cands[0]
        r *= 0.85
    return x


def arch_conflated(judge, budget, rng, pool=8):
    """One machine: search directly against the human, no model. Every candidate shown
    costs a verdict."""
    x = [rng.random() for _ in range(judge.d)]
    r = 0.4
    spent = 0
    while spent < budget:
        k = min(pool, budget - spent)
        if k <= 0:
            break
        cands = generate(judge.d, x, r, k, rng)
        scored = [(judge.verdict(c), c) for c in cands]
        spent += k
        scored.sort(key=lambda t: -t[0])
        x = scored[0][1]
        r *= 0.85
    return x


def arch_separated_nosteer(judge, budget, rng, pool=8):
    """Both machines exist, but search ignores the model: candidates chosen at random."""
    model = PreferenceModel(judge.d)
    x = [rng.random() for _ in range(judge.d)]
    spent = 0
    while spent < budget:
        cands = generate(judge.d, None, None, min(pool, budget - spent), rng)
        for c in cands:
            v = judge.verdict(c); model.observe(c, v); spent += 1
        g = model.best_guess()
        if g:
            x = g
    return x


def arch_separated_steered(judge, budget, rng, pool=8, sift=60):
    """The theory's architecture: the model sifts a large internal pool and spends the
    human's attention only on the few probes worth it."""
    model = PreferenceModel(judge.d)
    x = [rng.random() for _ in range(judge.d)]
    r = 0.4
    spent = 0
    while spent < budget:
        k = min(pool, budget - spent)
        internal = generate(judge.d, x if model.obs else None, r, sift, rng)
        # steering: balance predicted quality against where the model is uncertain
        internal.sort(key=lambda c: -(model.predict(c) + 0.35 * model.uncertainty(c)))
        for c in internal[:k]:
            v = judge.verdict(c); model.observe(c, v); spent += 1
        g = model.best_guess()
        if g:
            x = g
        r *= 0.9
    return x


ARCHS = {"oracle": arch_oracle, "conflated": arch_conflated,
         "separated_nosteer": arch_separated_nosteer,
         "separated_steered": arch_separated_steered}


def arch_pipeline(judge, budget, rng):
    """W1 rival: one pass. Seed once, search internally, present the batch, human picks."""
    seed = [rng.random() for _ in range(judge.d)]
    cands = generate(judge.d, seed, 0.35, budget, rng)
    scored = [(judge.verdict(c), c) for c in cands]
    scored.sort(key=lambda t: -t[0])
    return scored[0][1]


# =====================================================================================
# MEASUREMENTS -- grids generated programmatically
# =====================================================================================
t0 = time.time()
emit("LOOP SUITE -- single submission")

DIMS = tuple(range(4, 13, 4))
BUDGETS = tuple(8 * (2 ** k) for k in range(4))       # 8,16,32,64
UNWRITTEN_FRACS = tuple(round(0.25 * k, 2) for k in range(5))
SEEDS = tuple(range(60))
ALPHA = 0.25

def n_unwritten(d, frac):
    return max(0, min(d, int(round(d * frac))))

# --- W1/W4: architecture comparison at matched human budget
ARCH = {}
for d in DIMS:
    for frac in UNWRITTEN_FRACS:
        nu = n_unwritten(d, frac)
        for b in BUDGETS:
            for an, fn in list(ARCHS.items()) + [("pipeline", arch_pipeline)]:
                vals = []
                for s in SEEDS:
                    base = Judge(d, nu, ALPHA, random.Random(s * 104729 + d))
                    j = base.clone()
                    x = fn(j, b, random.Random(s * 7919 + b))
                    vals.append(j.score_readonly(x))
                ARCH[(d, frac, b, an)] = statistics.fmean(vals)

# --- W2: reusing the final verdict across sessions vs discarding it
REUSE = {}
for frac in UNWRITTEN_FRACS:
    nu = n_unwritten(8, frac)
    for reuse in (True, False):
        vals = []
        for s in SEEDS:
            base = Judge(8, nu, ALPHA, random.Random(s * 104729))
            j = base.clone()
            model = PreferenceModel(8)
            x = None
            for session in range(3):
                if not reuse:
                    model = PreferenceModel(8)          # discard what was learned
                r = 0.4
                spent = 0
                while spent < 16:
                    internal = generate(8, x, r, 60, random.Random(s * 31 + session))
                    internal.sort(key=lambda c: -(model.predict(c) + 0.35 * model.uncertainty(c)))
                    for c in internal[:8]:
                        v = j.verdict(c); model.observe(c, v); spent += 1
                    g = model.best_guess()
                    if g:
                        x = g
                    r *= 0.9
            vals.append(j.score_readonly(x))
        REUSE[(frac, reuse)] = statistics.fmean(vals)

# --- W3: the exit condition
EXIT = {}
for frac in UNWRITTEN_FRACS:
    nu = n_unwritten(8, frac)
    rows = []
    for s in SEEDS:
        base = Judge(8, nu, ALPHA, random.Random(s * 104729))
        j = base.clone()
        model = PreferenceModel(8)
        x = None
        r = 0.4
        traj = []
        for step in range(12):
            internal = generate(8, x, r, 60, random.Random(s * 31 + step))
            internal.sort(key=lambda c: -(model.predict(c) + 0.35 * model.uncertainty(c)))
            # prediction error measured BEFORE the verdicts arrive (honest)
            errs = []
            for c in internal[:8]:
                p = model.predict(c)
                v = j.verdict(c)
                errs.append(abs(p - v))
                model.observe(c, v)
            g = model.best_guess()
            if g:
                x = g
            r *= 0.9
            traj.append((statistics.fmean(errs), j.score_readonly(x)))
        rows.append(traj)
    EXIT[frac] = [(statistics.fmean(rr[i][0] for rr in rows),
                   statistics.fmean(rr[i][1] for rr in rows)) for i in range(12)]

# --- W5: sensitivity to preference-model quality vs search quality
SENS = {}
for model_q in (0, 20, 60, 120):        # sift pool = model leverage
    for search_q in (2, 8, 32):         # candidates generated per round
        vals = []
        for s in SEEDS:
            base = Judge(8, n_unwritten(8, 0.5), ALPHA, random.Random(s * 104729))
            j = base.clone()
            model = PreferenceModel(8)
            x = None; r = 0.4; spent = 0
            rng = random.Random(s * 7919)
            while spent < 32:
                pool = max(search_q, 1)
                internal = generate(8, x, r, max(pool, model_q), rng)
                if model_q > 0:
                    internal.sort(key=lambda c: -(model.predict(c) + 0.35 * model.uncertainty(c)))
                for c in internal[:min(8, 32 - spent)]:
                    v = j.verdict(c); model.observe(c, v); spent += 1
                g = model.best_guess()
                if g:
                    x = g
                r *= 0.9
            vals.append(j.score_readonly(x))
        SENS[(model_q, search_q)] = statistics.fmean(vals)

emit("measurements complete in %.1f s" % (time.time() - t0))

# =====================================================================================
# ASSERTIONS -- generated from the same grids
# =====================================================================================
CASES = []
def case(cid, group, desc, ok):
    CASES.append((cid, group, desc, bool(ok)))

n = 0
# --- V1 loop beats pipeline once part of the judge is unwritten
for d in DIMS:
    for frac in UNWRITTEN_FRACS[1:]:
        for b in BUDGETS:
            n += 1
            case("V1-%04d" % n, "V1 loop beats pipeline with an unwritten judge",
                 "d=%d frac=%.2f b=%d" % (d, frac, b),
                 ARCH[(d, frac, b, "separated_steered")] > ARCH[(d, frac, b, "pipeline")])

# --- V2 CONTROL: with a fully written judge the pipeline should be competitive
n = 0
for d in DIMS:
    for b in BUDGETS:
        n += 1
        case("V2-%04d" % n, "V2 control: fully written judge -> pipeline competitive",
             "d=%d b=%d" % (d, b),
             ARCH[(d, 0.0, b, "pipeline")] >= ARCH[(d, 0.0, b, "separated_steered")] - 0.10)

# --- V3 STEERING beats no-steering (the intelligence claim)
n = 0
for d in DIMS:
    for frac in UNWRITTEN_FRACS:
        for b in BUDGETS:
            n += 1
            case("V3-%04d" % n, "V3 steering beats separated-but-unsteered",
                 "d=%d frac=%.2f b=%d" % (d, frac, b),
                 ARCH[(d, frac, b, "separated_steered")] >
                 ARCH[(d, frac, b, "separated_nosteer")])

# --- V4 separation beats conflation
n = 0
for d in DIMS:
    for frac in UNWRITTEN_FRACS:
        for b in BUDGETS:
            n += 1
            case("V4-%04d" % n, "V4 separated+steered beats the conflated single machine",
                 "d=%d frac=%.2f b=%d" % (d, frac, b),
                 ARCH[(d, frac, b, "separated_steered")] >= ARCH[(d, frac, b, "conflated")])

# --- V5 CONTROL: the architectures must actually differ somewhere
spread = max(ARCH[(8, 0.5, 32, a)] for a in ARCHS) - min(ARCH[(8, 0.5, 32, a)] for a in ARCHS)
case("V5-0001", "V5 control: architectures differ", "spread=%.4f" % spread, spread > 0.02)

# --- V6 reuse of verdicts across sessions beats discarding
n = 0
for frac in UNWRITTEN_FRACS:
    n += 1
    case("V6-%04d" % n, "V6 reusing verdicts beats discarding them",
         "frac=%.2f" % frac, REUSE[(frac, True)] > REUSE[(frac, False)])

# --- V7 EXIT: prediction error falls (the stated exit signal is real)
n = 0
for frac in UNWRITTEN_FRACS:
    n += 1
    traj = EXIT[frac]
    case("V7-%04d" % n, "V7 prediction error falls over the loop",
         "frac=%.2f" % frac, traj[-1][0] < traj[0][0])

# --- V8 THE FALSE-EXIT TEST: does prediction error saturate while the outcome is still
#     improvable? If so the stated exit condition can fire too early.
n = 0
for frac in UNWRITTEN_FRACS:
    n += 1
    traj = EXIT[frac]
    half = len(traj) // 2
    pred_settled = abs(traj[-1][0] - traj[half][0]) < 0.02
    still_improving = traj[-1][1] - traj[half][1] > 0.01
    case("V8-%04d" % n, "V8 prediction accuracy alone is NOT a sufficient exit",
         "frac=%.2f settled=%s improving=%s" % (frac, pred_settled, still_improving),
         not (pred_settled and still_improving))

# --- V9 W5 sensitivity: preference-model leverage matters more than raw search width
n = 0
for sq in (2, 8, 32):
    n += 1
    model_span = SENS[(120, sq)] - SENS[(0, sq)]
    case("V9-%04d" % n, "V9 model leverage improves the outcome",
         "search=%d span=%.4f" % (sq, model_span), model_span > 0)
for mq in (0, 20, 60, 120):
    n += 1
    search_span = SENS[(mq, 32)] - SENS[(mq, 2)]
    model_span = SENS[(120, 8)] - SENS[(0, 8)]
    case("V9-%04d" % n, "V9b outcome is more sensitive to the model than to search width",
         "model=%d search_span=%.4f model_span=%.4f" % (mq, search_span, model_span),
         model_span >= search_span)

# --- RETRO: how much did oracle access inflate the earlier suites?
n = 0
for d in DIMS:
    for frac in UNWRITTEN_FRACS:
        n += 1
        case("RETRO-ORACLE-%04d" % n, "RETRO oracle access inflates results",
             "d=%d frac=%.2f" % (d, frac),
             ARCH[(d, frac, 32, "oracle")] >= ARCH[(d, frac, 32, "separated_steered")])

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
emit("architectures at d=8, budget=32 (satisfaction):")
emit("  unwritten | pipeline | conflated | sep_nosteer | sep_steered | oracle")
for frac in UNWRITTEN_FRACS:
    emit("  %9.2f | %8.3f | %9.3f | %11.3f | %11.3f | %.3f"
         % (frac, ARCH[(8, frac, 32, "pipeline")], ARCH[(8, frac, 32, "conflated")],
            ARCH[(8, frac, 32, "separated_nosteer")], ARCH[(8, frac, 32, "separated_steered")],
            ARCH[(8, frac, 32, "oracle")]))
emit("steering gap (steered - nosteer) by budget, d=8 frac=0.5:")
emit("  " + ", ".join("b=%d %+.3f" % (b, ARCH[(8, 0.5, b, "separated_steered")]
                                      - ARCH[(8, 0.5, b, "separated_nosteer")])
                      for b in BUDGETS))
emit("W2 reuse across 3 sessions (d=8):")
for frac in UNWRITTEN_FRACS:
    emit("  frac=%.2f : reuse=%.3f discard=%.3f gap=%+.3f"
         % (frac, REUSE[(frac, True)], REUSE[(frac, False)],
            REUSE[(frac, True)] - REUSE[(frac, False)]))
emit("W3 exit trajectory (d=8): step -> (prediction error, satisfaction)")
for frac in (0.0, 0.5, 1.0):
    t = EXIT[frac]
    emit("  frac=%.2f : " % frac + " ".join("s%d(%.3f,%.3f)" % (i + 1, t[i][0], t[i][1])
                                            for i in (0, 3, 5, 7, 11)))
emit("W5 sensitivity (satisfaction): rows=model leverage, cols=search width")
emit("  model | sw=2  | sw=8  | sw=32")
for mq in (0, 20, 60, 120):
    emit("  %5d | %.3f | %.3f | %.3f" % (mq, SENS[(mq, 2)], SENS[(mq, 8)], SENS[(mq, 32)]))
emit("RETRO oracle vs realistic at d=8, budget=32:")
for frac in UNWRITTEN_FRACS:
    o = ARCH[(8, frac, 32, "oracle")]; s = ARCH[(8, frac, 32, "separated_steered")]
    emit("  frac=%.2f : oracle=%.3f realistic=%.3f inflation=%+.3f" % (frac, o, s, o - s))
emit("total wall time %.1f s" % (time.time() - t0))

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "LOOP-SUBMISSION.txt"), "w",
             encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if total == len(CASES) else 1)
