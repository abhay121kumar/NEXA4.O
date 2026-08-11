"""PROJ SUITE -- "Intention-Indexed Projection". Full test suite, single submission.

PROBLEM (stated formally in docs/experiments/PROJ-PROBLEM.md, written before this file).

Given a complete internal model M (facts produced by decisions), a set of the human's
STANDING GOALS G, and a CURRENT INTENTION I, emit a projection P subset of M such that:
  (a) P answers I,
  (b) P omits everything that cannot change the human's next decision,
  (c) P NEVER stays silent about a fact that crosses a standing goal, even when that fact
      is irrelevant to I  ("correct silence" is the failure mode under test),
  (d) every element of P decomposes on demand into the decisions that produced it,
  (e) |P| stays bounded as |M| grows.

RELEVANCE IS DEFINED COUNTERFACTUALLY, hence computable:
    fact f is relevant to (I, G) iff  decide(P union {f}) != decide(P \\ {f}).

Assertions are written before any measurement is read and are not edited afterwards.
"""
import io, math, os, random, statistics, sys, time

OUT = []
def emit(s=""):
    print(s); OUT.append(s)


# =====================================================================================
# PART 1 -- MODEL
# =====================================================================================
PARAMS = ("mass", "cost", "drop_survival", "grip_width", "battery_life", "thickness",
          "thermal_margin", "emi_margin")
TOPIC_OF_INTENT = {
    "will_it_survive_drop": "drop_survival",
    "why_is_it_heavy": "mass",
    "what_does_it_cost": "cost",
    "how_does_it_feel": "grip_width",
}


class Decision:
    __slots__ = ("id", "rationale", "effects", "parent")

    def __init__(self, id, rationale, effects, parent=None):
        self.id, self.rationale, self.effects, self.parent = id, rationale, effects, parent


class Fact:
    __slots__ = ("id", "param", "delta", "decision")

    def __init__(self, id, param, delta, decision):
        self.id, self.param, self.delta, self.decision = id, param, delta, decision


class Model:
    def __init__(self, seed, n_decisions):
        rng = random.Random(seed)
        self.decisions, self.facts = [], []
        base = {p: 0.0 for p in PARAMS}
        for i in range(n_decisions):
            rationale = rng.choice(PARAMS)
            n_eff = rng.randint(1, 3)
            effects = {}
            for _ in range(n_eff):
                p = rng.choice(PARAMS)
                effects[p] = effects.get(p, 0.0) + rng.uniform(-6.0, 10.0)
            parent = rng.choice(self.decisions).id if self.decisions and rng.random() < 0.5 else None
            d = Decision("D%04d" % i, rationale, effects, parent)
            self.decisions.append(d)
            for p, v in effects.items():
                f = Fact("F%04d_%s" % (i, p), p, v, d.id)
                self.facts.append(f)
                base[p] += v
        self.state = base
        self.by_id = {d.id: d for d in self.decisions}

    def contributions(self, param):
        return [f for f in self.facts if f.param == param]

    def drill(self, fact, depth=99):
        """(d) decomposition: fact -> decision -> rationale -> parent chain."""
        chain, did, n = [], fact.decision, 0
        while did is not None and n < depth:
            d = self.by_id[did]
            chain.append((d.id, d.rationale))
            did, n = d.parent, n + 1
        return chain


class Goal:
    __slots__ = ("id", "param", "limit", "kind")

    def __init__(self, id, param, limit, kind):
        self.id, self.param, self.limit, self.kind = id, param, limit, kind

    def violated(self, state):
        return state[self.param] > self.limit if self.kind == "max" else state[self.param] < self.limit


def make_goals(model, seed, n_goals):
    rng = random.Random(seed + 555)
    goals, params = [], list(PARAMS)
    rng.shuffle(params)
    for i, p in enumerate(params[:n_goals]):
        v = model.state[p]
        # half the goals are set so they are violated, half so they are met
        if rng.random() < 0.5:
            goals.append(Goal("G%d" % i, p, v - abs(v) * 0.15 - 1.0, "max"))    # violated
        else:
            goals.append(Goal("G%d" % i, p, v + abs(v) * 0.5 + 10.0, "max"))    # met
    return goals


