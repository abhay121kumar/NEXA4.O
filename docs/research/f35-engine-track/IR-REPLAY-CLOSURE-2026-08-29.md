> **PROGRAMME-CLOSURE CLAIM WITHDRAWN — 29 AUGUST 2026:** The 55 replay checks
> remain valid mechanical consistency evidence. They replay an invalidated Stage 11+
> chain and cannot close the programme or prove semantic correctness. See
> `AUTOMATIC-SEQUENCE-INDEPENDENT-SEMANTIC-AUDIT-2026-08-29.md`.

# Integration rehearsals IR-A/B/C — closure record (corrected chain v1.0)

**Status:** CLOSED — `PASS` — 55 checks, 0 failures  
**Date:** 29 August 2026  
**Run artifact:** `experiments/ir/v1.0/run-v1.0/IR-REPLAY-RESULT-v1.0.json`
(SHA-256 `BAC49782C05A09FF7EE49F6701A84BEC5702AF53A07396BA0910B3FDC27D99CF`)  
**Replaces:** the invalidated sweep rehearsals (`experiments/stage11-16/ir_replay_v10.py`
results), preserved unchanged as history.

## What was replayed

- **IR-A (12 checks):** all 10 promoted artifact hashes across the chain
  re-verified; the original human expression `i want to make engine of` preserved
  verbatim in the purpose state; the Stage-10 gap state recomputed identically
  from its frozen inputs through the frozen engine.
- **IR-B (30 checks):** Stages 11–13 recomputed identically (possibility register,
  constraint state including the quantitative relation, consequence set including
  the graph version); all 22 consequence traces resolve; every non-satisfied gap
  dimension (D1, D2b, D3, D4) is addressed by at least one candidate.
- **IR-C (13 checks):** Stages 14–16 recomputed identically (69-claim evidence
  grades, authority coverage, direction); every HOLD gate is named and typed; and
  **authority sensitivity was re-demonstrated on an in-memory copy** — recording
  the owner's build decision on the single-gate D4 route flips the direction from
  `HOLD` to `ACCOUNTABLE_DIRECTION`, while the promoted state remains `HOLD`.

## Honesty boundary (per audit checkpoint 9, preserved)

A replay demonstrates internal consistency and reproducibility of the corrected
chain, **not semantic correctness**. On this chain, semantic correctness rests on
each corrected stage's engine, its detection-power record (every stage's guards
were proven able to fail by fault injection) and its in-run independent
recomputation. The rehearsals added no ontology, no requirement, no source and no
capability.

## Programme position after this record

The finite purpose-to-reality map is complete through IR-C on the corrected,
machine-executed chain: Stage 8 → Stage 9 (+ Run 2 typed) → Stage 10 v1.1 →
Stages 11–16 v1.0 → IR-A/B/C. The programme now stands at its **explicit terminal
gate**: the final-gate owner decision — a genuinely irreducible authority
decision. Stage 17 (action on reality) remains unauthorized and untouched, and
requires its own safety and execution authorization regardless of the final-gate
choice.
