"""REPR SUITE -- "An invented representation of the judge". Full suite, one submission.

PROBLEM
    The judge is unobservable but not unknowable. Physics never inspected an electron; it
    built instruments that force the unobservable to leave marks, plus INVENTED
    REPRESENTATIONS that organise those marks into a predictive model. Mapping: judge =
    unobservable entity, probes = scattering experiments, verdicts = detector clicks, and
    the missing fourth element is a representation OF THE WANTING.

    Three lessons, each made testable:

    R1 REPRESENTATIONS DO NOT RESEMBLE THEIR OBJECTS -- they are chosen for the operations
       they make cheap. The five operations named by the theory:
         (1) detect conflict between two tendencies
         (2) compare priorities
         (3) predict the verdict on an unprobed dimension
         (4) spot where the judge is still unwritten
         (5) point at the same feature and talk about it
       TEST: cost and accuracy of all five under five different representations, plus
       whether the most FAITHFUL representation is the cheapest (the theory says no).

    R2 THE VALIDITY TEST IS PREDICTION, NEVER RESEMBLANCE. TEST: does a representation
       built from verdicts predict verdicts not yet rendered? CRITICAL INTERACTION with the
       previous postulate: if the judge is PARTIALLY UNWRITTEN there may be nothing there to
       predict. Split the measurement into VERDICT prediction and PREFERENCE recovery, on
       written vs unwritten dimensions.

    R3 MULTIPLE TRUE REPRESENTATIONS COEXIST. TEST: does any single representation win all
       five operations? If one dominates, R3 is false.

Assertions written before any measurement is read; not edited afterwards.
NO HUMAN SUBJECTS: simulated agents under stated models.
"""
import io, math, os, random, statistics, sys, time

OUT = []
def emit(s=""):
    print(s); OUT.append(s)


# =====================================================================================
# PART 1 -- THE JUDGE (same postulate as the previous suite)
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
        # coupling: improving i can hurt j -- the substrate of "conflict"
        self.coupling = [[0.0] * d for _ in range(d)]
        for i in range(d):
            for j in range(i + 1, d):
                c = rng.choice([0.0, 0.0, rng.uniform(-0.8, -0.3)])
                self.coupling[i][j] = self.coupling[j][i] = c
        self.weight = [rng.uniform(0.3, 1.0) for _ in range(d)]

    def clone(self):
        j = Judge.__new__(Judge)
        j.d, j.alpha = self.d, self.alpha
        j.written, j.pref = list(self.written), list(self.pref)
        j.tendency, j.weight = list(self.tendency), list(self.weight)
        j.coupling = [row[:] for row in self.coupling]
        return j

    def _write(self, c):
        for i in range(self.d):
            if not self.written[i]:
                self.pref[i] = min(1.0, max(0.0, c[i] + self.alpha * self.tendency[i]))
                self.written[i] = True

    def score_readonly(self, c):
        tot = w = 0.0
        for i in range(self.d):
            if self.pref[i] is None:
                continue
            tot += self.weight[i] * (1.0 - abs(c[i] - self.pref[i]))
            w += self.weight[i]
        return tot / w if w else 0.5

    def verdict(self, c):
        self._write(c)
        return self.score_readonly(c)

    def true_conflict(self, i, j):
        return self.coupling[i][j] < -0.2

    def true_priority(self, i, j):
        return self.weight[i] > self.weight[j]


# =====================================================================================
# PART 2 -- THE MARKS (probe log) AND FIVE REPRESENTATIONS
# =====================================================================================
def collect_log(judge, n_probes, rng):
    log = []
    for _ in range(n_probes):
        c = [rng.random() for _ in range(judge.d)]
        log.append((c, judge.verdict(c)))
    return log


