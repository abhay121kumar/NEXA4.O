# Stage 4 corrective supplemental v1.1 — required corrections

**Date:** 8 August 2026  
**Status:** REQUIRED NEXT-RUN SPECIFICATION — NOT IMPLEMENTED, NOT EXECUTED  
**Basis:** [`runs/SUPP-RUN-1-INDEPENDENT-REVIEW.md`](runs/SUPP-RUN-1-INDEPENDENT-REVIEW.md)

This document does not rewrite frozen v1.0. It records the minimum corrections a new versioned implementation and suite must satisfy before the supplemental result can be reviewed again.

## Mandatory implementation corrections

1. **Real source linkage.** A source/interpretation record must carry an explicit assertion relation such as `bears_on_assertion_id`; tests must construct the record and traverse the link both ways. Field-name inspection is not enough.
2. **Proposal-only W mutation.** `propose-change` may emit a `ChangeProposal`; no interaction mode may directly write authorized or observed state. Release remains a separate authority-gated operation.
3. **Operational threshold types.** Event kind and unit must be validated as a pair. Calendar thresholds require calendar units; accumulated-use thresholds require their declared use unit. A mismatch returns invalid/undetermined before applicability is evaluated.
4. **Exact credit association.** Previous-action procedure identifier, revision/date, subject, configuration and effectivity must be associated in one structured source record. Independent substring presence anywhere in a clause is insufficient.
5. **Required-term execution gate.** Formula execution must compare the selected term set with the source/version registry before calculation. Missing required terms produce `executed=false`, no result, no verdict and no output assertion.
6. **Assumption/evidence conflict.** A simplifying assumption may not overwrite contradictory supplied inputs. The conflict must be returned explicitly and resolved by an authorized selection of inputs/specification before execution.
7. **Property-aware presence.** An observation must state what property was measured and the rule by which its value bears on subject presence. `measured-zero` alone cannot mean absence.
8. **Explicit current-state relations.** A later valid time is not by itself revision, correction, supersession or transition. Incompatible applicable witnesses without such a relation yield conflict/undetermined; current standing must name the relation that authorizes selection.
9. **Scoped release verdicts.** A local washer-clearance evaluation returns a washer-condition verdict. Whole-assembly release stays undetermined until every required release criterion has an evaluated disposition or an authorized waiver.
10. **Complete process gate.** Both suite subprocesses must exit 0, both stderr streams must be empty, and the runner must state whether determinism is over original bytes or normalized text. A crash is never counted as an assertion detection.

## Mandatory reporting corrections

- Separate an external source rule from a synthetic state to which the rule is applied. Composite rows must not be labelled as pure authoritative external records.
- Count two separately implemented thrust computations plus one literal witness accurately; do not call the witness a third independent route.
- State that dimensions cannot prove same-dimension term completeness, while source/version structural term comparison remains required.
- Record the original S1 twenty-record breadth run as completed. If a design-blind corpus is added, label it as a new stronger test and pre-register its selection and expected misfit criteria.
- Do not infer universal project history from a search for one fault-injection technique.

## Mandatory v1.1 regression cases

The next suite must include all R02–R11 counterexamples from the independent review as named rows. For each corrected production rule it must include:

- a positive case;
- a negative case;
- a boundary case;
- a representative injected implementation fault that turns the named assertion red without crashing; and
- an explicit scope statement describing what the row cannot prove.

The next formal runner must also re-run the authoritative E1–E7 package and show that any expected output change is explained by a versioned amendment rather than silently treated as byte-identical regression.

## Completion boundary

This document alone fixes no code and supplies no new Stage 4 verdict. The corrective supplement can be reviewed again only after a v1.1 implementation, independent oracle where applicable, full run package, and fault-injection package exist under new hashes. Stage 4 remains open.
