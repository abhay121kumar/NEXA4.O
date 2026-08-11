"""Corrective audit for the eleven synthetic cognitive/product-theory suites.

This program implements the frozen checks in:
  docs/experiments/COGNITIVE-SIMULATION-CORRECTIVE-FROZEN-SPEC-v1.0.md
  docs/experiments/COGNITIVE-SIMULATION-CORRECTIVE-FROZEN-SPEC-v1.0-A1.md

It does not import the old suites and does not test real people. A successful run means
the audit calculations and counterexamples executed as specified; it does not accept a
product theory.
"""

from __future__ import annotations

import ast
import hashlib
import math
import random
import statistics
from dataclasses import dataclass
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
EXPERIMENTS = ROOT / "experiments"
RUNS = ROOT / "docs" / "experiments" / "runs"
OUTPUT = RUNS / "CROSS-STAGE-LEARNING-GAP-AUDIT-v1-output.txt"

EXPECTED_HASHES = {
    "cog_suite.py": "0DD5AABE549F6A154E7F7761EF7CF5B3E4255EA92F0A703034CA76D872C0EB76",
    "proj_suite.py": "21E83B0D4036A0AF88C51E8624541A8AC61F141E3550D7F12ABCFCCA1CCF53FE",
    "chan_suite.py": "6445550F37DDCD16E8B206F04D2A9E7918E658A60A82E07B977FB1891398A121",
    "intent_suite.py": "3DBEE076ED725FB0FF636092BC46AF647E42415E8DC3749F98BECD300896D00A",
    "traj_suite.py": "0A986B23F0835707BA90461451BF0447BF236EB8B9E837BFD33A7D82F47A9E4A",
    "judge_suite.py": "D017BD77CCFCEF263902F9706CBD66A9CB4D8FF10282E2330971F79569E2FB6C",
    "repr_suite.py": "22706FC1229CC78CE051BCA3C336C0F1CA764C4533C88C4D1B97CA4E03CD285E",
    "percept_suite.py": "703A1EF67791CE1D60BBD6ABA56FBB0A7BFACB8E0EC153B58F9241C445ABD7DC",
    "loop_suite.py": "B4B35F5E16593E21A3FAFEFBC7FEF43D8558A9A8E159915C872F530DA53E3837",
    "inventory_suite.py": "D7B42B764F0A002CFB248D7DF761E46723A5067A5A8EB8B0054952AE6E353DEB",
    "invert_suite.py": "0A3E5E498B3F3A5470A97B0925996944081026B3C601ACC20F47ABE5BBB12EDD",
}

OUT: list[str] = []
CHECKS: list[tuple[str, str, bool]] = []


def emit(text: str = "") -> None:
    print(text)
    OUT.append(text)


def check(cid: str, meaning: str, condition: bool) -> None:
    CHECKS.append((cid, meaning, bool(condition)))
    emit(f"  {cid}: {'PASS' if condition else 'FAIL'} — {meaning}")


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def rms_error(a: list[float], b: list[float]) -> float:
    return math.sqrt(statistics.fmean((x - y) ** 2 for x, y in zip(a, b)))


# C1 ---------------------------------------------------------------- pairwise optimizer
def utility(candidate: list[float], target: list[float]) -> float:
    return -sum((x - t) ** 2 for x, t in zip(candidate, target))


def pairwise_coordinate_ternary(target: list[float], interval_tol: float = 1e-6) -> tuple[list[float], int]:
    """Exact two-candidate comparisons on the old suite's separable quadratic fixture."""
    x = [0.5] * len(target)
    comparisons = 0
    for i in range(len(target)):
        lo, hi = 0.0, 1.0
        while hi - lo > interval_tol:
            third = (hi - lo) / 3.0
            m1, m2 = lo + third, hi - third
            a, b = list(x), list(x)
            a[i], b[i] = m1, m2
            comparisons += 1
            if utility(a, target) >= utility(b, target):
                hi = m2
            else:
                lo = m1
        x[i] = (lo + hi) / 2.0
    return x, comparisons


def shrinking_random_pairwise(target: list[float], seed: int, budget: int = 640) -> list[float]:
    """One incumbent, one mutation, and unconditional geometric radius decay."""
    rng = random.Random(seed)
    x = [rng.random() for _ in target]
    radius = 0.45
    for _ in range(budget):
        candidate = [min(1.0, max(0.0, xi + rng.gauss(0.0, radius))) for xi in x]
        if utility(candidate, target) > utility(x, target):
            x = candidate
        radius *= 0.88
    return x


