# N7A — what the whole stretch did, in order

Date 2026-09-13. N7 failed: three clean 7B runs of the frozen home prompt, 8/14 each, construction gate NOT PASSED.
The owner ruled twice that this was unfinished engineering, not a decision to be asked about, and set the N7A sequence.
Each checkpoint below has its own record beside this file.

| | Checkpoint | The one sentence |
|---|---|---|
| N7A.1 | [Failure provenance](N7A1-FAILURE-PROVENANCE-2026-09-13.md) | **Its central claim is WRONG and corrected in place (2026-09-18).** The rule blocked nothing: the model named *Foundation* as a part under the *Foundation* system. It simply never proposed a wall, choosing *Siding*. Six causes, not one, still stands. |
| N7A.2R | [Claim classification](N7A2R-CLAIM-CLASSIFICATION-RECORD-2026-09-13.md), [matrix v2](SOURCE-QUALIFICATION-MATRIX-v2.md) | A source's statement now carries its **kind**. Only a universal requirement may fail an answer; a part list proposes and nothing more. |
| — | [Representation repair](N7A2R-REPRESENTATION-REPAIR-RECORD-2026-09-13.md) | A system may be a **physical aggregate**, and the answer's own shape says whether the thing itself is present. |
| N7A.3 | [Candidate pack](N7A3-CANDIDATE-PACK-RECORD-2026-09-13.md) | 68 Wikidata candidates (CC0) and 12 BOT predicate definitions (0.3.2, CC BY 1.0). It raises **nothing**. |
| N7A.4 | [Grounded completion](N7A4-GROUNDED-COMPLETION-RECORD-2026-09-13.md) | A capability declares what it needs; completion fills it by strength, and **a provider default never satisfies the gate**. |
| N7A.5 | [Completion levels](N7A5-COMPLETION-LEVELS-RECORD-2026-09-13.md) | Seven levels replace "built". A run can reach the fourth; `REFERENCE_VALIDATED` can never be awarded by a run at all. |
| — | [Diagnostic run](N7A6-DIAGNOSTIC-RUN-RECORD-2026-09-13.md) | One run of the frozen prompt with the pack on: **8/14 to 10/14**, gate from 6 unmet to 1, and **latency worse**. |

## The thread running through all of it

Each checkpoint **reduced** what NEXA is allowed to claim, and the product got better anyway:

- a retrieved part list can no longer fail an answer, so the pack cannot make a gate pass;
- an assumed part is marked as NEXA's assumption and the gate refuses to count it;
- "built" is gone, replaced by a level plus the list of what was not established;
- the one alias NEXA asserts on its own authority says so inside the pack.

## Measured

On the saved 7B answers, through the product's own `nexa build`, the gate went from 6 unmet requirements to 2.

Then one live run of the frozen prompt on the same 7B, scored by the same untouched evaluator:

| | Before | After |
|---|---|---|
| Frozen evaluator | 8 / 14 | **10 / 14** |
| Gate requirements unmet | 6 | **1** |
| Outline latency | 75 s | **165 s, worse** |
| Native test suites | | 35 of 35 pass |
| Module dependency violations | | 0 across 118 files |

The model's own pass A1 answer was identical to every earlier run. The gain came at pass A2, where the candidates were
in front of it and it chose walls, windows, doors and stairs for itself.

**The gate still does not pass, no run has been claimed as a success, and the latency cost was caused by this work.**

## What is not done

- The **completion request to the model**: a need the answer and the sources cannot meet goes straight to the provider
  default, instead of asking the model to fill it with the candidates in view.
- `CONSTRAINTS_SATISFIED` exists as a level but nothing awards it yet.
- **Latency** is the separate **N7P** track, by the owner's instruction, and none of this work may be credited to it.