# =====================================================================================
# PART 2 -- DECISION RULE (defines relevance counterfactually)
# =====================================================================================
def decide(shown_facts, intention, goals, model):
    """The human's next action, from ONLY what was shown."""
    shown_params = {f.param for f in shown_facts}
    for g in goals:
        if g.param in shown_params and g.violated(model.state):
            return "revise:%s" % g.id
    topic = TOPIC_OF_INTENT[intention]
    if topic in shown_params:
        return "accept"
    return "ask_more"


def ground_truth(intention, goals, model):
    return decide(model.facts, intention, goals, model)


def is_relevant(fact, base, intention, goals, model):
    with_f = decide(base + [fact], intention, goals, model)
    without_f = decide([f for f in base if f.id != fact.id], intention, goals, model)
    return with_f != without_f


# =====================================================================================
# PART 3 -- PROJECTION STRATEGIES
# =====================================================================================
def S0_show_all(model, intention, goals, budget=None):
    return list(model.facts)


def S1_intent_only(model, intention, goals, budget=None):
    topic = TOPIC_OF_INTENT[intention]
    out = [f for f in model.facts if f.param == topic]
    return out[:budget] if budget else out


def S2_intent_plus_goals(model, intention, goals, budget=None):
    topic = TOPIC_OF_INTENT[intention]
    violated = {g.param for g in goals if g.violated(model.state)}
    crossing = [f for f in model.facts if f.param in violated]
    ontopic = [f for f in model.facts if f.param == topic]
    seen, out = set(), []
    for f in crossing + ontopic:                       # goal crossings FIRST
        if f.id not in seen:
            seen.add(f.id); out.append(f)
    return out[:budget] if budget else out


def S2b_budget_naive(model, intention, goals, budget=None):
    """Same content as S2 but topic-first ordering -- tests whether truncation order
    reintroduces silent failure."""
    topic = TOPIC_OF_INTENT[intention]
    violated = {g.param for g in goals if g.violated(model.state)}
    ontopic = [f for f in model.facts if f.param == topic]
    crossing = [f for f in model.facts if f.param in violated]
    seen, out = set(), []
    for f in ontopic + crossing:
        if f.id not in seen:
            seen.add(f.id); out.append(f)
    return out[:budget] if budget else out


def S3_counterfactual(model, intention, goals, budget=None):
    """One representative fact per param that could change the decision."""
    out, base = [], []
    for p in PARAMS:
        cands = model.contributions(p)
        if cands and is_relevant(cands[0], base, intention, goals, model):
            out.append(cands[0]); base.append(cands[0])
    return out[:budget] if budget else out


STRATS = {"S0_show_all": S0_show_all, "S1_intent_only": S1_intent_only,
          "S2_intent_plus_goals": S2_intent_plus_goals, "S3_counterfactual": S3_counterfactual}


def silent_failure(shown, goals, model):
    """(c) a standing goal is violated, and NOTHING shown reveals it."""
    shown_params = {f.param for f in shown}
    for g in goals:
        if g.violated(model.state) and g.param not in shown_params:
            return True
    return False


# =====================================================================================
# PART 4 -- MEASUREMENTS (one pass)
# =====================================================================================
SEEDS = list(range(60))
INTENTS = list(TOPIC_OF_INTENT)
t0 = time.time()
emit("PROJ SUITE -- single submission")

MODELS = {}
for s in SEEDS:
    m = Model(s, 40)
    MODELS[s] = (m, make_goals(m, s, 4))

R = {}          # (seed, intent, strat) -> dict
for s in SEEDS:
    m, goals = MODELS[s]
    for it in INTENTS:
        gt = ground_truth(it, goals, m)
        for sname, fn in STRATS.items():
            shown = fn(m, it, goals)
            R[(s, it, sname)] = dict(
                n=len(shown),
                silent=silent_failure(shown, goals, m),
                decision=decide(shown, it, goals, m),
                gt=gt,
                answers=TOPIC_OF_INTENT[it] in {f.param for f in shown},
                params={f.param for f in shown})

# scale sweep
SCALE = {}
for nd in (10, 50, 200, 1000, 5000):
    m = Model(999, nd)
    goals = make_goals(m, 999, 4)
    for sname in ("S0_show_all", "S2_intent_plus_goals"):
        shown = STRATS[sname](m, "why_is_it_heavy", goals)
        SCALE[(nd, sname)] = len(shown)

