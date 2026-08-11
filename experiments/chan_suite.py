"""CHAN SUITE -- "Native Channels + Backward Translation". Full suite, single submission.

PROBLEM
    Intuitive is not a property added to a display. It is what remains when translation
    effort is zero: assign each kind of information to a channel the human already runs
    natively. Six claims are made testable here:

    C1 BACKWARD TRANSLATION (the load-bearing one). Explanation requires re-expressing an
       internal state in the human's stated purposes. The theory says this needs a causal
       provenance chain built in during compilation, and cannot be bolted on afterwards.
       TEST: compile with provenance vs reconstruct causality post-hoc; measure how often
       the post-hoc story is FALSE.
    C2 CHANNEL FIDELITY. Some properties (heft, balance, texture) have no faithful screen
       encoding. TEST: route properties to channels; measure information actually carried.
    C3 COMPARISON BEATS ABSOLUTE under a discrimination limit. TEST: same JND, absolute
       judgment across a full range vs delta against a near anchor.
    C4 QUESTION VOCABULARY. A question in model vocabulary re-conscripts the human; one in
       consequence vocabulary is answerable by anyone who knows what they want.
       TEST: answerability by an agent holding preferences but no model knowledge.
    C5 ATTENTION DISCIPLINE. Pre-poured detail spends a budget the human needs for what
       matters. TEST: decision accuracy vs volume of unrequested detail.
    C6 THE COMPACT TEST. If the interface demands only purpose, reaction and preference,
       training has nothing to attach to -- an observer should not be able to tell a
       trained user from an untrained one. TEST: classify trained vs untrained from the
       interaction trace; measure separability.

Assertions are written before any measurement is read, and are not edited afterwards.
NO HUMAN SUBJECTS: simulated agents under stated models. This tests structural
consequences, not how people behave.
"""
import io, math, os, random, statistics, sys, time

OUT = []
def emit(s=""):
    print(s); OUT.append(s)

LN3 = math.log(3.0)
WEBER = 0.02
PARAMS = ("mass", "stiffness", "cost", "grip", "durability", "thermal")
INTENTS = ("light", "strong", "cheap", "comfortable", "tough", "cool")
INTENT_PARAM = dict(zip(INTENTS, PARAMS))


# =====================================================================================
# PART 1 -- COMPILER WITH AND WITHOUT PROVENANCE  (C1)
# =====================================================================================
class Decision:
    __slots__ = ("id", "serves", "effects")

    def __init__(self, id, serves, effects):
        self.id, self.serves, self.effects = id, serves, effects


def compile_design(seed, n_dec, n_intents, overlap):
    """`overlap` = probability a decision's largest effect lands on a param that is NOT
    the one its intent targets (shared machinery between purposes)."""
    rng = random.Random(seed)
    intents = list(INTENTS[:n_intents])
    decisions = []
    for i in range(n_dec):
        serves = rng.choice(intents)
        own = INTENT_PARAM[serves]
        effects = {own: rng.uniform(2.0, 6.0)}
        for p in PARAMS:
            if p != own and rng.random() < 0.5:
                effects[p] = rng.uniform(-3.0, 3.0)
        if rng.random() < overlap:                      # side effect dominates
            other = rng.choice([p for p in PARAMS if p != own])
            effects[other] = effects[own] + rng.uniform(0.5, 3.0)
        decisions.append(Decision("D%03d" % i, serves, effects))
    return decisions, intents


def explain_with_provenance(d):
    """Built in from the first line: the chain was recorded."""
    return d.serves


def explain_post_hoc(d, intents):
    """Bolted on later: infer the purpose from the final state. Best-match heuristic."""
    best, bestv = None, None
    for it in intents:
        v = d.effects.get(INTENT_PARAM[it], 0.0)
        if bestv is None or v > bestv:
            best, bestv = it, v
    return best


