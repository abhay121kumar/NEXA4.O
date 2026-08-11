# Supplemental run 1 — independent adversarial review

**Date:** 8 August 2026  
**Status:** EXECUTED — review harness valid; original supplemental result **NOT CLEAN**  
**Stage boundary:** Stage 4 remains open. Stage 5 has not started.

## Verdict first

The historical statement “99 rows passed” is reproducible. It is also insufficient.

The frozen independent review ran 17 predeclared checks twice. Both review executions exited 0, wrote no stderr, and produced byte-identical output with SHA-256 `4576D117D54AD4C9CBB3B3F7D821FEC63438E430D14A5BC489B0D60F9FFAA859`.

All 17 review rows produced their predeclared discriminator:

- **15 original claims rejected**;
- **2 limits recorded**; and
- **0 review-row failures**.

This does not mean “17 more design tests passed.” It means the review worked and found that the original conformance suite missed ten apparatus/runner defects and made five unsupported reporting or bookkeeping claims.

## What reproduced cleanly

The untouched v1 suite still exits 0 and reproduces its normalized output hash `9423E376…F8292`. Re-running its formal runner also reproduced the authoritative E1–E7 regression as 7/7.

Those facts establish repeatability of the old harness. They do not rescue claims excluded by its fixture set.

## Ten apparatus and runner defects

| Review | Concrete counterexample | Correct finding |
|---|---|---|
| R02 | `core_model.Assertion` has no `source_entry` or `interpretation`; `SourceEntry` has no assertion link; the suite constructs zero `SourceEntry` objects | E1.1 checked field presence, not custody linkage. Its all-fields-retained claim fails. |
| R03 | `resolve_w(..., "propose-change")` with mode `committed` returns `writes_state_directly=true` | The ambiguous W fixture survives, but the general no-direct-write claim fails. |
| R04 | Calendar event labelled `cycle` and cycle event labelled `day` still return `due` | `ThresholdEvent.unit` is stored but never evaluated. “Threshold events stay typed” fails. |
| R05 | Bulletin `72-1033` paired with the date of `72-1019` is admitted | Procedure ID and date are searched independently across the clause. Exact credit association fails. |
| R06 | A formula missing `pressure-area` reports the omission but still returns `executed=true` and emits `32,112 N` | M12 displays the defect; the execution gate does not catch/block it. |
| R07 | Declared equal flow plus supplied `mdot_e=200`, `mdot_0=180` silently overwrites `mdot_e` and emits `33,200 N` | Declaring an assumption does not resolve a contradiction with supplied evidence. |
| R08 | `temperature measured 0 C` makes the generic resolver report the sensor absent | Zero of a property is not absence of the subject. Presence semantics need the measured property and a declared boundary. |
| R09 | Two incompatible claims at different valid times with no transition relation silently select the later claim | Conflict is preserved only for equal `valid_from`; the general no-latest-wins claim fails. |
| R10 | Passing the washer-clearance control returns whole `release_blocked=false` while nut, bracket, stress, drawing, inspection and supplier paths are unevaluated | Only the washer condition is satisfied. Whole-assembly release remains undetermined. |
| R11 | `supp_run_v1.py` checks only the first return code and checks neither stderr stream | Observed repeatability survives, but the formal two-process gate is incomplete. It also compares newline-normalized text, not the original process byte stream. |

## Five reporting and bookkeeping corrections

### 1. Earlier suites did have detection-power controls

The statement “no prior suite could detect a broken implementation” is false.

- `e5_change_identity_run2.py` removes the sensible-heat dependency, reruns traversal, and requires the missing effect to be detected.
- `exp_bitemporal_scale.py` runs a deliberately wrong known-at-ignoring projector and requires it to differ.

Searching only for function replacement, `__code__`, or module reloading tested whether one technique had been used. It could not support the universal historical claim.

### 2. Six evidence rows were misclassified

The output labels eight rows `authoritative external record`. Five apply a retained FAA rule to synthetic maintenance states, and one is a synthetic unlisted-procedure control. Those six are composite source-rule-plus-synthetic-application rows, not pure documentary observations.

The documentary core that survives is narrower: the retained clause contains the listed bulletin/date text, and the retained source hashes match.

### 3. The S1 twenty-brief obligation is not still owed

`E1-RUN-3.md` and `P1-V2-VERIFIED-REGISTRY.md` already record twenty retained issuer/canonical sources and 80 linked principal assertions. A new design-blind corpus would be a stronger supplemental falsification test, but it would not be payment of an unpaid S1 obligation.

