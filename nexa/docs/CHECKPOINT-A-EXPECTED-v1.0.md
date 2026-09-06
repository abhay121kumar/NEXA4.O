# CHECKPOINT A — INPUT INTEGRITY — EXPECTED BEHAVIOUR (frozen before implementation)

Date frozen: 2026-09-02. Owner finding: typing a real sentence containing an
apostrophe ("i don't know the name of the stool part...") opened Unreal's
Gameplay Debugger over the product; the Slate input box is disconnected from
the input-protection mechanism; product hotkeys can fire while typing.

## Expected behaviour (pass conditions, fixed now)

1. Typing NEVER activates an Unreal debug system. The Gameplay Debugger is
   not merely re-keyed or recoloured - it is disabled in the product
   runtime, so no keystroke can reach it.
2. While the conversation input box has keyboard focus, NO camera control,
   product shortcut or debug binding fires: not Space, R, F, N, Tab,
   A/D/W/S, F2/F3/F5-F9, PageUp/Down, or the apostrophe. Focus of the box
   IS the typing state - the protection engages from Slate focus itself,
   not from a separate mode key.
3. Controls are restored only after focus leaves the input box.
4. Punctuation and non-ASCII input survive exactly: the expression record's
   verbatim words are byte-identical to what was typed, including
   apostrophes, quotes, and non-English characters.
5. The complete submitted text equals what the human typed - nothing
   truncated at the first special character.

## Required tests (one exact-failure, one unseen wording)

- EXACT: the sentence `I don't know what this part is` (the owner's failure
  class, apostrophe included) reaches the accountable state verbatim.
- UNSEEN: a different sentence with heavier punctuation and non-ASCII
  content (quotes, comma, question mark, an accented word) reaches the
  state verbatim.
- STRUCTURAL: the project definition proves the GameplayDebugger plugin is
  disabled for this product (a source/config scan test, so re-enabling it
  is a visible test failure, not a silent regression).
- WIRING: focusing the input box sets the typing-protection state; leaving
  it clears it (asserted at the subsystem level, where the viewport client
  reads it).

## What machine tests cannot prove here (owner walkthrough required)

OS-level keystroke routing through the real window. The final word on
checkpoint A is the owner typing the exact failing sentence into the live
application and seeing the full sentence appear with no debugger, no camera
motion, and no shortcut firing.

## Failure ledger (append-only; a failed run stays failed)

- 2026-09-02 owner live run: FAILED — apostrophe opened Gameplay Debugger;
  full sentence never reached NEXA as typed. This entry is permanent.
- 2026-09-02 (later): machine-side assertions PASS (72/72 suite,
  `suite-cpABC-final.log`): GameplayDebugger plugin DISABLED in
  NexaStool4D.uproject (structural test GameplayDebuggerIsDisabled;
  uproject sha now 58AD5223B0B3C1DDD43557CFD74459733D6A447CCE244686CCD768B9BED091F5,
  recorded as a 9th freeze mismatch); Slate input focus now drives the
  typing-protection state and the viewport swallows unconsumed keys while
  it holds (wiring tripwire test); Escape releases focus and restores
  controls; the exact sentence `I don't know what this part is` and an
  unseen unicode sentence round-trip store->disk->replay byte-identical
  (PunctuationSurvivesVerbatim). CHECKPOINT A REMAINS OPEN until the owner
  types the failing sentence into the live application and sees the full
  sentence, no debugger, no camera motion, no shortcut.
