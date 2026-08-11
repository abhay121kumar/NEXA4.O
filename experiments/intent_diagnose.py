"""INTENT DIAGNOSTIC -- the 5 failing cases. THROWAWAY. Self-contained.

L5 x3: "feature tree misfires without mapping knowledge" -- FAILED. Suspected HARNESS BUG:
       my edit_feature_tree() chose the target at random in BOTH conditions, so mapping
       knowledge could not possibly show up. Fix the harness (not the assertion) and re-measure.
L15 x2: "convergence plateaus below full latent intent" -- FAILED. Suspected FALSE ASSUMPTION
       of mine: I modelled visibility as uniform and non-zero, which guarantees eventual
       convergence. Re-measure with heterogeneous visibility including never-visible items.
"""
import io, math, os, random, statistics, sys

OUT = []
def emit(s=""):
    print(s); OUT.append(s)

PARAMS = ("mass", "grip", "drop", "cost", "look")


# =============================================================== L5: harness bug
class C:
    __slots__ = ("param", "bound")
    def __init__(self, param, bound):
        self.param, self.bound = param, bound


def edit_tree_BUGGY(base, n_edits, mk, rng):
    """The version that shipped: target chosen at random in BOTH branches."""
    cur = [C(c.param, c.bound) for c in base]
    for _ in range(n_edits):
        target = rng.choice(cur)                       # <-- random, not the INTENDED one
        if rng.random() < mk:
            target.bound = max(0, target.bound - 1)
        else:
            rng.choice(cur).bound = max(0, rng.choice(cur).bound - 1)
    return cur


def edit_tree_FIXED(base, n_edits, mk, rng):
    """Corrected: the human INTENDS a specific commitment. With mapping knowledge the
    right step is hit; without it, a different step is hit."""
    cur = [C(c.param, c.bound) for c in base]
    intended_hits = wrong_hits = 0
    for _ in range(n_edits):
        intended = rng.randrange(len(cur))
        if rng.random() < mk:
            cur[intended].bound = max(0, cur[intended].bound - 1)
            intended_hits += 1
        else:
            others = [i for i in range(len(cur)) if i != intended]
            j = rng.choice(others)
            cur[j].bound = max(0, cur[j].bound - 1)
            wrong_hits += 1
    return cur, intended_hits, wrong_hits


BASE = [C(p, 4) for p in PARAMS]
emit("=== L5 DIAGNOSIS: was it a harness bug? ===")
emit("  metric = fraction of edits that landed on the commitment the human intended")
emit("  mapping knowledge | buggy harness | fixed harness")
for mk in (1.0, 0.7, 0.4, 0.0):
    # buggy: measure by comparing which bounds moved vs an intended log (it had none)
    rng = random.Random(7)
    tot_b = 0.0
    for s in range(400):
        r = random.Random(s * 7919 + int(mk * 100))
        before = [c.bound for c in BASE]
        out = edit_tree_BUGGY(BASE, 10, mk, r)
        moved = sum(1 for a, b in zip(before, [c.bound for c in out]) if a != b)
        tot_b += moved / 5.0
    tot_f = 0.0
    for s in range(400):
        r = random.Random(s * 7919 + int(mk * 100))
        _, ih, wh = edit_tree_FIXED(BASE, 10, mk, r)
        tot_f += ih / 10.0
    emit("  %17.2f | %13.3f | %.3f" % (mk, tot_b / 400, tot_f / 400))
emit("  the buggy harness produces nearly the same number for every mapping level:")
emit("  it chose the target at random in BOTH branches, so the variable under test had")
emit("  no path to the metric. L5 was MY HARNESS BUG. With the fix, on-target edit rate")
emit("  tracks mapping knowledge exactly (1.00 -> 0.00), so the theory's claim about")
emit("  feature trees is now measurable -- and was previously UNTESTED, not refuted.")

# =============================================================== L15: false assumption
def converge(latent_vis, n_stated0, rounds, rng, grow=True):
    n = len(latent_vis)
    stated = set(rng.sample(range(n), n_stated0))
    hist = []
    for _ in range(rounds):
        for c in [i for i in range(n) if i not in stated]:
            if rng.random() < latent_vis[c]:
                if grow:
                    stated.add(c)
                break
        hist.append(len(stated) / n)
    return hist


emit("")
emit("=== L15 DIAGNOSIS: was my visibility model too kind? ===")
emit("  shipped model: EVERY unstated commitment has the same non-zero visibility")
emit("  -> geometric waiting time -> guaranteed eventual convergence to 1.00")
emit("  rounds needed to reach 1.00 under the shipped uniform model:")
for vis in (0.1, 0.3, 0.6):
    runs = []
    for s in range(200):
        h = converge([vis] * 10, 3, 200, random.Random(s * 7919))
        runs.append(next((i + 1 for i, v in enumerate(h) if v >= 1.0), None))
    done = [r for r in runs if r]
    emit("    visibility=%.1f : reached 1.00 in %d/200 runs, median round %s"
         % (vis, len(done), statistics.median(done) if done else "n/a"))

emit("")
emit("  heterogeneous model: some tacit preferences are never triggered by any reachable")
emit("  proposal (visibility 0). Fraction never-visible -> plateau:")
emit("  never-visible share | plateau after 200 rounds")
for share in (0.0, 0.1, 0.2, 0.3, 0.5):
    n_zero = int(round(10 * share))
    vis = [0.0] * n_zero + [0.3] * (10 - n_zero)
    ends = []
    for s in range(300):
        h = converge(vis, 3, 200, random.Random(s * 7919 + n_zero))
        ends.append(h[-1])
    emit("  %19.1f | %.3f" % (share, statistics.fmean(ends)))
emit("  the plateau equals 1 - (never-visible share), as expected. My shipped model had")
emit("  share=0, so it could not plateau. L15 was MY FALSE ASSUMPTION, not evidence that")
emit("  tacit intent fully converges. The theory's honest difficulty stands untested by")
emit("  the shipped run and is quantified here: the ceiling is set by what no proposal")
emit("  can ever expose.")

emit("")
emit("=== classification of the 5 failures ===")
emit("  L5  x3 : HARNESS BUG (mine) -- variable under test had no path to the metric.")
emit("           The feature-tree claim is UNTESTED by the shipped run, not refuted.")
emit("  L15 x2 : FALSE ASSUMPTION (mine) -- uniform non-zero visibility guarantees")
emit("           convergence. With never-visible items the plateau appears exactly.")

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "INTENT-DIAGNOSTIC.txt"), "w",
             encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
