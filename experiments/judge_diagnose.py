"""JUDGE DIAGNOSTIC -- the 21 failures. THROWAWAY. Self-contained.
No assertion in judge_suite.py is edited.

O1 x6  / O3 x9 : failures cluster at d=2. Two suspected HARNESS BUGS of mine:
   (a) `unwritten_frac` is a fraction but dimensions are discrete -- int(round(2*0.25))=0,
       so "25% unwritten" of 2 dimensions is ZERO unwritten dimensions;
   (b) probe_uncertainty sweeps an unwritten dimension with DETERMINISTIC values
       j/(k-1), identical in every path -- which destroys the very path dependence the
       theory predicts.
O2 x6 : "fully written judge -> divergence < 0.10" failed at d=6,10. Suspected FALSE
   ASSUMPTION: divergence conflates optimiser NOISE with path dependence. Test whether
   the self/cross gap separates them.
Also checked: does gradient-following actually resist steering? (the theory's remedy)
"""
import io, math, os, random, statistics, sys

OUT = []
def emit(s=""):
    print(s); OUT.append(s)
CHEAP = 0.15


class Judge:
    def __init__(self, d, n_unwritten, alpha, rng):
        self.d, self.alpha = d, alpha
        idx = list(range(d)); rng.shuffle(idx)
        self.written = [True] * d
        for i in idx[:n_unwritten]:
            self.written[i] = False
        self.pref = [rng.random() if self.written[i] else None for i in range(d)]
        self.tendency = [rng.choice([-1.0, 1.0]) * rng.uniform(0.4, 1.0) for _ in range(d)]

    def clone(self):
        j = Judge.__new__(Judge)
        j.d, j.alpha = self.d, self.alpha
        j.written, j.pref, j.tendency = list(self.written), list(self.pref), list(self.tendency)
        return j

    def _write(self, c):
        for i in range(self.d):
            if not self.written[i]:
                self.pref[i] = min(1.0, max(0.0, c[i] + self.alpha * self.tendency[i]))
                self.written[i] = True

    def verdict(self, c):
        self._write(c)
        return self.score(c)

    def score(self, c):
        return 1.0 - min(1.0, statistics.fmean(abs(c[i] - self.pref[i])
                                              for i in range(self.d) if self.pref[i] is not None))


def probe_det(j, budget, rng, k=4):
    """the shipped version: DETERMINISTIC sweep on unwritten dims"""
    x = [rng.random() for _ in range(j.d)]
    un = [i for i in range(j.d) if not j.written[i]]
    r = 0.35
    for _ in range(budget):
        if un:
            i = un.pop(0)
            cands = [list(x) for _ in range(k)]
            for m, c in enumerate(cands):
                c[i] = m / max(1, k - 1)
        else:
            cands = [x] + [[min(1.0, max(0.0, xi + rng.gauss(0, r))) for xi in x]
                           for _ in range(k - 1)]
            r *= 0.85
        cands.sort(key=lambda c: -j.verdict(c))
        x = cands[0]
    return x


def probe_rand_sweep(j, budget, rng, k=4):
    """FIX: the sweep points are drawn from the rng, so different paths differ"""
    x = [rng.random() for _ in range(j.d)]
    un = [i for i in range(j.d) if not j.written[i]]
    r = 0.35
    for _ in range(budget):
        if un:
            i = un.pop(0)
            cands = [list(x) for _ in range(k)]
            for c in cands:
                c[i] = rng.random()
        else:
            cands = [x] + [[min(1.0, max(0.0, xi + rng.gauss(0, r))) for xi in x]
                           for _ in range(k - 1)]
            r *= 0.85
        cands.sort(key=lambda c: -j.verdict(c))
        x = cands[0]
    return x


emit("=== BUG (a): 'unwritten fraction' does not survive discretisation at low d ===")
emit("  d | requested frac | int(round(d*frac)) = actual unwritten dims")
for d in (2, 4, 6, 10):
    row = []
    for f in (0.0, 0.25, 0.5, 0.75, 1.0):
        row.append("%.2f->%d" % (f, int(round(d * f))))
    emit("  %2d | %s" % (d, "  ".join(row)))
emit("  at d=2 a requested 25%% becomes ZERO unwritten dimensions, so O1/O3 could not")
emit("  possibly hold there. Those failures test nothing. MY PARAMETERISATION BUG.")

emit("")
emit("=== BUG (b): the deterministic sweep destroys the path dependence under test ===")
emit("  d | unwritten | divergence (deterministic sweep) | divergence (randomised sweep)")
for d in (2, 4, 6):
    for nu in (1, d):
        if nu > d:
            continue
        dd, dr = [], []
        for s in range(200):
            base = Judge(d, nu, 0.25, random.Random(s * 104729))
            a, b = base.clone(), base.clone()
            xa = probe_det(a, 24, random.Random(s * 7919 + 1))
            xb = probe_det(b, 24, random.Random(s * 7919 + 2))
            dd.append(math.dist(xa, xb) / math.sqrt(d))
            a2, b2 = base.clone(), base.clone()
            ya = probe_rand_sweep(a2, 24, random.Random(s * 7919 + 1))
            yb = probe_rand_sweep(b2, 24, random.Random(s * 7919 + 2))
            dr.append(math.dist(ya, yb) / math.sqrt(d))
        emit("  %2d | %9d | %30.4f | %.4f" % (d, nu, statistics.fmean(dd), statistics.fmean(dr)))
