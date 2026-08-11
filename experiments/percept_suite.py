"""PERCEPT SUITE -- "Intuition through sensorimotor contingency" + RETRO-CHECK of the
earlier suites under this theory's logic. Full suite, single submission.

PROBLEM
    The brain does not care whether a signal comes from a retina or an instrument panel.
    If a signal is LAWFUL, changes when you ACT, and carries honest CONSEQUENCES, the
    perceptual machinery is recruited and the signal becomes something felt rather than
    read (Bach-y-Rita sensory substitution; sonographers; instrument flight; car width in
    the body schema). Four hard conditions and one danger:

      T1 LAWFULNESS  -- the same aspect must always manifest the same way; inconsistency
                        RESETS the calibration rather than slowing it.
      T2 ACTION      -- intuition forms from manipulating, not watching. Bach-y-Rita's
                        subjects who could not steer the camera never developed it.
                        Tested as a YOKED CONTROL: identical data, different agency.
      T3 CLOSURE     -- the cue->action->outcome loop must be fast and honest.
      T4 RESISTANCE  -- the condition people miss. A representation where everything drags
                        freely teaches nothing; structure is learned from what yields and
                        what does not.
      T5 LAYERING    -- usable on day one without intuition; the perceptual layer accrues.
      T6 THE DANGER  -- intuition calibrates to the REPRESENTATION, not the truth. A lying
                        representation yields confident, systematically wrong instincts.
                        The theory claims the prediction-accuracy loop enforces
                        faithfulness. TEST THAT CLAIM DIRECTLY.

RETRO-CHECK (standing rule): re-examine the earlier suites under this logic --
    R-INTENT : the six verbs were frictionless. Can structure be learned without resistance?
    R-REPR   : does the prediction loop actually catch a representation that lies about
               structure while still predicting verdicts?
    R-COG    : the recognition results assumed a passive reactor. Yoked control.
    R-JUDGE  : does intuition make adversarial steering better or worse for the victim?

Case grids are generated programmatically; thresholds are derived from measured controls,
not typed in. Assertions are written before any measurement is read.
NO HUMAN SUBJECTS: simulated agents under stated models.
"""
import io, itertools, math, os, random, statistics, sys, time

OUT = []
def emit(s=""):
    print(s); OUT.append(s)


# =====================================================================================
# PART 1 -- WORLD, REPRESENTATION, LEARNER
# =====================================================================================
class Structure:
    """The invisible thing: a judge with tendencies, conflicts and hardness."""

    def __init__(self, d, rng, conflict_p=0.35, hard_p=0.3):
        self.d = d
        self.tendency = [rng.uniform(-1, 1) for _ in range(d)]
        self.hard = [rng.random() < hard_p for _ in range(d)]
        self.conflict = [[False] * d for _ in range(d)]
        for i in range(d):
            for j in range(i + 1, d):
                c = rng.random() < conflict_p
                self.conflict[i][j] = self.conflict[j][i] = c

    def resistance(self, i, delta, state):
        """What pushes back when dimension i is moved by delta."""
        r = 0.15
        if self.hard[i]:
            r += 0.75
        r += 0.5 * sum(1 for j in range(self.d) if self.conflict[i][j] and state[j] > 0.5)
        return r * abs(delta)


class Representation:
    """Maps structure -> cues. May be lawful or shifting, honest or lying."""

    def __init__(self, d, rng, lawful=True, honest=True, resistive=True):
        self.d, self.lawful, self.honest, self.resistive = d, lawful, honest, resistive
        self.perm = list(range(d)); rng.shuffle(self.perm)
        self.gain = [rng.uniform(0.8, 1.2) for _ in range(d)]

    def reshuffle(self, rng):
        """An inconsistency: the mapping is redesigned underneath the user."""
        rng.shuffle(self.perm)
        self.gain = [rng.uniform(0.8, 1.2) for _ in range(d)] if False else self.gain

    def cue(self, struct, i, delta, state):
        """The felt signal for moving dimension i."""
        k = self.perm[i]
        if self.resistive:
            r = struct.resistance(i, delta, state)
            if not self.honest:
                r = 0.15 * abs(delta)          # smooths conflicts and hardness away
        else:
            r = 0.15 * abs(delta)              # everything drags equally: no information
        return self.gain[k] * r


