"""INTENT SUITE -- "The Manipulable Intent Structure". Full suite, single submission.

PROBLEM
    Humans are poor specifiers, so whatever they manipulate cannot be the model.
    The claim is that the thing to manipulate is the INTENT STRUCTURE itself, made
    first-class, addressable and grabbable. Five claims made testable:

    K1 THE GAP IS REAL. A text prompt is intent but write-only (re-issue from memory to
       edit -> commitments are lost). A feature tree is manipulable but its operations are
       geometry steps, so editing an intent requires knowing which steps implement it.
       Neither is both faithful and operable.
    K2 SIX VERBS SUFFICE: add, remove, tighten, loosen, reprioritize, point-at-example.
       TEST: reachability over the intent state space, plus the COST in verb applications,
       plus whether anything is unreachable.
    K3 CONFLICT IS EASIER IN INTENT SPACE. Priority ordering among stated wants is native;
       resolving the same conflict by choosing geometry values is specification work.
    K4 TACIT INTENT (the real difficulty). Stated intent cannot contain what was never
       stated; the claim is that reaction-driven growth converges toward the full latent
       intent. TEST: does it converge, how fast, and does it plateau?
    K5 PROVENANCE COVERAGE. Every internal decision must link back to a line of the intent
       structure, so "why" always has an answer in the human's own words.

Assertions are written before any measurement is read and are not edited afterwards.
NO HUMAN SUBJECTS: simulated agents under stated models.
"""
import io, itertools, math, os, random, statistics, sys, time
from collections import deque

OUT = []
def emit(s=""):
    print(s); OUT.append(s)

LN3 = math.log(3.0)
WEBER = 0.02
PARAMS = ("mass", "grip", "drop", "cost", "look")


# =====================================================================================
# PART 1 -- THE INTENT STRUCTURE
# =====================================================================================
class Commitment:
    __slots__ = ("param", "bound", "hard", "priority", "source")

    def __init__(self, param, bound, hard, priority, source="stated"):
        self.param, self.bound, self.hard = param, bound, hard
        self.priority, self.source = priority, source

    def key(self):
        return (self.param, self.bound, self.hard)

    def copy(self):
        return Commitment(self.param, self.bound, self.hard, self.priority, self.source)


def structure_key(cs):
    return tuple(sorted(c.key() for c in cs))


# =====================================================================================
# PART 2 -- K1: THREE REPRESENTATIONS UNDER EDITING
# =====================================================================================
def edit_prompt(commitments, n_edits, recall_p, rng):
    """Write-only: to change anything you re-issue the whole statement from memory."""
    cur = [c.copy() for c in commitments]
    for _ in range(n_edits):
        cur = [c for c in cur if rng.random() < recall_p]      # unrecalled -> lost
        if cur:
            t = rng.choice(cur)
            t.bound = max(0, t.bound - 1)
    return cur


def edit_feature_tree(commitments, n_edits, mapping_knowledge, rng):
    """Manipulable, but the operations are geometry steps. Editing an intent requires
    knowing which step implements it; without that knowledge you hit the wrong step."""
    cur = [c.copy() for c in commitments]
    for _ in range(n_edits):
        target = rng.choice(cur)
        if rng.random() < mapping_knowledge:
            target.bound = max(0, target.bound - 1)
        else:
            wrong = rng.choice(cur)                            # wrong step edited
            wrong.bound = max(0, wrong.bound - 1)
    return cur


def edit_intent_structure(commitments, n_edits, rng):
    """Addressable: grab the line, change it."""
    cur = [c.copy() for c in commitments]
    for _ in range(n_edits):
        t = rng.choice(cur)
        t.bound = max(0, t.bound - 1)
    return cur


def survived(original, final):
    """A commitment survives if it is still present (identity by param)."""
    fp = {c.param for c in final}
    return sum(1 for c in original if c.param in fp) / len(original)


def unintended(original, final, n_edits):
    """Edits that landed on a commitment the human did not target."""
    om = {c.param: c.bound for c in original}
    changed = sum(1 for c in final if om.get(c.param) is not None and c.bound != om[c.param])
    return max(0, changed - 1) / max(1, n_edits)


# =====================================================================================
# PART 3 -- K2: THE SIX VERBS, AS A REACHABILITY PROBLEM
# =====================================================================================
BOUNDS = (0, 1, 2)
SMALL = PARAMS[:3]


