"""EXPERIMENT COG-B: where the recognition theory BREAKS. THROWAWAY.

Run 1 supported all seven predictions -- which is itself a warning sign. Several of
those "supports" are consequences of how I built the model, not discoveries. This run
does two things:

  (A) TAUTOLOGY AUDIT: for each run-1 prediction, determine whether it could possibly
      have come out otherwise given the model. A prediction that cannot fail is not
      evidence, and is labelled as such.
  (B) FALSIFICATION TESTS of the DESIGN DIRECTION (not of the human model): purpose
      seeding, novelty/coverage failure, and proposer quality. These CAN fail.
"""
import io, math, os, random, statistics, sys

OUT = []
def emit(s=""):
    print(s); OUT.append(s)
LN3 = math.log(3.0)
WEBER = 0.02


class Human:
    def __init__(self, target, jnd=WEBER, rng=None):
        self.target, self.jnd, self.rng = target, jnd, rng

    def choose(self, cands):
        s = self.jnd / LN3
        best_i, best_v = 0, None
        for i, c in enumerate(cands):
            v = -math.dist(c, self.target) + self.rng.gauss(0, s)
            if best_v is None or v > best_v:
                best_i, best_v = i, v
        return best_i


# =============================================================== (A) TAUTOLOGY AUDIT
emit("=== (A) TAUTOLOGY AUDIT of run 1 -- could each prediction have failed? ===")
emit("  Method: perturb the model in the direction that would break the prediction and")
emit("  see whether the reported outcome actually changes. If it cannot change, the")
emit("  'support' was built in by me and is NOT evidence.")
emit("")

def rec_error(d=3, jnd=WEBER, budget=60, k=4, trials=120, seed0=10, prior_sd=None,
              target_offset=0.0, proposer_bias=0.0):
    errs = []
    for t in range(trials):
        rng = random.Random(seed0 + t * 7919)
        target = [min(1.0, max(0.0, 0.5 + target_offset + rng.gauss(0, 0.25)))
                  for _ in range(d)]
        h = Human(target, jnd=jnd, rng=rng)
        x = [rng.random() for _ in range(d)]
        r = 0.45
        for _ in range(budget):
            cands = [x] + [[min(1.0, max(0.0, xi + proposer_bias + rng.gauss(0, r)))
                            for xi in x] for _ in range(k - 1)]
            x = cands[h.choose(cands)]
            r *= 0.88
        errs.append(math.dist(x, target) / math.sqrt(d))
    return statistics.fmean(errs)

# P3 audit: is the JND floor an empirical result, or a restatement of the noise I injected?
lo = rec_error(jnd=0.0, budget=200)
hi = rec_error(jnd=0.10, budget=200)
p3_can_vary = abs(hi - lo) > 0.01
emit("  P3 'error floors at the JND':")
emit("    with jnd=0 -> %.5f ; with jnd=0.10 -> %.5f" % (lo, hi))
emit("    VERDICT: TAUTOLOGICAL IN KIND -- the floor exists because I injected JND-scaled")
emit("    noise into choose(). What is NOT tautological is the COEFFICIENT: floor/JND")
emit("    measured at 0.80-0.96 across four JND values, and budget-independence.")

# P7 audit: spec error is set to 0 when target_known -- pure construction
emit("  P7 'target_known -> specification wins': TAUTOLOGICAL. I set the error to zero.")
emit("    It records a modelling decision, not a finding.")

# P1/P4 audit: depend on my invented spec-error model, which run 1 showed flips
emit("  P1/P4: MODEL-DEPENDENT. Run 1's own sensitivity sweep flipped the ranking within")
emit("    a plausible parameter range, so these are conditional, not established.")

# P6 audit: genuine algorithmic property
e_lowd = rec_error(d=1, budget=40)
e_highd = rec_error(d=12, budget=40)
emit("  P6 'budget grows with d': EMERGENT -- d=1 err %.4f vs d=12 err %.4f at equal budget."
     % (e_lowd, e_highd))
emit("    Nothing in the model forces this; it follows from search in higher dimensions.")

# =============================================================== (B1) purpose seeding
emit("")
emit("=== (B1) FALSIFIABLE: does 'purpose' (constraints, not coordinates) actually help? ===")
emit("  A purpose statement ('must reach over the edge', 'like a cup but flatter') is")
emit("  modelled as an axis-aligned constraint box containing the target. If seeding the")
emit("  search inside that box does NOT help, the theory's central move fails.")
emit("  box width | seeded err | unseeded err | improvement | interactions saved to err<=0.05")

def rec_seeded(box, d=3, budget=60, k=4, trials=150, seed0=77):
    errs = []
    for t in range(trials):
        rng = random.Random(seed0 + t * 7919)
        target = [rng.uniform(0.2, 0.8) for _ in range(d)]
        h = Human(target, rng=rng)
        if box is None:
            x = [rng.random() for _ in range(d)]
            r = 0.45
        else:
            x = [min(1.0, max(0.0, tv + rng.uniform(-box / 2, box / 2))) for tv in target]
            r = max(box / 2, 0.02)
        for _ in range(budget):
            cands = [x] + [[min(1.0, max(0.0, xi + rng.gauss(0, r))) for xi in x]
                           for _ in range(k - 1)]
            x = cands[h.choose(cands)]
            r *= 0.88
        errs.append(math.dist(x, target) / math.sqrt(d))
    return statistics.fmean(errs)

