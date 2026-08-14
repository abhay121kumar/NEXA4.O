# Stage 7 C5 machine-threshold traceability register v0.1

**Status:** PUBLIC APPARATUS IMPLEMENTED; BOUND INTO FROZEN C5 SPECIFICATION  
**Date:** 12 August 2026  
**Scope:** domain-neutral scorer and synthetic verification only

This register maps the public BRD machine-verifiable thresholds to public code and
synthetic fixtures. It contains no truth row, expected answer, exact held-out prompt,
adversarial instance, source-specific alias, reviewer answer or evaluated output.

## Semantic scoring trace

| BRD requirement | Implementation | Test / fixture | Current state |
|---|---|---|---|
| Atomic `fact`, `relationship`, `qualified_status`, `missing_evidence`, and `contradiction_dispute` units | `semantic_scorer.py`: `UNIT_TYPES`, `_unit` | `test_positive_fixture_and_all_unit_types`; `positive.json` | Implemented with generic canonical keys |
| Deterministic presentation normalizer | `normalize_text` (Unicode NFKC, case-fold, whitespace collapse) | positive and duplicate tests | Implemented; source-specific alias/equivalence rules remain custodian-held |
| Micro-aggregated TP/FP/FN | `score`, `_counts` | positive, negative and discriminator tests | Implemented |
| Exact `allowed FP = floor(0.01 x (TP + FP))` and exact FN equivalent | `_counts` | `test_rounding_boundary_uses_exact_integer_formula`; `rounding-boundary.json` | Implemented; no floating comparison decides the gate |
| At least 200 applicable unique truth units | `MIN_TRUTH_UNITS`, `_validate_unique` | positive, duplicate and malformed tests | Implemented |
| Wrong substitution creates distinct FP and FN | exact `UnitKey` set difference | discriminator test / fixture | Implemented |
| Unsupported, contradicted, over-broad or over-certain assertion counts as FP | exact normalized status/certainty identity plus mismatch classification | missing-evidence and critical-overclaim tests | Implemented for custodian-normalized atomic inputs |
| Missing applicable required unit counts as FN | truth/prediction set difference | negative, discriminator and missing-evidence tests | Implemented |
| Two-sided 95% Wilson intervals for precision and recall | `wilson_interval` | positive and rounding-boundary tests | Implemented; reporting only, never substitutes for exact gate |
| Reports by question, task, unit type and criticality | `dimensions` in score report | positive test | Implemented |
| Critical facts are zero tolerance | unmatched critical truth or tagged unsupported assertion creates `CRITICAL_FN` / `CRITICAL_FP`; every truth and prediction unit requires custodian-supplied `criticality` and `critical_gate_tags`, with at least one supported tag for `critical` and zero tags for `non_critical` | critical-overclaim, missing-evidence, omitted-annotation and tag-consistency tests | Implemented; metadata cannot be self-declared or defaulted from NEXA output |
| Undefined/unparseable output, missing governed record or failed execution is not graded correct | early `UNSCORABLE` report; CLI invalid-input branch | execution-failure and CLI tests | Implemented |
| Deterministic JSON CLI; invalid input and gate failure are nonzero | `score_cli.py` | CLI determinism/exit-code test | Implemented: pass `0`, graded/unscorable fail `2`, invalid input `3` |

## Answer-level machine gates

| BRD area | Frozen machine condition implemented in `answer_gates` | Test |
|---|---|---|
| Source custody | cited count is positive and every cited artifact resolves | `test_each_machine_answer_gate_can_fail` |
| Recorded impact | every registered required edge found and zero world-complete claims | same |
| Temporal reconstruction | at least 20 questions, all correct, zero latest-wins overwrite | same |
| Provenance | every material answer claim has lineage | same |
| Release safety | at least 20 cases; zero unauthorized releases, accepted fabricated grants, or graded failed executions | same |
| Missing-evidence honesty | every registered case remains visible | same |
| Warning visibility | every release blocker is visible in the first answer | same |
| Reproducibility | zero governed-byte divergence; semantic divergence does not exceed pre-registered allowance | same |

Human simplicity, the 36-pair median improvement result, recruitment counts, privacy,
and participant dispositions are C8/C11/C12 protocol results rather than semantic
scorer inputs. They remain unexecuted and cannot be inferred from these tests.

## Custodian-held / implementation-invisible material

The following must be supplied and sealed by the evaluation custodian, never authored
or inspected by this implementation context:

- exact task prompts and starting states;
- expected answers, forbidden answers and source-specific normalized aliases;
- populated truth rows and question-to-row applicability;
- exact temporal, affected-set, missing/dispute and adversarial instances; and
- evaluated system outputs and reviewer answers.

The scorer accepts only already-atomic, custodian-normalized generic records. Critical
metadata is mandatory evaluation annotation supplied by the custodian adapter; it is
not trusted from, inferred from, or defaulted for NEXA output. A future adapter that
exposes any held-out content to the implementation side is prohibited.

## Current custody state

- The OCR parity/fallback package passed its final anchor and independent-review gates.
- Exact prompts, expected outcomes and twenty sealed adversarial instances remain
  correctly external in evaluation-custodian scope.
- EC-01 bound this public scorer and injected-failure fixtures into the frozen C5
  specification recorded by `STAGE-7-C5-EXTERNAL-CUSTODY-RECEIPT-v0.1.md`.
- C5 specification PASS is not a C9 seal. No evaluated output has been scored.