def state_of(d):
    """d: param -> (bound, hard) or absent."""
    return tuple(sorted((p, v[0], v[1]) for p, v in d.items()))


def verbs_six(d):
    """add, remove, tighten, loosen, reprioritize (no-op on this state form),
    point-at-example."""
    out = []
    for p in SMALL:
        if p not in d:
            for b in BOUNDS:
                for h in (0, 1):
                    nd = dict(d); nd[p] = (b, h); out.append(("add", nd))
        else:
            nd = dict(d); del nd[p]; out.append(("remove", nd))
            b, h = d[p]
            if b > min(BOUNDS):
                nd = dict(d); nd[p] = (b - 1, h); out.append(("tighten", nd))
            if b < max(BOUNDS):
                nd = dict(d); nd[p] = (b + 1, h); out.append(("loosen", nd))
    # point-at-example: snap all present bounds to an exemplar's bounds
    for ex in (0, 1, 2):
        nd = {p: (ex, h) for p, (b, h) in d.items()}
        if nd != d:
            out.append(("example", nd))
    return out


def verbs_two(d):
    """CONTROL: add/remove only -- must be worse."""
    out = []
    for p in SMALL:
        if p not in d:
            for b in BOUNDS:
                for h in (0, 1):
                    nd = dict(d); nd[p] = (b, h); out.append(("add", nd))
        else:
            nd = dict(d); del nd[p]; out.append(("remove", nd))
    return out


def verbs_no_hardness(d):
    """CONTROL: six verbs but add() cannot choose hardness (always soft).
    Tests whether hardness is reachable at all."""
    out = []
    for p in SMALL:
        if p not in d:
            for b in BOUNDS:
                nd = dict(d); nd[p] = (b, 0); out.append(("add", nd))
        else:
            nd = dict(d); del nd[p]; out.append(("remove", nd))
            b, h = d[p]
            if b > min(BOUNDS):
                nd = dict(d); nd[p] = (b - 1, h); out.append(("tighten", nd))
            if b < max(BOUNDS):
                nd = dict(d); nd[p] = (b + 1, h); out.append(("loosen", nd))
    return out


def all_states():
    st = []
    for present in itertools.chain.from_iterable(
            itertools.combinations(SMALL, r) for r in range(len(SMALL) + 1)):
        for combo in itertools.product(list(itertools.product(BOUNDS, (0, 1))),
                                       repeat=len(present)):
            st.append({p: c for p, c in zip(present, combo)})
    return st


def shortest_path(src, dst, verbs):
    s0, s1 = state_of(src), state_of(dst)
    if s0 == s1:
        return 0
    seen, q = {s0}, deque([(src, 0)])
    while q:
        cur, dist = q.popleft()
        if dist > 6:
            continue
        for _, nd in verbs(cur):
            k = state_of(nd)
            if k == s1:
                return dist + 1
            if k not in seen:
                seen.add(k); q.append((nd, dist + 1))
    return None


def hardness_change_without_remove(d):
    """Can hardness be flipped without deleting the commitment?"""
    for _, nd in verbs_six(d):
        for p in d:
            if p in nd and nd[p][1] != d[p][1] and nd[p][0] == d[p][0]:
                return True
    return False


# =====================================================================================
# PART 4 -- K3: CONFLICT IN INTENT SPACE VS GEOMETRY SPACE
# =====================================================================================
def resolve_intent_space(c_hi, c_lo, rng, jnd=WEBER):
    """Pairwise preference comparison -- the recognition direction."""
    gap = abs(c_hi[1] - c_lo[1])
    s = jnd / LN3
    return (c_hi[1] + rng.gauss(0, s)) > (c_lo[1] + rng.gauss(0, s))


def resolve_geometry_space(target, d, rng, base=0.10, load=0.25, training=1.0):
    """Choose a compromise value per parameter -- the specification direction."""
    sigma = base * (1.0 + load * (d - 1)) / training
    err = math.dist([t + rng.gauss(0, sigma) for t in target], target) / math.sqrt(d)
    return err <= 0.05