# =====================================================================================
# PART 2 -- CHANNELS  (C2)
# =====================================================================================
# fidelity[channel][property_class] in [0,1] -- how much of the property survives
PROPERTY_CLASS = {
    "purpose": "abstract", "causality": "abstract", "tradeoff": "abstract",
    "quantity": "numeric", "delta": "numeric",
    "shape": "visual", "fit": "visual",
    "heft": "haptic", "balance": "haptic", "texture": "haptic",
}
CHANNELS = {
    "language":   {"abstract": 1.0, "numeric": 0.9, "visual": 0.3, "haptic": 0.1},
    "comparison": {"abstract": 0.6, "numeric": 1.0, "visual": 0.4, "haptic": 0.2},
    "picture":    {"abstract": 0.2, "numeric": 0.3, "visual": 1.0, "haptic": 0.0},
    "physical":   {"abstract": 0.2, "numeric": 0.4, "visual": 0.9, "haptic": 1.0},
}
THEORY_ASSIGNMENT = {"purpose": "language", "causality": "language", "tradeoff": "language",
                     "quantity": "comparison", "delta": "comparison",
                     "shape": "picture", "fit": "picture",
                     "heft": "physical", "balance": "physical", "texture": "physical"}
SCREEN_ONLY = {p: ("picture" if PROPERTY_CLASS[p] in ("visual",) else "language")
               for p in PROPERTY_CLASS}


def carried(assignment):
    return {p: CHANNELS[assignment[p]][PROPERTY_CLASS[p]] for p in PROPERTY_CLASS}


# =====================================================================================
# PART 3 -- ABSOLUTE VS COMPARISON  (C3)
# =====================================================================================
def judge_absolute(true_val, rng, rng_range, jnd=WEBER):
    """Discriminate a value across the whole range: noise scales with the range."""
    return true_val + rng.gauss(0, jnd * rng_range / LN3)


def judge_delta(true_val, anchor, rng, jnd=WEBER):
    """Discriminate a difference against a near anchor: noise scales with the gap."""
    gap = abs(true_val - anchor)
    return anchor + (true_val - anchor) + rng.gauss(0, jnd * max(gap, 1e-6) / LN3)


# =====================================================================================
# PART 4 -- QUESTIONS  (C4)
# =====================================================================================
MODEL_QUESTIONS = [("prioritise mass or stiffness?", {"mass", "stiffness"}),
                   ("wall thickness 2.4 or 3.0 mm?", {"thickness"}),
                   ("increase rib count?", {"ribs"}),
                   ("target modulus?", {"modulus"})]
CONSEQUENCE_QUESTIONS = [
    ("I can make it lighter, but then it flexes when you lean on it -- which matters more?", set()),
    ("It can cost less if it feels rougher in the hand -- acceptable?", set()),
    ("It survives the drop if it gets 20 g heavier -- worth it?", set()),
    ("It runs cooler but is bulkier -- which do you prefer?", set())]


def untrained_can_answer(question):
    _, needs = question
    return len(needs) == 0                  # holds preferences, no model knowledge


def trained_can_answer(question):
    return True


# =====================================================================================
# PART 5 -- ATTENTION  (C5)
# =====================================================================================
def decide_with_attention(items, budget, critical_ids):
    """The human processes only the first `budget` items."""
    seen = items[:budget]
    return any(i in critical_ids for i in seen)


# =====================================================================================
# PART 6 -- TRAINED VS UNTRAINED SEPARABILITY  (C6)
# =====================================================================================
def trace_specification(trained, rng, n=12):
    """Interface demands numbers. Trained users supply precise ones; untrained cannot."""
    out = []
    for _ in range(n):
        if trained:
            out.append(rng.gauss(0.5, 0.03))
        else:
            out.append(rng.gauss(0.5, 0.30))
    return out


def trace_purpose_reaction(trained, rng, n=12):
    """Interface demands only purpose/reaction/preference. Expertise may still leak
    through reaction CONSISTENCY -- that leakage is what the test measures."""
    out = []
    for _ in range(n):
        p = 0.85 if trained else 0.75       # trained react slightly more consistently
        out.append(1.0 if rng.random() < p else 0.0)
    return out