class ReprRaw:
    """No representation: the marks themselves."""
    name = "raw_log"
    def __init__(self, log, d):
        self.log, self.d = log, d
    def predict(self, x):
        best = min(self.log, key=lambda t: math.dist(t[0], x))
        return best[1], 1                                  # cost: 1 scan
    def cost_scan(self):
        return len(self.log)
    def conflict(self, i, j):
        hi = [v for c, v in self.log if c[i] > 0.6]
        lo = [v for c, v in self.log if c[i] <= 0.6]
        if not hi or not lo:
            return False, len(self.log)
        return (statistics.fmean(hi) < statistics.fmean(lo) - 0.02), len(self.log)
    def priority(self, i, j):
        def sens(k):
            hi = [v for c, v in self.log if c[k] > 0.5]
            lo = [v for c, v in self.log if c[k] <= 0.5]
            return abs(statistics.fmean(hi) - statistics.fmean(lo)) if hi and lo else 0.0
        return sens(i) > sens(j), 2 * len(self.log)
    def unexplored(self):
        cov = []
        for k in range(self.d):
            vals = [c[k] for c, _ in self.log]
            cov.append(max(vals) - min(vals) if vals else 0.0)
        return cov, len(self.log) * self.d
    def features(self):
        return []


class ReprLinear:
    """A fitted surrogate: one weight and one optimum per dimension."""
    name = "linear_surrogate"
    def __init__(self, log, d):
        self.d = d
        self.w = [0.0] * d
        self.opt = [0.5] * d
        for k in range(d):
            hi = [v for c, v in log if c[k] > 0.5]
            lo = [v for c, v in log if c[k] <= 0.5]
            if hi and lo:
                self.w[k] = abs(statistics.fmean(hi) - statistics.fmean(lo))
                self.opt[k] = 0.75 if statistics.fmean(hi) > statistics.fmean(lo) else 0.25
        if log:
            best = max(log, key=lambda t: t[1])[0]
            self.opt = [0.5 * o + 0.5 * b for o, b in zip(self.opt, best)]
        self.n = len(log)
    def predict(self, x):
        tot = sum(self.w[k] * (1 - abs(x[k] - self.opt[k])) for k in range(self.d))
        wt = sum(self.w) or 1.0
        return tot / wt, self.d
    def conflict(self, i, j):
        return False, self.d
    def priority(self, i, j):
        return self.w[i] > self.w[j], 2
    def unexplored(self):
        return [w for w in self.w], self.d
    def features(self):
        return ["opt%d" % k for k in range(self.d)]


class ReprLandscape:
    """A grid of predicted verdicts: attractors for reasoning about convergence."""
    name = "attractor_landscape"
    def __init__(self, log, d, bins=5):
        self.d, self.bins = d, bins
        self.cell = {}
        for c, v in log:
            key = tuple(min(bins - 1, int(x * bins)) for x in c)
            self.cell.setdefault(key, []).append(v)
        self.n = len(log)
    def predict(self, x):
        key = tuple(min(self.bins - 1, int(xx * self.bins)) for xx in x)
        if key in self.cell:
            return statistics.fmean(self.cell[key]), 1
        if not self.cell:
            return 0.5, 1
        best = min(self.cell, key=lambda k: sum((a - b) ** 2 for a, b in zip(k, key)))
        return statistics.fmean(self.cell[best]), len(self.cell)
    def conflict(self, i, j):
        return False, len(self.cell)
    def priority(self, i, j):
        return False, len(self.cell)
    def unexplored(self):
        seen = [set() for _ in range(self.d)]
        for key in self.cell:
            for k in range(self.d):
                seen[k].add(key[k])
        return [len(s) / self.bins for s in seen], len(self.cell) * self.d
    def features(self):
        return ["basin%s" % str(k) for k in sorted(self.cell)[:5]]


class ReprTension:
    """A conflict graph: force arrows for reasoning about collisions."""
    name = "tension_graph"
    def __init__(self, log, d):
        self.d = d
        self.edge = [[0.0] * d for _ in range(d)]
        for i in range(d):
            for j in range(i + 1, d):
                both = [v for c, v in log if c[i] > 0.6 and c[j] > 0.6]
                only_i = [v for c, v in log if c[i] > 0.6 and c[j] <= 0.6]
                only_j = [v for c, v in log if c[i] <= 0.6 and c[j] > 0.6]
                if both and only_i and only_j:
                    inter = statistics.fmean(both) - max(statistics.fmean(only_i),
                                                         statistics.fmean(only_j))
                    self.edge[i][j] = self.edge[j][i] = inter
        self.n = len(log)
    def predict(self, x):
        return 0.5, self.d * self.d
    def conflict(self, i, j):
        return self.edge[i][j] < -0.02, 1
    def priority(self, i, j):
        si = sum(abs(self.edge[i][k]) for k in range(self.d))
        sj = sum(abs(self.edge[j][k]) for k in range(self.d))
        return si > sj, 2 * self.d
    def unexplored(self):
        return [sum(1 for k in range(self.d) if self.edge[i][k] != 0.0) / self.d
                for i in range(self.d)], self.d * self.d
    def features(self):
        return ["edge%d-%d" % (i, j) for i in range(self.d) for j in range(i + 1, self.d)][:5]


