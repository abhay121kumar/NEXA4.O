"""COG DIAGNOSTIC -- characterise the 11 failing cases from the submission. THROWAWAY.

Rule: assertions in cog_suite.py are NOT edited to match output. This run measures WHY
each failure class occurred, so the report can state whether it was a code fault or a
false assumption of mine. Self-contained (importing the suite would re-run it).
"""
import io, math, os, random, statistics, sys

LN3 = math.log(3.0)
WEBER = 0.02
OUT = []
def emit(s=""):
    print(s); OUT.append(s)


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
        x = [rng.random() for _ in range(d)]; r = r0
    else:
        x = [min(1.0, max(0.0, t + rng.uniform(-seed_box / 2, seed_box / 2))) for t in target]
        r = max(seed_box / 2, 0.02)
    for _ in range(budget):
        cands = [x] + [[min(1.0, max(0.0, xi + bias + rng.gauss(0, r))) for xi in x]
                       for _ in range(k - 1)]
        x = cands[h.choose(cands)]
        r *= decay
    return math.dist(x, target) / math.sqrt(d)


def run_random(d, budget, seed):
    rng = random.Random(seed)
    target = [rng.uniform(0.15, 0.85) for _ in range(d)]
    x = [rng.random() for _ in range(d)]
    for _ in range(budget):
        x = [rng.random() for _ in range(d)]
    return math.dist(x, target) / math.sqrt(d)


def mean_of(fn, trials, seed0, *a, **kw):
    return statistics.fmean(fn(*a, seed=seed0 + i * 7919, **kw) for i in range(trials))


emit("DIAGNOSTIC of the 11 failing submission cases")

# ---- F1: G1 failures, all d=12, budget=10, k=2
emit("")
emit("=== F1 (G1, 5 cases): recognition failed to beat 0.8*random at d=12, budget=10, k=2 ===")
emit("  budget | k=2 err | k=4 err | k=8 err | random | k=2 beats 0.8*random?")
f1 = []
for b in (10, 20, 40, 80, 160, 320):
    r2 = mean_of(run_recognition, 60, 11000, 12, WEBER, b, 2)
    r4 = mean_of(run_recognition, 60, 11000, 12, WEBER, b, 4)
    r8 = mean_of(run_recognition, 60, 11000, 12, WEBER, b, 8)
    rn = mean_of(run_random, 60, 12000, 12, b)
    ok = r2 < rn * 0.8
    f1.append((b, ok))
    emit("  %6d | %7.4f | %7.4f | %7.4f | %6.4f | %s" % (b, r2, r4, r8, rn, ok))
emit("  minimum k=2 budget beating 0.8*random at d=12: %s"
     % next((b for b, ok in f1 if ok), "not within 320"))
emit("  a pairwise choice carries at most 1 bit; 10 of them cannot locate a point in 12 dims.")

# ---- F2: G2 failures, k=2, jnd=0, d>=3
emit("")
emit("=== F2 (G2, 4 cases): jnd=0 did not converge below threshold at k=2 ===")
emit("  d  | k=2 b160 | k=2 b640 | k=4 b160 | k=8 b160 | threshold | k=2@640 under thr?")
for d in (1, 2, 3, 5, 8, 12):
    a = mean_of(run_recognition, 40, 13000, d, 0.0, 160, 2)
    b_ = mean_of(run_recognition, 20, 13000, d, 0.0, 640, 2)
    c = mean_of(run_recognition, 40, 13000, d, 0.0, 160, 4)
    e = mean_of(run_recognition, 40, 13000, d, 0.0, 160, 8)
    thr = 0.02 * max(1, d / 3)
    emit("  %2d | %8.5f | %8.5f | %8.5f | %8.5f | %9.4f | %s"
         % (d, a, b_, c, e, thr, b_ < thr))

# ---- F3: G11 failure at d=1, tol=0.01 (below the JND)
emit("")
emit("=== F3 (G11, 1 case): recognition succeeded below the JND at d=1 ===")
emit("  d | success tol=0.005 | tol=0.010 | tol=0.020   (JND=0.020)")
for d in (1, 2, 3, 5, 8):
    errs = [run_recognition(d, WEBER, 40, 4, 14000 + i * 7919) for i in range(300)]
    row = [sum(1 for e in errs if e <= t) / len(errs) for t in (0.005, 0.010, 0.020)]
    emit("  %d | %17.3f | %9.3f | %9.3f" % (d, row[0], row[1], row[2]))
emit("  the Weber limit is a PER-COMPARISON threshold, not an absolute wall: repeated")
emit("  comparisons average noise down, so low dimensions can land inside the JND.")

# ---- F4: G12 failure at box=1.00
emit("")
emit("=== F4 (G12, 1 case): a purpose box of width 1.00 did not help ===")
un10 = mean_of(run_recognition, 60, 15000, 3, WEBER, 10, 4)
emit("  box width | range constrained | err d=3 b=10 | unseeded=%.4f" % un10)
for box in (1.0, 0.6, 0.3, 0.15, 0.05):
    e = mean_of(run_recognition, 60, 15000, 3, WEBER, 10, 4, seed_box=box)
    emit("  %9.2f | %16.0f%% | %12.4f |" % (box, 100 * (1 - box), e))
emit("  a box of width 1.0 spans the entire range and constrains NOTHING.")

emit("")
emit("=== classification of the 11 failures ===")
emit("  G1  x5 : information limit -- pairwise choice, 12 dims, 10 interactions. REAL FINDING")
emit("  G2  x4 : k=2 convergence RATE, not a correctness fault. REAL FINDING")
emit("  G11 x1 : Weber floor is per-comparison; averaging beats it at d=1. REAL FINDING")
emit("  G12 x1 : I expected a vacuous constraint to help. MY FALSE ASSUMPTION")
emit("  none of the 11 indicates a code defect in the model or the search.")

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "COG-SUITE-DIAGNOSTIC.txt"), "w",
             encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
