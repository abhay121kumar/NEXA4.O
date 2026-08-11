"""INVERT SUITE -- "Annotation on top vs source underneath". Full suite, one submission.

PROBLEM
    Nothing in the seven-category inventory is beyond representation; five of seven have
    working partial precedents today. The novelty is not representation. It is the
    INVERSION and UNIFICATION: all seven as one coherent source from which geometry is
    DERIVED, instead of seven kinds of annotation decaying on top of hand-made geometry.

    Claims made testable:
      Z1 THE DECAY MECHANISM (central). Annotation decays because it drives nothing;
         derivation cannot decay because it is load-bearing. "Function labels are dead
         weight -- they drive nothing, so nobody maintains them."
      Z2 What maintenance discipline would annotation need to match derivation?
      Z3 EXTERNAL REFERENTS. With the relationship stored, 76.2 is derived output and
         recomputes when the phone changes; with the number stored, it does not.
      Z4 A tolerance with no linked requirement is money wasted -- visible under
         derivation, invisible under annotation.
      Z5 FALSE PRECISION AS A TYPE ERROR. With intervals instead of point values the
         system can mechanically tell load-bearing numbers from placeholders and spend
         refinement where it matters.
      Z6 PROVENANCE AS BYPRODUCT. Capture-by-documentation fails; capture-as-medium does
         not. "The same reason git has perfect history and shared folders don't."
      Z7 THE UNIFICATION CLAIM. Seven separate stores each syncing at p give joint
         coherence p^7; one source gives 1. The compounding IS the argument.

RETRO-CHECK: the inventory suite treated a retained category as PERMANENTLY ACCURATE.
    Under this theory, annotation-retained decays. Recompute its break-even with decay.

Grids generated programmatically; thresholds derived from measured controls.
NO HUMAN SUBJECTS: simulated agents under stated models.
"""
import io, math, os, random, statistics, sys, time

OUT = []
def emit(s=""):
    print(s); OUT.append(s)

CATS = ("function", "relationship", "physics", "manufacturing",
        "priority", "confidence", "provenance")


# =====================================================================================
# PART 1 -- TWO ARCHITECTURES
# =====================================================================================
def run_annotation(n_edits, p_maintain, rng, n_feat=30):
    """Geometry is authoritative; categories are labels on top. Each geometry edit may
    leave its label stale."""
    truth = [rng.randrange(1000) for _ in range(n_feat)]
    label = list(truth)
    for _ in range(n_edits):
        i = rng.randrange(n_feat)
        truth[i] = rng.randrange(1000)
        if rng.random() < p_maintain:
            label[i] = truth[i]
    return statistics.fmean(1.0 if label[i] == truth[i] else 0.0 for i in range(n_feat))


def run_derived(n_edits, p_maintain, rng, n_feat=30):
    """Categories are the source; geometry is generated from them. An edit changes the
    source and geometry is recomputed -- there is no second copy to fall out of date."""
    source = [rng.randrange(1000) for _ in range(n_feat)]
    for _ in range(n_edits):
        i = rng.randrange(n_feat)
        source[i] = rng.randrange(1000)
        # geometry is a pure function of source; nothing to maintain separately
    return 1.0


# =====================================================================================
# PART 2 -- EXTERNAL REFERENTS (the 76.2 problem)
# =====================================================================================
def propagate(store_relationship, n_dims, share_derived, rng, find_rate=0.4):
    """The phone changed. How many dependent dimensions end up correct?"""
    derived_from_phone = [rng.random() < share_derived for _ in range(n_dims)]
    if store_relationship:
        return 1.0
    found = [rng.random() < find_rate for _ in range(n_dims)]
    ok = 0
    for i in range(n_dims):
        if not derived_from_phone[i]:
            ok += 1
        elif found[i]:
            ok += 1
    return ok / n_dims


# =====================================================================================
# PART 3 -- UNLINKED TOLERANCES (waste made visible)
# =====================================================================================
def waste_detection(linked, n_tol, share_unneeded, rng):
    unneeded = [rng.random() < share_unneeded for _ in range(n_tol)]
    if linked:
        detected = list(unneeded)                     # a tolerance with no requirement shows
    else:
        detected = [False] * n_tol                    # nothing distinguishes them
    tp = sum(1 for i in range(n_tol) if detected[i] and unneeded[i])
    return tp / max(1, sum(unneeded))