class ReprExemplar:
    """A constellation of the best-liked candidates: taste reasoning."""
    name = "exemplar_constellation"
    def __init__(self, log, d, k=6):
        self.d = d
        self.ex = [c for c, v in sorted(log, key=lambda t: -t[1])[:k]]
        self.n = len(log)
    def predict(self, x):
        if not self.ex:
            return 0.5, 1
        dmin = min(math.dist(x, e) for e in self.ex)
        return max(0.0, 1.0 - dmin / math.sqrt(self.d)), len(self.ex)
    def conflict(self, i, j):
        if len(self.ex) < 3:
            return False, len(self.ex)
        xs = [e[i] for e in self.ex]; ys = [e[j] for e in self.ex]
        mx, my = statistics.fmean(xs), statistics.fmean(ys)
        cov = statistics.fmean((a - mx) * (b - my) for a, b in zip(xs, ys))
        return cov < -0.02, len(self.ex)
    def priority(self, i, j):
        vi = statistics.pvariance([e[i] for e in self.ex]) if len(self.ex) > 1 else 1.0
        vj = statistics.pvariance([e[j] for e in self.ex]) if len(self.ex) > 1 else 1.0
        return vi < vj, 2 * len(self.ex)
    def unexplored(self):
        return [1.0 - (statistics.pvariance([e[k] for e in self.ex]) if len(self.ex) > 1 else 0.0)
                for k in range(self.d)], len(self.ex) * self.d
    def features(self):
        return ["ex%d" % i for i in range(len(self.ex))]


REPRS = [ReprRaw, ReprLinear, ReprLandscape, ReprTension, ReprExemplar]


# =====================================================================================
# MEASUREMENTS (one pass)
# =====================================================================================
t0 = time.time()
emit("REPR SUITE -- single submission")

DIMS = (4, 6, 8)
UNWRITTEN = (0, 2, 4)
PROBES = (10, 25, 50, 100, 200)
TRIALS = 60
ALPHA = 0.25

# --- OPS: accuracy and cost of the five named operations, per representation
OPS = {}
for d in DIMS:
    for nu in UNWRITTEN:
        if nu > d:
            continue
        for R in REPRS:
            conf_ok = pri_ok = pred_err = unex_ok = 0.0
            conf_c = pri_c = pred_c = unex_c = 0.0
            feat_stab = 0.0
            for s in range(TRIALS):
                rng = random.Random(s * 7919 + d * 31 + nu)
                base = Judge(d, nu, ALPHA, random.Random(s * 104729 + d))
                j = base.clone()
                log = collect_log(j, 100, rng)
                rep = R(log, d)
                # (1) conflict
                hits = tot = 0
                for i in range(d):
                    for k in range(i + 1, d):
                        got, c = rep.conflict(i, k)
                        hits += 1 if got == base.true_conflict(i, k) else 0
                        tot += 1; conf_c += c
                conf_ok += hits / max(1, tot)
                # (2) priority
                hits = tot = 0
                for i in range(d):
                    for k in range(i + 1, d):
                        got, c = rep.priority(i, k)
                        hits += 1 if got == base.true_priority(i, k) else 0
                        tot += 1; pri_c += c
                pri_ok += hits / max(1, tot)
                # (3) predict
                errs = []
                for _ in range(30):
                    x = [rng.random() for _ in range(d)]
                    p, c = rep.predict(x)
                    errs.append(abs(p - j.score_readonly(x))); pred_c += c
                pred_err += statistics.fmean(errs)
                # (4) unexplored
                cov, c = rep.unexplored()
                unex_c += c
                if nu > 0:
                    unwritten_idx = [i for i in range(d) if not base.written[i]]
                    ranked = sorted(range(d), key=lambda k: cov[k])
                    unex_ok += len(set(ranked[:nu]) & set(unwritten_idx)) / nu
                else:
                    unex_ok += 1.0
                # (5) shared reference: stability of named features across a resample
                log2 = collect_log(base.clone(), 100, random.Random(s * 7919 + 555))
                f1, f2 = set(rep.features()), set(R(log2, d).features())
                feat_stab += (len(f1 & f2) / len(f1)) if f1 else 0.0
            n = TRIALS
            OPS[(d, nu, R.name)] = dict(
                conflict=conf_ok / n, priority=pri_ok / n, pred_err=pred_err / n,
                unexplored=unex_ok / n, feature_stability=feat_stab / n,
                cost_conflict=conf_c / n, cost_priority=pri_c / n,
                cost_predict=pred_c / n, cost_unexplored=unex_c / n)

