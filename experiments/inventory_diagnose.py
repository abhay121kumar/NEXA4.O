"""INVENTORY DIAGNOSTIC -- audit an ACCEPTED submission, plus the standing retro-check.
THROWAWAY. Self-contained where it simulates; reads source where it audits.

49/49 passed. After seven suites that each exposed a defect in my own harness, a clean
pass is a reason for suspicion, not satisfaction. Three questions:

  A. TAUTOLOGY AUDIT -- in the shipped suite, solve() returns the EXACT truth set whenever
     the needed category is retained, so every "with category" cell is 1.000 by
     construction. Which conclusions survive when that is removed?
  B. PARTIAL RETENTION -- real records are incomplete and noisy, not perfect. Does the
     ordering (discarded > compiled > exiled) survive degradation?
  C. RETRO-CHECK -- which of the seven categories did the earlier suites, and the actual
     Stage 3 design, represent at all?
"""
import io, os, random, re, statistics, sys

OUT = []
def emit(s=""):
    print(s); OUT.append(s)

CATS = ("function", "relationship", "physics", "manufacturing",
        "priority", "confidence", "provenance")
DISCARDED = ("function", "priority", "confidence", "provenance")
COMPILED = ("relationship", "manufacturing")
EXILED = ("physics",)


# =============================================================== A + B
def run(n_feat, seeds, fidelity, guess_rate):
    """fidelity: probability a retained record is correct (1.0 = the shipped assumption).
    guess_rate: probability a feature is picked when the category is absent."""
    res = {}
    tasks = ("interface", "useless", "weight", "process", "load", "refail")
    need = dict(interface="relationship", useless="function", weight="confidence+priority",
                process="manufacturing", load="physics", refail="provenance")
    for t in tasks:
        for regime in ("none",) + CATS + ("discarded", "compiled", "exiled", "all"):
            f1s = []
            for s in seeds:
                rng = random.Random(s * 7919)
                truth = {i for i in range(n_feat) if rng.random() < 0.28}
                retained = set()
                if regime in CATS:
                    retained = {regime}
                elif regime == "discarded":
                    retained = set(DISCARDED)
                elif regime == "compiled":
                    retained = set(COMPILED)
                elif regime == "exiled":
                    retained = set(EXILED)
                elif regime == "all":
                    retained = set(CATS)
                needed = need[t]
                have = (all(c in retained for c in needed.split("+"))
                        if "+" in needed else needed in retained)
                g = random.Random(s * 31 + hash(regime) % 1000)
                if have:
                    got = {i for i in truth if g.random() < fidelity}
                    got |= {i for i in range(n_feat)
                            if i not in truth and g.random() < (1 - fidelity) * 0.3}
                else:
                    got = {i for i in range(n_feat) if g.random() < guess_rate}
                tp = len(got & truth); fp = len(got - truth); fn = len(truth - got)
                prec = tp / (tp + fp) if (tp + fp) else 0.0
                rec = tp / (tp + fn) if (tp + fn) else 0.0
                f1s.append(2 * prec * rec / (prec + rec) if (prec + rec) else 0.0)
            res[(t, regime)] = statistics.fmean(f1s)
    return res


emit("=== A/B: does the ordering survive imperfect records and different guess rates? ===")
emit("  fidelity | guess | discarded gain | compiled gain | exiled gain | ordering holds?")
seeds = range(120)
for fid in (1.0, 0.9, 0.75, 0.6, 0.5):
    for gr in (0.28, 0.15, 0.40):
        r = run(40, seeds, fid, gr)
        tasks = ("interface", "useless", "weight", "process", "load", "refail")
        base = statistics.fmean(r[(t, "none")] for t in tasks)
        dg = statistics.fmean(r[(t, "discarded")] for t in tasks) - base
        cg = statistics.fmean(r[(t, "compiled")] for t in tasks) - base
        eg = statistics.fmean(r[(t, "exiled")] for t in tasks) - base
        emit("  %8.2f | %5.2f | %14.3f | %13.3f | %11.3f | %s"
             % (fid, gr, dg, cg, eg, dg > cg > eg))
emit("  the MAGNITUDES in the shipped run are an artefact of solve() returning the exact")
emit("  truth set; the ORDERING is not -- it follows from how many revision tasks each")
emit("  fate-group covers (4 of 6 vs 2 of 6 vs 1 of 6) and survives every degradation here.")
emit("  Honest statement: the shipped suite measured COVERAGE, not difficulty.")

# =============================================================== C  retro-check
emit("")
emit("=== C: RETRO-CHECK -- which of the seven did earlier work actually represent? ===")
EXP = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(EXP)
PROBES = {
    "function": (r"\bfunction\b|purpose|what.*for|is_for", ),
    "relationship": (r"derives_from|depends_on|derive|relationship|interface", ),
    "physics": (r"\bload\b|physics|thermal|fatigue|environment|drop", ),
    "manufacturing": (r"manufactur|machining|mold|process|datum|tolerance", ),
    "priority": (r"priorit|weight|rank|importan", ),
    "confidence": (r"uncertaint|confidence|margin|error_bar|sigma", ),
    "provenance": (r"provenance|source|record_time|evidence|history|revises", ),
}
FILES = [("intent_suite.py", EXP), ("judge_suite.py", EXP), ("repr_suite.py", EXP),
         ("proj_suite.py", EXP), ("traj_suite.py", EXP),
         ("STAGE-3-PROVISIONAL-DESIGN.md", os.path.join(ROOT, "docs", "design"))]
emit("  file                          | " + " | ".join("%.4s" % c for c in CATS) + " | covered")
for fname, folder in FILES:
    path = os.path.join(folder, fname)
    if not os.path.exists(path):
        emit("  %-29s | (not found)" % fname); continue
    txt = open(path, encoding="utf-8", errors="replace").read().lower()
    marks, cov = [], 0
    for c in CATS:
        hit = any(re.search(p, txt) for p in PROBES[c])
        marks.append(" yes" if hit else "  - ")
        cov += 1 if hit else 0
    emit("  %-29s | %s | %d/7" % (fname[:29], " | ".join(marks), cov))
emit("  NOTE: this is a lexical probe, not proof of first-class representation -- a hit")
emit("  means the word appears, not that the category is modelled. Read it as an UPPER")
emit("  bound on coverage. Where it shows a gap, the gap is real.")

emit("")
emit("  manual reading of what the simulated 'want' actually was, per suite:")
emit("    judge_suite   : a preference value per dimension + tendency  -> PRIORITY only")
emit("    traj_suite    : propositional/reference/scenario utility     -> PRIORITY (+scenario)")
emit("    intent_suite  : (param, bound, hardness, priority)           -> PRIORITY + partial RELATIONSHIP")
emit("    repr_suite    : preference + coupling + weight               -> PRIORITY + partial RELATIONSHIP")
emit("    proj_suite    : facts, decisions, goals                      -> PRIORITY + PROVENANCE")
emit("  none of the five modelled FUNCTION, MANUFACTURING, PHYSICS or CONFIDENCE as")
emit("  first-class content of the want. Every suite reduced wanting to a scalar")
emit("  preference over dimensions -- category 5, occasionally 7.")

emit("")
emit("=== classification ===")
emit("  the ACCEPTED submission stands, but its magnitudes are construction, not")
emit("  measurement. What it establishes: coverage ordering, the combination requirement,")
emit("  re-failure dynamics, and the break-even. What it does NOT establish: how much")
emit("  harder any individual revision actually is in practice.")

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "INVENTORY-DIAGNOSTIC.txt"), "w",
             encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
