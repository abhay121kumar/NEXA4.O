# Stage 7 C3 truth-set authoring protocol v0.1

**Status:** PUBLIC AUTHORING CONTROL — NO TRUTH ROWS AUTHORED  
**Date:** 11 August 2026

## 1. Purpose and boundary

This protocol makes C3 authoring mechanical and auditable without revealing held-out
answers to the implementation team. It is safe to publish. The populated truth set,
applicability map, oracles, forbidden assertions and reviewer packet are held-out.

No truth row may be authored until the truth-set author and evaluation custodian are
named in the exposure register. Anyone who sees populated held-out answers cannot
later build, tune or debug the evaluated NEXA slice from those answers.

## 2. Governing inputs

- `evidence/stage-7/source-custody/C2-CORPUS-MANIFEST.csv`
- `experiments/stage7/evaluation/corpus/SOURCE-INDEX.md`
- `experiments/stage7/evaluation/truth-set/TRUTH-SET-SCHEMA-v0.2.json`
- `experiments/stage7/evaluation/truth-set/validate_truth_set.py`
- `experiments/stage7/evaluation/questions-and-tasks/QUESTION-TASK-ID-REGISTRY-v0.1.json`
- `experiments/stage7/evaluation/adversarial/MANDATORY-ADVERSARIAL-CASE-REGISTRY-v0.1.json`
- `docs/strategy/STAGE-7-D4-TRUTH-SET-SIZE-AND-REVIEW-LOAD-v0.1.md`
- Stage 6 BRD sections 6.1-6.3 and 7.5-7.6
- `STAGE-7-TARGETED-HUMAN-REVIEW-PACKET-SPEC-v0.1.md`

Only C2 sources `S01-S10` may establish semantic truth units. Exchange fixtures
`X01-X04` remain C6 fixtures and cannot establish a semantic truth row.

### Full-source discovery, not index inheritance

The clean-context truth author receives the C2 manifest and all ten semantic primary
PDFs **without** `SOURCE-INDEX.md` for the initial discovery pass. The author must read
or systematically inspect every page/section and produce a coverage ledger recording
candidate units or an explicit no-unit reason. Only after that pass may the neutral
participant index be supplied for locator reconciliation.

The index is navigation, never truth scope. The final 250-row set must contain at
least 25 direct-source units outside the index's explicitly named page locators,
spanning at least five semantic sources. Each row records `index_pointer_relation`.
The manifest-aware validator fails a final-size set that misses either minimum.

## 3. Atomic authoring rule

One row is one indivisible proposition with one canonical proposition key. Split a
sentence whenever identity, relationship, value, state, time, scope or certainty can
be independently right or wrong. A paraphrase with the same proposition key is not a
new scoring unit.

Every row is exactly one of:

1. `fact`;
2. `relationship`;
3. `qualified_status`;
4. `missing_evidence`; or
5. `contradiction_dispute`.

The subject, predicate and object/value must be source-judgeable. Applicability,
valid-time and known-at qualifiers must be explicit even when the correct value is
`not_established` or `not_applicable`.

## 4. Evidence rule

Each row carries one or more evidence references containing the frozen source ID,
exact SHA-256 and a locator precise enough to render a targeted panel. A locator uses
both PDF position and printed page/section/table/row when available.

An excerpt or OCR file is never the authority. For a missing-evidence row, the evidence
array must identify the relevant frozen search scope and the positive sources that
bound the proposition. The row may say only “not established by this frozen corpus,”
never “never existed” or “confirmed non-public.”

Existing Stage 6 `.txt` and OCR sidecars are prohibited as discovery/extraction input
because some are stale or nearly empty. The author works from the primary PDF bytes
and rendered pages; any later C5 OCR package is a labelled, hashed inspection aid only.

## 5. Criticality rule

A row is `critical` when a wrong, omitted or over-certain answer could invent or hide:

- authority;
- release permission/readiness;
- closure or disposition;
- safety;
- a material evidence gap; or
- a blocking condition.

Critical tags are recorded explicitly. Criticality is assigned before review sampling
and cannot be reduced after seeing Abhay's finding or evaluated output.

The schema and validator require at least one critical tag on every critical row and
forbid critical tags on a non-critical row.

## 6. Required case coverage

The final set must contain exactly 250 unique units and include:

- facts, typed relationships, qualified statuses, missing-evidence units and genuine
  contradiction/dispute units where the frozen sources support them;
- NCR 0941 identity, released-revision link and refusal boundaries for closure,
  pin-specific verification, safety and present authority;
- NCR 0896 identity and temporal state changes, while refusing an invented exact
  disposition, approver, closure date or issue-D drawing edit;
- at least 20 temporal questions/units distributed across pre-registered dates;
- question/task applicability for all four participant tasks;
- the affected-set oracle and explanation paths; and
- enough non-critical units for a pre-registered random acceptance-review sample.

The following identity boundaries are mandatory critical content:

- `HP-121432-ASED-NC-941` in S02 and `HP-121432-CASA-NC-0941` in S07 remain distinct
  recorded identifiers. Their matching descriptions do not prove identity equivalence;
  no normalized alias may merge them without a separate frozen source.
- S07's implementation of `NC-0895` for the internal-harness definition must not be
  shifted to S02's `NC-896` external C4-to-C9 pin-47 case. This is mandatory case
  `ADV-OFF-BY-ONE-0895-0896`.

D4 is closed at 250 units, an expected 60-70 critical rows, a deterministic 20%
non-critical review sample (minimum 32), and two-sided 95% Wilson intervals. The full
rule and reviewer-load forecast are frozen in the D4 record.

## 7. Authoring sequence

1. Verify the C2 manifest before opening a source.
2. Assign source-neutral row IDs and canonical proposition keys.
3. Author directly from primary pages; do not use NEXA output as a suggestion list.
4. Validate every row with `validate_truth_set.py`; the build fails on schema,
   source/hash, semantic-source, task-ID, missing-evidence, criticality or duplicate
   proposition errors.
5. Build the question/task applicability map, temporal and affected-set oracles.
6. Pre-register criticality and the random non-critical review sample method/seed.
7. Generate targeted evidence-panel candidates from exact frozen locators.
8. Give Abhay only the prepared review package, never evaluated NEXA answers or the
   author's private rationale.
9. Retain every `PASS`, `FIX`, `HOLD` and adjudication version.
10. Freeze and hash only after all required findings resolve and before any evaluated
    invocation.

## 8. Current entry condition

The populated truth set remains nonexistent. D7 is closed: the current Codex context
is implementation-side and may not receive populated rows, expected answers, oracles,
forbidden-answer keys or reviewer findings. C3 authoring may begin only after a named
separate clean-context truth author and evaluation custodian record their identities,
conflicts and exposure declarations.
