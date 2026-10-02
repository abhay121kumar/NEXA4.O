# Open questions: the interface between backend and frontend (v2)

Supersedes `OPEN-QUESTIONS-INTERFACE-v1.md` (2026-10-01). Written 2026-10-02 after three owner rulings that changed
what a question is allowed to be:

1. **Evidence wins.** NEXA reasons with what it knows and asks only what it cannot work out. "Ground floor and first
   floor" needs no question. "Level A / Level B" does. "Put a door in the wall" is obvious. "Something between the two
   rooms" is not.
2. **Plain words.** A question says what NEXA found and the one thing it needs, in short plain English, in the answer's
   own part names. It never uses the words role, level, circulation, gate, storey or admission.
3. **N7 is the whole correction loop.** The person asks, NEXA builds as well as it can, the person looks and says
   what is wrong or missing, and NEXA rebuilds. Questions come only from what is still genuinely open; they are never
   a way to make the person finish NEXA's work.

Board cells: C1-W3-BE (the backend produces the questions), C1-W3-FE (the card shows them), C1-W4-FE (the card redraws
after every answer). Neither side may add a field without changing this note first.

## 1. Before any question: what NEXA settles itself

These are worked out and never asked (`backend/libs/application/include/nexa/application/derivations.hpp`):

- a part named like a floor ("Ground Floor") is a floor. The head word decides, so "Ground Floor Rooms" are rooms.
- floors whose names carry an order (ground, first, second) stand in that order. A model statement that says the
  opposite is removed, and the removal is said plainly.
- with exactly two floors, a staircase joins those two.
- a staircase the request needs (people use the upper floor) is worked out by NEXA, not assumed.
- in a thing with floors, a part named as a door or a window is an opening ("Windows" the model called equipment).
- an opening the answer placed nowhere, when there is exactly one wall part, is in that wall (the owner's own example:
  "put a door in the wall" is obvious).
- a circle of "holds up" statements, where each part would carry itself, is broken where NEXA can tell which way is
  up: a roof is at the top, a foundation at the bottom, floors in their named order. The model's statement whose
  supporter stands highest is removed. A circle NEXA cannot rank is asked, with the circle named in plain words.
- a part the model gave the role of a floor, whose name is only floor words with no number ("Floors", "Floor Slabs"),
  is what the floors are made of, not a floor, when the floors the request names are already there. Any other extra
  floor ("Mezzanine Floor") is asked about.

An answer is marked as having lost information only when something was removed or could not be read. A fault the
model would not correct, with nothing removed, stays open: NEXA settles it by the rules above or asks about it.

What the person says is never overridden by any of these.

## 2. Where the questions come from (backend, deterministic, no model call)

`openQuestions(understanding, outcome, admission)` in `backend/libs/application/include/nexa/application/open_questions.hpp`,
called after every final build that admission refuses. The sources come in this order:

1. **The construction gate's missing needs.**
   - A part NEXA only guessed (`provider_default`). The question asks whether the thing should have it, and the
     example asks for it. Asking for a guessed part is the person's statement of it (`amendAddImpl`).
   - What a way between floors joins, when there are more than two floors.
   - What an opening is in.
   - What holds up the top floor.
2. **The understanding's own faults, as admission finds them.**
   - A part connected to nothing.
   - An opening in nothing.
   - Two statements that contradict.
   - More floors than were asked for. The example names the odd one out: a floor whose name carries no floor number,
     else the last one ("the Mezzanine Floor is a room"; "the Floors are slabs" when the name is only floor words).
3. **What one sentence cannot settle.**
   - An answer that had to lose information.
   - A plan that failed.
   - Something no NEXA capability builds.
   - A hard constraint that does not fit.

A reason two sources share is asked once.

## 3. The question object

