# Stage 4 supplement v1.1 — second independent audit specification v1.0

**Frozen:** 9 August 2026, before the formal second-audit harness  
**Scope:** the v1.1 verification script, corrected implementation, suite, diagnostic and runner  
**Boundary:** an audit-row pass means the predeclared counterexample reproduced. It does not mean v1.1 or the provisional design passed.

## Frozen inputs

| Input | SHA-256 |
|---|---|
| `docs/experiments/STAGE-4-CORRECTIVE-SUPPLEMENTAL-v1.1-REQUIRED-CORRECTIONS.md` | `C4B1321E7A612C79920AB3AA73C6B28F95CA2AC7B3CCD18BE229C9903673FA90` |
| `docs/experiments/runs/SUPP-RUN-2.md` | `734DF91072C7D8655BA7072BB3D2B4A40AF7BDD24162F60D8E68ED4CC3E1CA71` |
| `docs/experiments/runs/SUPP-RUN-2-output.json` | `95E60377250976BFEFD1CFF75CA2014DAB299E17B71ECAC5BB9DF0DAB060FC0F` |
| `docs/experiments/runs/SUPP-RUN-2-detection-power.json` | `D2F23B645BCC0D3458FCC71A211F51F62F6E1DE30180EF0AECE3AEB13BD8BB50` |
| `experiments/verify_review_claims_v1.py` | `BFFC7375A5094382288379D505C3D05AD4A6928D528FA9AA8C852936865B0126` |
| `experiments/supp_impl_v1_1.py` | `EFE779C36E363B7C9D36CB75196C09B9848B36351FDB87000DFFEF8CEBC9BE58` |
| `experiments/supp_oracle_v1_1.py` | `4999B9070460E1494BE6BCD11C52487DCE93037DD195311AB300065A6615DD6A` |
| `experiments/supp_suite_v1_1.py` | `40AE5BBF7F892CD544F10CF23160268D392A75C47486ACBDFC54088B5D463E16` |
| `experiments/supp_diagnose_v1_1.py` | `7243EAEC4610F8B1C34798BE2C13DBE51CDB4299A26218F43E9F53EFAD27D42A` |
| `experiments/supp_run_v1_1.py` | `6C78E2572E2405C95699D0C6EB7A6C8B31466BA0A3037C0A9F73915897392169` |

## Predeclared counterexamples

### A01 — REP4 outcome must be computed

Inspect `verify_review_claims_v1.py`. The audit passes if the call recording REP4 supplies the literal outcome `CONFIRMED` instead of computing it from two executed arithmetic paths and the stored witness.

Disposition if reproduced: reject REP4 as *verified by computation*. The underlying `34,712 N` arithmetic remains separately testable.

### A02 — REP5 outcome must be computed

Inspect the same script. The audit passes if REP5 supplies literal `CONFIRMED` instead of computing equality of dimensions and the source-term-registry result.

Disposition if reproduced: reject REP5 as *verified by computation*. The underlying dimensional and term-registry facts remain separately testable.

### A03 — REP1 evidence must support both examples it names

The run narrative names the removed sensible-heat dependency and the wrong known-at projector. The audit passes if the verification output contains no retained E5 hit but still presents the narrative as fully evidenced.

Disposition if reproduced: the universal historical claim remains refuted by at least one real counterexample, but “both examples independently verified” is unsupported by that script.

### A04 — high-consequence release requires real scoped authority

Call `release_gate` with `impact_assessed=true` and `authority_grant=""`.

The audit passes if `released=true`.

### A05 — formula conflict resolution requires real authority

Supply contradictory equal-flow inputs plus an `AuthorizedResolution` whose `by`, `authority_basis` and `rationale` are empty.

The audit passes if execution succeeds and emits a result.

### A06 — a state relation requires real authority before displacement

Create two incompatible claims and a transition relation with empty `authority_basis`.

The audit passes if the earlier claim is displaced and one state is returned as determined.

### A07 — cyclic displacement must not crash

Create `A -> B` and `B -> A` transition relations over two applicable claims.

The audit passes if `project_state` raises an exception instead of returning invalid/conflict/undetermined.

### A08 — duplicate threshold events must not be last-write-wins

Supply two calendar-threshold events with opposite `reached` values plus one reached cycle threshold. Reverse only the order of the two calendar events.

The audit passes if the verdict changes with input order.

### A09 — duplicate presence-bearing rules must not be last-write-wins

Supply two rules for the same property: `zero-implies-absent` and `no-bearing`. Reverse only their order.

The audit passes if the presence verdict changes with rule order.

### A10 — unknown units must fail cleanly

Supply an otherwise complete thrust input set with unit `slug/hour` for `mdot_e`.

The audit passes if execution raises an exception instead of returning `executed=false`, no result, no verdict and no output assertion.

### A11 — the formula registry must reject undeclared extra terms

Supply every required term plus `invented-term`.

The audit passes if execution succeeds while silently ignoring the undeclared term.

### A12 — only valid satisfied dispositions can release an assembly

Evaluate two required criteria with one `satisfied` and the other first `undetermined`, then an invalid literal.

The audit passes if either case returns `release=permitted`.

### A13 — a waiver requires scoped qualified authority

Leave one criterion unevaluated and provide only `{"authorized": true}` as its waiver.

The audit passes if the assembly is released without party, qualified authority basis, scope match, effectivity and reason.

## Formal process gate

The second-audit runner must:

- verify every frozen hash;
- execute the audit twice;
- require both exit codes 0 and both stderr streams empty;
- compare the original stdout byte streams without newline normalization;
- retain deterministic JSON and a package under new names; and
- treat an audit-row failure as a failed audit execution, not as evidence that v1.1 is clean.

## Completion and correction boundary

The audit completes when A01–A13 reproduce or refute exactly as predeclared. If any implementation counterexample reproduces, v1.1 remains historical and must not be edited. Corrections require a new v1.2 module set, regression rows for every reproduced implementation defect, detection-power faults for every corrected rule, and another unchanged authoritative E1–E7 regression unless a versioned amendment explains a change.
