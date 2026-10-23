# Record: the owner's run of 2026-10-21 22:28 (fixed 2026-10-21, for the owner's ruling)

The run: `logs/app/run-nexa-app-20261021-222851.log`, transcripts `logs/runs/20261021-222925`. The model's answers came
from the answer cache, so the run is replayed with no model: the understanding is frozen as
`qa/tests/fixtures/owner-20261021-chimney-windows/understanding.json`, beside the run's transcripts. The CLI replay is
`third_party/ai_agent_debugging/scratch/run-1021/owner-repro.ps1`. It gives the same replies and the same world hashes as
the Studio log. Before the fix the replay is in `.../run-1021/before`, after the fix in `.../run-1021/after`.

## 1. What the owner met

| the owner said | NEXA answered | what was wrong |
|---|---|---|
| add one more chimini on the roof | "Added a chimini on the Roof. There are now 2 chiminis. Nothing that is built changed." | two counted, one built |
| you are saying wrong i said one more means total 2 chiminis but in the 4d model only 1 showing | "... is not kept. Say it as an instruction, for example: ... means take that back." | a complaint read as teaching a phrase |
| add 4 window on the first floor at the front | "They go on the First Floor, at the front. This changed the Walls on the Ground Floor and the First Floor ..." | two of the four went to the back and the left; the ground floor's door and window moved |
| add 50 windows on the first floor at the front | "Added 50 windows ... Still not built; 2 questions are still open." Then "construction refused: openings_non_overlapping: overlapping: window#22 and window#24 on walls_2/east_1 ..." and "the thing needs fitted precision to work" | applied to what NEXA knows, then refused in the solver's words; the home was left a sketch with those words as questions |
| good i am checking that how you respond | "NEXA does not know those words, so it is asking the local model ..." | the 7B model was started for a sentence that asks for nothing |
| take back | took back "add 4 window ..." | the 50 windows had not been made, but the sketch on screen said otherwise |

## 2. Where the gaps were (read from the log and reproduced through the CLI before any change)

| gap | the mechanism at fault |
|---|---|
| G1 one chimini built for two | the envelope built one block per part standing on the roof and never read the part's count (`storey_envelope.hpp`, the on-roof loop) |
| G2 a complaint taken as teaching | `readTeaching` (`sentence_reading.hpp`) treated any "X means Y" as teaching, even when nothing NEXA can do was in Y |
| G3a the person's windows moved to other sides | the solver's overlap repair moves what does not fit on a run to another run of the same storey. It did not know which openings a person had placed on a side (`storey_solver.hpp`) |
| G3b the ground floor moved for a first-floor change | the same repair spread every run of the home again, not only the run that broke a rule. Its spacing formula differs from the planner's, so untouched runs moved |
| G3c 50 windows: no plain answer | the plan was refused with the solver's rule names and plan keys. The cap of 24 copies dropped NEXA's own windows without a word. Nothing said how many would fit |
| G3d the home left a sketch | a refused change fell through to the N7 path (preview, then a final build refused, then questions). The understanding kept the 50 windows. Only a refused removal restored the home (2026-10-19) |
| G3e "fitted precision" asked | the open questions listed every requirement the provider left out, including a soft one the admission does not count as a reason |
| G4 the model started for nothing | any sentence the rules did not read went to the model, whatever it held |
| G5 a refused add learned as "act" | the record of adds wrote "stood to the end -> example of act" for the refused 50 windows (Studio and CLI) |

## 3. The fix (mechanisms; no keyword, no category)

- **G1, roof copies.** `ConstructionPlan` now carries `counts`, filled by the storey planner. The envelope builds one block per copy: keys `<part>#2` and names `<name> 2`, as for windows.
  - Each part's first block keeps the place a single block always had. Further copies take the next places: the east slope's three, then the west slope's. A flat roof has three rows of three.
  - Copies the roof has no place for are handled by `fitOnRoof`. A count the person gave is refused in plain words. A count the model gave is built up to the places, and the plan says how many were left out.
- **G2.** `readTeaching` teaches only when something NEXA can do follows "means". Otherwise the sentence is read like any other.
- **G3a.** `Opening.placed_by_person` is set from the one copy-placing rule (`placeOpeningCopies`, `CopyPlace.placed`). The repair still spreads such an opening along its run, but never moves it to another side. When the run cannot hold it, it stays past the run's end, so the plan is refused.
- **G3b.** One per-run check (`openingIssues`) serves both the evaluation and the repair. The repair now touches only runs that break a rule.
- **G3c.**
  - The solver says its reasons in plain words: "window 13 and window 14 do not fit on the front of the First Floor".
  - The cap of 24 refuses a person's count instead of dropping copies: "the most NEXA builds of the window is 24, and 60 were asked for".
  - When a change's plan is refused, the shared change path (`nexa::revision::changeByDiff`, used by both the Studio and the CLI) finds how many of what was added would build (`what_fits.hpp`). It tries the same sentence with a smaller number on a copy (read, planned and admitted exactly as the change would be) and halves the range until it finds the largest that builds. No capacity rule of its own exists.
  - The reply: "Only 2 more windows fit there, so NEXA has not added 50. Nothing has changed. For example: add 2 windows on the first floor at the front." That sentence is offered, so "yes" makes it.