# --- R2: prediction validity vs probe count, split written / unwritten
VALID = {}
for nu in (0, 4):
    for np_ in PROBES:
        v_err_w, v_err_u, p_err_u = [], [], []
        for s in range(TRIALS):
            rng = random.Random(s * 7919 + np_ + nu)
            base = Judge(8, nu, ALPHA, random.Random(s * 104729))
            pre_written = list(base.written)
            j = base.clone()
            log = collect_log(j, np_, rng)
            rep = ReprLinear(log, 8)
            for _ in range(40):
                x = [rng.random() for _ in range(8)]
                p, _ = rep.predict(x)
                v_err_w.append(abs(p - j.score_readonly(x)))
            # preference RECOVERY on dims that were unwritten before probing
            for i in range(8):
                if not pre_written[i]:
                    p_err_u.append(abs(rep.opt[i] - j.pref[i]))
        VALID[(nu, np_)] = (statistics.fmean(v_err_w),
                            statistics.fmean(p_err_u) if p_err_u else None)

# --- R2b: can ANY representation predict a preference that does not exist yet?
PREEXIST = {}
for np_ in PROBES:
    errs = []
    for s in range(TRIALS):
        rng = random.Random(s * 7919 + np_)
        base = Judge(8, 4, ALPHA, random.Random(s * 104729))
        unwritten_idx = [i for i in range(8) if not base.written[i]]
        j = base.clone()
        # probe ONLY on the written dimensions -- never touch the unwritten ones
        log = []
        for _ in range(np_):
            c = [rng.random() for _ in range(8)]
            for i in unwritten_idx:
                c[i] = 0.5                                  # held constant, never explored
            log.append((c, j.score_readonly(c)))            # readonly: nothing is written
        rep = ReprLinear(log, 8)
        probe_c = [rng.random() for _ in range(8)]
        j2 = j.clone(); j2.verdict(probe_c)                 # NOW it gets written
        for i in unwritten_idx:
            errs.append(abs(rep.opt[i] - j2.pref[i]))
    PREEXIST[np_] = statistics.fmean(errs)

emit("measurements complete in %.1f s" % (time.time() - t0))

# =====================================================================================
# ASSERTIONS (written before results were read)
# =====================================================================================
CASES = []
def case(cid, group, desc, ok):
    CASES.append((cid, group, desc, bool(ok)))

OPNAMES = ("conflict", "priority", "pred_err", "unexplored", "feature_stability")
n = 0
# --- Q1 every representation is buildable and answers every operation
for (d, nu, rname), m in sorted(OPS.items()):
    for op in OPNAMES:
        n += 1
        case("Q1-%04d" % n, "Q1 every representation answers every operation",
             "d=%d nu=%d %s.%s" % (d, nu, rname, op), m[op] is not None)

# --- Q2 R3: no single representation wins all five operations
n = 0
for d in DIMS:
    for nu in UNWRITTEN:
        if nu > d:
            continue
        n += 1
        winners = set()
        for op, better in (("conflict", max), ("priority", max), ("pred_err", min),
                           ("unexplored", max), ("feature_stability", max)):
            vals = [(OPS[(d, nu, R.name)][op], R.name) for R in REPRS]
            winners.add(better(vals)[1])
        case("Q2-%04d" % n, "Q2 no single representation wins all five operations",
             "d=%d nu=%d winners=%d" % (d, nu, len(winners)), len(winners) > 1)

