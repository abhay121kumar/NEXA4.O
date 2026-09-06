# CHECKPOINT R3 — GENERAL CONVERSATIONAL INTENT — EXPECTED BEHAVIOUR

**Frozen 2026-09-05 before the R3 code change.** This is a machine-side
qualification only. It cannot close owner-open gates and does not claim the
deterministic structural fallback is general language understanding.

## Live failure opening R3

In owner session `nexa-session-1788603223.jsonl`, stroke `STK-0004` resolved
to `overlay.combined_com`. The owner then asked for the circled part's name
and tentatively suggested, "may it is seat in orange colour". NEXA discarded
the spatial reference, selected the word-matched seat, and answered as though
the conflict did not exist.

Language and a spatial reference are independent observations about what the
human may mean. Neither may silently erase the other.

## Frozen requirements

1. A tentative named suggestion (`maybe`, `may be`, `is it`, `could it be`)
   that conflicts with the current pointed/circled subject creates a visible
   ambiguity.
2. NEXA names both candidates and asks the owner to choose.
3. No explanation, purpose, authority, task or write occurs before the choice.
4. A direct request such as "explain the backrest" may deliberately replace
   an unrelated stale click.
5. Choosing a subject establishes a reference only; it never authorizes work.
6. Standing constraints survive clarification.

## Provider boundary

The interpretation request carries verbatim words, conversation history,
current purpose, standing constraints, the subject catalogue and spatial
reference. A model-backed provider may later propose a reading through the
same interface, but it may not create purpose, authority or accepted state.

## Pass condition

- The exact owner failure produces a two-way clarification, not a seat answer.
- An explicit named explanation still overrides a stale click.
- Clarification creates zero tasks and zero authority records.
- Held-out paraphrases route correctly or visibly refuse.
- Owner review remains open.

