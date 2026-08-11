---
name: retro-check-previous-experiments
description: PROCESS RULE — every new experiment must re-check earlier experiments against the new logic, update them with proof, and explain why the scenario was missed; thresholds must be derived dynamically, never hardcoded
metadata:
  type: feedback
---

Nandha, 8 August 2026: *"When we keep experimenting, the next thing you need to check with
previous experiments — that they are also correct on this logic or not. If not, then update
there also with attached valid proof and evidence, and why at that time Claude you did not
able to think about this scenario. Because you need to write the test case for each
scenario. And make sure don't do cheating, brute force, write anything — it should be
dynamic."*

## The rule

1. **Retro-check.** Every new theory/experiment must be turned back on the earlier ones:
   does the new logic invalidate, weaken, or leave a gap in what was already concluded?
2. **Update with proof.** Where an earlier conclusion no longer holds, amend that report
   with the measurement that shows it — not an opinion, a run.
3. **Explain the blind spot.** State *why* the scenario was not considered at the time.
   Usually it is a structural assumption shared by every earlier suite, and naming it is
   more valuable than the individual fix.
4. **A test case per scenario.** Each retro-check gets its own assertion, not a paragraph.
5. **Dynamic, never brute-forced.** Generate the case grid programmatically from parameter
   spaces; derive thresholds from measured controls rather than typing constants. A suite
   full of literal expected values is the hardcoding offence in another costume.

## Known structural blind spot (found 8 Aug 2026)

Every suite up to REPR modelled the human as a **memoryless evaluator** — a scoring
function that never improves. No suite had a learner that accumulates skill across
sessions. So no earlier result could have captured perceptual learning, resistance as
information, or intuition calibrating to a lying representation. When a whole family of
experiments shares an assumption, it is invisible from inside any one of them.

Related: [[experiment-process-order]] · [[test-before-you-assert]]