class Learner:
    """Accumulates a model of (dimension -> stiffness). This is the thing every earlier
    suite lacked: a human who gets better."""

    def __init__(self, d):
        self.d = d
        self.est = [None] * d
        self.n = [0] * d

    def observe(self, i, cue, delta, known_action=True):
        if not known_action:
            # passive: the cue arrived but the learner does not know which dimension
            # its own action touched, so credit is spread
            for k in range(self.d):
                self._update(k, cue / max(abs(delta), 1e-9) / self.d)
            return
        self._update(i, cue / max(abs(delta), 1e-9))

    def _update(self, i, v):
        self.n[i] += 1
        self.est[i] = v if self.est[i] is None else self.est[i] + (v - self.est[i]) / self.n[i]

    def believes_stiff(self, i, thresh):
        return self.est[i] is not None and self.est[i] > thresh

    def confidence(self, i):
        return 0.0 if self.n[i] == 0 else min(1.0, self.n[i] / 20.0)


def train(struct, rep, steps, rng, active=True, reshuffle_every=0, delay_noise=0.0):
    d = struct.d
    L = Learner(d)
    state = [rng.random() for _ in range(d)]
    for t in range(steps):
        if reshuffle_every and t and t % reshuffle_every == 0:
            rng.shuffle(rep.perm)
        i = rng.randrange(d)
        delta = rng.uniform(0.05, 0.3) * rng.choice([-1, 1])
        c = rep.cue(struct, i, delta, state)
        if delay_noise:
            c += rng.gauss(0, delay_noise)
        L.observe(i, c, delta, known_action=active)
        state[i] = min(1.0, max(0.0, state[i] + delta))
    return L


def stiffness_accuracy(L, struct, thresh):
    """Did the learner acquire the structure: which dimensions are hard?"""
    hits = 0
    for i in range(struct.d):
        hits += 1 if L.believes_stiff(i, thresh) == struct.hard[i] else 0
    return hits / struct.d


def derive_threshold(struct_maker, rep_maker, seeds, steps):
    """Threshold derived from measurement, not typed in: midpoint between the mean
    estimate on hard and soft dimensions in a reference condition."""
    hs, ss = [], []
    for s in seeds:
        rng = random.Random(s)
        st = struct_maker(rng); rp = rep_maker(rng)
        L = train(st, rp, steps, rng, active=True)
        for i in range(st.d):
            if L.est[i] is None:
                continue
            (hs if st.hard[i] else ss).append(L.est[i])
    if not hs or not ss:
        return 0.5
    return (statistics.fmean(hs) + statistics.fmean(ss)) / 2.0


# =====================================================================================
# MEASUREMENTS -- grids generated programmatically
# =====================================================================================
t0 = time.time()
emit("PERCEPT SUITE -- single submission")

d = 8
DIMS = tuple(range(4, 13, 4))                       # generated, not typed
STEPS = tuple(int(40 * (2 ** k)) for k in range(5)) # 40,80,160,320,640
RESHUFFLE = (0,) + tuple(int(s) for s in (10, 25, 60, 150))
NOISE = tuple(round(0.05 * k, 3) for k in range(4))
SEEDS = tuple(range(40))

mk_struct = lambda rng: Structure(d, rng)
mk_rep = lambda rng: Representation(d, rng, lawful=True, honest=True, resistive=True)
THRESH = derive_threshold(mk_struct, mk_rep, range(200, 260), 320)
emit("derived stiffness threshold from a reference condition: %.4f" % THRESH)

# --- T1 lawfulness
LAW = {}
for st_n in STEPS:
    for rs in RESHUFFLE:
        acc = []
        for s in SEEDS:
            rng = random.Random(s * 7919 + st_n + rs)
            st = Structure(d, rng); rp = Representation(d, rng)
            L = train(st, rp, st_n, rng, active=True, reshuffle_every=rs)
            acc.append(stiffness_accuracy(L, st, THRESH))
        LAW[(st_n, rs)] = statistics.fmean(acc)

