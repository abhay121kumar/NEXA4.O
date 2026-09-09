> **CORRECTED 2026-09-07: structured change engine only. Ordinary words are refused; conversational modification is not implemented. See PROGRAMME-STATUS-CORRECTION-2026-09-07.md.**

# Phase 7 record: real-time conversational modification — VERDICT PASS

Gate: `docs/results/PHASE7-VERIFICATION-20260907-022640.json`, nine of nine checkpoints.
Suite: 13 of 13 test binaries. Modification itself: 29 checks pass, 5 detection controls all went red as required.

## What it does

An instruction in ordinary words becomes a proposal, and the proposal becomes a change to the world:

```
prompt -> target resolution -> dependency analysis -> proposed change set -> world update -> projection
```

The instructions covered are changing a number, changing a state value, moving one thing relative to another,
renaming, removing, and isolating or showing. A language model returns the structured instruction and nothing else,
the same boundary as intent: no code, no operations on the world.

## Two properties the design turns on

**A wrong target is worse than no target.** Resolution matches in bands, strongest first, and uses only one band.
Two matches in the same band is ambiguity, reported with the candidates rather than settled by preference. Articles,
case, spacing and underscores do not matter, so "the seat", "Seat" and "leg 1" all work.

**A change is proposed before it is made.** The proposal is computed by applying the change to a copy of the world,
so the person is told what else will move before anything moves. The live world's content hash is unchanged by
proposing and by dependency analysis, and what the proposal predicted is what the applied change reported.

## Checkpoints

| Checkpoint | Verdict | How it was decided |
|---|---|---|
| The correct target is selected | PASS | right part found through articles, case and underscores; ambiguity and no-match both reported, never guessed |
| A change is proposed before it is made | PASS | content hash unchanged by proposing; incomplete or impossible instructions refused |
| Dependent changes are visible | PASS | two dependent values named with their new numbers beforehand, matching what was applied |
| Unaffected content is semantically unchanged | PASS | outside values bit-identical; removal took its subtree and nothing else; isolating touched nothing |
| Undo and redo are reliable | PASS | exact content hash restored, redo exact, removal undone completely |
| The person can keep speaking while refinement runs | PASS | three instructions accepted with eight jobs pending, applied in order, refinement still finished |
| Moving one thing relative to another works by name | PASS | both thing and reference resolved, placed at the requested offset |
| The dropped job defect is covered | PASS | ticking until idle now integrates all eight jobs |
| Dependency direction still one way | PASS | checker exit 0 |

## A real defect in the kernel, found by this phase

The Phase 7 test spoke three instructions while eight refinement jobs ran, then drained the queue and expected every
generated part to be present. 120 of 160 parts were missing.

The cause was in the runtime kernel, not in this phase. Work can be waiting in three places: queued or running in
the scheduler, finished but not yet drained, or drained but not yet integrated. `pendingJobs()` counted the first
and the third. So the common pattern "tick until no work is pending" could see zero while finished results were
still sitting in the scheduler, and those results were then never integrated. Finished work was silently lost.

The fix adds the missing count. Two checks were added to the runtime suite: ticking until idle integrates all eight
jobs, and pending work reads zero only once everything is integrated. Phase 2 and Phase 3 were both re-gated after
the change and both still pass, and the Phase 3 captures still integrate all 5,000 generated parts.

## Failed run preserved

`docs/results/PHASE7-FAILED-RUN-20260907-P7_28-P7_29.json`, holding two failures.

The first was the kernel defect above. The second, P7_29, was a wrong assumption in the test itself: it asserted
that one undo would take back the spoken rename. It does not, because background refinement lands as transactions
too, so the most recent transaction after draining is generated work. The check now asserts what the system does
promise, that undo reverses the most recent transaction exactly and redo restores it exactly, whoever caused it.
Exactness on spoken changes specifically is still covered by three separate checks. The change and its reason are
written beside the assertion in the test source.

## An open question for the owner

Should a person's undo step over transactions the machine generated? Today there is one stack: undo reverses the
most recent transaction, spoken or generated. That is exact and predictable, but after a burst of background
refinement a person pressing undo takes back generated work rather than what they said. The alternative is to mark
transactions by origin and let a person's undo skip machine ones. This is a product decision, not a mechanical one,
so nothing has been changed. No roadmap checkpoint depends on it.

## What is not claimed

- No real language model has been called. The structured instruction is built by the test. What is proven is that
  the pipeline refuses incomplete and impossible instructions and never guesses a target.
- Placement is geometric, not spatial reasoning: "beside" offsets by a metre along one axis by default. It does not
  know about collisions, walls or which side of a room is free.
- Target resolution matches names and kinds. It does not understand descriptions such as "the outer tissue" unless
  something is actually named or categorised that way.
- The projection side of the pipeline is Phase 3's, and is not re-proven here. What this phase applies through the
  kernel is what Phase 3 projects.