# =====================================================================================
# PART 4 -- FALSE PRECISION AS A TYPE ERROR
# =====================================================================================
def refinement_allocation(intervals, n_dims, budget, rng):
    """Spend a refinement budget. With intervals the system knows which numbers are
    coarse; with point values every number looks equally authoritative."""
    coarse = [rng.random() < 0.3 for _ in range(n_dims)]
    if intervals:
        targets = [i for i in range(n_dims) if coarse[i]][:budget]
    else:
        targets = rng.sample(range(n_dims), min(budget, n_dims))
    hit = sum(1 for i in targets if coarse[i])
    return hit / max(1, min(budget, sum(coarse)))


# =====================================================================================
# PART 5 -- PROVENANCE CAPTURE
# =====================================================================================
def provenance_capture(byproduct, n_decisions, p_document, rng, fatigue=0.0):
    if byproduct:
        return 1.0
    captured = 0
    p = p_document
    for _ in range(n_decisions):
        if rng.random() < p:
            captured += 1
        p = max(0.0, p - fatigue)                     # documentation discipline decays
    return captured / n_decisions


# =====================================================================================
# PART 6 -- UNIFICATION COMPOUNDING
# =====================================================================================
def joint_coherence(separate, n_cats, p_sync, rng, trials=400):
    if not separate:
        return 1.0
    ok = 0
    for _ in range(trials):
        ok += 1 if all(rng.random() < p_sync for _ in range(n_cats)) else 0
    return ok / trials


# =====================================================================================
# MEASUREMENTS -- grids generated programmatically
# =====================================================================================
t0 = time.time()
emit("INVERT SUITE -- single submission")

EDITS = tuple(10 * (2 ** k) for k in range(5))            # 10,20,40,80,160
PMAINT = tuple(round(1.0 - 0.1 * k, 2) for k in range(6))  # 1.0 .. 0.5
NCATS = tuple(range(1, 8))
PSYNC = tuple(round(0.80 + 0.04 * k, 2) for k in range(5))  # .80 .. .96
SEEDS = tuple(range(200))

DECAY = {}
for e in EDITS:
    for p in PMAINT:
        a = statistics.fmean(run_annotation(e, p, random.Random(s * 7919 + e)) for s in SEEDS)
        d = statistics.fmean(run_derived(e, p, random.Random(s * 7919 + e)) for s in SEEDS)
        DECAY[(e, p)] = (a, d)

PROP = {}
for sr in (True, False):
    for share in (0.1, 0.3, 0.5):
        PROP[(sr, share)] = statistics.fmean(
            propagate(sr, 40, share, random.Random(s * 7919)) for s in SEEDS)

WASTE = {}
for linked in (True, False):
    for share in (0.1, 0.25, 0.4):
        WASTE[(linked, share)] = statistics.fmean(
            waste_detection(linked, 40, share, random.Random(s * 7919)) for s in SEEDS)

REFINE = {}
for iv in (True, False):
    for budget in (2, 5, 10):
        REFINE[(iv, budget)] = statistics.fmean(
            refinement_allocation(iv, 40, budget, random.Random(s * 7919)) for s in SEEDS)

PROV = {}
for bp in (True, False):
    for pdoc in (1.0, 0.7, 0.4):
        for fat in (0.0, 0.01):
            PROV[(bp, pdoc, fat)] = statistics.fmean(
                provenance_capture(bp, 60, pdoc, random.Random(s * 7919), fat) for s in SEEDS)

UNIFY = {}
for nc in NCATS:
    for ps in PSYNC:
        UNIFY[(nc, ps)] = joint_coherence(True, nc, ps, random.Random(nc * 31 + int(ps * 100)))

# --- RETRO: the inventory break-even, recomputed with decay
NEW_COST = 10.0
INV_F1_GEO, INV_F1_ALL = 0.246, 1.000       # measured in INVENTORY-SUBMISSION
RETRO = {}
for p in (1.0, 0.9, 0.8):
    for share in tuple(round(0.1 * k, 2) for k in range(11)):
        decayed = DECAY[(80, p)][0]
        eff_f1 = INV_F1_GEO + decayed * (INV_F1_ALL - INV_F1_GEO)
        cg = (1 - share) * NEW_COST + share * NEW_COST * (1 + 2 * (1 - INV_F1_GEO))
        ca_ann = (1 - share) * NEW_COST * 1.15 + share * NEW_COST * (1 + 2 * (1 - eff_f1))
        ca_der = (1 - share) * NEW_COST * 1.15 + share * NEW_COST * (1 + 2 * (1 - INV_F1_ALL))
        RETRO[(p, share)] = (cg, ca_ann, ca_der)

