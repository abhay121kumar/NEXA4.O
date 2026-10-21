# Engineering plan: the question NEXA asks before it builds (started 2026-10-19, after N10)

**Status corrected 2026-10-19 22:40 (owner's review): the learned decision is a narrow prototype trained mostly on the
rule's own answers; it is not the learning layer, which is the pre-N11 learning checkpoint
(`PRE-N11-LEARNING-CHECKPOINT-PLAN-2026-10-19.md`).** **Status, 2026-10-19 17:40: steps 1-4 and 4b built and closed with evidence (record `docs/baseline/ASK-NOT-GUESS-RECORD-2026-10-19.md`: chain PASSED 57 of 57 / 38 of 38, the frozen asking script 72 of 72, the decider trained from 820 examples giving every ruling back); step 5, the owner's own run and ruling, is open.** (Earlier, 16:40: steps 1 and 4b built - the reader asks, the pending question is answered, the learning unit and the ask decider stand (57 of 57 native suites, the decider gives 20 of 20 rulings back); steps 2-4 evidence in `docs/baseline/ASK-NOT-GUESS-RECORD-2026-10-19.md`; step 5, the owner's run, open.)**

Owner, 2026-10-19: "if I say anything and it is not meaningful and questionable to ask - for example here I said
'add 2 windows' - then NEXA should ask: where? ground floor, first floor, any other particular position? That is the
heart of NEXA." And the standing rulings: evidence wins, NEXA asks only what it cannot work out (2026-10-02); every
question says what was asked, what NEXA found and the one thing it needs, in plain words (2026-10-02); the person's
correction is for genuine ambiguity, never a substitute for NEXA's reasoning. My own mistake that this plan repairs
is written in `N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md` (2026-10-19): I made NEXA guess a place to be fast, and
tested the guess.

## 1. The sentences this plan is judged by (the owner's own, frozen)

| said | today | must be |
|---|---|---|
| "add window 2", "add windows 2" | two windows "in the Walls - the only place it can go" (the Ground Floor, a side NEXA chose) | a question: which floor, and which side |
| "add 2 window at 1st floors" | "Added 2 windows at the Floors" (the part named Floors, on the Ground Floor) | the First Floor; then: which side? |
| "add 2 window at 2nd floor" | the same | the second storey from the ground is the First Floor, said so; then: which side? |
| "first floor, back" (the answer) | "I do not know the word first as something to do" | the two windows on the First Floor at the back, and the card says so |
| "yes" to the example NEXA offered | taken (N10) | taken |
| "add four windows in the walls" (N7, frozen, approved) | one on each side of a storey, applied | unchanged: four windows name the four sides |
| "add 2 window in first floor in back side of home" (N8, frozen) | applied, placed | unchanged |
| "put a chimney on the roof" (N7, frozen) | applied | unchanged: one roof, nothing to ask |

## 2. What practice and research say (read before designing, not assumed)

