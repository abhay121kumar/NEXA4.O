> **CORRECTED 2026-09-07: NOT EXECUTED against a real prompt interpreter. The provider returned prepared JSON; the application cannot accept ordinary language. Model access is engineering, not owner input. See PROGRAMME-STATUS-CORRECTION-2026-09-07.md.**

# Phase 4 record: prompt-to-structured-intent core — VERDICT CORE PASS, LIVE MODEL HOLD

Gate: `docs/results/PHASE4-VERIFICATION-20260907-020213.json`. Six mechanical checkpoints pass. One checkpoint is
held for owner input and is not claimed.

## What it does

Ordinary language goes in. A typed intent document comes out, carrying purpose, requested object, scale, parts,
relationships, behaviour, time expectations, assumptions, missing information, limitations and a confidence number.
The language model returns that document and nothing else: it never returns code and never returns operations on the
world. The intent library names no change set, no kernel and no transaction type, and the dependency checker enforces
that from the outside.

## Checkpoints

| Checkpoint | Verdict | How it was decided |
|---|---|---|
| Ordinary language becomes typed intent | PASS | all eleven intent fields populated from a school prompt |
| Paraphrases compare by meaning, not wording | PASS | equivalence survives order, case, spacing and confidence; a swimming pool makes it unequal |
| Invalid structured output cannot reach the world | PASS | seven injected faults each rejected with a named error |
| Assumptions are explained in ordinary words | PASS | explanation names subject, purpose, assumptions and gaps with no engineering word and no machine punctuation |
| Intent layer cannot touch the world | PASS | four forbidden names absent across the library, dependency checker clean |
| Dependency direction still one way | PASS | checker exit 0 |
| A real model produces equivalent intent for paraphrases | HOLD | needs model credentials the owner must supply |

Suite: 10 checks pass, 9 detection controls all went red as required. Full run 11 of 11 test binaries.

## The rejected faults

Missing subject, confidence outside zero to one, empty prompt (never reaches the provider at all), provider
unavailable, malformed field types, a model that wrapped its answer in markdown, and a model transport failure. Each
returns a named error code rather than a partial intent.

## Failed run preserved

`docs/results/PHASE4-FAILED-RUN-20260907-P4_10-substring-jargon-check.json`. The terminology check first compared
jargon as substrings, so it matched "struct" inside the ordinary word "construction" and failed a correct
explanation. The check was changed to compare whole words, and to reject machine punctuation separately. The change
is named in the test source beside the assertion. No assertion was weakened: the word list grew from ten to twenty
terms.

## What is not claimed

- No real language model has been called. Every test uses a substituted model whose output is controlled by the
  test. That proves the pipeline rejects bad output and compares intents by meaning. It proves nothing about how a
  real model behaves on paraphrases, which is why that checkpoint is a HOLD.
- Equivalence deliberately ignores the confidence number. Two paraphrases that mean the same thing but carry
  different confidence are treated as equivalent requests.
- Nothing here writes to the world yet. Turning intent into a plan is Phase 5 and turning a plan into world content
  is Phase 6.