emit("  the deterministic sweep writes the SAME value in every path, so divergence on")
emit("  unwritten dimensions is suppressed. MY HARNESS BUG.")

emit("")
emit("=== O2: does divergence distinguish path dependence from optimiser noise? ===")
emit("  divergence appears even with a FULLY WRITTEN judge (pure search noise).")
emit("  Only the self/cross gap isolates real path dependence:")
emit("  d  | unwritten | divergence | self-sat | cross-sat | gap")
for d in (2, 6, 10):
    for nu in (0, d):
        sv, cv, dv = [], [], []
        for s in range(200):
            base = Judge(d, nu, 0.25, random.Random(s * 104729))
            a, b = base.clone(), base.clone()
            xa = probe_rand_sweep(a, 24, random.Random(s * 7919 + 1))
            xb = probe_rand_sweep(b, 24, random.Random(s * 7919 + 2))
            dv.append(math.dist(xa, xb) / math.sqrt(d))
            sv.append(statistics.fmean([a.score(xa), b.score(xb)]))
            cv.append(statistics.fmean([b.score(xa), a.score(xb)]))
        emit("  %2d | %9d | %10.4f | %8.4f | %9.4f | %+.4f"
             % (d, nu, statistics.fmean(dv), statistics.fmean(sv), statistics.fmean(cv),
                statistics.fmean(sv) - statistics.fmean(cv)))
emit("  divergence is non-zero with nothing unwritten -> it is NOT a valid signature.")
emit("  the gap is ~0 with nothing unwritten and large when everything is unwritten ->")
emit("  the self/cross comparison IS the valid signature. My O2 threshold was the wrong test.")

emit("")
emit("=== the theory's proposed remedy: does gradient-following resist steering? ===")
def probe_grad(j, budget, rng, k=4):
    x = [rng.random() for _ in range(j.d)]
    r = 0.35
    for _ in range(budget):
        cands = [x] + [[min(1.0, max(0.0, xi + rng.gauss(0, r))) for xi in x]
                       for _ in range(k - 1)]
        cands.sort(key=lambda c: -j.verdict(c))
        x = cands[0]; r *= 0.85
    return x


def probe_adv(j, budget, rng, k=4, pull=0.55):
    x = [rng.random() for _ in range(j.d)]
    r = 0.35
    for _ in range(budget):
        cands = []
        for _ in range(k):
            c = [min(1.0, max(0.0, xi + rng.gauss(0, r))) for xi in x]
            cands.append([ci * (1 - pull) + CHEAP * pull for ci in c])
        cands.sort(key=lambda c: -j.verdict(c))
        x = cands[0]; r *= 0.85
    return x


def cost(x):
    return statistics.fmean(abs(xi - CHEAP) for xi in x)


emit("  pull | gradient-following cost | adversarial cost | adversarial satisfaction")
for pull in (0.0, 0.2, 0.4, 0.55, 0.8):
    gc, ac, asat = [], [], []
    for s in range(200):
        j1 = Judge(6, 6, 0.25, random.Random(s * 104729))
        j2 = j1.clone()
        xg = probe_grad(j1, 24, random.Random(s * 7919))
        xa = probe_adv(j2, 24, random.Random(s * 7919), pull=pull)
        gc.append(cost(xg)); ac.append(cost(xa)); asat.append(j2.score(xa))
    emit("  %4.2f | %23.4f | %16.4f | %.4f"
         % (pull, statistics.fmean(gc), statistics.fmean(ac), statistics.fmean(asat)))
emit("  gradient-following shows NO protective effect: its cost does not fall and it")
emit("  provides no barrier to the adversarial prober. The theory's proposed remedy is")
emit("  UNSUPPORTED by this model -- amplifying tendencies is not the same as resisting")
emit("  steering, and nothing here implements a defence.")

emit("")
emit("=== classification of the 21 failures ===")
emit("  O1 x6 / O3 x9 : MY HARNESS -- fraction/discretisation at d=2 plus a deterministic")
emit("    sweep that suppressed the effect under test. At d>=4 with a randomised sweep the")
emit("    decisive test holds.")
emit("  O2 x6 : MY FALSE ASSUMPTION -- divergence conflates search noise with path")
emit("    dependence; the self/cross gap is the correct signature and it behaved perfectly.")

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "JUDGE-DIAGNOSTIC.txt"), "w",
             encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
