# Stage 4 corrective supplemental v1.2 specification

**Frozen:** 9 August 2026, before v1.2 implementation  
**Status:** FROZEN TEST SPECIFICATION — NOT YET EXECUTED  
**Basis:** [`runs/SUPP-RUN-2-SECOND-AUDIT.md`](runs/SUPP-RUN-2-SECOND-AUDIT.md)

v1.0 and v1.1 remain immutable history. v1.2 may import their unaffected types and functions, but every changed behavior must live under a new module name and new hashes.

## Verdict meaning

A v1.2 pass means only that the corrected apparatus handles the predeclared cases and that its checker detects the injected faults. It does not establish general design adequacy, human usability, representative scale, physical truth, compliance, certification or airworthiness.

## V1 — computed verification repair

Produce a new verifier that reruns the v1 counterexamples without modifying v1.

- REP1 passes only if both named earlier controls are located by exact behavior-bearing markers: E5 removes the sensible-heat edge and requires detection; the bitemporal suite executes a known-at-ignoring projector and requires a difference.
- REP4 passes only if the v1 producer and separate oracle both execute to `34,712 N`, their result-producing code objects differ, neither result module imports the other, and the third item is shown by source inspection to be a stored literal rather than a computation.
- REP5 passes only if full and pressure-omitted executions have equal force dimensions and the versioned registry reports `pressure-area` missing.

No verification outcome may be supplied as a literal constant to the result-recording call.

## C11 — qualified authority for release

Use a structured authority grant containing ID, party, qualified authority basis, matching scope, validity/effectivity and reason.

- valid scoped grant plus completed impact assessment → released;
- absent grant → not released;
- empty party/basis/reason, invalid grant or scope mismatch → not released;
- A04 regression: an empty string is never a grant.

## C12 — qualified authority for formula conflict resolution

An `AuthorizedResolution` must name who decided, qualified authority basis, rationale, scope match and validity.

- no resolution over contradictory equal-flow inputs → clean refusal;
- valid resolution selecting supplied inputs → general result `41,600 N` (`200×420 − 180×250 + 2,600`) with the frozen remaining values;
- valid resolution selecting the simplifying specification → `33,200 N`;
- empty/invalid/out-of-scope resolution → clean refusal, no result or verdict;
- A05 regression is mandatory.

## C13 — authority and cycle safety for current-state relations

- a valid authorized transition may displace its named predecessor;
- empty authority cannot displace; the claims remain conflict/undetermined;
- relations with unknown endpoints or cross-subject/cross-layer endpoints are invalid;
- a displacement cycle returns `invalid` with the cycle members and never crashes;
- A06 and A07 are mandatory regression rows.

## C14 — duplicate threshold events

At most one event may supply each required threshold kind for one evaluation state. Any duplicate—matching or conflicting—returns `invalid` before due calculation. Reordering duplicates cannot change the result. A08 is mandatory.

## C15 — duplicate presence-bearing rules

At most one bearing rule may govern a property within one evaluation. Duplicate rules return `invalid` with the property named. Reordering them cannot change the result. A09 is mandatory.

## C16 — clean formula-specification and unit failure

- an unknown unit returns `executed=false`, no result, no verdict and no output assertion; it never raises;
- the selected term set must exactly equal the versioned required-term registry;
- missing terms and undeclared extra terms return distinct clean refusal reasons;
- a complete exact specification continues to produce `34,712 N`;
- A10 and A11 are mandatory.

## C17 — release dispositions and waivers

Allowed criterion dispositions are `satisfied`, `violated` and `undetermined`.

- any `violated` criterion blocks release;
- any absent or `undetermined` criterion keeps release `undetermined`;
- any invalid disposition keeps release `undetermined` and is reported;
- release is `permitted` only when every criterion is satisfied or covered by a valid waiver;
- a waiver must carry ID, party, qualified authority basis, matching scope, validity/effectivity and reason;
- a boolean `authorized=true` alone is not a waiver;
- A12 and A13 are mandatory.

## Required suite structure

Each C11–C17 rule must have positive, negative and boundary rows, an explicit `cannot_prove` field, and its named audit regression. The suite must also retain:

- the exact v1.1 60-row stdout hash as a historical carry-forward check;
- the full/general thrust arithmetic, equal-flow difference, equal dimensions, independent-input variance and covariance control;
- composite-versus-documentary evidence-class separation; and
- no claim of human participation or design adequacy.

## Detection-power gate

Inject at least one representative defect into every corrected production rule C11–C17. A fault counts as detected only if at least one named row turns red. A crash is a failed detection. The final package must retain every fault, watched rows, red rows and exception state.

## Formal runner

The runner must:

1. verify the frozen v1.2 specification and every implementation/source input hash;
2. execute the new verifier and require all three repaired rows to pass;
3. execute v1.2 twice with both exit codes 0 and both stderr streams empty;
4. compare original stdout bytes without newline normalization;
5. reproduce the exact v1.1 60-row output hash;
6. run the C11–C17 detection-power package with zero undetected faults and zero crashes;
7. rerun authoritative E1–E7 and require every historical output unchanged unless a separately frozen amendment explains the change; and
8. write the raw output, detection output and package under new v1.2 names.

## Completion boundary

v1.2 completes only when all required rows pass, every corrected rule demonstrates detection power, the process gate passes, and authoritative E1–E7 remain accounted for. Stage 4 still requires owner review under the locked roadmap; a machine pass cannot provide that approval.
