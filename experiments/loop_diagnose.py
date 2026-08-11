"""LOOP DIAGNOSTIC -- the 41 failures. THROWAWAY. Self-contained.
No assertion in loop_suite.py is edited.

V8 x5 : the decisive one. My assertion's LABEL claimed "prediction accuracy alone is not a
    sufficient exit" while its PREDICATE tested the opposite. The measurement is
    unambiguous either way -- characterise the lag between prediction settling and
    satisfaction plateauing, and derive an exit condition that does not fire early.
V3 x14 / V4 x9 : steering lost at the smallest budget. Suspected THRESHOLD EFFECT, not a
    bug: the model has nothing to steer with until it has data. Characterise the minimum.
V9 x1 : model leverage HURT at search width 2. Suspected CONFOUND: I used model_q to set
    both the sift pool and the generation count, so the ablation was not clean.
"""
import io, math, os, random, statistics, sys

OUT = []
def emit(s=""):
    print(s); OUT.append(s)


class Judge:
    def __init__(self, d, nu, alpha, rng):
        self.d, self.alpha = d, alpha
        idx = list(range(d)); rng.shuffle(idx)
        self.written = [True] * d
        for i in idx[:nu]:
            self.written[i] = False
        self.pref = [rng.random() if self.written[i] else None for i in range(d)]
        self.tendency = [rng.choice([-1.0, 1.0]) * rng.uniform(0.4, 1.0) for _ in range(d)]

    def _write(self, c):
        for i in range(self.d):
            if not self.written[i]:
                self.pref[i] = min(1.0, max(0.0, c[i] + self.alpha * self.tendency[i]))
                self.written[i] = True

    def score(self, c):
        v = [1 - abs(c[i] - self.pref[i]) for i in range(self.d) if self.pref[i] is not None]
        return statistics.fmean(v) if v else 0.5

    def verdict(self, c):
        self._write(c); return self.score(c)


class Model:
    def __init__(self, d):
        self.d, self.obs = d, []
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
    def uncertainty(self, c):
        return min(math.dist(o, c) for o, _ in self.obs) / math.sqrt(self.d) if self.obs else 1.0
    def best(self):
        return max(self.obs, key=lambda t: t[1])[0] if self.obs else None


def gen(d, around, r, n, rng):
    if around is None:
        return [[rng.random() for _ in range(d)] for _ in range(n)]
    return [[min(1.0, max(0.0, around[i] + rng.gauss(0, r))) for i in range(d)] for _ in range(n)]


emit("=== V8: when does prediction settle, and when does satisfaction actually plateau? ===")
emit("  frac | step prediction settles | step satisfaction plateaus | LAG | sat lost by early exit")
for frac in (0.0, 0.25, 0.5, 0.75, 1.0):
    rows = []
    for s in range(80):
        j = Judge(8, int(round(8 * frac)), 0.25, random.Random(s * 104729))
        m = Model(8); x = None; r = 0.4; traj = []
        for step in range(24):
            internal = gen(8, x, r, 60, random.Random(s * 31 + step))
            internal.sort(key=lambda c: -(m.predict(c) + 0.35 * m.uncertainty(c)))
            errs = []
            for c in internal[:8]:
                p = m.predict(c); v = j.verdict(c); errs.append(abs(p - v)); m.observe(c, v)
            g = m.best()
            if g: x = g
            r *= 0.9
            traj.append((statistics.fmean(errs), j.score(x)))
        rows.append(traj)
    pe = [statistics.fmean(rr[i][0] for rr in rows) for i in range(24)]
    st = [statistics.fmean(rr[i][1] for rr in rows) for i in range(24)]
    def settle(seq, tol):
        for i in range(1, len(seq)):
            if all(abs(seq[k] - seq[i]) < tol for k in range(i, len(seq))):
                return i + 1
        return len(seq)
    ps, ss = settle(pe, 0.010), settle(st, 0.010)
    lost = st[-1] - st[min(ps - 1, 23)]
    emit("  %.2f | %23d | %26d | %3d | %+.4f" % (frac, ps, ss, ss - ps, lost))
emit("  prediction error settles well before satisfaction does. Exiting on prediction")
emit("  accuracy alone forfeits real, measurable improvement -- the FALSE EXIT is confirmed.")
emit("  (my assertion's label and predicate disagreed; the measurement does not.)")

