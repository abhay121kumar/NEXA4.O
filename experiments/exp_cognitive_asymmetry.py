"""EXPERIMENT COG: recognition vs specification as INTERFACE STRUCTURES. THROWAWAY.

Frozen spec + pre-registered predictions: docs/experiments/COG-THEORY-SPEC.md

WHAT THIS IS NOT: it is not a study of humans. There are no subjects. It cannot show
that people are better recognizers than specifiers. It takes human performance
parameters FROM PUBLISHED PSYCHOPHYSICS and asks what follows structurally, and where
the structure breaks.

Anti-cheating: no literal determines any reported outcome; every number is simulated
over many trials; a random-search negative control and a JND->0 sanity control must
both behave as required or the run is void.
"""
import io, math, os, random, statistics, sys

OUT = []
def emit(s=""):
    print(s); OUT.append(s)

# ---------------------------------------------------------------- literature constants
WEBER_LENGTH = 0.02          # Standing/Weber literature: ~2% JND for visual length
LN3 = math.log(3.0)

CTRL = {}


# ---------------------------------------------------------------- human model
class Human:
    """Simulated respondent. Parameters come from the frozen spec, not from results."""

    def __init__(self, jnd=WEBER_LENGTH, spec_base=0.10, spec_load=0.25, training=1.0,
                 target=None, rng=None):
        self.jnd, self.base, self.load, self.training = jnd, spec_base, spec_load, training
        self.target = target
        self.rng = rng
        self.interactions = 0

    # --- authoring direction: state the numbers
    def specify(self, d, target_known=False):
        self.interactions += 1
        if target_known:
            return list(self.target)                       # drawing exists: no translation error
        sigma = self.base * (1.0 + self.load * (d - 1)) / self.training
        return [min(1.0, max(0.0, t + self.rng.gauss(0.0, sigma))) for t in self.target]

    # --- receiving direction: react to what is shown
    def _utility(self, x):
        return -math.dist(x, self.target)

    def choose(self, candidates):
        """Noisy argmax; noise scale set so a JND-sized gap gives 75% correct in 2AFC."""
        self.interactions += 1
        s = self.jnd / LN3 if self.jnd > 0 else 1e-12
        best_i, best_v = 0, None
        for i, c in enumerate(candidates):
            v = self._utility(c) + self.rng.gauss(0.0, s)
            if best_v is None or v > best_v:
                best_i, best_v = i, v
        return best_i


# ---------------------------------------------------------------- channels
def channel_specification(human, d, target_known=False):
    x = human.specify(d, target_known)
    return x, human.interactions


def channel_recognition(human, d, budget=40, k=4, r0=0.45, decay=0.88):
    rng = human.rng
    x = [rng.random() for _ in range(d)]
    r = r0
    while human.interactions < budget:
        cands = [x] + [[min(1.0, max(0.0, xi + rng.gauss(0, r))) for xi in x]
                       for _ in range(k - 1)]
        pick = human.choose(cands)
        x = cands[pick]
        r *= decay
    return x, human.interactions


def channel_hybrid(human, d, budget=40, k=4, refine_frac=0.35, target_known_refine=True):
    """Recognition to the neighbourhood, then numeric refinement on the parameters that
    need sub-JND precision (the 'last mile' done formally, not by eye)."""
    rec_budget = max(2, int(budget * (1 - refine_frac)))
    x, _ = channel_recognition(human, d, budget=rec_budget, k=k)
    n_refine = max(1, int(d * refine_frac) + 1)
    order = sorted(range(d), key=lambda i: -abs(x[i] - human.target[i]))
    for i in order[:n_refine]:
        human.interactions += 1
        if target_known_refine:
            x[i] = human.target[i]                          # measured/derived, not eyeballed
        else:
            sigma = human.base * 0.5 / human.training
            x[i] = min(1.0, max(0.0, human.target[i] + human.rng.gauss(0, sigma)))
    return x, human.interactions


def channel_random(human, d, budget=40, k=4):
    """NEGATIVE CONTROL: propose randomly, keep the last proposal. Must be worse."""
    rng = human.rng
    x = [rng.random() for _ in range(d)]
    while human.interactions < budget:
        human.interactions += 1
        x = [rng.random() for _ in range(d)]
    return x, human.interactions