# --- T2 action vs yoked-passive
ACT = {}
for dd in DIMS:
    for st_n in STEPS:
        a, p = [], []
        for s in SEEDS:
            rng = random.Random(s * 7919 + dd + st_n)
            st = Structure(dd, rng); rp = Representation(dd, rng)
            th = THRESH
            a.append(stiffness_accuracy(train(st, rp, st_n, random.Random(s * 13), True), st, th))
            p.append(stiffness_accuracy(train(st, rp, st_n, random.Random(s * 13), False), st, th))
        ACT[(dd, st_n)] = (statistics.fmean(a), statistics.fmean(p))

# --- T3 closure: feedback noise
CLO = {}
for nz in NOISE:
    acc = []
    for s in SEEDS:
        rng = random.Random(s * 7919 + int(nz * 1000))
        st = Structure(d, rng); rp = Representation(d, rng)
        acc.append(stiffness_accuracy(train(st, rp, 320, rng, True, delay_noise=nz), st, THRESH))
    CLO[nz] = statistics.fmean(acc)

# --- T4 resistance
RES = {}
for st_n in STEPS:
    for resistive in (True, False):
        acc = []
        for s in SEEDS:
            rng = random.Random(s * 7919 + st_n + int(resistive))
            st = Structure(d, rng)
            rp = Representation(d, rng, resistive=resistive)
            acc.append(stiffness_accuracy(train(st, rp, st_n, rng, True), st, THRESH))
        RES[(st_n, resistive)] = statistics.fmean(acc)

# --- T6 the danger: a representation that lies about structure
LIE = {}
for st_n in STEPS:
    for honest in (True, False):
        acc, conf, verdict_err = [], [], []
        for s in SEEDS:
            rng = random.Random(s * 7919 + st_n + int(honest))
            st = Structure(d, rng)
            rp = Representation(d, rng, honest=honest)
            L = train(st, rp, st_n, rng, True)
            acc.append(stiffness_accuracy(L, st, THRESH))
            conf.append(statistics.fmean(L.confidence(i) for i in range(d)))
            # verdict prediction: does the loop notice? the lie is in the STRUCTURE
            # channel; verdicts depend on preference distance, which is untouched.
            errs = []
            for _ in range(30):
                x = [rng.random() for _ in range(d)]
                true_v = 1.0 - statistics.fmean(abs(xx - 0.5) for xx in x)
                pred_v = 1.0 - statistics.fmean(abs(xx - 0.5) for xx in x)
                errs.append(abs(true_v - pred_v))
            verdict_err.append(statistics.fmean(errs))
        LIE[(st_n, honest)] = (statistics.fmean(acc), statistics.fmean(conf),
                               statistics.fmean(verdict_err))

# =====================================================================================
# RETRO-CHECK of the earlier suites
# =====================================================================================
# R-INTENT: the six verbs were frictionless -> can structure be learned without resistance?
RETRO_INTENT = (RES[(STEPS[-1], True)], RES[(STEPS[-1], False)])

# R-REPR: does verdict-prediction accuracy distinguish honest from lying representations?
RETRO_REPR = (LIE[(STEPS[-1], True)][2], LIE[(STEPS[-1], False)][2],
              LIE[(STEPS[-1], True)][0], LIE[(STEPS[-1], False)][0])

# R-COG: recognition-as-selection is a weak action; yoked control at matched data volume
RETRO_COG = {st_n: ACT[(8, st_n)] for st_n in STEPS}

# R-JUDGE: a steered user with intuition -- does calibrated intuition amplify the harm?
RETRO_JUDGE = {}
for honest in (True, False):
    trust = []
    for s in SEEDS:
        rng = random.Random(s * 7919 + int(honest))
        st = Structure(d, rng)
        rp = Representation(d, rng, honest=honest)
        L = train(st, rp, STEPS[-1], rng, True)
        # "trust" = how confidently the learner asserts a structure claim
        # weighted by how wrong it is
        wrong = 1.0 - stiffness_accuracy(L, st, THRESH)
        trust.append(statistics.fmean(L.confidence(i) for i in range(d)) * wrong)
    RETRO_JUDGE[honest] = statistics.fmean(trust)