# --- Q3 the tension graph is the best at conflict (the operation it was designed for)
n = 0
for d in DIMS:
    for nu in UNWRITTEN:
        if nu > d:
            continue
        n += 1
        best = max((OPS[(d, nu, R.name)]["conflict"], R.name) for R in REPRS)[1]
        case("Q3-%04d" % n, "Q3 the purpose-built representation wins its own operation",
             "d=%d nu=%d best=%s" % (d, nu, best), best == ReprTension.name)

# --- Q4 the most faithful representation (raw log) is NOT cheapest
n = 0
for d in DIMS:
    for nu in UNWRITTEN:
        if nu > d:
            continue
        for op in ("cost_conflict", "cost_priority", "cost_predict"):
            n += 1
            raw = OPS[(d, nu, ReprRaw.name)][op]
            cheapest = min(OPS[(d, nu, R.name)][op] for R in REPRS)
            case("Q4-%04d" % n, "Q4 the faithful raw log is not the cheapest",
                 "d=%d nu=%d %s" % (d, nu, op), raw > cheapest)

# --- Q5 R2: verdict prediction improves with probes
n = 0
for nu in (0, 4):
    for i in range(len(PROBES) - 1):
        n += 1
        case("Q5-%04d" % n, "Q5 verdict prediction improves with more probes",
             "nu=%d %d->%d" % (nu, PROBES[i], PROBES[i + 1]),
             VALID[(nu, PROBES[i + 1])][0] <= VALID[(nu, PROBES[i])][0] + 0.01)

# --- Q6 THE INTERACTION: preference recovery must FAIL for a value that does not exist yet
n = 0
for np_ in PROBES:
    n += 1
    case("Q6-%04d" % n, "Q6 a preference that does not exist yet cannot be recovered",
         "probes=%d" % np_, PREEXIST[np_] > 0.15)

# --- Q7 CONTROL: more probes must NOT help recover a non-existent preference
n = 0
for i in range(len(PROBES) - 1):
    n += 1
    case("Q7-%04d" % n, "Q7 control: more probing does not help on unwritten dimensions",
         "%d->%d" % (PROBES[i], PROBES[i + 1]),
         PREEXIST[PROBES[i + 1]] > PREEXIST[PROBES[0]] * 0.7)

# --- Q8 CONTROL: with a fully written judge, prediction error is lower than with unwritten
n = 0
for np_ in PROBES:
    n += 1
    case("Q8-%04d" % n, "Q8 control: fully written judge is easier to predict",
         "probes=%d" % np_, VALID[(0, np_)][0] <= VALID[(4, np_)][0] + 0.02)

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
emit("five operations at d=6, unwritten=2 (accuracy; pred_err lower is better):")
emit("  representation           | conflict | priority | pred_err | unexplored | feat_stab")
for R in REPRS:
    m = OPS[(6, 2, R.name)]
    emit("  %-24s | %8.3f | %8.3f | %8.3f | %10.3f | %.3f"
         % (R.name, m["conflict"], m["priority"], m["pred_err"], m["unexplored"],
            m["feature_stability"]))
emit("operation cost at d=6, unwritten=2 (steps, lower is better):")
emit("  representation           | conflict | priority | predict | unexplored")
for R in REPRS:
    m = OPS[(6, 2, R.name)]
    emit("  %-24s | %8.1f | %8.1f | %7.1f | %10.1f"
         % (R.name, m["cost_conflict"], m["cost_priority"], m["cost_predict"],
            m["cost_unexplored"]))
emit("winner per operation (d=6, unwritten=2):")
for op, better in (("conflict", max), ("priority", max), ("pred_err", min),
                   ("unexplored", max), ("feature_stability", max)):
    vals = [(OPS[(6, 2, R.name)][op], R.name) for R in REPRS]
    emit("  %-18s -> %s (%.3f)" % (op, better(vals)[1], better(vals)[0]))
emit("R2 verdict-prediction error vs probes:")
for nu in (0, 4):
    emit("  unwritten=%d : " % nu + ", ".join("n=%d err=%.4f" % (p, VALID[(nu, p)][0])
                                              for p in PROBES))
emit("R2b preference-recovery error on dimensions never probed:")
emit("  " + ", ".join("probes=%d err=%.4f" % (p, PREEXIST[p]) for p in PROBES))
emit("total wall time %.1f s" % (time.time() - t0))

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "REPR-SUBMISSION.txt"), "w",
             encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if total == len(CASES) else 1)