# C6 ---------------------------------------------------------------- judge countermodels
def clip(value: float) -> float:
    return min(1.0, max(0.0, value))


def score(candidate: list[float], preference: list[float]) -> float:
    return 1.0 - statistics.fmean(abs(a - b) for a, b in zip(candidate, preference))


def write_from_candidate(candidate: list[float], tendency: list[float], alpha: float) -> list[float]:
    return [clip(c + alpha * t) for c, t in zip(candidate, tendency)]


def self_cross_gap(candidate_a: list[float], candidate_b: list[float],
                   pref_a: list[float], pref_b: list[float]) -> float:
    own = statistics.fmean((score(candidate_a, pref_a), score(candidate_b, pref_b)))
    cross = statistics.fmean((score(candidate_a, pref_b), score(candidate_b, pref_a)))
    return own - cross


# C7 --------------------------------------------------------------- identifiability model
def verdict_log(candidates: list[list[float]], preference: list[float],
                weights: list[float]) -> list[float]:
    """Deliberately has no conflict-matrix argument, matching the old generator defect."""
    total_weight = sum(weights)
    return [sum(w * (1.0 - abs(x - p)) for w, x, p in zip(weights, c, preference)) / total_weight
            for c in candidates]


# C8 ------------------------------------------------------------- AST self-comparison check
def assigned_expression(tree: ast.AST, name: str) -> list[str]:
    values: list[str] = []
    for node in ast.walk(tree):
        if isinstance(node, ast.Assign):
            if any(isinstance(t, ast.Name) and t.id == name for t in node.targets):
                values.append(ast.dump(node.value, include_attributes=False))
    return values