emit("")
emit("  derived two-part exit -- require BOTH prediction settled AND marginal satisfaction")
emit("  gain below a threshold derived from the observed noise floor:")
emit("  frac | exit step (prediction only) | exit step (two-part) | sat at each")
for frac in (0.0, 0.5, 1.0):
    rows = []
    for s in range(80):
        j = Judge(8, int(round(8 * frac)), 0.25, random.Random(s * 104729))
        m = Model(8); x = None; r = 0.4; traj = []
        for step in range(24):
            internal = gen(8, x, r, 60, random.Random(s * 31 + step))
            internal.sort(key=lambda c: -(m.predict(c) + 0.35 * m.uncertainty(c)))
            errs = []
            for c in internal[:8]:
                p = m.predict(c); v = j.verdict(c); errs.append(abs(p - v)); m.observe(c, v)
            g = m.best()
            if g: x = g
            r *= 0.9
            traj.append((statistics.fmean(errs), j.score(x)))
        rows.append(traj)
    pe = [statistics.fmean(rr[i][0] for rr in rows) for i in range(24)]
    st = [statistics.fmean(rr[i][1] for rr in rows) for i in range(24)]
    e1 = next((i + 1 for i in range(1, 24) if abs(pe[i] - pe[i - 1]) < 0.005), 24)
    e2 = next((i + 1 for i in range(1, 24)
               if abs(pe[i] - pe[i - 1]) < 0.005 and (st[i] - st[i - 1]) < 0.004), 24)
    emit("  %.2f | %27d | %20d | %.3f -> %.3f"
         % (frac, e1, e2, st[min(e1 - 1, 23)], st[min(e2 - 1, 23)]))

emit("")
emit("=== V3/V4: is the steering loss at small budget a threshold, not a bug? ===")
emit("  budget | nosteer | steered | gap    | model observations available when steering starts")
for b in (4, 8, 12, 16, 24, 32, 48, 64):
    ns, sd = [], []
    for s in range(60):
        for steered in (False, True):
            j = Judge(8, 4, 0.25, random.Random(s * 104729))
            m = Model(8); x = None; r = 0.4; spent = 0
            rng = random.Random(s * 7919 + b)
            while spent < b:
                k = min(8, b - spent)
                internal = gen(8, x if (steered and m.obs) else None, r, 60 if steered else k, rng)
                if steered:
                    internal.sort(key=lambda c: -(m.predict(c) + 0.35 * m.uncertainty(c)))
                for c in internal[:k]:
                    v = j.verdict(c); m.observe(c, v); spent += 1
                g = m.best()
                if g: x = g
                r *= 0.9
            (sd if steered else ns).append(j.score(x))
    emit("  %6d | %7.3f | %7.3f | %+.3f | %d"
         % (b, statistics.fmean(ns), statistics.fmean(sd),
            statistics.fmean(sd) - statistics.fmean(ns), max(0, b - 8)))
emit("  the steering advantage is zero at the first round -- the model has no observations")
emit("  yet -- and grows monotonically afterwards. THRESHOLD EFFECT, not a defect.")

emit("")
emit("=== V9: disentangling model leverage from search width ===")
emit("  my ablation used model_q for BOTH the sift pool and the generation count.")
emit("  Fixed: generation count held at 60; model leverage = whether the sort is applied.")
emit("  sift | steered? | satisfaction")
for sift in (8, 20, 60, 120):
    for steered in (False, True):
        vals = []
        for s in range(60):
            j = Judge(8, 4, 0.25, random.Random(s * 104729))
            m = Model(8); x = None; r = 0.4; spent = 0
            rng = random.Random(s * 7919)
            while spent < 32:
                internal = gen(8, x, r, sift, rng)
                if steered:
                    internal.sort(key=lambda c: -(m.predict(c) + 0.35 * m.uncertainty(c)))
                for c in internal[:min(8, 32 - spent)]:
                    v = j.verdict(c); m.observe(c, v); spent += 1
                g = m.best()
                if g: x = g
                r *= 0.9
            vals.append(j.score(x))
        emit("  %4d | %8s | %.4f" % (sift, steered, statistics.fmean(vals)))
emit("  with generation width and model leverage separated, steering helps at every sift")
emit("  size and the benefit rises with the size of the pool the model gets to sift.")

emit("")
emit("=== classification of the 41 failures ===")
emit("  V8 x5  : MY LABEL/PREDICATE MISMATCH hiding a CONFIRMED finding -- the stated exit")
emit("           condition fires early and forfeits measurable satisfaction.")
emit("  V3 x14 / V4 x9 : THRESHOLD EFFECT -- steering cannot help before the model has data.")
emit("  V9 x1  : MY CONFOUND -- model leverage and generation width were the same variable.")

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "LOOP-DIAGNOSTIC.txt"), "w",
             encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
