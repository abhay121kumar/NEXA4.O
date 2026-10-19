# N8 record: change the home by talking (built 2026-10-03, for the owner's ruling)

Status: APPROVED by the owner on 2026-10-18 ("i N8 approve"), after their own runs of 14, 17 and 18 October and the audit and fixes of section 8. Built out on 2026-10-03.

## 1. What N8 had to do (the kill test, programme plan 2026-09-29)

> "Make the first floor 50 cm taller" changes the first-floor walls, roof, stairs and upper openings and nothing else;
> undo restores the previous world.

Found by the test and kept beside the frozen script (RAID I15): the first floor is the upper storey, so making it taller
grows its walls and raises the roof; the staircase and the first-floor windows stay where they are (only the wall over
each window grows). The stairs and the upper windows move when the GROUND floor is made taller - that sentence is in
the frozen script too, and both are tested on the built world.

## 2. What a person can now do, in plain words

1. **Change something, and only it changes.** A sentence changes the home in place: every piece it does not touch is
   the same piece in the same place (nothing is rebuilt; what you selected stays selected; "Only this" stays on).
2. **Hear what changed.** "The First Floor is now 3.5 m tall (it was 3 m). This changed the First Floor (1 piece), the
   Walls on the First Floor (16 pieces) and the Roof (1 piece). Nothing else."
3. **Take it back, put it back.** "take that back" (or the Take back button) gives back exactly the home before the
   sentence - the same content hash, every piece the same - and what NEXA understood before it; "put that back"
   returns the change. With nothing to take back, NEXA says so and nothing moves.
4. **Ask before changing.** "What would change if I make the first floor 50 cm taller?" is answered from a copy -
   "This would change ... Nothing else. Nothing has changed yet." - and the sentence is offered as one click.
5. **One floor on its own.** "Make the ground floor bigger" gives the ground floor more floor and says "The First Floor
   stays 10 m long and 8 m wide, as NEXA built it. Its height stays 3 m." "Make the walls bigger" still grows the whole
   house. A room's card shows the room's own size; its walls are as tall as its floor.
