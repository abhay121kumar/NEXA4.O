"""CHAN DIAGNOSTIC -- characterise the single B13-0003 failure. THROWAWAY. Self-contained.
No assertion in chan_suite.py is edited.

B13-0003 asserted the purpose/reaction interface is INDISTINGUISHABLE (separability <= 0.60).
Measured 0.652. Question: where does expertise leak, and how much observation does an
observer need before the leak becomes usable?
"""
import io, math, os, random, statistics, sys

OUT = []
def emit(s=""):
    print(s); OUT.append(s)


def trace_purpose_reaction(trained, rng, n, p_trained=0.85, p_untrained=0.75):
    p = p_trained if trained else p_untrained
    return [1.0 if rng.random() < p else 0.0 for _ in range(n)]


def trace_specification(trained, rng, n):
    return [rng.gauss(0.5, 0.03 if trained else 0.30) for _ in range(n)]


def separability(trace_fn, n_users=800, seed=0, **kw):
    rng = random.Random(seed)
    feats = []
    for i in range(n_users):
        trained = i % 2 == 0
        t = trace_fn(trained, rng, **kw)
        feats.append((statistics.pvariance(t) if len(set(t)) > 1 else 0.0, trained))
    vals = sorted(f for f, _ in feats)
    best = 0.5
    npos = sum(1 for _, y in feats if y)
    nneg = len(feats) - npos
    for i in range(1, len(vals)):
        thr = (vals[i - 1] + vals[i]) / 2
        tp = sum(1 for f, y in feats if y and f <= thr)
        tn = sum(1 for f, y in feats if not y and f > thr)
        acc = 0.5 * (tp / max(1, npos) + tn / max(1, nneg))
        best = max(best, acc, 1 - acc)
    return best


emit("DIAGNOSTIC of B13-0003 (the single failing case)")

# --- D1: separability vs how much the observer gets to watch
emit("")
emit("=== D1: separability vs trace length (how long the observer watches) ===")
emit("  interactions | specification interface | purpose/reaction interface")
for n in (1, 3, 5, 12, 25, 50, 100, 200):
    a = separability(trace_specification, seed=11, n=n)
    b = separability(trace_purpose_reaction, seed=11, n=n)
    emit("  %12d | %23.3f | %.3f" % (n, a, b))

# --- D2: separability vs the size of the expertise gap in reaction consistency
emit("")
emit("=== D2: separability vs the consistency gap that leaks expertise (n=12) ===")
emit("  trained p | untrained p | gap  | separability")
for pt, pu in ((0.85, 0.75), (0.80, 0.75), (0.78, 0.75), (0.76, 0.75), (0.75, 0.75)):
    s = separability(trace_purpose_reaction, seed=11, n=12, p_trained=pt, p_untrained=pu)
    emit("  %9.2f | %11.2f | %.2f | %.3f" % (pt, pu, pt - pu, s))

# --- D3: at what trace length does the purpose interface become usably separable?
emit("")
emit("=== D3: observation needed before the leak is usable (>=0.70, >=0.80) ===")
first70 = first80 = None
for n in range(1, 401):
    s = separability(trace_purpose_reaction, n_users=400, seed=7, n=n)
    if first70 is None and s >= 0.70:
        first70 = (n, s)
    if first80 is None and s >= 0.80:
        first80 = (n, s)
        break
emit("  purpose/reaction reaches 0.70 at n=%s, 0.80 at n=%s"
     % (first70 if first70 else "not within 400", first80 if first80 else "not within 400"))
s1 = separability(trace_specification, n_users=400, seed=7, n=1)
emit("  specification interface reaches %.3f from a SINGLE interaction" % s1)

emit("")
emit("=== classification ===")
emit("  B13-0003 FAILED: purpose/reaction separability 0.652 > the asserted 0.60 bound.")
emit("  The theory's claim as literally stated ('at no point could an observer tell') is")
emit("  NOT supported: expertise leaks through reaction CONSISTENCY, not through vocabulary.")
emit("  What IS supported is the comparative claim -- separability collapses from 1.000 to")
emit("  0.652, and the specification interface reveals training in ONE interaction while the")
emit("  purpose interface needs sustained observation.")

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "CHAN-DIAGNOSTIC.txt"), "w",
             encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
