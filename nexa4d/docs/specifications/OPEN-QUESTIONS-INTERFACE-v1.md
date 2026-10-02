# Open questions — the interface between backend and frontend (v1)

**Superseded on 2026-10-02 by `OPEN-QUESTIONS-INTERFACE-v2.md`** (the owner's evidence and plain-English rulings). Kept as written.

Board cell C1-W1-FE, written 2026-10-01 before either side codes it (programme plan, Cycle 1). The backend produces the
questions (C1-W3-BE); the frontend shows them on a card and routes a typed answer back (C1-W3-FE). Neither side may add
a field without changing this note first.

## 1. Why it exists

The Week-0 baseline (`docs/results/cycle-1/week-0/BASELINE-V4.md`) refuses the frozen home in every run for the same
reason: nothing says the staircase connects the two storeys. Today the person sees that reason as a sentence on the card
and has no way to answer it. N7 is closed by the person answering (decision D1). So the refusal must become a short list
of questions, each with one sentence the person can type.

## 2. Where the questions come from (backend, deterministic, no model call)

In this order, each source skipped when empty:

1. **Construction gate** — `CompletenessGate.missing` with `missing_ids` (planning contracts, `capability.hpp`): one
   question per missing requirement.
2. **Other admission reasons** — `ConstructionAdmission.reasons` not already covered by a gate item (for example
   "1 of 10 parts are connected to nothing: staircase").
3. **Open relation questions** — `openRelationQuestions` (knowledge layer) for relations the plan still needs.

A reason that says the answer was degraded ("Required information was removed during understanding") becomes a
question of kind `degraded` with no example: the person cannot settle it by one sentence, and the card says so.

## 3. The question object

One JSON object per question, in a list ordered as in section 2. Carried on the understanding result the Studio already
holds, and saved with it.

| field | type | meaning |
|---|---|---|
| `id` | string | stable within one understanding: the gate slot id, or `admission:<n>`, or the relation question id |
| `kind` | enum | `missing_part`, `missing_relation`, `missing_size`, `refused_statement`, `degraded` |
| `about` | string[] | the ids of the understood parts the question is about, from this answer only |
| `ask` | string | one plain question in the answer's own names, for example "How does the staircase meet the storeys?" |
| `example` | string | one sentence the person could type to settle it, built from the answer's own names, for example "the staircase connects the ground floor and the first floor"; empty for `degraded` |
| `settles` | string | the admission reason this question answers, word for word |
| `answerable_now` | bool | true only when the conversation can already act on a sentence of this kind; the card must not invite a sentence NEXA cannot read |

Rules both sides keep:

- No building word is written in code; every name in `ask` and `example` comes from the answer being asked about.
- The leakage scanner (`unit_prompt_leakage`) runs over the generated `ask` and `example` texts in its tests.
- A question is never sent to the model. It is for the person.
- When admission passes, the list is empty and the card is not shown.

## 4. The frontend

- The question card lists `ask` with `example` under it, in the order given, at most five, then "and N more".
- Clicking an example puts it into the command bar; the person may edit it before sending.
- A typed sentence goes through the existing path (`Say`, which tries `amendUnderstanding` first).
- After each answer the backend recomputes the list; the card redraws from the new list, never from its own memory.
- When `answerable_now` is false, the card shows the question without an example and says the conversation cannot
  settle this kind of item yet.

## 5. Not in v1

Questions asked by voice, several answers in one sentence, questions about sizes the provider defaulted, and any model
call to phrase a question.