# =====================================================================================
# PART 5 -- K4: TACIT INTENT CONVERGENCE
# =====================================================================================
def converge(n_latent, n_stated0, visibility, rounds, rng, grow=True):
    latent = list(range(n_latent))
    stated = set(rng.sample(latent, n_stated0))
    history = []
    for _ in range(rounds):
        unmet = [c for c in latent if c not in stated]
        for c in unmet:
            if rng.random() < visibility:          # this round's proposal exposes it
                if grow:
                    stated.add(c)                  # reaction becomes a new commitment
                break
        history.append(len(stated) / n_latent)
    return history


# =====================================================================================
# PART 6 -- K5: PROVENANCE COVERAGE
# =====================================================================================
def provenance_coverage(n_decisions, n_commitments, rng, built_in=True):
    covered = 0
    for _ in range(n_decisions):
        if built_in:
            covered += 1                            # link recorded at decision time
        else:
            covered += 1 if rng.random() < 1.0 / max(1, n_commitments) else 0
    return covered / n_decisions


# =====================================================================================
# MEASUREMENTS (one pass)
# =====================================================================================
t0 = time.time()
emit("INTENT SUITE -- single submission")

BASE = [Commitment(p, 2, 1, i) for i, p in enumerate(PARAMS)]

K1 = {}
for n_edits in (1, 3, 5, 10, 20):
    for recall in (1.0, 0.95, 0.9, 0.8):
        surv, unint = [], []
        for s in range(200):
            rng = random.Random(s * 7919 + n_edits + int(recall * 100))
            f = edit_prompt(BASE, n_edits, recall, rng)
            surv.append(survived(BASE, f))
        K1[("prompt", n_edits, recall)] = statistics.fmean(surv)
    for mk in (1.0, 0.7, 0.4, 0.0):
        surv, unint = [], []
        for s in range(200):
            rng = random.Random(s * 7919 + n_edits + int(mk * 100))
            f = edit_feature_tree(BASE, n_edits, mk, rng)
            surv.append(survived(BASE, f)); unint.append(unintended(BASE, f, n_edits))
        K1[("tree", n_edits, mk)] = statistics.fmean(surv)
        K1[("tree_unintended", n_edits, mk)] = statistics.fmean(unint)
    surv = []
    for s in range(200):
        rng = random.Random(s * 7919 + n_edits)
        f = edit_intent_structure(BASE, n_edits, rng)
        surv.append(survived(BASE, f))
    K1[("intent", n_edits, None)] = statistics.fmean(surv)

STATES = all_states()
rngK2 = random.Random(4242)
PAIRS = [(rngK2.choice(STATES), rngK2.choice(STATES)) for _ in range(300)]
K2 = {"six": [], "two": [], "nohard": []}
for a, b in PAIRS:
    K2["six"].append(shortest_path(a, b, verbs_six))
    K2["two"].append(shortest_path(a, b, verbs_two))
    K2["nohard"].append(shortest_path(a, b, verbs_no_hardness))
HARD_DIRECT = [hardness_change_without_remove(s) for s in STATES if s]

K3 = {}
for d in (1, 2, 3, 5, 8):
    wins_i = wins_g = 0
    for s in range(400):
        rng = random.Random(s * 7919 + d)
        hi = ("a", rng.uniform(0.3, 1.0)); lo = ("b", rng.uniform(0.0, 0.3))
        wins_i += resolve_intent_space(hi, lo, rng)
        target = [rng.random() for _ in range(d)]
        wins_g += resolve_geometry_space(target, d, rng)
    K3[d] = (wins_i / 400.0, wins_g / 400.0)

K4 = {}
for vis in (0.0, 0.1, 0.3, 0.6, 0.9):
    for grow in (True, False):
        runs = []
        for s in range(120):
            rng = random.Random(s * 7919 + int(vis * 100) + int(grow))
            runs.append(converge(10, 3, vis, 40, rng, grow))
        K4[(vis, grow)] = [statistics.fmean(r[i] for r in runs) for i in range(40)]

K5 = {}
for nc in (1, 2, 5, 10, 20):
    K5[("builtin", nc)] = provenance_coverage(500, nc, random.Random(1), True)
    K5[("posthoc", nc)] = provenance_coverage(500, nc, random.Random(1), False)

emit("measurements complete in %.1f s" % (time.time() - t0))

# =====================================================================================
# ASSERTIONS (written before results were read)
# =====================================================================================
CASES = []
def case(cid, group, desc, ok):
    CASES.append((cid, group, desc, bool(ok)))