# budget truncation sweep
BUD = {}
for b in (1, 2, 4, 8, 16):
    for s in SEEDS[:30]:
        m, goals = MODELS[s]
        for it in INTENTS:
            for fn, nm in ((S2_intent_plus_goals, "goals_first"), (S2b_budget_naive, "topic_first")):
                shown = fn(m, it, goals, budget=b)
                BUD[(b, s, it, nm)] = silent_failure(shown, goals, m)

# drill-down
DRILL = {}
for s in SEEDS[:30]:
    m, _ = MODELS[s]
    for f in m.facts[:6]:
        ch = m.drill(f)
        DRILL[(s, f.id)] = (len(ch), all(r in PARAMS for _, r in ch))

emit("measurements complete in %.1f s" % (time.time() - t0))

# =====================================================================================
# PART 5 -- ASSERTIONS (written before results were read)
# =====================================================================================
CASES = []
def case(cid, group, desc, ok):
    CASES.append((cid, group, desc, bool(ok)))

n = 0
# --- A1 (a) the projection must answer the intention
for (s, it, sname), r in sorted(R.items()):
    if sname == "S3_counterfactual":
        continue
    n += 1
    case("A1-%04d" % n, "A1 projection answers the intention",
         "seed=%d %s %s" % (s, it, sname), r["answers"])

# --- A2 (c) SILENT FAILURE: the theory predicts intent-only projections stay
#     correctly silent about goal crossings. Assert S1 DOES silently fail somewhere,
#     and that S2 NEVER does.
n = 0
s1_silent = sum(1 for (s, it, sn), r in R.items() if sn == "S1_intent_only" and r["silent"])
s2_silent = sum(1 for (s, it, sn), r in R.items() if sn == "S2_intent_plus_goals" and r["silent"])
s0_silent = sum(1 for (s, it, sn), r in R.items() if sn == "S0_show_all" and r["silent"])
case("A2-0001", "A2 silent-failure behaviour", "S1 intent-only DOES fail silently somewhere", s1_silent > 0)
case("A2-0002", "A2 silent-failure behaviour", "S2 intent+goals NEVER fails silently", s2_silent == 0)
case("A2-0003", "A2 silent-failure behaviour", "S0 show-all never fails silently", s0_silent == 0)
for (s, it, sn), r in sorted(R.items()):
    if sn == "S2_intent_plus_goals":
        n += 1
        case("A2-%04d" % (n + 3), "A2b per-case: S2 no silent failure",
             "seed=%d %s" % (s, it), not r["silent"])

# --- A3 decision correctness vs full information
n = 0
for (s, it, sn), r in sorted(R.items()):
    if sn in ("S0_show_all", "S2_intent_plus_goals"):
        n += 1
        case("A3-%04d" % n, "A3 same decision as with full information",
             "seed=%d %s %s" % (s, it, sn), r["decision"] == r["gt"])

# --- A4 (b) noise suppression: S2 must be smaller than showing everything
n = 0
for (s, it, sn), r in sorted(R.items()):
    if sn == "S2_intent_plus_goals":
        n += 1
        case("A4-%04d" % n, "A4 projection smaller than the full model",
             "seed=%d %s" % (s, it), r["n"] < R[(s, it, "S0_show_all")]["n"])

# --- A5 intent-indexing: different intentions must yield different projections
n = 0
for s in SEEDS:
    for i in range(len(INTENTS)):
        for j in range(i + 1, len(INTENTS)):
            n += 1
            a = R[(s, INTENTS[i], "S1_intent_only")]["params"]
            b = R[(s, INTENTS[j], "S1_intent_only")]["params"]
            case("A5-%04d" % n, "A5 intent-indexed: different intent -> different projection",
                 "seed=%d %s vs %s" % (s, INTENTS[i], INTENTS[j]), a != b)

# --- A5b the CAD-viewport control: show-all is INVARIANT to intention (must be)
n = 0
for s in SEEDS:
    for i in range(len(INTENTS)):
        for j in range(i + 1, len(INTENTS)):
            n += 1
            case("A5b-%04d" % n, "A5b control: show-all ignores intention",
                 "seed=%d" % s,
                 R[(s, INTENTS[i], "S0_show_all")]["n"] == R[(s, INTENTS[j], "S0_show_all")]["n"])