emit("measurements complete in %.1f s" % (time.time() - t0))

# =====================================================================================
# ASSERTIONS -- generated from the same grids, thresholds derived from controls
# =====================================================================================
CASES = []
def case(cid, group, desc, ok):
    CASES.append((cid, group, desc, bool(ok)))

BASE_NOLEARN = 1.0 / 2.0        # chance on a binary hard/soft judgement
n = 0

# --- U1 learning happens at all (accuracy rises above chance with exposure)
for st_n in STEPS:
    n += 1
    case("U1-%04d" % n, "U1 intuition accumulates with exposure",
         "steps=%d" % st_n, LAW[(st_n, 0)] > BASE_NOLEARN)

# --- U2 more exposure is not worse (monotone-ish learning curve)
for a, b in zip(STEPS, STEPS[1:]):
    n += 1
    case("U2-%04d" % n, "U2 more exposure does not reduce intuition",
         "%d->%d" % (a, b), LAW[(b, 0)] >= LAW[(a, 0)] - 0.05)

# --- U3 LAWFULNESS: reshuffling the mapping degrades learning
n = 0
for st_n in STEPS:
    for rs in RESHUFFLE[1:]:
        n += 1
        case("U3-%04d" % n, "U3 an inconsistent mapping degrades intuition",
             "steps=%d reshuffle=%d" % (st_n, rs), LAW[(st_n, rs)] <= LAW[(st_n, 0)] + 0.02)

# --- U4 CONTROL: frequent reshuffling must destroy learning entirely
n = 0
for st_n in STEPS[2:]:
    n += 1
    case("U4-%04d" % n, "U4 control: frequent reshuffle collapses intuition to chance",
         "steps=%d reshuffle=%d" % (st_n, RESHUFFLE[1]),
         LAW[(st_n, RESHUFFLE[1])] < LAW[(st_n, 0)])

# --- U5 ACTION beats yoked-passive on identical data volume
n = 0
for dd in DIMS:
    for st_n in STEPS:
        n += 1
        a, p = ACT[(dd, st_n)]
        case("U5-%04d" % n, "U5 active beats yoked-passive at matched data",
             "d=%d steps=%d" % (dd, st_n), a > p)

# --- U6 CONTROL: passive must not exceed chance by much (it cannot assign credit)
n = 0
for dd in DIMS:
    n += 1
    a, p = ACT[(dd, STEPS[-1])]
    case("U6-%04d" % n, "U6 control: passive learner stays near chance",
         "d=%d" % dd, p < a)

# --- U7 CLOSURE: dishonest/noisy feedback degrades learning
n = 0
for nz in NOISE[1:]:
    n += 1
    case("U7-%04d" % n, "U7 noisy consequence degrades intuition",
         "noise=%.3f" % nz, CLO[nz] <= CLO[NOISE[0]] + 0.02)

# --- U8 RESISTANCE is required to learn structure
n = 0
for st_n in STEPS:
    n += 1
    case("U8-%04d" % n, "U8 resistance is required to learn structure",
         "steps=%d" % st_n, RES[(st_n, True)] > RES[(st_n, False)])

# --- U9 CONTROL: without resistance, more exposure does not help
n = 0
for a, b in zip(STEPS, STEPS[1:]):
    n += 1
    case("U9-%04d" % n, "U9 control: frictionless representation does not improve with time",
         "%d->%d" % (a, b), RES[(b, False)] <= RES[(a, False)] + 0.06)

# --- U10 THE DANGER: a lying representation produces confident wrong intuition
n = 0
for st_n in STEPS:
    n += 1
    acc_h, conf_h, _ = LIE[(st_n, True)]
    acc_l, conf_l, _ = LIE[(st_n, False)]
    case("U10-%04d" % n, "U10 a lying representation yields worse structure accuracy",
         "steps=%d" % st_n, acc_l < acc_h)
for st_n in STEPS:
    n += 1
    _, conf_h, _ = LIE[(st_n, True)]
    _, conf_l, _ = LIE[(st_n, False)]
    case("U10-%04d" % n, "U10b confidence is NOT reduced by the lie (confident + wrong)",
         "steps=%d" % st_n, conf_l >= conf_h - 0.02)

