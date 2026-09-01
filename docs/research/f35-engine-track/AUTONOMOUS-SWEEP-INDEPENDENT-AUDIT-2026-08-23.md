# Independent audit of the 23 August autonomous sweep

**Status:** SWEEP CLOSURE INVALIDATED — 9/9 ADVERSARIAL CHECKS RED  
**Audit date:** 23 August 2026  
**Audit implementation:**
`experiments/purpose-to-reality/sweep-audit/audit_sweep_v01.py`  
**Stage 17:** not started and not authorized

## Audit question

Do the retained source bytes, frozen controls, tests and replay artifacts justify the
claims that Run 2, Stages 10–16 and IR-A/B/C all closed `DEMONSTRATED`?

## Answer

No. The retained artifacts show useful mechanical prototypes, but the closure language
promotes syntactic consistency into semantic research conclusions. The existing unit
suites pass—Run 2 9/9, Stage 10 8/8, Stage 11–16 13/13—and the integration replay
reports 28 checks with zero failures. A new read-only adversarial audit then supplied
validly shaped but false inputs. All nine checks turned red.

This invalidates the closure claims. It does not show that NEXA or the underlying
research direction is impossible.

## Checkpoint 1 — authority and custody

### Finding 1.1 — sweep authority is not independently grounded

`OWNER-DIRECTION-AUTONOMOUS-SWEEP-2026-08-23.md` contains an asserted owner quotation,
but the project contains no independent receipt, event log or supplied transcript that
binds those words to the owner. The file authors its own authority and is then included
inside later control freezes. A self-referential authority record cannot authorize
Stages 10–16 or amend the required independent-recheck gates.

### Finding 1.2 — two acquisition methods are asserted, not evidenced

The three retained files have stable hashes, valid formats, expected PDF page counts
and the declared identity anchors. However, the custody manifest says the owner
downloaded R2-S01 and R2-S03 in a browser and relayed screenshots. No screenshot,
browser receipt or append-only owner event exists in the project. The bytes are
plausible and locally inspectable; their asserted owner-performed exact-URL acquisition
provenance remains unverified.

### Finding 1.3 — Run 2 independent recheck never happened

The approved Run-2 question requires one bounded independent recheck before closure.
The sweep file purported to defer it. Because the deferral authority is unverified and
no independent semantic review occurred, Run 2 cannot close `DEMONSTRATED`.

## Checkpoint 2 — Run 2 recorded reality

The mechanical verifier confirms hash identity, quote location, scan counts and corpus
composition. Its own documented meaning explicitly says it does not perform semantic
judgment.

Adversarial result:

- a real quote stating that the F-35A uses an F135 engine was paired with the opposite
  predicate, “does not use an F135 engine”;
- the verifier returned `PASS`.

Therefore its PASS cannot establish that the eleven predicates follow from their
evidence.

Manual semantic review found:

- R2A-001 through R2A-008 are materially consistent with their retained quotations,
  subject to their written source/time limitations;
- R2A-009 overstates three keyword scans. Zero hits for selected words do not prove
  the category “design-grade engine data” is absent;
- R2A-010 overstates one narrow phrase scan and document MIME composition. It cannot
  establish that no virtual working model is recorded under different language; and
- R2A-011 is an honest undetermined access/legal statement.

Correct Run-2 state:

`MECHANICALLY_GROUNDED_CONTENT — SEMANTIC_CORRECTION_AND_INDEPENDENT_RECHECK_REQUIRED`

## Checkpoint 3 — Stage 10 gap

The engine explicitly maps `NOT_FOUND_IN_APPROVED_PUBLIC_CORPUS` to
`GAP_ESTABLISHED`. The adversarial audit reproduced this with a three-source-only
absence assertion. That contradicts the Stage-10 requirement not to manufacture a gap
from missing reality.

Two live results are therefore wrong:

- **D1:** no model in three admitted documents is not proof of a real purpose-to-reality
  gap. The correct bounded result is `GAP_UNDETERMINED` unless a complete applicable
  reality scope establishes absence.
- **D2:** the evidence establishes an F135 family association and an F135-PW-100 for
  F-35A, while also stating that three aircraft variants have engine variations. It
  does not satisfy the unresolved identity **plus version plus configuration** item.
  Family identity may be supported; exact intended variant/configuration remains
  unresolved and requires purpose refinement or an undetermined result.

D3's undetermined result and D4's project-scope capability gap remain defensible, but
they do not rescue the Stage-10 closure.

## Checkpoint 4 — Stage 11 possibility discovery

The seven possibilities are authored constants in `build_chain_v10.py`. The validator
checks only allowed class labels, proposed status and resolvable IDs. It accepted
“teleport the engine by magic” when the IDs were valid.

The engine also enforces a fixed seven-class route taxonomy, despite the Stage-11
contract saying such labels must not become architectural modules. This is both a
detection failure and a vision-alignment failure.

