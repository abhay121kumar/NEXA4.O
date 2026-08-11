"""PROJ DIAGNOSTIC -- characterise the 164 A7 failures + audit a weak assertion.
THROWAWAY. Self-contained. No assertion in proj_suite.py is edited.
"""
import io, math, os, random, statistics, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
OUT = []
def emit(s=""):
    print(s); OUT.append(s)

PARAMS = ("mass", "cost", "drop_survival", "grip_width", "battery_life", "thickness",
          "thermal_margin", "emi_margin")
TOPIC = {"will_it_survive_drop": "drop_survival", "why_is_it_heavy": "mass",
         "what_does_it_cost": "cost", "how_does_it_feel": "grip_width"}


class Model:
    def __init__(self, seed, nd):
        rng = random.Random(seed)
        self.facts, self.state = [], {p: 0.0 for p in PARAMS}
        for i in range(nd):
            for _ in range(rng.randint(1, 3)):
                p = rng.choice(PARAMS)
                v = rng.uniform(-6.0, 10.0)
                self.facts.append((("F%04d_%s" % (i, p)), p, v))
                self.state[p] += v


def make_goals(m, seed, n_goals, force_violated=None):
    rng = random.Random(seed + 555)
    ps = list(PARAMS); rng.shuffle(ps)
    goals = []
    for i, p in enumerate(ps[:n_goals]):
        v = m.state[p]
        viol = (i < force_violated) if force_violated is not None else (rng.random() < 0.5)
        goals.append((("G%d" % i), p, (v - abs(v) * 0.15 - 1.0) if viol else (v + abs(v) * 0.5 + 10.0)))
    return goals


def violated(goals, m):
    return [g for g in goals if m.state[g[1]] > g[2]]


def silent(shown, goals, m):
    sp = {f[1] for f in shown}
    return any(g[1] not in sp for g in violated(goals, m))


def proj_goals_first(m, it, goals, budget):
    vp = {g[1] for g in violated(goals, m)}
    crossing = [f for f in m.facts if f[1] in vp]
    ontopic = [f for f in m.facts if f[1] == TOPIC[it]]
    seen, out = set(), []
    for f in crossing + ontopic:
        if f[0] not in seen:
            seen.add(f[0]); out.append(f)
    return out[:budget]


def proj_round_robin(m, it, goals, budget):
    """FIX under test: one fact PER violated goal first, then topic."""
    vg = violated(goals, m)
    buckets = {g[1]: [f for f in m.facts if f[1] == g[1]] for g in vg}
    out, seen = [], set()
    idx = 0
    while any(idx < len(b) for b in buckets.values()):
        for p in buckets:
            if idx < len(buckets[p]):
                f = buckets[p][idx]
                if f[0] not in seen:
                    seen.add(f[0]); out.append(f)
        idx += 1
    for f in m.facts:
        if f[1] == TOPIC[it] and f[0] not in seen:
            seen.add(f[0]); out.append(f)
    return out[:budget]


emit("DIAGNOSTIC of the 164 A7 failures")

# ---- D1: minimum safe budget vs number of violated goals
emit("")
emit("=== D1: minimum safe budget vs number of VIOLATED standing goals ===")
emit("  violated goals | min safe budget (goals-first) | min safe budget (round-robin)")
for nv in (1, 2, 3, 4, 5, 6):
    def minsafe(fn):
        for b in range(1, 40):
            bad = 0
            for s in range(40):
                m = Model(s, 40)
                goals = make_goals(m, s, 6, force_violated=nv)
                for it in TOPIC:
                    if silent(fn(m, it, goals, b), goals, m):
                        bad += 1
            if bad == 0:
                return b
        return None
    a, b_ = minsafe(proj_goals_first), minsafe(proj_round_robin)
    emit("  %14d | %28s | %s" % (nv, a, b_))
emit("  interpretation: goals-first spends the budget on MANY facts of the FIRST violated")
emit("  goal. Round-robin spends one slot per goal, so the minimum equals the goal count.")

# ---- D2: failure rate at fixed budget
emit("")
emit("=== D2: silent-failure rate at fixed budget (4 goals, 60 seeds x 4 intents) ===")
emit("  budget | goals-first | round-robin")
for b in (1, 2, 3, 4, 6, 8, 12, 16):
    gf = rr = 0
    for s in range(60):
        m = Model(s, 40)
        goals = make_goals(m, s, 4)
        for it in TOPIC:
            gf += silent(proj_goals_first(m, it, goals, b), goals, m)
            rr += silent(proj_round_robin(m, it, goals, b), goals, m)
    emit("  %6d | %11d | %d" % (b, gf, rr))

# ---- D3: AUDIT OF A WEAK ASSERTION -- is the projection actually BOUNDED?
emit("")
emit("=== D3: audit -- A6b PASSED, but was the assertion strong enough? ===")
emit("  A6b only required projection < 0.6 x model. The theory claims the projection stays")
emit("  BOUNDED as the model grows (Google Maps / chip analogy). Testing the real claim:")
emit("  n_decisions | model facts | S2 projection | ratio | round-robin@budget16")
rows = []
for nd in (10, 50, 200, 1000, 5000, 20000):
    m = Model(999, nd)
    goals = make_goals(m, 999, 4)
    full = len(m.facts)
    p2 = len(proj_goals_first(m, "why_is_it_heavy", goals, 10 ** 9))
    rr16 = len(proj_round_robin(m, "why_is_it_heavy", goals, 16))
    rows.append((nd, full, p2, rr16))
    emit("  %11d | %11d | %13d | %.3f | %d" % (nd, full, p2, p2 / full, rr16))
growth = rows[-1][2] / rows[0][2]
model_growth = rows[-1][1] / rows[0][1]
emit("  model grew %.0fx ; unbounded projection grew %.0fx (ratio %.2f -> LINEAR, not bounded)"
     % (model_growth, growth, growth / model_growth))
emit("  a budgeted projection stays at %d items regardless of model size." % rows[-1][3])
emit("  VERDICT: A6b passed but was TOO WEAK to test the theory's actual scale claim.")
emit("  Unbudgeted 'show every goal-crossing fact' scales LINEARLY with the model and")
emit("  therefore does NOT reproduce the chip/Maps property. Bounding requires an explicit")
emit("  budget plus per-goal round-robin, which D1 shows is safe at budget >= goal count.")

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "PROJ-DIAGNOSTIC.txt"), "w",
             encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
