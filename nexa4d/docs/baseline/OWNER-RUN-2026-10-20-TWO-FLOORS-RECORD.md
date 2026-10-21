# Record: the owner's run of 2026-10-20 07:17, "create two floors house" (fixed 2026-10-21, for the owner's ruling)

The run: `logs/app/run-nexa-app-20261020-071521.log`, transcripts `logs/runs/20261020-071547`. The model's answer is frozen
as it came, so the case is replayed without the model: `qa/tests/fixtures/owner-20261020-two-floors/understanding.json`
(and the nine request/response transcripts beside it).

## 1. What the owner met

- "create two floors house" -> after 11 minutes of the model: "Not built yet. NEXA has 2 questions for you: The answer
  does not say what the Windows is in. Is it in the Walls? ... the Doors ... Is it in the Walls?" - and a one-storey
  sketch on screen.
- "i said two floors but you make 1 floor onyl why?" -> "No: there is 1 floors, on the Structural Frame."

## 2. Where the gaps were (read from the log and the transcripts, reproduced through the CLI before any change)

| gap | what the log shows | the mechanism at fault |
|---|---|---|
| G1 the hosting question NEXA already had the answer to | the parents pass (transcript 003) says `windows -> walls_2`, `doors -> walls_2`: the model put them IN the Walls. Hosting is judged by an `opens_through` relation only (`hostsOf`), so the gate said "not said to open through a wall", the bounded question went to the model (no answer), then to the person | `derivations.hpp` derived hosting from attachment never (N7R.1, right) and from the parent never (wrong: a parent is "mounted in or on", which for an opening in a solid part is hosting) |
| G2 one storey for "two floors" | the model answered ONE part "Floors" with the role level (transcripts 002, 005). Completion added a "First Floor" beside it in the final build, so the understanding had a storey called "Floors" and one called "First Floor"; but the final was refused by G1, so the one-storey sketch (planned without completion) stayed on screen | no rule read "Floors" as the two floors asked for; `completeDemands` adds storeys beside it rather than reading the plural as the aggregate |
| G3 "there is 1 floors" | the question found the part named "Floors", count 1, and answered about that part | `answerAbout` had no reading of "the floors" as the storeys themselves |
| G4 after G2's fix, the new First Floor had no load path | nothing carried the storey NEXA made, so the gate asked "what holds up the First Floor?" | the answer said the Structural Frame supports "the floors": what carries the floors carries each floor |

## 3. The fix (two derivations and one answer; no keyword, no category)

- **Rule 1b** (`derivations.hpp`): an opening whose parent is a solid part (structural element or unknown role, never a
  storey or the floor structure) and that nothing hosts opens through that parent, provenance derived, source "the
  answer put it in the Walls". Attachment alone is still asked, never rewritten (N7R.1 stands).
- **Rule 0e** (`derivations.hpp`): when the request fixes N > 1 floors and the answer's only floor is one part whose name
  means the floors themselves ("Floors", "Storeys", "Levels"; `vocabulary::meansTheLevels`) with no number and no
  ordinal, that part is the N floors in one word: it becomes the lowest storey by its plain name (its id kept, so the
  rooms the answer put on the floors stay on it), the other N-1 storeys are made beside it named by their place from
  the ground, and what the answer said carries the floors carries each of them. Said in plain words:
  "The answer gave one part 'Floors' for the 2 floors you asked for. NEXA made them Ground Floor and First Floor; what
  the answer put on the floors is on the Ground Floor." The inverse case (floors named and a "Floors" part beside them)
  is rule 0d, unchanged.
- **The floors question** (`understanding_amendment.hpp`, `answerAbout`): a question with "floors" (storeys, levels)
  is answered with the storeys there are: "Yes: there are 2 floors: the Ground Floor and the First Floor."
- Both derivations run where every derivation runs: in the understanding pipeline after the roles land (so the sizes
  milestone build already carries them), in `reasonInto` before every plan with completion, and in the planner's own
  plan (so even a sketch shows two floors).

## 4. Evidence

| what | where | result |
|---|---|---|
| the frozen answer through the CLI, before the fix | `nexa build` | gate NOT PASSED: "every opening hosted by a wall"; "the request asks for 2 stacked levels; only 1 were represented"; 2 questions |
| after the fix | `nexa build` on the same fixture | gate PASSED, 2 storeys, 0 unresolved, no question; `nexa converse`: "Yes: there are 2 floors: the Ground Floor and the First Floor."; "add 2 windows on the first floor at the back" placed and built |
| the derivations on the frozen answer and the cases they must leave alone (a count someone stated, no count in the request, two floors already; an opening in a car body is hosted, one put on a storey or in the floor structure is not, attachment alone is not) | `qa/tests/unit/derivation_tests.cpp` F0-F4 (new, 19 checks) | see section 5 |
| one gate test re-fixtured: its unhosted window is now put on a storey, since one put in a wall is hosted and one placed nowhere goes in the only wall | `construction_gate_tests.cpp` G3 | 28 of 28 |
| the suites around the rules | relation_amendment 139 of 139, level_completion 39 of 39, asking, removal, completion, planning_service, realisation, construction | passed |
| the Studio: the frozen answer loaded, built as two storeys with no question, the two floor questions answered, a window placed on the first floor | `NexaExperienceTests.cpp` P10_28 | see section 5 |

## 5. The full chain

`logs/build/friday-chain-20261021-111149.md`: **PASSED** - native 60 of 60 suites (unit_derivation among them, 19 of 19),
dependency contract 160 files and 0 violations, Studio build exit 0 and automation 41 of 41, P10_28 among them. The first
chain (`friday-chain-20261021-105004`) passed the Studio 41 of 41 and failed one native suite, unit_application: its
A16 test (2026-10-02) expected the hosting question for a door the model had put IN the walls - the very case of this
run - and now expects the hosting derived from the parent, the attachment kept as stated. The CLI acceptance scripts on
the chain's build: the frozen asking script 72 of 72 (`docs/results/asking/cli-asking-20261021-111319`), the owner-run
script 126 of 126 (`docs/results/asking/cli-owner-run-1851-20261021-111324`).

## 6. Not done

- The names NEXA gives the floors are the convention's (Ground Floor, First Floor). A person who says "two floors" and
  means to name them otherwise says so afterwards, as before.
- The model's own confusion (one part for two floors; parents given but hosting not) is not sent back to the model; NEXA
  reasons it out, as the vision says, and says what it did.