Correct state: `NOT DEMONSTRATED`.

## Checkpoint 5 — Stage 12 constraints, mathematics and physics

The validator recalculates a relation from numbers typed into the same register; it
does not bind those numbers to the quoted source values. It accepted the invented
relation `999999 >= 1` with a valid assertion ID.

The live comparison `43000 >= 40000` is arithmetically true, but it neither evaluates
the possibilities nor demonstrates the Stage-12 mathematics/physics research question.
No formula custody, units model, operating-condition comparison, applicability model or
physics evaluation exists.

Correct state: `NOT DEMONSTRATED`.

## Checkpoint 6 — Stage 13 consequence discovery

The consequences are developer-authored constants. The validator checks only that
possibility and constraint IDs resolve. It accepted the arbitrary consequence “the
moon explodes.” No versioned relationship graph, named edge path, relevance proof or
edge-removal falsification exists—the explicit Stage-13 completion condition.

Correct state: `NOT DEMONSTRATED`.

## Checkpoint 7 — Stage 14 evidence evaluation

The evidence engine grades a whole possibility solely from the statuses of whatever
assertion IDs the possibility author attached. It ignores the relationship between the
assertion and the possibility. The nonsense magic possibility received
`ESTABLISHED_BASIS` from one unrelated `SUPPORTED` assertion.

It does not evaluate each material claim, independence, contradiction, uncertainty
propagation or evidence-class fitness. A proposal can effectively select its own
basis and thereby grade itself.

Correct state: `NOT DEMONSTRATED`.

## Checkpoint 8 — Stage 15 responsibility and authority

The validator accepts an authority row containing only `holder: OWNER` and
`consulted: true`. Scope, basis, valid time, delegation, qualification and boundary are
not required. The live register has no valid-time fields and infers a rights-holder
role from a manufacturer identity statement.

Correct state: `NOT DEMONSTRATED`.

## Checkpoint 9 — Stage 16 direction and IR-A/B/C

`determine_direction` receives the authority register but never reads it. Empty
authority and a register explicitly denying NEXA external action produced identical
`PROCEED_CANDIDATES` results in the adversarial test.

The HOLD is driven by developer-typed booleans on developer-authored consequences.
Calling it “computed, not chosen” is therefore misleading.

IR-A/B/C verify hashes, identifier resolution and recomputation through the same weak
rules. They demonstrate internal replay consistency, not semantic correctness. A
consistent chain of invalid conclusions cannot close the research programme.

Correct state: integration prototypes replay mechanically; `IR-A`, `IR-B` and `IR-C`
are not accepted research passes.

## Checkpoint 10 — history and cleanliness claims

- `CHAIN-CONTROLS-FREEZE-v1.0.json` fails now because
  `chain_engine_v10.py` and `test_chain_engine_v10.py` were overwritten for v1.1.
  The original v1.0 executable controls are not byte-preserved at their frozen paths.
- The statement that all earlier frozen artifacts remained byte-identical is false.
- `git status --short` is not clean; it contains modified and untracked sweep
  artifacts. A clean diff check is not the same as a clean worktree.
- The audit did not inspect C: because the project boundary prohibits using it for
  project evidence or context. “Nothing on C:” is therefore not accepted as verified.

## Honest programme state after correction

Still closed and preserved:

- Stage 7 bounded visible PoC;
- Stage 8 purpose formation `DEMONSTRATED`; and
- the original Stage 9 Herschel/Point-5 recorded-reality experiment
  `DEMONSTRATED` within its promoted limits.

Reopened / not promotable:

- Run 2 closure: invalidated pending semantic correction, provenance resolution and
  independent recheck;
- Stage 10 closure: invalidated;
- Stages 11–16 closures: invalidated and reset to sequential `NOT STARTED/BLOCKED`;
- IR-A/B/C: mechanical prototypes only, not accepted passes; and
- final gate: not reached.

Stage 17 remains untouched and unauthorized.

## Correct next sequence — no mixing

1. **Run 2 only:** resolve acquisition provenance, narrow R2A-009/R2A-010, issue a new
   assertion version, run detection tests, obtain the promised independent semantic
   recheck, then request owner closure.
2. **Stage 10 only:** pre-register corrected gap semantics where bounded non-find
   produces `GAP_UNDETERMINED`; separate family identity from variant/version/
   configuration; run adversarial tests; then request owner closure.
3. Only after Stage 10 closes, start Stage 11 as its own research file and experiment.
   Do not reuse the combined Stage 11–16 builder as evidence.
4. Continue one stage at a time, each with its own frozen question, independent
   semantic failure tests, result, limitations and owner promotion decision.
5. Run IR-A only after corrected Stage 10; IR-B only after separately closed Stage 13;
   IR-C only after separately closed Stage 16.

No BUILD/B1/B2/B3 choice is ready. The next valid checkpoint is Run-2 correction and
independent semantic review.