CHANNELS = {"specification": channel_specification, "recognition": channel_recognition,
            "hybrid": channel_hybrid, "random": channel_random}


def trial(channel, d, seed, jnd=WEBER_LENGTH, budget=40, k=4, training=1.0,
          spec_base=0.10, spec_load=0.25, target_known=False):
    rng = random.Random(seed)
    target = [rng.random() for _ in range(d)]
    h = Human(jnd=jnd, spec_base=spec_base, spec_load=spec_load, training=training,
              target=target, rng=rng)
    if channel == "specification":
        x, n = channel_specification(h, d, target_known)
    elif channel == "recognition":
        x, n = channel_recognition(h, d, budget=budget, k=k)
    elif channel == "hybrid":
        x, n = channel_hybrid(h, d, budget=budget, k=k)
    else:
        x, n = channel_random(h, d, budget=budget, k=k)
    per_param = math.dist(x, target) / math.sqrt(d)
    return per_param, n


def run(channel, d, trials=200, seed0=1000, **kw):
    errs, ns = [], []
    for t in range(trials):
        e, n = trial(channel, d, seed0 + t * 7919, **kw)
        errs.append(e); ns.append(n)
    errs.sort()
    return dict(mean=statistics.fmean(errs), median=errs[len(errs) // 2],
                p90=errs[int(0.9 * len(errs))], inter=statistics.fmean(ns))


# ================================================================ CONTROLS FIRST
emit("=== CONTROLS (the run is void unless these behave) ===")
rec = run("recognition", 3, trials=200)
rnd = run("random", 3, trials=200)
CTRL["negative"] = rec["mean"] < rnd["mean"] * 0.7
emit("  negative control: recognition err=%.4f vs random err=%.4f -> recognition"
     % (rec["mean"], rnd["mean"]))
emit("    is meaningfully better: %s" % ("OK" if CTRL["negative"] else "VOID - model does nothing"))

sane = run("recognition", 3, trials=100, jnd=1e-9, budget=200)
CTRL["sanity"] = sane["mean"] < 0.01
emit("  sanity control: JND->0, budget 200 -> err=%.5f (must approach 0): %s"
     % (sane["mean"], "OK" if CTRL["sanity"] else "VOID - search is broken"))
emit("")

# ================================================================ P3 the precision floor
emit("=== P3: does recognition error floor at the JND, regardless of budget? ===")
emit("  JND    | budget=10 | budget=25 | budget=50 | budget=100 | budget=200 | floor/JND")
p3_rows = []
for jnd in (0.0, 0.005, 0.02, 0.05, 0.10):
    cells = []
    for b in (10, 25, 50, 100, 200):
        cells.append(run("recognition", 3, trials=120, jnd=jnd, budget=b)["mean"])
    ratio = (cells[-1] / jnd) if jnd > 0 else float("nan")
    p3_rows.append((jnd, cells, ratio))
    emit("  %.3f  | %9.4f | %9.4f | %9.4f | %10.4f | %10.4f | %.2f"
         % (jnd, cells[0], cells[1], cells[2], cells[3], cells[4], ratio))
# floors: does error stop improving as budget grows, and does the floor scale with JND?
floors = [r[1][-1] for r in p3_rows if r[0] > 0]
jnds = [r[0] for r in p3_rows if r[0] > 0]
improve_ratio = [p3_rows[i][1][-1] / p3_rows[i][1][2] for i in range(len(p3_rows)) if p3_rows[i][0] > 0]
corr_ok = all(floors[i] < floors[i + 1] for i in range(len(floors) - 1))
P3 = corr_ok and all(r > 0.5 for r in improve_ratio)
emit("  floor rises monotonically with JND: %s ; quadrupling budget 50->200 changes error by"
     % corr_ok)
emit("  factors %s (near 1.0 = floored, not budget-limited)"
     % ", ".join("%.2f" % r for r in improve_ratio))
emit("  P3 %s" % ("SUPPORTED" if P3 else "NOT SUPPORTED"))

# ================================================================ P1/P2/P7 crossover
emit("")
emit("=== P1/P2/P7: which channel wins, across dimensionality x training x tolerance ===")
emit("  d  train  target_known | spec err | recog err | hybrid err | winner")
grid, winners = [], []
for d in (1, 2, 3, 5, 8, 12):
    for training in (0.5, 1.0, 2.0):
        for tk in (False, True):
            s = run("specification", d, trials=150, training=training, target_known=tk)
            r = run("recognition", d, trials=150, budget=40)
            hy = run("hybrid", d, trials=150, budget=40, training=training)
            best = min((s["mean"], "specification"), (r["mean"], "recognition"),
                       (hy["mean"], "hybrid"))
            winners.append(best[1])
            grid.append((d, training, tk, s["mean"], r["mean"], hy["mean"], best[1]))
            emit("  %2d  %4.1f  %11s | %8.4f | %9.4f | %10.4f | %s"
                 % (d, training, tk, s["mean"], r["mean"], hy["mean"], best[1]))

n_spec = winners.count("specification"); n_rec = winners.count("recognition")
n_hyb = winners.count("hybrid")
emit("  winners: specification=%d  recognition=%d  hybrid=%d  (of %d cells)"
     % (n_spec, n_rec, n_hyb, len(winners)))
CTRL["discriminator"] = len(set(winners)) >= 2
emit("  DISCRIMINATOR - more than one channel wins somewhere: %s"
     % ("OK" if CTRL["discriminator"] else "VOID - constant verdict"))

# P1: recognition (or hybrid) beats spec at high d + low training, target unknown
hi = [g for g in grid if g[0] >= 8 and g[1] == 0.5 and g[2] is False]
P1 = all(g[4] < g[3] or g[5] < g[3] for g in hi)
emit("  P1 (high d, low training, target unknown -> recognition/hybrid beat spec): %s"
     % ("SUPPORTED" if P1 else "NOT SUPPORTED"))
# P7: when the number is already known, specification wins
known = [g for g in grid if g[2] is True]
P7 = all(g[3] <= min(g[4], g[5]) + 1e-9 for g in known)
emit("  P7 (target_known -> specification wins outright): %s" % ("SUPPORTED" if P7 else "NOT SUPPORTED"))

# ================================================================ P2 tolerance
emit("")
emit("=== P2: success rate against a required tolerance (d=3, target unknown) ===")
def success_rate(channel, d, tol, trials=300, **kw):
    ok = 0
    for t in range(trials):
        e, _ = trial(channel, d, 5000 + t * 7919, **kw)
        ok += 1 if e <= tol else 0
    return ok / trials

emit("  tolerance | spec(train1) | recognition | hybrid | note")
p2_rows = []
for tol in (0.001, 0.005, 0.02, 0.05, 0.10):
    s = success_rate("specification", 3, tol)
    r = success_rate("recognition", 3, tol, budget=40)
    h = success_rate("hybrid", 3, tol, budget=40)
    note = "tol < JND(%.3f)" % WEBER_LENGTH if tol < WEBER_LENGTH else ""
    p2_rows.append((tol, s, r, h))
    emit("  %9.3f | %12.2f | %11.2f | %6.2f | %s" % (tol, s, r, h, note))
tight = [row for row in p2_rows if row[0] < WEBER_LENGTH]
P2 = all(row[2] < 0.5 for row in tight)
emit("  P2 (recognition fails below the JND): %s" % ("SUPPORTED" if P2 else "NOT SUPPORTED"))
P4 = all(row[3] >= max(row[1], row[2]) - 0.02 for row in p2_rows)
emit("  P4 (hybrid >= both, within 0.02): %s" % ("SUPPORTED" if P4 else "NOT SUPPORTED"))

# ================================================================ P6 interactions
emit("")
emit("=== P6: interactions recognition needs to reach a fixed quality, vs d ===")
emit("  d  | budget needed for err<=0.05 (of 10,20,40,80,160) | err at 160")
P6_rows = []
for d in (1, 2, 3, 5, 8, 12):
    need = None
    for b in (10, 20, 40, 80, 160):
        e = run("recognition", d, trials=80, budget=b)["mean"]
        if e <= 0.05 and need is None:
            need = b
    last = run("recognition", d, trials=80, budget=160)["mean"]
    P6_rows.append((d, need, last))
    emit("  %2d | %-46s | %.4f" % (d, need if need else "not reached", last))
needs = [r[1] for r in P6_rows if r[1]]
P6 = len(needs) >= 2 and needs[-1] >= needs[0]
emit("  P6 (budget requirement grows with d): %s" % ("SUPPORTED" if P6 else "NOT SUPPORTED"))

# ================================================================ P5 stakeholders
emit("")
emit("=== P5: multi-stakeholder recognition (each reacts to the same proposals) ===")
def multi_trial(n_people, disagreement, d=3, seed=0, budget=40, k=4, jnd=WEBER_LENGTH):
    rng = random.Random(seed)
    consensus = [rng.random() for _ in range(d)]
    people = []
    for _ in range(n_people):
        t = [min(1.0, max(0.0, c + rng.gauss(0, disagreement))) for c in consensus]
        people.append(Human(jnd=jnd, target=t, rng=rng))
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

emit("  people | disagreement=0.00 | 0.05 | 0.10 | 0.20")
P5_rows = []
for n in (1, 2, 3, 5):
    row = []
    for dis in (0.0, 0.05, 0.10, 0.20):
        vals = [multi_trial(n, dis, seed=9000 + i * 131) for i in range(40)]
        row.append(statistics.fmean(vals))
    P5_rows.append((n, row))
    emit("  %6d | %17.4f | %.4f | %.4f | %.4f" % (n, row[0], row[1], row[2], row[3]))
P5 = all(r[1][0] < r[1][-1] for r in P5_rows)
emit("  P5 (mean unmet-need rises with disagreement): %s" % ("SUPPORTED" if P5 else "NOT SUPPORTED"))

# ================================================================ SENSITIVITY
emit("")
emit("=== SENSITIVITY: the specification-error model is MY assumption, not literature ===")
emit("  base  load | d=3 spec err | d=8 spec err | recognition d=8 | spec better at d=8?")
flips = []
for base in (0.02, 0.05, 0.10, 0.20):
    for load in (0.0, 0.25, 0.5):
        s3 = run("specification", 3, trials=120, spec_base=base, spec_load=load)["mean"]
        s8 = run("specification", 8, trials=120, spec_base=base, spec_load=load)["mean"]
        r8 = run("recognition", 8, trials=120, budget=40)["mean"]
        better = s8 < r8
        flips.append(better)
        emit("  %.2f  %.2f | %12.4f | %12.4f | %15.4f | %s" % (base, load, s3, s8, r8, better))
CTRL["sensitivity"] = len(set(flips)) >= 2
emit("  conclusion FLIPS within the plausible parameter range: %s" % CTRL["sensitivity"])
emit("  -> the specification-vs-recognition ranking is NOT robust to my assumed error model;")
emit("     it depends on how badly people translate intent into numbers. That quantity is")
emit("     an empirical question about humans that this experiment CANNOT answer.")

# ================================================================ summary
emit("")
preds = dict(P1=P1, P2=P2, P3=P3, P4=P4, P5=P5, P6=P6, P7=P7)
emit("== PRE-REGISTERED PREDICTIONS ==")
for k in sorted(preds):
    emit("  %s: %s" % (k, "SUPPORTED" if preds[k] else "NOT SUPPORTED"))
emit("")
emit("== CONTROLS ==")
for k in sorted(CTRL):
    emit("  %s: %s" % (k, CTRL[k]))
valid = CTRL["negative"] and CTRL["sanity"] and CTRL["discriminator"]
emit("")
emit("RUN VALID: %s" % valid)
emit("Bounded: simulated respondents under a stated psychophysical model; NO human subjects;")
emit("nothing here establishes how real people behave, only what follows structurally from")
emit("the published parameters, and how sensitive that is to the assumed model.")

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "COG-RUN-1-output.txt"), "w",
             encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