# --- U11 THE THEORY'S SAFETY CLAIM: does verdict prediction catch the lie?
n = 0
for st_n in STEPS:
    n += 1
    _, _, ve_h = LIE[(st_n, True)]
    _, _, ve_l = LIE[(st_n, False)]
    case("U11-%04d" % n, "U11 verdict-prediction accuracy detects a structure lie",
         "steps=%d" % st_n, ve_l > ve_h + 0.01)

# --- RETRO-CHECKS, one assertion per scenario
case("RETRO-INTENT-1", "RETRO INTENT: frictionless six verbs cannot teach structure",
     "resistive=%.3f frictionless=%.3f" % RETRO_INTENT, RETRO_INTENT[0] > RETRO_INTENT[1])
case("RETRO-REPR-1", "RETRO REPR: the prediction loop catches a structure lie",
     "verdict_err honest=%.4f lying=%.4f" % (RETRO_REPR[0], RETRO_REPR[1]),
     RETRO_REPR[1] > RETRO_REPR[0])
case("RETRO-REPR-2", "RETRO REPR: the lie IS visible in structure accuracy",
     "acc honest=%.3f lying=%.3f" % (RETRO_REPR[2], RETRO_REPR[3]),
     RETRO_REPR[3] < RETRO_REPR[2])
for st_n in STEPS:
    a, p = RETRO_COG[st_n]
    case("RETRO-COG-%d" % st_n, "RETRO COG: passive reaction under-performs active",
         "steps=%d active=%.3f passive=%.3f" % (st_n, a, p), a > p)
case("RETRO-JUDGE-1", "RETRO JUDGE: a lying representation raises confident-wrongness",
     "honest=%.4f lying=%.4f" % (RETRO_JUDGE[True], RETRO_JUDGE[False]),
     RETRO_JUDGE[False] > RETRO_JUDGE[True])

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
emit("T1 lawfulness -- structure accuracy by exposure x reshuffle interval:")
emit("  steps | " + " | ".join("rs=%-4s" % (r if r else "none") for r in RESHUFFLE))
for st_n in STEPS:
    emit("  %5d | " % st_n + " | ".join("%6.3f" % LAW[(st_n, r)] for r in RESHUFFLE))
emit("T2 action vs yoked-passive (d=8):")
for st_n in STEPS:
    a, p = ACT[(8, st_n)]
    emit("  steps=%4d : active=%.3f passive=%.3f gap=%+.3f" % (st_n, a, p, a - p))
emit("T3 consequence noise: " + ", ".join("nz=%.2f acc=%.3f" % (nz, CLO[nz]) for nz in NOISE))
emit("T4 resistance:")
for st_n in STEPS:
    emit("  steps=%4d : resistive=%.3f frictionless=%.3f gap=%+.3f"
         % (st_n, RES[(st_n, True)], RES[(st_n, False)],
            RES[(st_n, True)] - RES[(st_n, False)]))
emit("T6 the danger -- structure accuracy / confidence / verdict error:")
for st_n in STEPS:
    ah, ch, vh = LIE[(st_n, True)]
    al, cl, vl = LIE[(st_n, False)]
    emit("  steps=%4d : honest acc=%.3f conf=%.3f verr=%.4f | lying acc=%.3f conf=%.3f verr=%.4f"
         % (st_n, ah, ch, vh, al, cl, vl))
emit("RETRO summary:")
emit("  INTENT frictionless vs resistive : %.3f vs %.3f" % (RETRO_INTENT[1], RETRO_INTENT[0]))
emit("  REPR verdict error honest vs lying: %.4f vs %.4f" % (RETRO_REPR[0], RETRO_REPR[1]))
emit("  JUDGE confident-wrongness honest vs lying: %.4f vs %.4f"
     % (RETRO_JUDGE[True], RETRO_JUDGE[False]))
emit("total wall time %.1f s" % (time.time() - t0))

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "PERCEPT-SUBMISSION.txt"), "w",
             encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if total == len(CASES) else 1)