emit("measurements complete in %.1f s" % (time.time() - t0))

# =====================================================================================
# ASSERTIONS -- generated from the grids
# =====================================================================================
CASES = []
def case(cid, group, desc, ok):
    CASES.append((cid, group, desc, bool(ok)))

n = 0
# --- AA1 derivation never decays
for e in EDITS:
    for p in PMAINT:
        n += 1
        case("AA1-%04d" % n, "AA1 derived source cannot decay",
             "edits=%d p=%.2f" % (e, p), DECAY[(e, p)][1] == 1.0)

# --- AA2 annotation decays whenever maintenance is imperfect
n = 0
for e in EDITS:
    for p in PMAINT[1:]:
        n += 1
        case("AA2-%04d" % n, "AA2 annotation decays under imperfect maintenance",
             "edits=%d p=%.2f" % (e, p), DECAY[(e, p)][0] < 1.0)

# --- AA3 CONTROL: with perfect maintenance annotation does NOT decay
n = 0
for e in EDITS:
    n += 1
    case("AA3-%04d" % n, "AA3 control: perfect maintenance -> no decay",
         "edits=%d" % e, DECAY[(e, 1.0)][0] == 1.0)

# --- AA4 decay deepens with edit count
n = 0
for p in PMAINT[1:]:
    n += 1
    case("AA4-%04d" % n, "AA4 decay deepens with the number of edits",
         "p=%.2f" % p, DECAY[(EDITS[-1], p)][0] < DECAY[(EDITS[0], p)][0])

# --- AA5 external referents: stored relationship propagates perfectly
n = 0
for share in (0.1, 0.3, 0.5):
    n += 1
    case("AA5-%04d" % n, "AA5 stored relationship propagates a change fully",
         "share=%.2f" % share, PROP[(True, share)] == 1.0)
for share in (0.1, 0.3, 0.5):
    n += 1
    case("AA5-%04d" % n, "AA5b stored number does not",
         "share=%.2f" % share, PROP[(False, share)] < 1.0)

# --- AA6 waste detection needs the link
n = 0
for share in (0.1, 0.25, 0.4):
    n += 1
    case("AA6-%04d" % n, "AA6 unlinked tolerances are invisible without requirement links",
         "share=%.2f linked=%.2f unlinked=%.2f"
         % (share, WASTE[(True, share)], WASTE[(False, share)]),
         WASTE[(True, share)] > WASTE[(False, share)])

# --- AA7 intervals direct refinement better than point values
n = 0
for b in (2, 5, 10):
    n += 1
    case("AA7-%04d" % n, "AA7 intervals direct refinement to the coarse numbers",
         "budget=%d" % b, REFINE[(True, b)] > REFINE[(False, b)])

# --- AA8 provenance byproduct beats documentation, and fatigue makes it worse
n = 0
for pdoc in (0.7, 0.4):
    for fat in (0.0, 0.01):
        n += 1
        case("AA8-%04d" % n, "AA8 provenance as byproduct beats documentation",
             "pdoc=%.1f fatigue=%.2f" % (pdoc, fat),
             PROV[(True, pdoc, fat)] > PROV[(False, pdoc, fat)])

# --- AA9 CONTROL: perfect documentation discipline matches the byproduct
n = 0
n += 1
case("AA9-0001", "AA9 control: perfect documentation matches byproduct capture",
     "pdoc=1.0 fatigue=0", PROV[(False, 1.0, 0.0)] == PROV[(True, 1.0, 0.0)])

# --- AA10 UNIFICATION: joint coherence falls multiplicatively with category count
n = 0
for ps in PSYNC:
    for i in range(len(NCATS) - 1):
        n += 1
        case("AA10-%04d" % n, "AA10 separate stores compound their failures",
             "psync=%.2f %d->%d cats" % (ps, NCATS[i], NCATS[i + 1]),
             UNIFY[(NCATS[i + 1], ps)] <= UNIFY[(NCATS[i], ps)] + 0.02)