def separability(trace_fn, n_users=400, seed=0):
    """Train a 1-D threshold classifier on trace variance; report balanced accuracy."""
    rng = random.Random(seed)
    feats = []
    for i in range(n_users):
        trained = i % 2 == 0
        t = trace_fn(trained, rng)
        feats.append((statistics.pvariance(t), trained))
    vals = sorted(f for f, _ in feats)
    best = 0.5
    for i in range(1, len(vals)):
        thr = (vals[i - 1] + vals[i]) / 2
        tp = sum(1 for f, y in feats if y and f <= thr)
        tn = sum(1 for f, y in feats if not y and f > thr)
        acc = 0.5 * (tp / max(1, sum(1 for _, y in feats if y)) +
                     tn / max(1, sum(1 for _, y in feats if not y)))
        best = max(best, acc, 1 - acc)
    return best


# =====================================================================================
# MEASUREMENTS (one pass)
# =====================================================================================
t0 = time.time()
emit("CHAN SUITE -- single submission")

# --- C1 grid
C1 = {}
for n_int in (1, 2, 3, 4, 6):
    for ov in (0.0, 0.1, 0.25, 0.5, 0.75):
        for seed in range(20):
            decs, ints = compile_design(seed, 60, n_int, ov)
            prov_ok = sum(1 for d in decs if explain_with_provenance(d) == d.serves)
            post_ok = sum(1 for d in decs if explain_post_hoc(d, ints) == d.serves)
            C1[(n_int, ov, seed)] = (prov_ok / len(decs), post_ok / len(decs), len(decs))

# --- C2
CARRIED_THEORY = carried(THEORY_ASSIGNMENT)
CARRIED_SCREEN = carried(SCREEN_ONLY)

# --- C3 grid
C3 = {}
for range_size in (10, 50, 100, 500, 1000):
    for gap in (1, 5, 20, 100):
        errs_a, errs_d = [], []
        for s in range(300):
            rng = random.Random(s * 7919 + range_size + gap)
            anchor = rng.uniform(0, range_size)
            true_v = max(0.0, min(range_size, anchor + rng.choice([-1, 1]) * gap))
            errs_a.append(abs(judge_absolute(true_v, rng, range_size) - true_v))
            errs_d.append(abs(judge_delta(true_v, anchor, rng) - true_v))
        C3[(range_size, gap)] = (statistics.fmean(errs_a), statistics.fmean(errs_d))

# --- C4
C4 = {"model_untrained": sum(untrained_can_answer(q) for q in MODEL_QUESTIONS),
      "model_trained": sum(trained_can_answer(q) for q in MODEL_QUESTIONS),
      "conseq_untrained": sum(untrained_can_answer(q) for q in CONSEQUENCE_QUESTIONS),
      "conseq_trained": sum(trained_can_answer(q) for q in CONSEQUENCE_QUESTIONS)}

# --- C5 grid
C5 = {}
for budget in (1, 2, 4, 8, 16):
    for prepour in (0, 2, 5, 10, 20):
        hits = 0
        for s in range(200):
            rng = random.Random(s * 104729 + budget * 31 + prepour)
            critical = {"CRIT"}
            items = ["noise%d" % i for i in range(prepour)] + ["CRIT"] + \
                    ["tail%d" % i for i in range(20)]
            hits += decide_with_attention(items, budget, critical)
        C5[(budget, prepour)] = hits / 200.0

# --- C6
SEP_SPEC = separability(trace_specification, seed=11)
SEP_PURP = separability(trace_purpose_reaction, seed=11)

emit("measurements complete in %.1f s" % (time.time() - t0))

# =====================================================================================
# ASSERTIONS (written before results were read)
# =====================================================================================
CASES = []
def case(cid, group, desc, ok):
    CASES.append((cid, group, desc, bool(ok)))

