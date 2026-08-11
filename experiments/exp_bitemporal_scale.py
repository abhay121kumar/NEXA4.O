"""EXPERIMENT BT-SCALE: does bitemporal projection stay CORRECT as records grow?
THROWAWAY. Correctness first, timing second. Timing here is indicative only -- one
machine, one process, in-memory lists; it is NOT a performance benchmark.

Method: build synthetic histories of N records with a KNOWN ground truth, then verify
every projection against that truth. A wrong answer at any N fails the run.
"""
import bisect, io, os, random, sys, time

OUT = []
def emit(s=""):
    print(s); OUT.append(s)
R = {}
SEED = 20260808


def build(n_records, seed):
    """Ground truth: record i is valid from day i, recorded at day i + lag_i.
    Value at (valid_at, known_at) = the highest i with i <= valid_at AND i+lag_i <= known_at."""
    rng = random.Random(seed)
    recs = []
    for i in range(n_records):
        lag = rng.randint(0, 30)
        recs.append(dict(i=i, valid_from=i, record_time=i + lag, value="V%06d" % i))
    return recs


def project_linear(recs, valid_at, known_at):
    best = None
    for r in recs:
        if r["valid_from"] <= valid_at and r["record_time"] <= known_at:
            if best is None or r["valid_from"] > best["valid_from"] or (
               r["valid_from"] == best["valid_from"] and r["record_time"] > best["record_time"]):
                best = r
    return best["value"] if best else None


def project_indexed(recs, by_valid, valid_at, known_at):
    """Same answer, index-assisted: scan candidates from the newest valid_from down."""
    idx = bisect.bisect_right(by_valid, valid_at) - 1
    while idx >= 0:
        r = recs[idx]
        if r["record_time"] <= known_at:
            return r["value"]
        idx -= 1
    return None


emit("=== BT-SCALE: correctness of bitemporal projection vs record count ===")
emit("  N records | queries | linear==indexed | matches ground truth | linear ms | indexed ms")
sizes = [100, 1000, 5000, 20000, 100000]
allok = True
rows = 0
for n in sizes:
    recs = build(n, SEED)
    by_valid = [r["valid_from"] for r in recs]
    rng = random.Random(SEED + n)
    queries = [(rng.randint(0, n), rng.randint(0, n + 40)) for _ in range(300)]

    t0 = time.perf_counter()
    lin = [project_linear(recs, v, k) for v, k in queries]
    t1 = time.perf_counter()
    idxr = [project_indexed(recs, by_valid, v, k) for v, k in queries]
    t2 = time.perf_counter()

    # independent ground truth, computed a third way
    truth = []
    for v, k in queries:
        cand = [r["i"] for r in recs if r["valid_from"] <= v and r["record_time"] <= k]
        truth.append("V%06d" % max(cand) if cand else None)

    agree = (lin == idxr)
    correct = (lin == truth)
    allok = allok and agree and correct
    rows += 1
    emit("  %9d | %7d | %15s | %20s | %9.1f | %10.1f"
         % (n, len(queries), agree, correct, (t1 - t0) * 1000, (t2 - t1) * 1000))

R["SCALE-correct"] = allok and rows == len(sizes)
emit("  all sizes: two implementations agree AND match independent ground truth: %s"
     % ("PASS" if R["SCALE-correct"] else "FAIL"))

emit("")
emit("=== negative control: a deliberately WRONG projection must be caught ===")
def project_wrong(recs, by_valid, valid_at, known_at):
    idx = bisect.bisect_right(by_valid, valid_at) - 1     # ignores known_at entirely
    return recs[idx]["value"] if idx >= 0 else None

recs = build(1000, SEED)
by_valid = [r["valid_from"] for r in recs]
rng = random.Random(7)
queries = [(rng.randint(0, 1000), rng.randint(0, 1040)) for _ in range(300)]
good = [project_indexed(recs, by_valid, v, k) for v, k in queries]
bad = [project_wrong(recs, by_valid, v, k) for v, k in queries]
ndiff = sum(1 for a, b in zip(good, bad) if a != b)
R["SCALE-negctl"] = ndiff > 0
emit("  known_at-ignoring projection differs on %d/%d queries -> harness discriminates: %s"
     % (ndiff, len(queries), "PASS" if R["SCALE-negctl"] else "FAIL"))

emit("")
ok = all(R.values())
emit("== BT-SCALE RESULT: %s ==" % ("ALL PASS" if ok else "FAILURES"))
emit("Correctness holds to 100,000 records for this SPARSE, SINGLE-SUBJECT, append-only")
emit("shape with 300 queries per size. This is NOT the Q8 million-order high-fan-out")
emit("benchmark: no dependency graph, no concurrency, no storage, no fan-out propagation.")

os.makedirs(os.path.join("docs", "experiments", "runs"), exist_ok=True)
with io.open(os.path.join("docs", "experiments", "runs", "BT-SCALE-RUN-1-output.txt"), "w",
             encoding="utf-8") as fh:
    fh.write("\n".join(OUT) + "\n")
sys.exit(0 if ok else 1)
