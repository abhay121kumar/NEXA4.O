# CHECKPOINT R1 — REPAIR THE CONVERSATION CONTRADICTION — EXPECTED BEHAVIOUR

**Frozen 2026-09-05, BEFORE any code change.** Anti-infinite-loop rule 2.
The owner's roadmap wording for R1 is reproduced as requirements here and
is not edited.

## The defect being repaired (diagnosed, not guessed)

The owner's screenshot: after typing `a`, NEXA says

> You picked option A...

and then, in the same reply,

> I am not going to pretend I read that: STRUCTURAL_FALLBACK-v2 could
> neither map any word to the domain nor classify the intent; interpreting
> this would be a guess.

**Cause, located in the source.** The word `a` on its own maps to nothing
and classifies as nothing, so the interpreter sets
`Standing = Refused` with that `RefusalReason`
(`NexaIntentInterpreter.cpp`, the standing block). The option-pick
override then replaces the target, the value and the restated outcome —
but **not** `Standing`, **not** `RefusalReason`, **not** `Assumptions`,
**not** `Ambiguities`. The panel therefore prints the pick and the refusal
together.

The existing test asserted only that "You picked option A" appears and
that the stage becomes `AwaitingJudgement`. **88/88 passed with a
user-visible self-contradiction in the product.** That is why this
checkpoint requires NEGATIVE assertions.

## Required behaviour after selecting an option (R1, verbatim)

1. NEXA states the exact selected option.
2. No structural-fallback refusal.
3. No claim that `a` was unmapped.
4. No stale ambiguity from the preceding prompt.
5. NEXA asks for judgement before authority.
6. No task is dispatched before authority.

## The frozen expected transcript

Given an offer of A/B/C for the footring height, and the human types `a`:

```text
You                a
NEXA               What I think you want: You picked option A: set the
                   footring height to 0.580 m - the highest it goes. So
                   you want the footring height set to 0.580 m.
NEXA               I am assuming: you picked option A from the list I
                   offered, so I did not interpret your words - I read the
                   letter of an option I had already stated.
NEXA               I am assuming: still in force from earlier: from your
                   own words [EXP-nnnn]: "<the protect clause>"
NEXA               Is that right? ACCEPT if it is, CORRECT it if not, or
                   say you cannot tell yet.
```

Nothing else. In particular NONE of these may appear:

- `I am not going to pretend I read that`
- `could neither map any word`
- `STRUCTURAL_FALLBACK` (the pick was not word-matched, so claiming it was
  is a false statement about NEXA's own reasoning)
- `This could be read more than one way`
- `These words meant nothing to me`
- any `EV-` evidence id

## What MUST still survive a pick

- **The human's standing constraints.** A protect clause stated earlier
  stays in force and is still said aloud. Dropping it while "cleaning up"
  the reading would be the worse bug: it is how a system succeeds by
  breaking something it was told to keep.
- **Every stage.** Understanding → the human's judgement → authority →
  task → verification → acceptance. A pick is an ANSWER, not an
  instruction to act.

## Edge cases frozen now (each becomes an assertion)

| # | input while A/B/C are offered | required reading |
|---|---|---|
| 1 | `a` | option A |
| 2 | `A` | option A (case-insensitive) |
| 3 | `option b` | option B |
| 4 | `the second one` | option B (ordinal) |
| 5 | `c` where C is "leave it as it is" | no loop, no authority, no task, nothing written |
| 6 | `a bit higher` | **NOT a pick.** A bare letter inside a longer sentence must never be read as a choice — "a" is an ordinary English word. Read normally instead. |
| 7 | `set it to 0.40` | **NOT a pick.** A fresh instruction replaces the offer. |
| 8 | `z` (a letter that was not offered) | **NOT a pick.** No option matches, so the words are read normally; NEXA never rounds a letter to the nearest offer. |
| 9 | a pick when no offer is standing | read normally; there is nothing to pick |

## Required tests — negative as well as positive

- the exact screenshot flow: offer, then `a`;
- for each edge case above, positive assertion on what NEXA *did* read;
- **negative assertions** that none of the forbidden phrases above appear
  anywhere in the reply;
- the stage is `AwaitingJudgement`, and `State().Tasks().Num() == 0` —
  nothing dispatched before authority;
- the standing constraint is still present after the pick.

## Pass condition (R1, verbatim)

- Exact screenshot flow passes.
- Unseen option letters and lower/upper case pass.
- **Owner confirms the transcript is understandable.** — machine tests do
  not close this; rule 5.

## Failure ledger (append-only; a failed run stays failed)

- 2026-09-05 FAILED, found by the owner from one screenshot, not by the
  88-test suite: the pick reply contradicted itself (see above). The suite
  had no negative assertion, so it passed. Recorded before the fix.

---

## Result of the fix (2026-09-05)

**Cause removed at the source.** The pick now replaces the WHOLE reading:
`Standing` becomes CONFIDENT (a pick is the most certain reading NEXA can
have - it is an answer to a closed question NEXA itself asked),
`RefusalReason` and `Ambiguities` are cleared, and the assumptions are
REBUILT rather than cleared - the false "I read your words with
STRUCTURAL_FALLBACK-v2" claim is replaced with the truthful "you picked
option B from the list I offered, so I did not interpret your words",
while every standing constraint is preserved.

**Live transcript, from the application (drill r1-drill, step 32):**

```text
You     b
NEXA    What I think you want: You picked option B: set the footring
        height to 0.050 m - the lowest it goes  [but then: her feet hang
        unsupported (floor 330 mm away; the footring is 280 mm too low)].
        So you want the footring height set to 0.050 m.
NEXA    I am assuming: you picked option B from the list I offered, so I
        did not interpret your words - I read the letter of an option I
        had already stated
NEXA    I am assuming: still in force from earlier: from your own words
        [EXP-0011]: "without making stability worse?"
NEXA    Is that right? ACCEPT if it is, CORRECT it if not, or say you
        cannot tell yet.
```

That matches the frozen expected transcript. The refusal is gone, the
constraint survived, judgement is asked before authority, and no task
exists.

**Tests: 91/91 pass** (`r1-run1.log`), with three new tests whose
assertions are mostly NEGATIVE:

- `R1.PickNeverContradictsItself` - for `a`, `A`, `option b` and
  `the second one`: asserts the pick is stated, asserts the truthful
  assumption is present, and asserts NONE of the six forbidden phrases
  appear; asserts stage is AwaitingJudgement and `Tasks().Num() == 0`.
- `R1.ABareLetterInASentenceIsNotAPick` - `a bit higher`, `set it to 0.40`
  and `z` must NOT be read as picks.
- `R1.LeaveItAloneRunsNoLoop` - `c` confirms in plain words, creates no
  task, and returns to listening.

Verified from the run log that none of the three took a skip branch.

**A second defect fixed while freezing the edge cases:** a bare letter was
matched anywhere in the utterance, so `a bit higher` would have been read
as "option A". A bare letter now counts only as the WHOLE utterance;
`option b` and `the second one` may appear inside a sentence.

## Status

**R1 machine-side COMPLETE. NOT CLOSED.** Its own pass condition requires
the owner to confirm the transcript is understandable. Rule 5: machine
tests never override an owner verdict.
