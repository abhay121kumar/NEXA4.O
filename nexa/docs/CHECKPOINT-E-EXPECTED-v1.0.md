# CHECKPOINT E — INTENT AND CAPABILITY ROUTING — EXPECTED BEHAVIOUR (frozen before implementation)

Date frozen: 2026-09-02. Owner finding, live: the owner typed
"i want to know what is the length of stool" and NEXA answered
"these words meant nothing to me: want, know, length, stool" - while its own
drawer said it holds 8 verified quantities, 3 declared and 2 named absences.
A system that cannot answer a question about a number it is holding is not a
conversation. The owner's demand: talk normally - ask, get an answer.

## The routing rule (fixed now)

Every expression routes to exactly ONE accountable operation:

- `ANSWER_FROM_EVIDENCE` - a question about something NEXA holds. READ-ONLY:
  no executor, no authority, no purpose needed. NEXA answers directly, with
  each number's STANDING (verified / declared / absent) and where it came
  from.
- `IDENTIFY_WHAT_I_HOLD` - "what is there", "what can you tell me", "what
  are the parts": NEXA lists what it holds, by name, with standing. Also the
  honest response when a question is real but its target is ambiguous: ANSWER
  with the candidates and ASK which one - never "your words meant nothing".
- `EVALUATE` / `IMPROVE` - the existing purpose loop (gap, routes, decision,
  authority, executor, verification).
- `UNSUPPORTED_CAPABILITY` - the outcome and target were understood, but this
  application has no verified action capability for it. NEXA says exactly:
  "I understood the requested outcome and target, but this application has no
  verified action capability for it yet. I am holding rather than pretending
  it was done." Recorded as HOLD - CAPABILITY_MISSING.
- `UNCLEAR` - genuinely unreadable: NEXA refuses to guess and asks, listing
  what it CAN discuss.

## Pass conditions

1. The owner's exact sentence produces an ANSWER containing real numbers
   from the catalogue with their standing - never "these words meant nothing
   to me".
2. An answer NEVER invents: a value NEXA does not hold is reported as
   missing, by name. Every answer names the evidence ids it came from and is
   recorded as an accountable answer record (a claim without a record is
   forbidden).
3. A question with an ambiguous target answers with the candidates and asks
   which - one message, not a refusal.
4. Held-out phrasings (not in source, not in fixtures) route correctly:
   asking a value, asking what exists, asking for a change NEXA cannot make,
   and a genuine evaluation request.
5. A request for a capability that does not exist (colour, size, moving
   things, text size) is an honest HOLD with the exact sentence above -
   never a silent success, never "meaningless words".
6. Read-only answers require NO authority and dispatch NO executor: proven
   by the record (no task, no authority, no result for an answer).

## Explicitly NOT in this checkpoint (recorded, not hidden)

Spatial pen and semantic object grounding (checkpoint D), presentation and
dimension change executors (checkpoint F), OS sandboxing (G). Until those
exist, requests needing them take the UNSUPPORTED_CAPABILITY path.

## Failure ledger (append-only; a failed run stays failed)

- 2026-09-02 owner live run (session nexa-session-1788343536.jsonl): FAILED —
  "i want to know what is the length of stool" produced
  "These words meant nothing to me and may matter: want, know, length,
  stool." while the catalogue held 8 verified quantities. Permanent entry.
- 2026-09-02 same session: FAILED — the human's typed message rendered as an
  empty card and NEXA's replies were scrolled out of view (ScrollToEnd ran
  before layout). Permanent entry.
- 2026-09-02 (later): machine-side assertions PASS (76/76,
  `suite-cpE-2.log`). Routing implemented in the interpreter (UNSUPPORTED
  first, then INVENTORY, then QUESTION, then the evaluate/improve cues) and
  answered by a DOMAIN-FREE composer in Nexa/Core (a test proves the
  composer's source contains no stool word). Evidence:
  - `OwnerExactQuestionIsAnswered`: the owner's exact sentence "i want to
    know what is the length of stool" routes to QUESTION, is recognised as
    a measurement question, and is answered with the real numbers (0.680,
    0.300) each carrying "verified" plus its source - and it asks which
    measurement was meant IN THE SAME message. The test also asserts NEXA
    never says "meant nothing" about it.
  - `HeldOutWordingsRouteCorrectly` (wordings absent from source and
    fixtures): "how tall is the seat?" -> answered 0.680; "what do you know
    about this workstation" -> inventory split verified / declared /
    missing; "turn the cushion blue please" -> UNSUPPORTED_CAPABILITY named
    as colour; "can you make the footrest bigger" -> UNSUPPORTED named as
    size; "is this stool suitable for a shorter operator" -> still EVALUATE
    (the answer path does not hijack the purpose loop).
  - `AbsenceIsAnsweredNotInvented`: asking for floor friction answers "I do
    not have this", names it on the record, and says NEXA will not invent
    it.
  - Live in the application (`drill-cpE-2.log`): "what is the height of the
    seat?" -> "seat height: 0.680 m (verified - custody-verified article
    v1.3, hash 6CDC61FF6478...)", recorded as an answer record with 1
    evidence id and weakest standing VERIFIED.
  - Read-only proven by construction: the answer path forms no purpose,
    requests no authority and dispatches no executor.
  - The scroll defect from the owner's screenshot is fixed (scroll after
    layout, not before).
  One test expectation MOVED and the reason is recorded in the code:
  "Paint it blue for the trade show next month" used to be REFUSED as
  unreadable and now correctly routes to UNSUPPORTED_CAPABILITY, so the
  REFUSED case was re-pointed at a sentence with no cue, no capability and
  no domain word. The expectation moved because the behaviour improved -
  not to turn a red test green.
  CHECKPOINT E REMAINS OPEN: the owner must ask their own unseen questions
  live. NOT implemented and recorded as HOLD - CAPABILITY_MISSING:
  spatial pen (D), presentation/dimension change executors and per-object
  explanation (F), OS sandbox (G).