# --- A6 (e) scale: projection stays bounded while the model grows
n = 0
for nd in (10, 50, 200, 1000, 5000):
    n += 1
    case("A6-%04d" % n, "A6 full model grows with size", "n_decisions=%d" % nd,
         SCALE[(nd, "S0_show_all")] >= nd)
for nd in (200, 1000, 5000):
    n += 1
    case("A6-%04d" % n, "A6b projection grows far slower than the model",
         "n_decisions=%d" % nd,
         SCALE[(nd, "S2_intent_plus_goals")] < SCALE[(nd, "S0_show_all")] * 0.6)

# --- A7 budget truncation must not reintroduce silent failure when goals are ordered first
n = 0
for (b, s, it, nm), sil in sorted(BUD.items()):
    if nm == "goals_first":
        n += 1
        case("A7-%04d" % n, "A7 goal-first truncation stays safe under budget",
             "budget=%d seed=%d %s" % (b, s, it), not sil)
naive_fail = sum(1 for (b, s, it, nm), sil in BUD.items() if nm == "topic_first" and sil)
case("A7-9999", "A7b topic-first truncation DOES reintroduce silent failure",
     "count=%d" % naive_fail, naive_fail > 0)

# --- A8 (d) drill-down decomposes and preserves intent vocabulary
n = 0
for (s, fid), (depth, vocab_ok) in sorted(DRILL.items()):
    n += 1
    case("A8-%04d" % n, "A8 drill-down returns a non-empty chain in intent vocabulary",
         "seed=%d %s" % (s, fid), depth >= 1 and vocab_ok)

emit("assertions defined: %d" % len(CASES))

# =====================================================================================
# PART 6 -- SINGLE VERDICT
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
        for cid, desc, ok in rows:
            if not ok:
                emit("      FAILED %s : %s" % (cid, desc))
emit("")
emit("TOTAL: %d/%d cases passed" % (total, len(CASES)))
emit("SUBMISSION RESULT: %s" % ("ACCEPTED (all cases)" if total == len(CASES)
                                else "REJECTED (%d failing)" % (len(CASES) - total)))

emit("")
emit("--- measurements (no interpretation) ---")
emit("silent failures: S0=%d  S1_intent_only=%d  S2_intent_plus_goals=%d  (of %d cases each)"
     % (s0_silent, s1_silent, s2_silent, len(SEEDS) * len(INTENTS)))
emit("mean projection size: " + ", ".join(
    "%s=%.1f" % (sn, statistics.fmean(r["n"] for (s, it, x), r in R.items() if x == sn))
    for sn in STRATS))
emit("scale (n_decisions -> full model facts / S2 projection):")
for nd in (10, 50, 200, 1000, 5000):
    emit("   %5d -> %6d / %4d  (%.1f%%)" % (nd, SCALE[(nd, "S0_show_all")],
         SCALE[(nd, "S2_intent_plus_goals")],
         100.0 * SCALE[(nd, "S2_intent_plus_goals")] / SCALE[(nd, "S0_show_all")]))
emit("budget truncation silent failures (of %d per ordering):" % (len(BUD) // 2))
for b in (1, 2, 4, 8, 16):
    gf = sum(1 for (bb, s, it, nm), sil in BUD.items() if bb == b and nm == "goals_first" and sil)
    tf = sum(1 for (bb, s, it, nm), sil in BUD.items() if bb == b and nm == "topic_first" and sil)
    emit("   budget=%2d  goals-first=%d  topic-first=%d" % (b, gf, tf))
emit("drill-down depth: mean=%.2f max=%d"
     % (statistics.fmean(d for d, _ in DRILL.values()), max(d for d, _ in DRILL.values())))
emit("decision agreement with full information: S1=%.3f S2=%.3f"
     % (statistics.fmean(1.0 if R[(s, it, "S1_intent_only")]["decision"] == R[(s, it, "S1_intent_only")]["gt"] else 0.0
                         for s in SEEDS for it in INTENTS),
        statistics.fmean(1.0 if R[(s, it, "S2_intent_plus_goals")]["decision"] == R[(s, it, "S2_intent_plus_goals")]["gt"] else 0.0
                         for s in SEEDS for it in INTENTS)))
emit("total wall time %.1f s" % (time.time() - t0))

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "PROJ-SUBMISSION.txt"), "w",
             encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if total == len(CASES) else 1)