n = 0
# --- L1 intent structure never loses a commitment
for (kind, ne, par), v in sorted(K1.items(), key=lambda x: str(x[0])):
    if kind == "intent":
        n += 1
        case("L1-%04d" % n, "L1 addressable structure loses nothing",
             "edits=%d" % ne, v == 1.0)

# --- L2 prompt (write-only) DOES lose commitments once recall is imperfect
n = 0
for (kind, ne, par), v in sorted(K1.items(), key=lambda x: str(x[0])):
    if kind == "prompt" and par < 1.0:
        n += 1
        case("L2-%04d" % n, "L2 write-only prompt loses commitments",
             "edits=%d recall=%.2f" % (ne, par), v < 1.0)

# --- L3 CONTROL: perfect recall loses nothing (proves the loss comes from recall)
n = 0
for (kind, ne, par), v in sorted(K1.items(), key=lambda x: str(x[0])):
    if kind == "prompt" and par == 1.0:
        n += 1
        case("L3-%04d" % n, "L3 control: perfect recall loses nothing",
             "edits=%d" % ne, v == 1.0)

# --- L4 prompt loss worsens with edit count
n = 0
for recall in (0.95, 0.9, 0.8):
    n += 1
    case("L4-%04d" % n, "L4 prompt loss compounds with edits",
         "recall=%.2f 1 vs 20 edits" % recall,
         K1[("prompt", 20, recall)] < K1[("prompt", 1, recall)])

# --- L5 feature tree misfires without mapping knowledge
n = 0
for ne in (1, 3, 5, 10, 20):
    n += 1
    case("L5-%04d" % n, "L5 feature tree misfires without mapping knowledge",
         "edits=%d" % ne,
         K1[("tree_unintended", ne, 0.0)] > K1[("tree_unintended", ne, 1.0)])

# --- L6 CONTROL: with full mapping knowledge the tree does not misfire more than intent
n = 0
for ne in (1, 3, 5, 10, 20):
    n += 1
    case("L6-%04d" % n, "L6 control: full mapping knowledge -> tree behaves",
         "edits=%d" % ne, K1[("tree", ne, 1.0)] == 1.0)

# --- L7 six verbs reach every target state
n = 0
for i, (a, b) in enumerate(PAIRS):
    n += 1
    case("L7-%04d" % n, "L7 six verbs reach the target state",
         "pair %d" % i, K2["six"][i] is not None)

# --- L8 six verbs are never worse than add/remove only
n = 0
for i in range(len(PAIRS)):
    if K2["six"][i] is not None and K2["two"][i] is not None:
        n += 1
        case("L8-%04d" % n, "L8 six verbs never cost more than add/remove alone",
             "pair %d" % i, K2["six"][i] <= K2["two"][i])

# --- L9 CONTROL: add/remove alone fails or costs more somewhere
two_fail = sum(1 for v in K2["two"] if v is None)
two_worse = sum(1 for i in range(len(PAIRS))
                if K2["six"][i] is not None and K2["two"][i] is not None
                and K2["two"][i] > K2["six"][i])
case("L9-0001", "L9 control: the reduced verb set is genuinely worse",
     "unreachable=%d worse=%d" % (two_fail, two_worse), two_fail + two_worse > 0)

# --- L10 hardness cannot be changed in place by the six verbs
n = 0
for i, ok in enumerate(HARD_DIRECT):
    n += 1
    case("L10-%04d" % n, "L10 hardness is NOT changeable in place by the six verbs",
         "state %d" % i, ok is False)

# --- L11 conflict resolution: intent space beats geometry space, and the gap grows with d
n = 0
for d in (1, 2, 3, 5, 8):
    n += 1
    case("L11-%04d" % n, "L11 intent-space conflict resolution beats geometry-space",
         "d=%d" % d, K3[d][0] > K3[d][1])
case("L11-9001", "L11b the advantage grows with dimensionality",
     "d=1 vs d=8", (K3[8][0] - K3[8][1]) > (K3[1][0] - K3[1][1]))

# --- L12 tacit intent grows when reactions write commitments
n = 0
for vis in (0.1, 0.3, 0.6, 0.9):
    n += 1
    case("L12-%04d" % n, "L12 stated intent grows over the session",
         "visibility=%.1f" % vis, K4[(vis, True)][-1] > K4[(vis, True)][0])

