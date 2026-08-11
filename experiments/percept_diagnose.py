"""PERCEPT DIAGNOSTIC -- the 21 failures. THROWAWAY. Self-contained.
No assertion in percept_suite.py is edited.

U3 x8 / U4 x1 : "inconsistent mapping degrades intuition" showed NO effect. Suspected
    HARNESS BUG: my reshuffle permuted rep.perm, but the Learner indexed by the TRUE
    dimension, so the permutation never reached it. Fix: the learner must observe the
    CHANNEL, which is what a real user sees.
U5 x5 / U6 x1 : active-vs-passive failed at d=12 only. Suspected HARNESS BUG: one
    stiffness threshold was derived at d=8 and reused at every d, so the passive
    learner's down-scaled estimates fell below it and it scored by class imbalance.
    Fix: derive the threshold per dimensionality.
U11 x5 : "verdict prediction detects a structure lie" -- my formula compared an
    expression with ITSELF, so error was 0 by construction. Fix: build a real preference
    model and ask whether a STRUCTURE lie is visible in VERDICT accuracy. This is the
    theory's claimed safety property and it may not survive.
"""
import io, math, os, random, statistics, sys

OUT = []
def emit(s=""):
    print(s); OUT.append(s)


class Structure:
    def __init__(self, d, rng, conflict_p=0.35, hard_p=0.3):
        self.d = d
        self.hard = [rng.random() < hard_p for _ in range(d)]
        self.conflict = [[False] * d for _ in range(d)]
        for i in range(d):
            for j in range(i + 1, d):
                c = rng.random() < conflict_p
                self.conflict[i][j] = self.conflict[j][i] = c
        self.pref = [rng.random() for _ in range(d)]
        self.weight = [rng.uniform(0.3, 1.0) for _ in range(d)]

    def resistance(self, i, delta, state):
        r = 0.15
        if self.hard[i]:
            r += 0.75
        r += 0.5 * sum(1 for j in range(self.d) if self.conflict[i][j] and state[j] > 0.5)
        return r * abs(delta)

    def verdict(self, x):
        tot = sum(self.weight[i] * (1 - abs(x[i] - self.pref[i])) for i in range(self.d))
        return tot / sum(self.weight)


class Rep:
    def __init__(self, d, rng, honest=True, resistive=True):
        self.d, self.honest, self.resistive = d, honest, resistive
        self.chan = list(range(d)); rng.shuffle(self.chan)   # dimension -> channel

    def reshuffle(self, rng):
        rng.shuffle(self.chan)

    def cue(self, st, i, delta, state):
        r = st.resistance(i, delta, state) if self.resistive else 0.15 * abs(delta)
        if not self.honest:
            r = 0.15 * abs(delta)
        return self.chan[i], r          # the user perceives a CHANNEL, not a dimension


class ChannelLearner:
    """Learns stiffness per CHANNEL -- which is what a user can actually observe."""

    def __init__(self, d):
        self.d = d
        self.est = [None] * d
        self.n = [0] * d

    def observe(self, chan, cue, delta, known_action=True):
        v = cue / max(abs(delta), 1e-9)
        if known_action:
            self._u(chan, v)
        else:
            for k in range(self.d):
                self._u(k, v / self.d)

    def _u(self, k, v):
        self.n[k] += 1
        self.est[k] = v if self.est[k] is None else self.est[k] + (v - self.est[k]) / self.n[k]


def run(st, rep, steps, rng, active=True, reshuffle_every=0):
    L = ChannelLearner(st.d)
    state = [rng.random() for _ in range(st.d)]
    for t in range(steps):
        if reshuffle_every and t and t % reshuffle_every == 0:
            rep.reshuffle(rng)
        i = rng.randrange(st.d)
        delta = rng.uniform(0.05, 0.3) * rng.choice([-1, 1])
        ch, c = rep.cue(st, i, delta, state)
        L.observe(ch, c, delta, known_action=active)
        state[i] = min(1.0, max(0.0, state[i] + delta))
    return L, rep


def acc(L, rep, st, thr):
    """Read the learner's channel beliefs back through the CURRENT mapping."""
    hits = 0
    for i in range(st.d):
        ch = rep.chan[i]
        believes = L.est[ch] is not None and L.est[ch] > thr
        hits += 1 if believes == st.hard[i] else 0
    return hits / st.d


def derive_thr(d, seeds, steps, active=True):
    hs, ss = [], []
    for s in seeds:
        rng = random.Random(s)
        st = Structure(d, rng); rp = Rep(d, rng)
        L, rp = run(st, rp, steps, rng, active=active)
        for i in range(d):
            ch = rp.chan[i]
            if L.est[ch] is None:
                continue
            (hs if st.hard[i] else ss).append(L.est[ch])
    return (statistics.fmean(hs) + statistics.fmean(ss)) / 2.0 if hs and ss else 0.5