n = 0
# --- B1 provenance is always exact
for (ni, ov, s), (p, ph, nd) in sorted(C1.items()):
    n += 1
    case("B1-%04d" % n, "B1 built-in provenance explains exactly",
         "intents=%d overlap=%.2f seed=%d" % (ni, ov, s), p == 1.0)

# --- B2 post-hoc reconstruction produces FALSE stories once purposes share machinery
n = 0
for (ni, ov, s), (p, ph, nd) in sorted(C1.items()):
    if ni >= 2 and ov >= 0.25:
        n += 1
        case("B2-%04d" % n, "B2 post-hoc explanation is not exact when purposes overlap",
             "intents=%d overlap=%.2f seed=%d" % (ni, ov, s), ph < 1.0)

# --- B3 post-hoc degrades as intents multiply
n = 0
for ov in (0.0, 0.1, 0.25, 0.5, 0.75):
    for s in range(20):
        n += 1
        one = C1[(1, ov, s)][1]
        many = C1[(6, ov, s)][1]
        case("B3-%04d" % n, "B3 post-hoc accuracy falls as purposes multiply",
             "overlap=%.2f seed=%d" % (ov, s), many <= one)

# --- B4 post-hoc degrades with overlap
n = 0
for ni in (2, 3, 4, 6):
    for s in range(20):
        n += 1
        lo = C1[(ni, 0.0, s)][1]
        hi = C1[(ni, 0.75, s)][1]
        case("B4-%04d" % n, "B4 post-hoc accuracy falls as shared machinery rises",
             "intents=%d seed=%d" % (ni, s), hi <= lo)

# --- B5 single-purpose control: post-hoc CAN be right when there is one purpose
n = 0
for ov in (0.0, 0.1):
    for s in range(20):
        n += 1
        case("B5-%04d" % n, "B5 control: post-hoc works with a single purpose",
             "overlap=%.2f seed=%d" % (ov, s), C1[(1, ov, s)][1] >= 0.99)

# --- B6 channel fidelity: theory assignment carries every property fully
n = 0
for p in PROPERTY_CLASS:
    n += 1
    case("B6-%04d" % n, "B6 theory assignment carries the property fully",
         "%s -> %s" % (p, THEORY_ASSIGNMENT[p]), CARRIED_THEORY[p] >= 0.99)

# --- B7 screen-only assignment loses haptic properties entirely
n = 0
for p in PROPERTY_CLASS:
    if PROPERTY_CLASS[p] == "haptic":
        n += 1
        case("B7-%04d" % n, "B7 screen-only assignment loses haptic properties",
             "%s" % p, CARRIED_SCREEN[p] <= 0.2)

# --- B8 comparison beats absolute
n = 0
for (rs, gap), (ea, ed) in sorted(C3.items()):
    n += 1
    case("B8-%04d" % n, "B8 delta judgment beats absolute judgment",
         "range=%d gap=%d" % (rs, gap), ed < ea)

# --- B9 the advantage grows with range/gap ratio
n = 0
for rs in (10, 50, 100, 500, 1000):
    for i, gap in enumerate((1, 5, 20)):
        n += 1
        r_small = C3[(rs, gap)][0] / max(C3[(rs, gap)][1], 1e-9)
        r_large = C3[(rs, 100)][0] / max(C3[(rs, 100)][1], 1e-9)
        case("B9-%04d" % n, "B9 delta advantage grows as the anchor gets nearer",
             "range=%d gap=%d vs 100" % (rs, gap), r_small >= r_large)

# --- B10 question vocabulary
case("B10-0001", "B10 question vocabulary",
     "model-vocabulary questions unanswerable by untrained", C4["model_untrained"] == 0)
case("B10-0002", "B10 question vocabulary",
     "consequence questions answerable by untrained", C4["conseq_untrained"] == len(CONSEQUENCE_QUESTIONS))
case("B10-0003", "B10 question vocabulary",
     "trained can answer both", C4["model_trained"] == len(MODEL_QUESTIONS) and
     C4["conseq_trained"] == len(CONSEQUENCE_QUESTIONS))

