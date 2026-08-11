---
name: intent-driven-operating-environment-engine-probe
description: Corrected aircraft-engine cross-stage stress record; earlier five-gap verdict retracted; supplemental AE-E1 to AE-E7 run 2 passed within strict limits; Stage 4 remains open
metadata:
  type: project
---

# Aircraft-engine cross-stage stress - corrected current record

On 8 August 2026, Nandha authorized a full Stage 1-4 retest using an aircraft-engine sample to fill gaps without replacing existing points. It remains a supplemental sample: not an eighth experiment, not a third Stage 2 anchor, not a product-domain choice and not an airworthiness or compliance evaluation.

## Prior-probe correction

The 7 August probe's claim of "five genuine design gaps" is retracted. Independent review found:

- P-D was manufactured by a function that returned unknown unconditionally;
- P-F rejected a representation the code itself had identified: a non-coercive recommendation fits a proposal/recommendation assertion plus scoped authority;
- P-B used invalid arithmetic across a date and a flight-cycle count;
- P-E overstated the need for a new assertion kind; a generic structured normative clause is sufficient; and
- P-C correctly exposed missing explicit previous-action credit.

The independently supported design additions are computable applicability/effectivity; explicit compliance credit; separation of lifecycle, normative effect and authority scope; dimension/assumption-aware formulas; and bounded assurance claims.

## Corrected run result

The frozen supplemental specification is `docs/experiments/AIRCRAFT-ENGINE-CROSS-STAGE-STRESS-SPEC.md`.

- Run 1 is retained as an invalid false pass: its million-record fixture was a lazy range and timed only a 12-record traversal.
- Run 2 materialized 1,000,000 compact synthetic record identities, then returned the frozen 12-record affected set with zero misses or false positives and cycle-safe termination.
- AE-E1 through AE-E7 passed their frozen conditions; 20/20 source/locked-document hashes matched.
- Historical AE-E7 produced 33,200 N, but that conclusion is now withdrawn as formula-custody evidence: it silently equated exit and inlet mass flow, and its missing-pressure control did not establish structural term completeness. The wrong-dimension control remains valid. The replacement frozen fixture uses the general equation, unequal flows and covariance-aware uncertainty in `docs/experiments/STAGE-4-CORRECTIVE-SUPPLEMENTAL-SPEC-v1.0.md`.
- All seven authoritative existing Stage 4 scripts were rerun: each exited 0 and each historical output remained byte-identical.

The million-record result is exactness for one compact sparse synthetic shape, not a representative performance benchmark or proof of general scale. E6 remained scripted and H7 remains unproven.

## Gate

Stage 1 has a supplemental research addendum; Stage 2 has a supplemental case note; Stage 3 v0.4 remains the approved historical baseline and its tested candidate v0.5 addendum awaits owner review. Nandha approved and closed Stage 4 on 9 August 2026. Stage 5 is eligible but has not started.

Related: [[intent-driven-operating-environment-stage-4-open]] · [[intent-driven-operating-environment-stage-3-close]]