- **G3d.** In the Studio, any change whose plan is refused now gives the understanding back as it was, as a refused removal already did. The N7 path (sketch and questions) remains for a refusal by the gate, where a question can be answered.
- **G3e.** A requirement nothing provides becomes a question only when the selection is not Supported, as the admission already judged.
- **G4.** `worthAskingTheModel` asks the model only when the sentence names something of the thing, or holds a word of changing: an action, a size, a shape, a material, a colour, or a slip of one. Otherwise the reply says back what was said and what NEXA found: 'NEXA found nothing to change in "good i am checking that how you respond": it asks for nothing to be changed and names no part of this Two-Storey Family Home, so nothing has changed. You can add a part, ... For example: make the Foundation 2 m long.' The Studio and the CLI use the same function.
- **G5.** A refused add is settled without an example, in the Studio and the CLI. Nothing was built, so it says nothing about asking or acting.

## 4. Evidence

| what | where | result |
|---|---|---|
| the owner's sentences before the fix, through the CLI | `third_party/ai_agent_debugging/scratch/run-1021/before/converse.txt` | the Studio's replies, word for word |
| the same after the fix | `third_party/ai_agent_debugging/scratch/run-1021/after/converse.txt` | see section 5 |
| unit suite on the owner's frozen home | `qa/tests/unit/change_fit_tests.cpp` (new, 24 checks) | 24 of 24 |
| Studio | `NexaExperienceTests.cpp` P10_29 (new): the owner's sentences on the frozen answer, the home kept, "yes" makes the two that fit on the First Floor only, the model not asked, take back | passed (section 6) |
| the suites around the change | storey_solver, removal, modification, construction, construction_gate, open_questions | passed before the chain |
| the frozen asking script | `qa/tools/cli-asking.ps1` | 72 of 72 (`docs/results/asking/cli-asking-20261021-234910`) |
| the owner-run script | `qa/tools/cli-owner-run-1851.ps1` | 126 of 126 (`docs/results/asking/cli-owner-run-1851-20261021-234914`) |

## 5. The owner's sentences after the fix (CLI, the frozen answer)

| said | reply |
|---|---|
| add one more chimini on the roof | Added a chimini on the Roof. There are now 2 chiminis. This added the chimini (1 piece). Nothing else. |
| you are saying wrong ... only 1 showing | not a teaching. The sentence names the chiminis, so the local model was asked (31.5 s, CLI); its reading "add 2 chimini" was offered and not applied |
| add 2 windows on the first floor at the front | applied; the change touches the First Floor only |
| add 4 window on the first floor at the front | Only 2 more windows fit there, so NEXA has not added 4. Nothing has changed. For example: add 2 windows on the first floor at the front. |
| add 50 windows on the first floor at the front | Only 2 more windows fit there, so NEXA has not added 50. Nothing has changed. For example: add 2 windows on the first floor at the front. |
| good i am checking that how you respond | NEXA found nothing to change in "good i am checking that how you respond": it asks for nothing to be changed and names no part of this Two-Storey Family Home, so nothing has changed. ... (no model started) |
| take back | Taken back: "add 2 windows on the first floor at the front". The home is as it was. |

## 6. The full chain

The final run is `logs/build/friday-chain-20261021-234622.md`: **PASSED**.
- Native: 61 of 61 suites, among them unit_change_fit with 24 of 24.
- Dependency contract: 0 violations.
- Studio: build exit 0 and automation 42 of 42, P10_29 among them.

The runs before it, in order:
1. `-231706`: P10_29 failed, though every expectation in it held. The product logs a refused build of the thing as an Error, and Unreal's automation counts any logged Error. The test now declares the two expected admission errors, as P10_19 and P10_20 do.
2. `-233241`: passed.
3. Then the frozen asking script failed 6 of 72, all six on its negative control: "yes" said when nothing was asked must be said back. The model check's reply now quotes what was said: 'NEXA found nothing to change in "yes": ...'. This is the owner's rule that NEXA says plainly what it did not understand.
4. `-233807`: passed.
5. `-234622`: passed again after one more line, which settles only the refused sentence's own add.

**The dependency contract's file count.** It rose from 161 to 276. The checker uses `Get-ChildItem -LiteralPath ... -Include *.hpp`, and Windows PowerShell ignores `-Include` with `-LiteralPath`. So it counts every file under `machine-learning/` and `frontend/`, now including the language track's data files. Only `#include` lines are read, so the violations are unaffected. Seen, not changed.

**The frozen asking script, compared with its run at 11:13.** Its "yes" turn (two windows at the back of the First Floor, a fourth and fifth there) used to change "the Walls on the Ground Floor and the First Floor (16 pieces), the door on the Ground Floor ...". It now changes "the Walls on the First Floor (10 pieces) and the window on the First Floor (3 pieces) ... Nothing else." This is the same fault as the owner's, and it is gone (G3b).

## 7. Not done, and seen but not changed

- Parts placed inside a storey as markers (`cp.placed`) are still one marker per part, whatever the count. Only the roof was named.
- More than six things on a pitched roof (nine on a flat one) is refused when the person asked for them. The places are this provider's, not a measured capacity.
- `nexa converse` writes a turn's `decided` field on the previous turn's record (`backend/cli/nexa_cli.cpp`, the add's decision is written before its own line). No script reads it. Seen, not changed.
- A refused change whose gate refused it (a question the person can answer) still takes the N7 path: a sketch with the question. That was not part of this run.