6. **A window where you say.** "add 2 window in first floor in back side of home" (the owner's own sentence of 2 Oct)
   puts two windows in the first floor's back wall and moves no other window: "They go on the First Floor, at the back."
7. **A size NEXA would not build is refused in words.** "make the first floor 50 metres taller": "The First Floor
   cannot be 53 m tall: that is too tall. NEXA builds it between 2 m and 6 m tall. Nothing was changed. Say: make the
   First Floor 6 m tall." (Before, the floor would have been built at 2.7 m, shorter, without a word.)
8. **Words the rules do not know.** NEXA asks the local model one closed question (every answer a choice from lists
   made from the home), checks the reading with the same rules and offers it as one click: "NEXA's reading of ...:
   make the First Floor 50 cm taller. Nothing has changed yet." The model never changes the home by itself and can
   never start a new thing.

## 3. How (one design, kept small)

- **A change is a difference between plans.** The plan the standing home was built from is kept; the new plan is
  compared with it piece by piece by a stable name, in one pass; a piece counts as moved only if its place in the world
  changed. Only the pieces that differ are written (`creation/plan_diff.hpp`, `synthesis.hpp: regenerate`).
- **Undo is the world's own record.** Every change keeps the numbers of the world transactions it made; taking it back
  undoes exactly those, all or none, and only when they are the newest (`transaction_log.hpp: undoGroup/redoGroup`),
  which is why the hash is exact. The revisions of what NEXA understood are a small bounded list beside it
  (`application/revision_history.hpp`).
- **Words from the plan.** Pieces are grouped by the part they belong to and the floor they stand on, all read from the
  plan itself (`creation/change_impact.hpp`).
- **Sizes the plan declares.** The builder states, per piece, which measures make its size (a floor's is its floor
  area), which measure several parts share (the floor plan: the walls are the whole, the floors its members), and the
  range it builds each measure in; the sentence reader follows those, and names no building part.
- **Threads.** Planning and the model question run as before (the closed question on a worker thread, one at a time,
  never while the model works on an understanding, waited for on close); the world is written only on the game thread.

## 4. Evidence

- Unit suite `unit_modification`, 85+ checks: the kill test on the built world (K0-K2), undo exact (U1-U6), one floor
  on its own (K3), the room's size (K4), "too tall" refused (K5), the owner's 13:04 sentences applied as differences
  equal to full builds (S1-S9), placement by floor and side (P1-P3), the words (I1-I5), the closed form (C1-C4).
- Studio automation: P10_15 (same pieces, selection and "Only this" kept), P10_16 (the screen equals a fresh drawing
  after each 13:04 sentence - red before its fix), P10_17 (take back / put back, exact hash, the screen as it was),
  P10_18 ("what would change if").
- The full chain, the frozen N7 conversation through the CLI, the frozen modification script through the CLI and in the
  real Studio, pictures at 1200x572 and 1840x980, and the 7B measurement: listed with their folders in section 6.

## 5. What is not done (for the owner to decide)

- Taking a sentence back after the app is closed and reopened (take back works for everything said while it is open).
- A storey made bigger than the one below has nothing built to hold up the part that reaches out; the lower storey's
  part beyond the one above has no roof of its own yet. Both are said in the plan's limitations, not built.
- Parts drawn as small markers (laid out nowhere yet) cannot be resized; NEXA says so and why.

## 6. Final evidence

| what | result | where |
|---|---|---|
| The full chain on the handed-over code | native 53 of 53, dependency contract 145 files 0 violations, Studio 31 of 31 | `logs/build/friday-chain-20261003-212955.md` |
| The frozen N7 conversation through the CLI | 24 of 24 turns built, world checker passes, script hash verified | `docs/results/cycle-1/week-5/cli-conversation-20261003-211539` |
| The frozen modification script through the CLI, six frozen answers | 48 of 48 (and again on the handed-over build) | `docs/results/n8/cli-modification-20261003-211559`, `-213429` |
| The frozen modification script in the real Studio, 1200x572 and 1920x1080 | 10 of 10 each, judged from the run's log; pictures beside | `docs/results/n8/studio-modification-20261003-211725`, `-211910` |
| The model's closed reading on the 7B, three runs | first question 0 of 9; clearer question 9 of 9, 12-31 s, 51-55 tokens | `docs/results/n8/ml-closed-reading-20261003-212131`, `-212629` |

Two failed runs are kept on purpose: `cli-modification-20261003-200032` (a plan judged against the understanding
before NEXA's reasoning) and `-204922` (a revision read after the history moved in memory). Both are fixed and checked.

## 7. For the owner

Your own run: open the Studio, build the home, then say the frozen sentences ("Make the first floor 50 cm taller.",
"take that back", "put that back", "Make the ground floor 50 cm taller.", "make the ground floor bigger") or anything
else; try "what would change if ...", and a sentence in your own words NEXA may not know. Then the ruling on N8, on the
kill test's physics note (I15), and on what is not done (section 5).

## 8. The owner's run of 14 October, the audit, and what was fixed

The owner ran the Studio on 2026-10-14 (log `logs/app/run-nexa-app-20261014-181743.log`, 16 screenshots) and ordered a
read-only audit of the run against this record and the plan. The audit, with every log line, screenshot, replay and
hash, is `third_party/ai_agent_debugging/scratch/n8/audit-20261014/AUDIT-REPORT-N8-2026-10-14.md`. In short:

- What the run showed working, on log and screen together: a change applied as a difference (18 changed, 108
  unchanged, 1 transaction, 17 ms), "nothing to take back", take back, put back, "what would change if", a kitchen
  added as a difference (6 added, 7 transactions), and the closed-form reading twice (the model's raw answers in the
  log, offered, never applied).
- What failed: "make it house without roof" never reached the local model. The creation path's own rule ("make it
  ..." sounds like a change to something that exists) refused it before the N8 fallback, and the reply the owner saw
  was the change reader's problem text. Through the CLI the same sentence did reach the model: the Studio and the CLI
  routed differently because the plan's one shared application function had never been built.
- What was partial: the reading took 65.2 s and 37.8 s in the Studio against 12-31 s through the CLI (the Studio drew
  at 59 fps while the model worked; an understanding is capped at 20 fps, a reading was not); the offered sentence's
  button lives only while its line is the last one.
- What the record overstated: "Studio 31 of 31" is right (31 tests, all Success, 23 clean and 8 with warnings, which
  Unreal's header counts apart); the exactness of take back in the owner's own run rested on replays and automation,
  because the Studio log carried no content hash.

Fixed on 2026-10-14 (the same day, after the audit; nothing in the frozen scripts, the evaluator or the model changed):

1. **One change path for the Studio and the CLI** (the plan's "changeByDiff / undoRevision"): a new module
   `backend/libs/revision` above application and creation - `changeByDiff` (plan, admit, regenerate in place, words,
   revision), `whatWouldChange` (on a copy), and in application `undoRevision` / `redoRevision` over a small log
   contract, plus `offerReading` (the model's reading checked on a copy). The Studio's kernel and the CLI's log each
   adapt to that contract in a few lines; both now call the same functions. Unit checks V1-V7 in `unit_modification`.
2. **A failed regeneration is undone as one**: the transactions applied before the failure go back through the log,
   so the world never holds half a change (V5, a world that refuses the third write of the kitchen).
3. **The fallback is reached**: a change sentence the rules do not read, about the thing on screen, goes to the model's
   closed reading before the creation path's own refusal; without the model NEXA says so and nothing moves. The
   interpreter marks such a sentence (`about_existing_thing`, carried through the document's JSON, controls F4I_4b-4d);
   Studio test P10_19; `-NexaNoModel` for scripted runs and tests that must never start the model.
4. **The reading is capped at 20 fps** like an understanding, restored the moment it lands (measured before and after,
   see the lines below).
5. **The world's hash is in the Studio log** after the build, every change, take back and put back ("NexaWorld: hash
   ..."), so the owner's own run shows exactness.
6. **Trials are logged as trials** ("Amendment tried on a copy", "would apply (a copy; nothing changed)").

Not changed, for the owner to decide: the offered button's life and the wording for a part rebuilt in one change (the
audit's usability items); "why?" (the N7 conversation); plan and diff still run on the game thread (17-19 ms per
change on the owner's home).

Evidence for the fixes (2026-10-14/15):

| what | result | where |
|---|---|---|
| The full chain on the fixed tree | native 53 of 53 suites (unit_modification 99 checks incl. V1-V7; interpreter controls F4I_4b-4d), dependency contract 148 files 0 violations, Studio automation 32 of 32 Success (23 clean, 9 with warnings) incl. P10_19 | `logs/build/friday-chain-20261014-235818.md`, `builds/ue/automation/index.json` |
| The reading's speed, same harness, same sentence, the owner's own home (hash 17409414421443886839, 132 pieces) | old build 65.8 s at 96 fps and 32 % CPU; new build 35.5 s (55 tokens both) | `third_party/ai_agent_debugging/logs/app/reading-before-20261014-224644.log`, `reading-after-owner-home-20261015-000251.log` |
| "make it house without roof" in the real Studio with the model, the owner's home | the rules refuse, the model is asked (log line "asking the local model ..."), answers in 32.9 s with no measure, NEXA says "The local model could not tell what you meant by ... either ... Nothing has changed."; world untouched | `third_party/ai_agent_debugging/logs/app/reading-roof-20261015-001452.log` |
| The frozen modification script through the refactored CLI, six frozen answers | 48 of 48, script hashes verified | `docs/results/n8/cli-modification-20261015-001628` |

The owner's runs of 15 and 17 October (log `logs/app/run-nexa-app-20261017-073052.log`) proved the fixes above in their
own hands - the take-back hash equal to the build's, the roof sentence reaching the model - and showed six older gaps,
all fixed on 2026-10-18 at the owner's word ("all but don't commit anything"):

1. An open question about an opening the model put in a floor offered the model's own statement as the button, which
   could never settle it; the walls the openings go in must be solid parts (`wallsFor`), so the button now offers "the
   Windows is in the Walls" (open_questions Q9).
2. The floor NEXA adds from a stated count was called "Level 2" and listed under the first system; it is now named as
   the storey above ("First Floor") and stands in the system of the model's own floor (level_completion 5b; the
   realisation decision ids follow the new names).
3. A sentence the rules cannot read while the home is still a sketch was answered with the one word NEXA did not know;
   it is now answered with the state of the home and its open questions, and that answer stands (Studio P10_20).
4. A misspelt new part ("chiminey") was added as an unknown block on the ground floor; a word a letter or two from one
   NEXA knows is now offered back ("Did you mean a chimney? Say: add chimney in roof"), nothing is added, and a part
   the roof CONTAINS stands on the roof (relation_amendment P4b).
5. "What would change if" on something already so says "nothing that is built would change. The home is already that
   way." and offers nothing (unit_modification V8).
6. The offered sentence's button lives while it is the newest offer and the home is as it was when offered, not only
   while its line is the last; a part removed and added in one change is said as "rebuilt (64 pieces become 1)"; "why?"
   is answered from the last refusal in its own words (Studio P10_19).

Evidence for the six: chain `logs/build/friday-chain-20261018-224540.md` PASSED (native 53 of 53, dependency contract
148 files 0 violations, Studio automation 33 of 33 incl. P10_19 and P10_20); the frozen modification script through the
CLI 48 of 48 (`docs/results/n8/cli-modification-20261018-224443`). Not yet run by the owner in the Studio.

Found on the way, not fixed, for the owner: the Studio automation tests save the frozen home into the application's own
`Saved/understandings/last.json` (every applied sentence saves there), so a chain run overwrites the owner's last home.
The owner's home of 14 Oct was restored from the audit's copy; the overwritten file is kept beside it
(`audit-20261014/last.json.overwritten-by-automation-20261014-2359`). The tests should write under their own folder.