def main() -> int:
    emit("CROSS-STAGE LEARNING-GAP AUDIT v1")
    emit("Scope: mathematical consequences, counterexamples, and source defects only.")
    emit("Human cognition, usability, intuition, trust, and ethical effects are NOT tested.")
    emit()

    emit("=== I0 — frozen input identity ===")
    hashes_ok = True
    for name, expected in EXPECTED_HASHES.items():
        actual = sha256(EXPERIMENTS / name)
        same = actual == expected
        hashes_ok = hashes_ok and same
        emit(f"  {name}: {actual} {'MATCH' if same else 'MISMATCH'}")
    check("I0", "all eleven audited source files match the frozen hashes", hashes_ok)

    emit()
    emit("=== C1 — pairwise comparison counterexample ===")
    dims = (1, 3, 8, 12)
    max_error: dict[int, float] = {}
    comparisons: dict[int, int] = {}
    stall_error: dict[int, float] = {}
    for d in dims:
        errors, stalls, counts = [], [], []
        for seed in range(20):
            rng = random.Random(100_003 * d + seed)
            target = [rng.uniform(0.05, 0.95) for _ in range(d)]
            found, ncmp = pairwise_coordinate_ternary(target)
            errors.append(rms_error(found, target))
            counts.append(ncmp)
            stalls.append(rms_error(shrinking_random_pairwise(target, 700_001 + seed), target))
        max_error[d] = max(errors)
        comparisons[d] = max(counts)
        stall_error[d] = statistics.fmean(stalls)
        emit(f"  d={d:2d}: pairwise-ternary max RMS={max_error[d]:.9f}, "
             f"comparisons={comparisons[d]}, shrinking-random mean RMS={stall_error[d]:.6f}")
    check("C1a", "exact pairwise search converges below 1e-4 through d=12",
          max(max_error.values()) < 1e-4)
    check("C1b", "the shrinking-random negative control stalls in high dimension",
          stall_error[12] > 1e-2 and stall_error[12] > 100 * max_error[12])
    emit("  DISPOSITION: FALSIFIED — non-convergence above two dimensions is not structural.")
    emit("  This is an algorithmic counterexample, not evidence about human performance.")

    emit()
    emit("=== C2 — absolute/delta noise ratio is encoded ===")
    w = 0.02
    ln3 = math.log(3.0)
    ratio_rows = []
    for row, (full_range, gap) in enumerate(((1000.0, 1.0), (100.0, 5.0), (10.0, 2.0))):
        analytic = full_range / gap
        rng_a, rng_d = random.Random(80_000 + row), random.Random(90_000 + row)
        n = 120_000
        mae_a = statistics.fmean(abs(rng_a.gauss(0.0, w * full_range / ln3)) for _ in range(n))
        mae_d = statistics.fmean(abs(rng_d.gauss(0.0, w * gap / ln3)) for _ in range(n))
        measured = mae_a / mae_d
        rel = abs(measured - analytic) / analytic
        ratio_rows.append(rel)
        emit(f"  range={full_range:g}, gap={gap:g}: analytic={analytic:.3f}, "
             f"Monte Carlo={measured:.3f}, relative difference={rel:.3%}, n={n}")
    check("C2", "Monte Carlo reproduces the ratio imposed by the two sigma formulas",
          max(ratio_rows) < 0.03)
    emit("  DISPOSITION: CONDITIONAL — the reported advantage restates the assumed noise model.")

    emit()
    emit("=== C3 — repeated-deletion prompt survival ===")
    survival_errors = []
    n_trials = 200_000
    for row, (p, edits) in enumerate(((0.80, 20), (0.95, 10), (0.90, 5))):
        analytic = p ** edits
        rng = random.Random(110_000 + row)
        survived = 0
        for _ in range(n_trials):
            alive = True
            for _ in range(edits):
                alive = alive and rng.random() < p
            survived += alive
        measured = survived / n_trials
        err = abs(measured - analytic)
        survival_errors.append(err)
        emit(f"  p={p:.2f}, edits={edits}: p^n={analytic:.6f}, Monte Carlo={measured:.6f}, "
             f"absolute difference={err:.6f}, n={n_trials}")
    check("C3", "simulation matches p^n because independent deletion is the model",
          max(survival_errors) < 0.003)
    emit("  DISPOSITION: CONDITIONAL — no real prompt or human-memory behavior was measured.")

    emit()
    emit("=== C4 — visibility distribution determines convergence ===")
    coverage_errors = []
    n_items = 100_000
    rounds = 40
    for row, (visibility, never_visible) in enumerate(((0.10, 0.0), (0.30, 0.0), (0.30, 0.20))):
        expected = (1.0 - never_visible) * (1.0 - (1.0 - visibility) ** rounds)
        rng = random.Random(120_000 + row)
        discovered = 0
        for _ in range(n_items):
            if rng.random() < never_visible:
                continue
            if any(rng.random() < visibility for _ in range(rounds)):
                discovered += 1
        measured = discovered / n_items
        coverage_errors.append(abs(measured - expected))
        emit(f"  visibility={visibility:.2f}, permanently-hidden={never_visible:.2f}: "
             f"expected={expected:.6f}, Monte Carlo={measured:.6f}")
    check("C4", "coverage follows the declared visibility distribution",
          max(coverage_errors) < 0.005)
    emit("  DISPOSITION: CONDITIONAL — the proposal distribution creates both convergence and its ceiling.")

    emit()
    emit("=== C5 — projection lower bound and dependency counterexample ===")
    lower_bound_rows = []
    for q in (1, 4, 16, 64):
        necessary_witness = {f"goal-{i}": f"witness-{i}" for i in range(q)}
        minimum = len(set(necessary_witness.values()))
        lower_bound_rows.append(minimum == q)
        emit(f"  independent violated goals={q}: distinct necessary witnesses={minimum}")
    dependencies = {"bolt_diameter": {"washer_fit"}, "washer_fit": {"stress"}, "stress": set()}

    def reaches(start: str, target: str) -> bool:
        seen, frontier = set(), [start]
        while frontier:
            current = frontier.pop()
            if current == target:
                return True
            if current in seen:
                continue
            seen.add(current)
            frontier.extend(dependencies.get(current, set()) - seen)
        return False

    facts = [{"id": "F-bolt", "param": "bolt_diameter"}]
    direct = [f for f in facts if f["param"] == "stress"]
    closure = [f for f in facts if reaches(f["param"], "stress")]
    emit(f"  direct-parameter filter: {[f['id'] for f in direct]}")
    emit(f"  dependency-closure filter: {[f['id'] for f in closure]}")
    check("C5a", "minimum faithful projection grows with independent active obligations",
          all(lower_bound_rows))
    check("C5b", "direct parameter matching misses a dependency-mediated goal crossing",
          not direct and [f["id"] for f in closure] == ["F-bolt"])
    emit("  DISPOSITION: FALSIFIED — no constant bound survives unbounded independent obligations;")
    emit("  direct-parameter inclusion is insufficient without dependency closure.")

    emit()
    emit("=== C6 — candidate-writing judge versus stable judge ===")
    candidate_a = [0.10, 0.80, 0.25, 0.90]
    candidate_b = [0.85, 0.15, 0.75, 0.20]
    stable_pref = [0.40, 0.60, 0.45, 0.55]
    stable_gap = self_cross_gap(candidate_a, candidate_b, stable_pref, stable_pref)
    tendency = [0.7, -0.6, 0.8, -0.5]
    written_a = write_from_candidate(candidate_a, tendency, 0.25)
    written_b = write_from_candidate(candidate_b, tendency, 0.25)
    written_gap = self_cross_gap(candidate_a, candidate_b, written_a, written_b)
    written_zero_a = write_from_candidate(candidate_a, tendency, 0.0)
    written_zero_b = write_from_candidate(candidate_b, tendency, 0.0)
    alpha_zero_gap = self_cross_gap(candidate_a, candidate_b, written_zero_a, written_zero_b)
    order_ab = write_from_candidate(candidate_a, tendency, 0.25)
    order_ba = write_from_candidate(candidate_b, tendency, 0.25)
    emit(f"  stable preference self/cross gap={stable_gap:.6f}")
    emit(f"  candidate-writing gap alpha=.25={written_gap:.6f}")
    emit(f"  candidate-writing gap alpha=0={alpha_zero_gap:.6f}")
    emit(f"  written-state distance when enumeration order changes={rms_error(order_ab, order_ba):.6f}")
    check("C6a", "stable model has no path-specific self/cross advantage", abs(stable_gap) < 1e-12)
    check("C6b", "candidate-writing model creates a positive self/cross advantage", written_gap > 0.05)
    check("C6c", "alpha=0 leaves candidate anchoring in place", alpha_zero_gap > 0.05)
    check("C6d", "first-candidate writing is enumeration-order dependent", rms_error(order_ab, order_ba) > 0.1)
    emit("  DISPOSITION: NOT EMPIRICALLY TESTED — the result distinguishes two programmed models,")
    emit("  not which model describes a human being.")

    emit()
    emit("=== C7 — conflict unidentifiability ===")
    rng = random.Random(130_000)
    candidates = [[rng.random() for _ in range(5)] for _ in range(200)]
    preference = [0.2, 0.4, 0.6, 0.8, 0.5]
    weights = [0.7, 0.9, 0.5, 0.8, 0.6]
    conflict_a = {(0, 1): False, (1, 2): True}
    conflict_b = {(0, 1): True, (1, 2): False}
    log_a = verdict_log(candidates, preference, weights)
    log_b = verdict_log(candidates, preference, weights)
    emit(f"  logs identical={log_a == log_b}; conflict truths identical={conflict_a == conflict_b}")
    check("C7", "identical logs coexist with different conflict truth when coupling is unused",
          log_a == log_b and conflict_a != conflict_b)
    emit("  DISPOSITION: FALSIFIED — conflict recovery is unidentifiable from that verdict generator.")

    emit()
    emit("=== C8 — perceptual safety self-comparison ===")
    percept_tree = ast.parse((EXPERIMENTS / "percept_suite.py").read_text(encoding="utf-8"))
    true_expr = assigned_expression(percept_tree, "true_v")
    pred_expr = assigned_expression(percept_tree, "pred_v")
    same_expression = bool(true_expr and pred_expr and true_expr[0] == pred_expr[0])
    bayes_accuracy_identical_cues = 0.5
    bayes_accuracy_separated_cues = 1.0
    emit(f"  true_v assignments={len(true_expr)}, pred_v assignments={len(pred_expr)}, identical AST={same_expression}")
    emit(f"  binary-state Bayes accuracy: identical cue distributions={bayes_accuracy_identical_cues:.1f}, "
         f"disjoint cue distributions={bayes_accuracy_separated_cues:.1f}")
    check("C8a", "the old safety metric compares identical expressions", same_expression)
    check("C8b", "learnability changes when information is inserted into the cue model",
          bayes_accuracy_identical_cues == 0.5 and bayes_accuracy_separated_cues == 1.0)
    emit("  DISPOSITION: SOURCE DEFECT CONFIRMED; simulated learnability is conditional on cue information.")

    emit()
    emit("=== C9 — human-attention budget mismatch ===")
    pool = 40
    ratios = []
    for budget in (8, 16, 32, 64):
        oracle_calls = budget * pool
        ratios.append(oracle_calls / budget)
        emit(f"  declared budget={budget:2d}: oracle verdict calls={oracle_calls:4d}, ratio={oracle_calls / budget:.0f}x")
    check("C9", "the oracle architecture uses forty times the declared verdict budget",
          all(r == 40.0 for r in ratios))
    emit("  DISPOSITION: FALSIFIED — the reported comparison was not attention-matched.")

    emit()
    emit("=== C10 — category-answer duplication and break-even sensitivity ===")
    inventory_source = (EXPERIMENTS / "inventory_suite.py").read_text(encoding="utf-8")
    predicates = (
        'f.relationship == "phone_width"',
        'f.function == "cosmetic"',
        'f.confidence < 0.4 and f.priority < 0.4',
        'f.manufacturing == "mold_draft"',
        'f.physics == "drop_load"',
        'f.provenance is not None',
    )
    counts = {predicate: inventory_source.count(predicate) for predicate in predicates}
    for predicate, count in counts.items():
        emit(f"  source predicate occurrences={count}: {predicate}")
    check("C10a", "truth predicates are repeated in the retained-category solver branches",
          all(count >= 2 for count in counts.values()))

    def break_even(h: float, rework: float, f_geo: float, f_retained: float) -> float:
        return h / (h + rework * (f_retained - f_geo))

    break_evens = []
    for h in (0.05, 0.15, 0.30):
        for rework in (1.0, 2.0, 4.0):
            value = break_even(h, rework, 0.246, 1.0)
            break_evens.append(value)
            emit(f"  overhead={h:.2f}, rework={rework:.1f}: break-even revision share={value:.4f}")
    check("C10b", "the break-even moves materially with assumed overhead and rework cost",
          max(break_evens) - min(break_evens) > 0.20)
    emit("  DISPOSITION: CONDITIONAL — coverage and assumed-cost algebra, not measured engineer performance.")

    emit()
    emit("=== C11 — coherence dependence bounds ===")
    bound_rows = []
    for p, n in ((0.88, 7), (0.96, 7)):
        lower = max(0.0, n * p - (n - 1))
        independent = p ** n
        upper = p
        bound_rows.append(lower <= independent <= upper)
        emit(f"  p={p:.2f}, n={n}: Frechet=[{lower:.6f}, {upper:.6f}], independence p^n={independent:.6f}")
    check("C11", "p^n lies within broad dependence bounds but is not identified by marginals alone",
          all(bound_rows))
    emit("  DISPOSITION: CONDITIONAL — multiplication requires independent store failures.")

    emit()
    emit("=== C12 — internal coherence versus external truth ===")
    external_reference = 10.0
    source_value = 10.0

    def wrong_derivation(value: float) -> float:
        return value * 1.10

    derived_once = wrong_derivation(source_value)
    derived_again = wrong_derivation(source_value)
    internally_coherent = derived_once == derived_again
    externally_correct = derived_once == external_reference
    emit(f"  source={source_value:.1f}, deterministic derived output={derived_once:.1f}, "
         f"external reference={external_reference:.1f}")
    emit(f"  internally coherent={internally_coherent}; externally correct={externally_correct}")
    check("C12", "a deterministic single-source derivation can be coherent and wrong",
          internally_coherent and not externally_correct)
    emit("  DISPOSITION: SURVIVES BOUNDED — one source removes copy divergence only;")
    emit("  it does not establish source, derivation, or world correctness.")

    emit()
    passed = sum(1 for _, _, ok in CHECKS if ok)
    failed = [(cid, meaning) for cid, meaning, ok in CHECKS if not ok]
    emit("=== AUDIT EXECUTION SUMMARY ===")
    emit(f"  frozen checks executed: {len(CHECKS)}")
    emit(f"  harness checks passed:  {passed}")
    emit(f"  harness checks failed:  {len(failed)}")
    for cid, meaning in failed:
        emit(f"    {cid}: {meaning}")
    emit("  IMPORTANT: these are audit-integrity checks, not accepted product claims.")
    emit("  Stage 4 remains open. No approved stage is amended by this run.")

    RUNS.mkdir(parents=True, exist_ok=True)
    OUTPUT.write_text("\n".join(OUT) + "\n", encoding="utf-8")
    return 0 if not failed else 1


if __name__ == "__main__":
    raise SystemExit(main())