| field | type | meaning |
|---|---|---|
| `id` | string | stable within one understanding: `gate:<slot>`, `fault:<code>:<part>`, `build:<n>`, `degraded` |
| `kind` | enum | `missing_part`, `missing_relation`, `refused_statement`, `degraded` (v1's `missing_size` is not produced) |
| `about` | string[] | ids of the understood parts it is about, from this answer only |
| `ask` | string | what NEXA found, then the one question, for example "The answer has no door, so NEXA put one in the Walls as a guess, and a guess does not count. Should the home have this door?" |
| `example` | string | one sentence that settles it, in the answer's own names, for example "add the door in the Walls"; empty when no sentence can |
| `settles` | string | the admission reason it answers, word for word |
| `answerable_now` | bool | true only when `example` was tried on a copy of the understanding and applied |

Rules both sides keep:

- **Every example is tried before it is offered.** The backend runs it through the amendment reader on a copy of the
  understanding. If it would not apply, it is dropped, `answerable_now` is false, and the log says why. The card never
  invites a sentence NEXA cannot read.
- **No building word is written in the question code.** Every part name comes from the answer. The plain words for
  what a part is (floor, room) come from the construction vocabulary (`planning/vocabulary.hpp`). A source scan in the
  tests enforces this.
- **No jargon reaches the person.** The tests scan the generated `ask` and `example` texts for role, level,
  circulation, gate, storey, admission and the provenance names. The answer's own part names are excluded from the
  scan.
- A question is never sent to a model. It is for the person.
- When admission accepts, the list is empty and no question is shown.

## 4. The frontend

- NEXA's questions are lines in the conversation: one column at the left of the screen, beside the thing and never
  over it, holding every line said and answered this session, newest at the bottom, with the box the person types in
  at its foot and the steps above it while the model works (owner ruling 2026-10-02: one place to read and to type, as
  in a messaging app or the Claude terminal; nothing NEXA says is shown anywhere else, so no size of screen can hide it
  - the owner's screen hid the whole question card below the steps). Each question carries its `example` as a button,
  "Say: ...".
- Clicking the button sends the sentence as if the person had typed it; it appears as theirs, and NEXA's answer
  follows. A question's button stays while the question is open and goes when it is settled, so after an answer the
  remaining questions are not asked again.
- A typed sentence takes the existing path (`Say`, which tries `amendUnderstanding` first). Replies to added parts,
  counts, places, what a part is, and a part the thing does not have are final: never handed to the world-level
  conversation, and never the start of a new thing. A near miss ("make the roop flat") is answered with the part meant
  and the sentence to say, offered as the same kind of button. A sentence typed while the model is still working is
  answered with that, and "stop" stops the run. Taking a part away ("remove the roof") is refused plainly and the part
  named ("The Roof stays; you can change its size or shape instead"). A kind word ("good nexa", "thanks") is answered
  in kind, never refused. A change of size is read by one mechanism whatever the words: "make the walls bigger",
  "increase the height of the walls by 0.5 m", "add 0.5 m to the height of the walls", "raise the height of the walls
  to 3 m", "reduce the width of the door by 10 cm", "make this taller" (about the selected part). Quotation marks
  around a sentence are not part of it.
- The person's own questions (2026-10-02, the owner's 13:04 run). A sentence that asks - a question mark on a sentence
  that does not start with something to do, or an asking first word - is answered from what NEXA knows and how it
  built the thing, and is never applied: "there are six windows?" is "No: there are 8 windows, in the Walls. To have
  six, say: there are six windows", with that sentence as the button (tried first). A part's name alone ("chimney") is
  described, with one sentence to say about it. A word one or two letters from one NEXA reads ("biger") is answered
  with the word meant and the corrected sentence as the button, tried first. An answer is drawn as NEXA's ordinary
  line, never as a refusal, and the part asked about is selected so its card is beside the answer.
- A change of size starts from the size NEXA built when nothing was said, and a measure another part decides is
  answered with the part to change ("The Walls' height comes from the floors ... Say: make the Ground Floor taller").
- The conversation and the cards beside it can be read whole: each is widened by dragging its edge, A- and A+ set the
  text size, "Full view" gives the conversation the column, "Copy" and "Save" keep all of it.
- After each answer the backend rebuilds and recomputes the list; the conversation follows the new list, never its own
  memory.
- When `answerable_now` is false, the question is a line with no button.
- What NEXA understood, part by part, is one click away ("Show the parts", at the top of the conversation) and opens on
  the right; it is not shown by default. Its banner
  follows the build: "Built from what NEXA understood. A rough first version: sizes are guesses, nothing is measured"
  once admission passes, "A rough sketch, not built yet" before that. No banner or reply uses "gate", "coarse" or
  "concept".

## 5. Not in v2

- Answering by "yes" (an answer with no sentence would need the card to remember which question it was).
- Several answers in one sentence.
- NEXA asking about sizes (the person asking "how big is the window" is answered, above).
- Taking a part away (a change to a built home: N8).
- Any model call to phrase a question.