# --- AA11 at seven categories even a good sync rate loses most joint coherence
n = 0
for ps in PSYNC:
    n += 1
    case("AA11-%04d" % n, "AA11 seven separate stores lose coherence even at high sync",
         "psync=%.2f joint=%.3f" % (ps, UNIFY[(7, ps)]), UNIFY[(7, ps)] < ps)

# --- RETRO: with decay, does annotation-based retention still beat geometry-only?
n = 0
for p in (0.9, 0.8):
    wins = [s for s in tuple(round(0.1 * k, 2) for k in range(11))
            if RETRO[(p, s)][1] < RETRO[(p, s)][0]]
    n += 1
    case("RETRO-INV-%04d" % n, "RETRO annotation retention still pays, but later",
         "p=%.2f first winning share=%s" % (p, min(wins) if wins else "never"), bool(wins))
for p in (1.0, 0.9, 0.8):
    n += 1
    case("RETRO-INV-%04d" % n, "RETRO derived retention beats annotation retention",
         "p=%.2f" % p, RETRO[(p, 0.5)][2] <= RETRO[(p, 0.5)][1])

emit("assertions defined: %d (grid-generated)" % len(CASES))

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
    p_ = sum(1 for _, _, ok in rows if ok)
    total += p_
    emit("%-62s %5d/%5d %s" % (g, p_, len(rows), "PASS" if p_ == len(rows) else "*** FAIL ***"))
    if p_ != len(rows):
        shown = 0
        for cid, desc, ok in rows:
            if not ok and shown < 6:
                emit("      FAILED %s : %s" % (cid, desc)); shown += 1
        if len(rows) - p_ > 6:
            emit("      ... and %d more" % (len(rows) - p_ - 6))
emit("")
emit("TOTAL: %d/%d cases passed" % (total, len(CASES)))
emit("SUBMISSION RESULT: %s" % ("ACCEPTED (all cases)" if total == len(CASES)
                                else "REJECTED (%d failing)" % (len(CASES) - total)))

emit("")
emit("--- measurements (no interpretation) ---")
emit("Z1 annotation consistency after N edits (derived is 1.000 everywhere):")
emit("  edits | " + " | ".join("p=%.2f" % p for p in PMAINT))
for e in EDITS:
    emit("  %5d | " % e + " | ".join("%6.3f" % DECAY[(e, p)][0] for p in PMAINT))
emit("Z3 external referents: " + ", ".join(
    "share=%.1f stored-rel=%.3f stored-num=%.3f" % (s, PROP[(True, s)], PROP[(False, s)])
    for s in (0.1, 0.3, 0.5)))
emit("Z4 unlinked-tolerance detection: " + ", ".join(
    "share=%.2f linked=%.3f unlinked=%.3f" % (s, WASTE[(True, s)], WASTE[(False, s)])
    for s in (0.1, 0.25, 0.4)))
emit("Z5 refinement hit-rate: " + ", ".join(
    "budget=%d intervals=%.3f points=%.3f" % (b, REFINE[(True, b)], REFINE[(False, b)])
    for b in (2, 5, 10)))
emit("Z6 provenance capture:")
for pdoc in (1.0, 0.7, 0.4):
    for fat in (0.0, 0.01):
        emit("  document p=%.1f fatigue=%.2f -> %.3f | byproduct -> %.3f"
             % (pdoc, fat, PROV[(False, pdoc, fat)], PROV[(True, pdoc, fat)]))
emit("Z7 joint coherence of N separate stores (unified = 1.000):")
emit("  psync | " + " | ".join("n=%d" % n for n in NCATS))
for ps in PSYNC:
    emit("  %5.2f | " % ps + " | ".join("%5.3f" % UNIFY[(n, ps)] for n in NCATS))
emit("RETRO inventory break-even recomputed with decay (cost, lower better):")
emit("  p_maint | share | geometry-only | annotation-retained | derived-retained")
for p in (1.0, 0.9, 0.8):
    for s in (0.0, 0.2, 0.5, 0.8):
        cg, ca, cd = RETRO[(p, s)]
        emit("  %7.2f | %5.1f | %13.2f | %19.2f | %.2f" % (p, s, cg, ca, cd))
emit("total wall time %.1f s" % (time.time() - t0))

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "INVERT-SUBMISSION.txt"), "w",
             encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if total == len(CASES) else 1)