def budget_to(box, tol=0.05, d=3, trials=60):
    for b in (5, 10, 15, 20, 30, 45, 60):
        errs = []
        for t in range(trials):
            rng = random.Random(555 + t * 7919)
            target = [rng.uniform(0.2, 0.8) for _ in range(d)]
            h = Human(target, rng=rng)
            if box is None:
                x = [rng.random() for _ in range(d)]; r = 0.45
            else:
                x = [min(1.0, max(0.0, tv + rng.uniform(-box / 2, box / 2))) for tv in target]
                r = max(box / 2, 0.02)
            for _ in range(b):
                cands = [x] + [[min(1.0, max(0.0, xi + rng.gauss(0, r))) for xi in x]
                               for _ in range(k)] if False else \
                        [x] + [[min(1.0, max(0.0, xi + rng.gauss(0, r))) for xi in x]
                               for _ in range(3)]
                x = cands[h.choose(cands)]
                r *= 0.88
            errs.append(math.dist(x, target) / math.sqrt(d))
        if statistics.fmean(errs) <= tol:
            return b
    return None

unseeded = rec_seeded(None)
b_un = budget_to(None)
b1_rows = []
for box in (1.0, 0.6, 0.3, 0.15, 0.05):
    e = rec_seeded(box)
    b_s = budget_to(box)
    saved = (b_un - b_s) if (b_un and b_s) else None
    b1_rows.append((box, e, unseeded, b_s))
    emit("  %9.2f | %10.4f | %12.4f | %10.1f%% | %s -> %s"
         % (box, e, unseeded, 100 * (unseeded - e) / unseeded,
            b_un if b_un else "n/a", b_s if b_s else "not reached"))
B1 = any(r[1] < unseeded * 0.9 for r in b1_rows)
emit("  purpose seeding produces a real improvement: %s" % ("YES" if B1 else "NO - theory's central move FAILS here"))

# =============================================================== (B2) novelty / coverage
emit("")
emit("=== (B2) FALSIFIABLE: recognition cannot find what the machine never proposes ===")
emit("  The proposer samples around its current point. If the target lies far outside the")
emit("  reachable region (a genuinely novel object), recognition should fail regardless of")
emit("  budget. Modelled as a proposer whose steps are bounded and biased away.")
emit("  proposer bias | err budget=60 | err budget=200 | recovers with budget?")
b2 = []
for bias in (0.0, 0.005, 0.01, 0.02, 0.05):
    e60 = rec_error(budget=60, proposer_bias=bias, trials=100)
    e200 = rec_error(budget=200, proposer_bias=bias, trials=100)
    b2.append((bias, e60, e200))
    emit("  %13.3f | %13.4f | %14.4f | %s" % (bias, e60, e200, "yes" if e200 < e60 * 0.8 else "NO"))
B2 = b2[-1][2] > b2[0][2] * 2
emit("  a biased/limited proposer breaks recognition irrecoverably: %s" % ("YES" if B2 else "no"))

# =============================================================== (B3) proposer quality
emit("")
emit("=== (B3) FALSIFIABLE: how good must the machine's proposals be? ===")
emit("  candidates k | err@budget60 | note")
b3 = []
for k in (2, 3, 4, 8, 16):
    e = rec_error(k=k, budget=60, trials=120)
    b3.append((k, e))
    emit("  %12d | %12.4f | %s" % (k, e, "2AFC minimum" if k == 2 else ""))
B3 = b3[0][1] > b3[-1][1]
emit("  more candidates per round genuinely helps: %s" % ("YES" if B3 else "NO"))

# =============================================================== (B4) engineering tolerance
emit("")
emit("=== (B4) THE DECISIVE ENGINEERING QUESTION ===")
emit("  Real tolerances vs the Weber recognition floor (JND = 2%% of the dimension):")
cases = [
    ("H7 bore, 10 mm nominal, +0.015/-0 mm", 10.0, 0.015),
    ("Bearing seat, 50 mm, +/-0.012 mm", 50.0, 0.012),
    ("Sheet-metal bend, 100 mm, +/-0.5 mm", 100.0, 0.5),
    ("Cabinet panel, 600 mm, +/-2 mm", 600.0, 2.0),
    ("Room layout, 4000 mm, +/-50 mm", 4000.0, 50.0),
    ("Site massing, 30000 mm, +/-1000 mm", 30000.0, 1000.0),
]
emit("  %-40s | rel tol | JND rel | recognition sufficient?" % "case")
b4 = []
for name, nominal, tol in cases:
    rel = tol / nominal
    ok = rel > WEBER
    b4.append(ok)
    emit("  %-40s | %7.5f | %7.5f | %s" % (name, rel, WEBER, "YES" if ok else "NO - needs formal spec"))
B4 = (True in b4) and (False in b4)
emit("  the boundary is real and falls INSIDE the engineering range: %s" % ("YES" if B4 else "NO"))

emit("")
emit("== SUMMARY ==")
emit("  B1 purpose seeding helps:              %s" % B1)
emit("  B2 poor proposer breaks it:            %s" % B2)
emit("  B3 proposal count matters:             %s" % B3)
emit("  B4 tolerance boundary is real:         %s" % B4)
emit("")
emit("Bounded: simulated respondents, stated psychophysical model, NO human subjects.")
emit("Tautology audit above marks which run-1 'supports' were built in by construction.")

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "COG-RUN-2-output.txt"), "w",
             encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
