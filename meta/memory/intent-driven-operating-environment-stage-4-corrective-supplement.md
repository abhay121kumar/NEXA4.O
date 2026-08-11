# Stage 4 corrective supplemental specification

**Date:** 8 August 2026  
**Status:** PROJECT LEARNING - v1 and v1.1 are NOT CLEAN; v1.2 and v1.3 corrections executed; Stage 4 approved and closed by Nandha on 9 August 2026

## Decision

The verified cognitive-simulation audit has been converted into:

- `docs/experiments/STAGE-4-CORRECTIVE-SUPPLEMENTAL-SPEC-v1.0.md`, SHA-256 `8AB214E08D16F2800D478C937C4BF1B3D1DEF35EB2176C83E5C57C49794E13C5`; and
- `docs/experiments/STAGE-4-FUTURE-REPRESENTATIVE-USER-PROTOCOL-v0.1.md`, SHA-256 `F3E519DE3AB7FCA330A4880EA918A11CD5D7DCF7609BF6B2EF0EC54E4C954FF1`.

The machine specification adds scenarios to E1-E7 and no eighth experiment. It preserves the approved Stage 3 v0.4 baseline and treats both supplemental Stage 3 addenda as falsifiable candidates, not silently approved rules.

## Key semantic correction

The environment must answer what exists, where it is and when a claim applies or was known. Location, configuration/state, valid time, record time and planned/authorized/observed layer remain typed and separate. A future control such as `W` may select a time, configuration or transition or may propose a change; it is not an ambiguous fourth metric coordinate and cannot directly rewrite reality.

## Frozen test additions

1. evidence-class custody and no synthetic-to-human promotion;
2. dependency closure before relevance filtering, including the bolt/washer release-gate path;
3. two-member conflict sets, three-valued presence and no latest-wins;
4. 64 semantic obligations with an 8-item presentation, explicit 56-item suppression count and reveal path;
5. bitemporal Machine-17 projections and exhaustive thirteen-relation interval checks;
6. source-bounded FAA later-of applicability, normative-effect and previous-action-credit controls;
7. NASA general thrust equation with distinct inlet/exit mass flow, covariance-aware uncertainty, missing-term and wrong-dimension mutations; and
8. producer/evaluator separation plus constant-output, dead-input and self-comparison integrity checks.

The synthetic full thrust fixture is `34,712 N`; the old equal-flow simplification gives `33,200 N` and is invalid for the frozen unequal-flow inputs. A dimension checker cannot detect the missing pressure term because the truncated equation is still dimensionally a force. Term completeness therefore has a separate source/version oracle.

## Validation and boundary

The frozen figures, three retained source hashes, 100 exhaustive interval-pair classifications and all local links were independently checked before freezing. Twenty-four design-integrity checks passed. That validation caught and corrected one mistyped FAA hash before any run.

## Historical execution result — run 25, 8 August 2026

Implemented as `experiments/supp_impl_v1.py` (producer), `supp_oracle_v1.py` (oracle), `supp_suite_v1.py` (harness), `supp_run_v1.py` (formal runner). Report: `docs/experiments/runs/SUPP-RUN-1.md`.

- **99 authored rows passed, 0 failed.** The normalized output reproduced (`9423E376…`). This is retained as a historical conformance count, not a clean supplemental verdict.
- **All sixteen mutation rows produced their authored discriminators**, but independent review found that M11 can silently replace contradictory flow inputs and M12 still executes/emits output with a required term missing.
- **Authoritative E1–E7 regression 7/7 unchanged**, byte-identical. `core_model.py` was not modified — which is why the interpretation/source-entry gap between the throwaway apparatus and approved design v0.4 §3.1 is recorded as an apparatus divergence rather than patched.
- **Fault injection (not required by the specification): the current 12 of 12 faults turn named rows red.** The diagnostic predicate is still too weak because it also accepts an exception as detection.

## Independent review correction — run 28, 8 August 2026

The frozen independent review ran 17 checks twice with byte-identical output
`4576D117…AA859`. All review discriminators reproduced. It rejected **15 original claims**:
ten apparatus/runner claims and five reporting/bookkeeping claims. Two further items were
bounded as limits.

Key corrections:

- source-entry/interpretation fields were defined but never instantiated or linked;
- `W` can directly write state under a committed propose-change mode;
- threshold units are not enforced;
- previous-action procedure/date association is not exact;
- a missing required formula term still executes and emits output;
- a declared equal-flow assumption silently overwrites contradictory supplied evidence;
- generic measured-zero incorrectly implies subject absence;
- different-valid-time incompatible claims silently use latest-wins;
- a washer-only control is labelled as whole-assembly release;
- the formal runner does not validate the second exit code or either stderr stream;
- six rows were misclassified as pure external records;
- the original S1 twenty-record breadth obligation was already executed, not still owed;
- `34,712 N` has two separately implemented arithmetic paths plus one literal witness, not three independent routes; and
- dimensional sufficiency was falsified, while source/version structural term checking remains necessary and must be enforced.

The corrected standing rule in [[test-before-you-assert]] applies to machine checkers:
representative injected faults or a justified equivalent must make named assertions fail for
the intended reason, and a crash does not count. This qualifies a checker; it does not by
itself complete an empirical or human experiment. The earlier universal claim that no prior
suite had detection-power controls is retracted; at least two earlier suites did.

The minimum v1.1 requirements were implemented and executed, but a second frozen audit
then reproduced 13/13 further counterexamples: 10 implementation defects and 3
verification/evidence defects. Therefore v1.1 is also historical and not clean.

## Final versioned correction chain - 9 August 2026

- **v1.2 / SUPP-RUN-3:** repaired computed verification and C11-C17. Result: verifier
  3/3, suite 36/36, fault detection 7/7 with zero crashes, exact v1.1 carry-forward,
  authoritative E1-E7 unchanged 7/7.
- A post-v1.2 exploratory boundary probe found release through blank proposals/empty
  criteria, truthiness coercion, invalid presence vocabulary, nonnumeric/non-finite
  formula values, and an offset-naive projection crash.
- **v1.3 / SUPP-RUN-4:** froze and corrected C18-C23. Result: 19/19, fault detection
  6/6 with zero crashes, exact v1.2 and v1.1 carry-forward, authoritative E1-E7
  unchanged 7/7.

Current review packet:
`docs/experiments/STAGE-4-FINAL-OWNER-REVIEW.md`. No locked Stage 4 experiment remains
unrun. The design-blind corpus is an optional stronger supplement, not unpaid S1; the
human protocol is not an eighth experiment and remains unrun because its prerequisites
and authorization do not exist.

## Boundary

The original v1 and v1.1 supplements are not clean. v1.3 is the current bounded
apparatus result, but authored-fixture conformance is not general design evidence. The
aircraft v0.5 addendum and Stage 3 supplemental learning candidates remain **candidates
awaiting owner decision**. The future human protocol is not authorized or run, so H7
and every human-facing property remain unproven; no person participated. Representative
scale, concurrency, storage, real workspace, external exchange, certification and
airworthiness are untested. Nandha approved the bounded deliverable on 9 August 2026;
Stage 4 is closed. Stage 5 is eligible but has not started.