- Ask one question at a time; narrow the question; make the choices explicit; when context resolves the ambiguity, do
  not ask ([Google conversation design, questions](https://developers.google.com/assistant/conversation-design/questions)).
  Explicit confirmation only where a mistake is costly or hard to undo ([confirmations](https://developers.google.com/assistant/conversation-design/confirmations?hl=en)).
- A dialog knows which required values are still missing and elicits one; the person answers with the value or with
  a whole sentence; "yes" inside that dialog confirms, outside it means something else
  ([Alexa dialog management](https://developer.amazon.com/en-US/blogs/alexa/alexa-skills-kit/2018/05/build-advanced-alexa-skills-confirm-what-customers-want-with-dialog-management),
  [dialog interface](https://developer.amazon.com/docs/custom-skills/dialog-interface-reference.html)).
- Ask when a wrong guess is costly and the intent is genuinely unclear; language models recognise ambiguity but
  rarely ask, which is the failure to design against ([Clarify when necessary](https://aclanthology.org/2025.findings-naacl.306/),
  [Act or clarify](https://awesomepapers.io/ai-agents/papers/2602.02843), [Knowing but not showing](https://awesomepapers.io/ai-agents/papers/2605.25284)).
- A builder asks the client closed, specific questions ("how many windows per side of the house?") and gets answers;
  open briefs stall ([brief to design](https://archipro.com.au/article/from-brief-to-design-r-architecture),
  [a staff report's window count request](https://detroitmi.gov/sites/detroitmi.localhost/files/hdc-staff-reports/2021-12/%2321-7612-481_2522%20W%20Boston%20-%20Full%20Staff%20Report%20Part2.pdf)).

## 3. The human and the business view

A homeowner says "add 2 windows" to a builder. The builder does not cut two holes in a wall of their choosing; a
window in the wrong wall costs a day to undo. They ask one thing: "Which floor, and which side?" - naming the floors
the house has and the four sides - and take "first floor, back" as the answer. They do not ask what they can see: one
roof for a chimney, one floor in a bungalow, four windows for four sides. NEXA cannot move a window yet (N8 changes
sizes, adds parts; it does not move them), so a wrong wall costs the person "take that back" and the whole sentence
again: the guess is the expensive path, the question the cheap one. Five seconds of question against a minute of
redo, every time, for every person who will ever type a sentence to NEXA.

## 4. The mechanism (one design, in the layers that exist)

- **What must be known before an added part is applied** (the amendment reader, `understanding_amendment.hpp`, the
  add branch): the count (asked already when a plural has none), the host, and for an opening the floor and the side.
  The reader's decision, in order, with the evidence it uses:
  1. one floor in the home -> the floor is known;
  2. the floor said, in words or digits ("first floor", "1st floor", "2nd floor", "upstairs", "ground") -> known; a
     name that matches a floor wins; an ordinal with no floor of that name is the storey counted from the ground, and
     NEXA says so ("the 2nd floor from the ground is the First Floor");
  3. the host named and the count equals the number of sides ("four windows in the walls") -> one on each side, said;
  4. the side said ("at the back", "on the north side") -> known;
  5. anything still missing -> **ask**, one question, with what was asked, what NEXA found (the floors by name, the
     sides), the one thing it needs, and an example sentence that would apply: "You asked to add 2 windows, but not
     where. This home has a Ground Floor and a First Floor, each with a front, a back, a left and a right side. Which
     floor, and which side? For example: add 2 windows on the first floor at the back." Never "the only place it can
     go" when there is more than one place.
- **The pending question** (`application/pending_ask.hpp`, shared by the CLI and the Studio as N8's change path is):
  `PendingAsk { sentence; missing (floor, side, count); floor_choices; side_choices; example }`, produced by the
  reader as part of `Amendment` and held by the composition root until the next sentence. `answerAsk(pending, said)`:
  "yes"/"ok" -> the example; a short answer -> the floor (name, ordinal, digits, "upstairs", "ground"), the side
  (front/back/left/right/rear/north...) and a count found in it, folded into the original sentence ("add 2 windows" +
  "first floor, back" -> "add 2 windows on the First Floor at the back") and read again; still missing -> the next
  question, never two at once; a sentence the reader reads as an instruction of its own -> the question is dropped and
  the sentence read as new. What is placed is recorded on the part as N8 does (`placed {count, level, side}`) and the
  planner honours it; nothing new is built for placement.
- **The card:** the question is the reply (a refusal in colour, as today), the example is its button, "yes" takes it
  (N10). The log says `NexaAsk: "<sentence>" needs <floor, side>; offered "<example>"` and `NexaAskAnswered: "<said>"
  read as "<completed sentence>"`.
- **What is not asked, and why:** anything the rules in section 1 of `OPEN-QUESTIONS-INTERFACE-v2.md` settle; one
  floor; one roof; four windows for four sides; a size change (already asks the measure when unclear).

## 4b. The decision is learned from examples, not written as rules (owner, 2026-10-19, during the work)

Owner: "Don't hard code everything ... let a program learn relationships from examples ... instead of manually
writing every decision rule, you train a model to learn a useful relationship from the examples ... wherever it is
required you can add the rules ... store locally one mathematical unit that performs calculations ... input layer,
hidden layers, output layer ... provide examples, calculate a prediction, measure the error, adjust the parameters,
repeat."

- **The unit** (`backend/libs/learning/`, foundation only): a small dense network - an input layer for the numbers,
  hidden layers that apply a weighted sum and a bend, an output layer that gives class scores or values - with the
  training loop the owner described (predict, error, adjust by gradient descent with momentum, repeat over rounds, a
  share of the examples held out so the report says how it does on what it never saw). Parameters and examples are
  JSON documents on D:. It knows nothing of homes or sentences. Unit tests prove it learns a line and an exclusive-or
  from examples, saves and reads back, and the error falls over the rounds.
- **Where it decides, and where rules stay.** Rules stay for what is fact and regulation: an opening needs a wall of
  some floor on some side to be built; a floor said by its order is that floor; four windows named into the walls are
  the four sides; a part cannot go in itself. The learned unit decides the judgement call the rules cannot: given what
  the sentence said and what the home is, **ask or act** - and, when acting, which fill is the likely one. Its inputs
  are measurements the reader already has, turned into numbers by one function (no words in the model): how many
  were asked, whether the count was said, how many floors the home has, whether the floor was said, whether the side
  was said, whether a host was named, whether the thing is an opening, whether it already exists, how many copies
  stand, how many sides a host has, whether the count equals the sides. Its outcome: a score for each of ask / act.
- **The examples** (`backend/assets/learning/ask-decider-examples.json`): the owner's rulings as known outcomes - the
  sentences of section 1 with ask/act - and every conversation turn NEXA records from now on (`builds/learning/
  ask-decider.jsonl`, one line a turn): an add that was applied and then taken back is an example of "should have
  asked"; one applied and left standing, of "act". `nexa learn ask-decider` trains from both files, prints the
  report, and writes the parameters (`backend/assets/learning/ask-decider.json`, shipped with NEXA); the Studio and
  the CLI load them at start and fall back to the rules' own decision when the file is missing.
- **Honesty about the score.** The decider's score is logged on every add (`NexaDecide: ask 0.93 / act 0.07`); when the
  model and the hard rules disagree, the rule wins and the disagreement is logged, so the examples file can be fed.

## 5. The steps

| step | lane | deliverable | done means |
|---|---|---|---|
| 1 | BE | the reader's decision (floor, side; ordinals in digits; the storey by order, said), `Amendment.ask`, `pending_ask.hpp` (`answerAsk`); the learning unit (`learning/network.hpp`, `training.hpp`, unit `learning_tests`) and the ask decider (`application/ask_decider.hpp`, its examples and parameters, `nexa learn`) | unit `asking_tests` on the frozen home: the eight sentences of section 1 give the replies of section 1; "first floor, back" after the question places two windows on the First Floor at the back; a new instruction drops the question; the N7/N8 suites unchanged (P1 of modification_tests rewritten to assert the question, as the mistakes file requires) |
| 2 | CLI | `nexa converse` holds the pending question between sentences; frozen `ACCEPTANCE-ASKING-HOME-v1.json` (+ sha256) with the section-1 sentences as turns and answers; `qa/tools/cli-asking.ps1` on the six frozen answers | 6 of 6 |
| 3 | FE | the Studio holds the pending question; the card shows the question with its example button; `NexaAsk`/`NexaAskAnswered` lines; Studio test P10_25 walks the owner's own chain | P10_25 green; pictures at 1200x572 and 1920x1080 of the question and the answer |
| 4 | QA/DO | the chain; the record `docs/baseline/ASK-NOT-GUESS-RECORD-2026-10-19.md`; roadmap note; commit message (owner commits) | chain PASSED; record written; one report |
| 5 | owner | the owner's own run and ruling | theirs |

## 6. Not in this work

Moving a part ("put the window at the back instead"); taking a part away; questions for anything but adding a part
(sizes and shapes already ask what they need); a question that offers a drawing to click on (the card's words and
buttons are the interface).