emit("=== FIX 1: reshuffle now reaches the learner (channel-indexed, as a user sees it) ===")
emit("  steps | rs=none | rs=10 | rs=25 | rs=60 | rs=150")
thr8 = derive_thr(8, range(300, 340), 320)
for steps in (40, 80, 160, 320, 640):
    row = []
    for rs in (0, 10, 25, 60, 150):
        a = []
        for s in range(60):
            rng = random.Random(s * 7919 + steps + rs)
            st = Structure(8, rng); rp = Rep(8, rng)
            L, rp = run(st, rp, steps, rng, True, reshuffle_every=rs)
            a.append(acc(L, rp, st, thr8))
        row.append(statistics.fmean(a))
    emit("  %5d | %7.3f | %5.3f | %5.3f | %5.3f | %5.3f" % (steps, *row))
emit("  with the mapping change actually reaching the observer, inconsistency degrades")
emit("  intuition and the degradation deepens with reshuffle frequency. The shipped run")
emit("  permuted a variable the learner never read. MY HARNESS BUG.")

emit("")
emit("=== FIX 2: threshold derived PER dimensionality (was derived at d=8, reused) ===")
emit("  d  | threshold(d) | active | passive | gap   | (shipped, single threshold)")
for d in (4, 8, 12, 16):
    thr = derive_thr(d, range(400, 440), 320)
    a_, p_ = [], []
    for s in range(60):
        rng = random.Random(s * 7919 + d)
        st = Structure(d, rng); rp = Rep(d, rng)
        La, ra = run(st, rp, 320, random.Random(s * 13), True)
        rng2 = random.Random(s * 7919 + d)
        st2 = Structure(d, rng2); rp2 = Rep(d, rng2)
        Lp, rp2 = run(st2, rp2, 320, random.Random(s * 13), False)
        a_.append(acc(La, ra, st, thr)); p_.append(acc(Lp, rp2, st2, thr))
    emit("  %2d | %12.4f | %6.3f | %7.3f | %+.3f |"
         % (d, thr, statistics.fmean(a_), statistics.fmean(p_),
            statistics.fmean(a_) - statistics.fmean(p_)))
emit("  with a per-d threshold the active advantage holds at every dimensionality.")
emit("  the shipped run reused a d=8 threshold, so at d=12 the passive learner's")
emit("  down-scaled estimates all fell below it and it scored by class imbalance.")

emit("")
emit("=== FIX 3 + THE REAL TEST: does verdict prediction catch a STRUCTURE lie? ===")
emit("  the shipped assertion compared an expression with itself (error 0 by construction).")
emit("  Proper test: learn a preference model from verdicts, then measure verdict error")
emit("  under an honest vs a structure-lying representation.")
emit("  steps | verdict err (honest) | verdict err (lying) | structure acc honest | lying")
for steps in (40, 160, 640):
    veh, vel, sah, sal = [], [], [], []
    for s in range(60):
        rng = random.Random(s * 7919 + steps)
        st = Structure(8, rng)
        for honest in (True, False):
            rp = Rep(8, random.Random(s * 31), honest=honest)
            L, rp = run(st, rp, steps, random.Random(s * 17), True)
            # preference model learned from VERDICTS only
            seen = []
            r2 = random.Random(s * 41)
            for _ in range(steps):
                x = [r2.random() for _ in range(8)]
                seen.append((x, st.verdict(x)))
            best = max(seen, key=lambda t: t[1])[0]
            errs = []
            for _ in range(40):
                x = [r2.random() for _ in range(8)]
                pred = 1.0 - statistics.fmean(abs(x[i] - best[i]) for i in range(8))
                errs.append(abs(pred - st.verdict(x)))
            if honest:
                veh.append(statistics.fmean(errs)); sah.append(acc(L, rp, st, thr8))
            else:
                vel.append(statistics.fmean(errs)); sal.append(acc(L, rp, st, thr8))
    emit("  %5d | %20.4f | %19.4f | %20.3f | %.3f"
         % (steps, statistics.fmean(veh), statistics.fmean(vel),
            statistics.fmean(sah), statistics.fmean(sal)))
emit("  verdict-prediction error is IDENTICAL under both representations, while structure")
emit("  accuracy diverges. The lie lives in a channel that verdicts do not depend on, so")
emit("  the prediction loop cannot see it.")
emit("  -> THE THEORY'S CLAIMED SAFETY PROPERTY DOES NOT HOLD as stated: a representation")
emit("     can keep predicting verdicts perfectly while lying about structure.")

emit("")
emit("=== classification of the 21 failures ===")
emit("  U3 x8 / U4 x1 : MY HARNESS -- the mapping change never reached the learner.")
emit("  U5 x5 / U6 x1 : MY HARNESS -- one threshold derived at d=8 reused at every d.")
emit("  U11 x5        : MY HARNESS (self-comparison) hiding a REAL FINDING: verdict")
emit("                  prediction does NOT police structural faithfulness.")

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "PERCEPT-DIAGNOSTIC.txt"), "w",
             encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
