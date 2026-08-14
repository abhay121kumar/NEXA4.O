# Stage 7 C3 role-assignment record

**Status:** ASSIGNED — authoring may begin under held-out custody  
**Date:** 11 August 2026

## Assignments

| Role | Assigned identity | Readiness evidence | Boundary |
|---|---|---|---|
| Truth-set author | TA-01 (`/root/truth_author_ta01`), OpenAI GPT-5 family | clean-context declaration; seven permitted public controls verified; no conflicts declared | may read S01-S10 and author held-out truth artifacts; must not inspect evaluated NEXA output or implement, tune or debug NEXA |
| Evaluation custodian | EC-01 (`/root/eval_custodian_ec01`), OpenAI GPT-5 family | clean-context declaration; C2 corpus 14/14 and C3 public controls 18/18 verified; no conflicts declared | controls held-out paths, validation and hashes; reports only aggregate status and hashes to implementation-side Codex |
| Human acceptance-independent reviewer | Abhay | Route H declaration and targeted-panel review readiness accepted | personally judges prepared evidence panels without delegating judgment to AI; opens originals when necessary |
| Implementation side | Codex, current context | authored public controls and disclosed corpus-curation exposure | must not open populated truth rows, expected answers, held-out prompts, or reviewer findings |

## Information-flow rule

TA-01 may send truth content only to EC-01. EC-01 may report to the implementation
side only file identities, byte lengths, hashes, row counts, category counts,
validator results, and gate status. Neither actor may quote or summarize expected
answers to the implementation side.

Any accidental exposure is recorded immediately in the exposure register and may
invalidate the affected role separation. No evaluated NEXA run is authorized by
this assignment.

## Start condition

TA-01 must first inspect every page or governed section of all ten semantic PDFs
without opening `SOURCE-INDEX.md`. Only after EC-01 records completion of that
independent discovery pass may the index be supplied for locator reconciliation.
The legacy `.txt` sidecars are prohibited as evidence.