# --- B11 pre-poured detail pushes the critical item out of the attention window
n = 0
for budget in (1, 2, 4, 8, 16):
    for prepour in (2, 5, 10, 20):
        n += 1
        case("B11-%04d" % n, "B11 pre-poured detail reduces critical-item hit rate",
             "budget=%d prepour=%d" % (budget, prepour),
             C5[(budget, prepour)] <= C5[(budget, 0)])

# --- B12 with zero pre-pour the critical item is always seen
n = 0
for budget in (1, 2, 4, 8, 16):
    n += 1
    case("B12-%04d" % n, "B12 control: zero pre-pour always surfaces the critical item",
         "budget=%d" % budget, C5[(budget, 0)] == 1.0)

# --- B13 the compact test
case("B13-0001", "B13 compact test", "specification interface separates trained/untrained",
     SEP_SPEC > 0.75)
case("B13-0002", "B13 compact test", "purpose/reaction interface is far less separable",
     SEP_PURP < SEP_SPEC - 0.15)
case("B13-0003", "B13 compact test", "purpose/reaction interface is indistinguishable (<=0.60)",
     SEP_PURP <= 0.60)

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
            if not ok and shown < 8:
                emit("      FAILED %s : %s" % (cid, desc)); shown += 1
        if len(rows) - p > 8:
            emit("      ... and %d more" % (len(rows) - p - 8))
emit("")
emit("TOTAL: %d/%d cases passed" % (total, len(CASES)))
emit("SUBMISSION RESULT: %s" % ("ACCEPTED (all cases)" if total == len(CASES)
                                else "REJECTED (%d failing)" % (len(CASES) - total)))

emit("")
emit("--- measurements (no interpretation) ---")
emit("C1 post-hoc explanation accuracy (mean over seeds):")
emit("  intents |  ov=0.00  ov=0.10  ov=0.25  ov=0.50  ov=0.75")
for ni in (1, 2, 3, 4, 6):
    row = "  %7d |" % ni
    for ov in (0.0, 0.1, 0.25, 0.5, 0.75):
        row += " %8.3f" % statistics.fmean(C1[(ni, ov, s)][1] for s in range(20))
    emit(row)
emit("C1 provenance accuracy: %.3f (constant by construction)"
     % statistics.fmean(v[0] for v in C1.values()))
emit("C2 carried fraction -- theory assignment: " +
     ", ".join("%s=%.2f" % (p, CARRIED_THEORY[p]) for p in ("purpose", "shape", "heft", "texture")))
emit("C2 carried fraction -- screen-only:       " +
     ", ".join("%s=%.2f" % (p, CARRIED_SCREEN[p]) for p in ("purpose", "shape", "heft", "texture")))
emit("C3 mean error absolute vs delta:")
for rs in (10, 100, 1000):
    emit("  range=%4d : " % rs + ", ".join(
        "gap=%d abs=%.3f delta=%.3f (%.1fx)" % (g, C3[(rs, g)][0], C3[(rs, g)][1],
                                                C3[(rs, g)][0] / max(C3[(rs, g)][1], 1e-9))
        for g in (1, 20, 100)))
emit("C4 answerable: model-vocab untrained=%d/%d, consequence-vocab untrained=%d/%d"
     % (C4["model_untrained"], len(MODEL_QUESTIONS),
        C4["conseq_untrained"], len(CONSEQUENCE_QUESTIONS)))
emit("C5 critical-item hit rate (rows=budget, cols=pre-poured items 0,2,5,10,20):")
for b in (1, 2, 4, 8, 16):
    emit("  budget=%2d : " % b + "  ".join("%.2f" % C5[(b, pp)] for pp in (0, 2, 5, 10, 20)))
emit("C6 separability -- specification interface=%.3f, purpose/reaction interface=%.3f"
     % (SEP_SPEC, SEP_PURP))
emit("total wall time %.1f s" % (time.time() - t0))

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "CHAN-SUBMISSION.txt"), "w",
             encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if total == len(CASES) else 1)