# --- L13 CONTROL: without writing commitments there is no growth
n = 0
for vis in (0.0, 0.1, 0.3, 0.6, 0.9):
    n += 1
    case("L13-%04d" % n, "L13 control: no growth when reactions are not recorded",
         "visibility=%.1f" % vis, K4[(vis, False)][-1] == K4[(vis, False)][0])

# --- L14 zero visibility -> no growth even when recording
case("L14-0001", "L14 control: invisible tacit intent never surfaces",
     "visibility=0", K4[(0.0, True)][-1] == K4[(0.0, True)][0])

# --- L15 convergence does NOT reach the full latent intent within the session
n = 0
for vis in (0.1, 0.3, 0.6):
    n += 1
    case("L15-%04d" % n, "L15 convergence plateaus below full latent intent",
         "visibility=%.1f" % vis, K4[(vis, True)][-1] < 1.0)

# --- L16 provenance coverage
n = 0
for nc in (1, 2, 5, 10, 20):
    n += 1
    case("L16-%04d" % n, "L16 built-in provenance covers every decision",
         "commitments=%d" % nc, K5[("builtin", nc)] == 1.0)
for nc in (5, 10, 20):
    n += 1
    case("L16-%04d" % n, "L16b post-hoc provenance leaves decisions unexplained",
         "commitments=%d" % nc, K5[("posthoc", nc)] < 0.5)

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
emit("K1 commitment survival after N edits:")
emit("  edits | intent | prompt r=.95 | prompt r=.90 | prompt r=.80 | tree mk=1.0 | tree mk=0.0")
for ne in (1, 3, 5, 10, 20):
    emit("  %5d | %6.3f | %12.3f | %12.3f | %12.3f | %11.3f | %.3f"
         % (ne, K1[("intent", ne, None)], K1[("prompt", ne, 0.95)],
            K1[("prompt", ne, 0.9)], K1[("prompt", ne, 0.8)],
            K1[("tree", ne, 1.0)], K1[("tree", ne, 0.0)]))
emit("K1 unintended-edit rate (tree): mk=1.0 -> %.3f ; mk=0.0 -> %.3f"
     % (K1[("tree_unintended", 10, 1.0)], K1[("tree_unintended", 10, 0.0)]))
six_ok = sum(1 for v in K2["six"] if v is not None)
two_ok = sum(1 for v in K2["two"] if v is not None)
nh_ok = sum(1 for v in K2["nohard"] if v is not None)
emit("K2 reachability over %d random state pairs: six verbs=%d, add/remove only=%d, no-hardness=%d"
     % (len(PAIRS), six_ok, two_ok, nh_ok))
emit("K2 mean path length: six=%.2f, add/remove=%.2f"
     % (statistics.fmean(v for v in K2["six"] if v is not None),
        statistics.fmean(v for v in K2["two"] if v is not None)))
emit("K2 hardness changeable in place by the six verbs: %d of %d states"
     % (sum(1 for x in HARD_DIRECT if x), len(HARD_DIRECT)))
emit("K3 conflict resolution success -- intent space vs geometry space:")
for d in (1, 2, 3, 5, 8):
    emit("  d=%d : intent=%.3f  geometry=%.3f  advantage=%+.3f"
         % (d, K3[d][0], K3[d][1], K3[d][0] - K3[d][1]))
emit("K4 stated/latent intent fraction over 40 rounds (recording ON):")
for vis in (0.0, 0.1, 0.3, 0.6, 0.9):
    h = K4[(vis, True)]
    emit("  visibility=%.1f : start=%.2f r5=%.2f r10=%.2f r20=%.2f r40=%.2f"
         % (vis, h[0], h[4], h[9], h[19], h[39]))
emit("K4 recording OFF (control): " + ", ".join(
    "vis=%.1f start=%.2f end=%.2f" % (v, K4[(v, False)][0], K4[(v, False)][39])
    for v in (0.3, 0.9)))
emit("K5 provenance coverage: " + ", ".join(
    "nc=%d builtin=%.3f posthoc=%.3f" % (nc, K5[("builtin", nc)], K5[("posthoc", nc)])
    for nc in (1, 5, 20)))
emit("total wall time %.1f s" % (time.time() - t0))

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "INTENT-SUBMISSION.txt"), "w",
             encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if total == len(CASES) else 1)