### 4. The thrust route count was overstated

`34,712 N` is reproduced by two separately implemented arithmetic paths and equals one prewritten literal witness. The literal is an expected value, not a third independent computational route.

Correct statement: **two implementations reproduce 34,712 N under the frozen synthetic inputs and declared equation.** This validates arithmetic, not engine behavior.

### 5. Only dimensional sufficiency was falsified

The full and pressure-omitted equations are both forces. Therefore dimensions cannot detect the omission.

The versioned term registry does detect that `pressure-area` is missing. That registry is a structural/content check. The correct rule is:

> Dimensional checking catches unit/type errors but not omission of a same-dimension term. Term completeness needs a separate source/version structural oracle, and execution must refuse an incomplete required-term set.

## Two limits, not rejections

1. The old normalized output is repeatable. Repeatability is a prerequisite, not correctness.
2. The current twelve injected faults each turn at least one named row red. That 12/12 observation survives. However, `supp_diagnose_v1.py` defines a fault as detected when either rows fail **or an exception occurs**. A future acceptance gate must require red rows; a crash is not a clean detection.

## What still survives

Within the frozen synthetic inputs and cited records:

- the general-equation arithmetic is `34,712 N`;
- the equal-flow simplification is `33,200 N`, exactly `1,512 N` lower;
- the full and pressure-omitted equations have the same force dimension;
- the independent-input and declared-covariance arithmetic reproduces the recorded values;
- the retained FAA clause contains the documented bulletin/date entries;
- all twenty original S1 breadth records were retained and exercised at principal-assertion depth;
- the current twelve fault injections turn named assertions red; and
- the authoritative E1–E7 outputs still reproduce their stored hashes.

None of those establishes design adequacy, physical validity beyond the declared equation and inputs, human usability, real-workspace behavior, representative scale, concurrency, storage, certification, compliance, or airworthiness.

## Failed review setup attempts retained as process history

Before the accepted formal review:

1. attempt 1 stopped on a UTF-8 BOM in the retained fault-injection JSON; the decoder was corrected to `utf-8-sig` without changing a test expectation;
2. attempt 2 exposed that v1's reported stdout hash is over newline-normalized text rather than the subprocess's original byte stream; R01 was corrected to reproduce v1's exact normalization, and R11 records the limitation.

Neither attempt produced an accepted output package. The third formal execution produced the retained deterministic package.

## Custody

| Artifact | SHA-256 |
|---|---|
| frozen review specification | `519B6AF474790803283CC9AFAD3D8DC74A1B2B5076D500C2B9F3946478D5E7FB` |
| independent review implementation | `92B951CBBFE07A3C910AA06CF03687F1252326A10AE0B394820158694F127E1E` |
| independent review runner | `70D9EA3D4DDDC52C448FC147E89A300F04FA0C470B65012C8C9AB383A545572F` |
| raw independent review output | `4576D117D54AD4C9CBB3B3F7D821FEC63438E430D14A5BC489B0D60F9FFAA859` |
| independent review package | `55A9C1249E6202D77A2AA398E19AD166E0B9C00438592CF122CC64510B7D8747` |

Artifacts: [`../SUPP-RUN-1-INDEPENDENT-REVIEW-SPEC-v1.0.md`](../SUPP-RUN-1-INDEPENDENT-REVIEW-SPEC-v1.0.md) · [`SUPP-RUN-1-INDEPENDENT-REVIEW-output.json`](SUPP-RUN-1-INDEPENDENT-REVIEW-output.json) · [`SUPP-RUN-1-INDEPENDENT-REVIEW-package.json`](SUPP-RUN-1-INDEPENDENT-REVIEW-package.json)

## Disposition

The v1 code and raw output remain unchanged as historical evidence. Their `99/99` result is reclassified as **formal conformance to an incomplete authored fixture set**, not a clean supplemental result and not evidence that the design is adequate.

Before any Stage 4 closure decision, a new versioned corrective suite must satisfy the frozen
[`v1.1 required corrections`](../STAGE-4-CORRECTIVE-SUPPLEMENTAL-v1.1-REQUIRED-CORRECTIONS.md),
fix R02–R11, and include their counterexamples as mandatory regression rows. That v1.1
implementation has not started. Stage 4 remains open; Stage 5 must not start without
Nandha's explicit approval.
