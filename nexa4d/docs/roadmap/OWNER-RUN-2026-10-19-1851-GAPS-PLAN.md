# Plan: the gaps the owner's run of 2026-10-19 18:51 showed (started 2026-10-19 19:05)

**Status, 2026-10-19 20:15: all of section 3 built and closed with evidence (record
`docs/baseline/OWNER-RUN-2026-10-19-1851-GAPS-RECORD.md`: chain PASSED 58 of 58 / 39 of 39, the owner's sentences 114
of 114 on six frozen homes, the frozen asking script 72 of 72). 22:10: the owner's rerun of 21:47 found three more
faults (a room's question not held, the model's "take that back" for "ground flor", a false log line), fixed; chain
PASSED again, 126 of 126. The owner's ruling is open.**

Owner, 2026-10-19 (eight screenshots and the log of the run 18:51-18:58): "see the attached screenshot and read the log
file and whichever gap is there fix that". Every gap below is in the Studio log `logs/app/run-nexa-app-20261019-185019.log`
and was reproduced through the CLI on a frozen home (`third_party/ai_agent_debugging/scratch/gaps-1851/before`), so
each lives in the shared reader, planner or change path - one fix, two roots (Studio and CLI).

## 1. The gaps, as the person met them

| # | said | NEXA did | must do |
|---|---|---|---|
| G1 | "add door in back" | "You asked to add door, but not where. ... Which floor: Ground Floor and First Floor?" | the side was said: "You asked to add a door at the back, but not on which floor. ... Which floor: Ground Floor or First Floor?" |
| G2 | "remove 1 window in front of house ground floor", "remove roof" | "NEXA cannot take a part away yet" | take the part (or the copies on that floor and side) away; ask when it cannot tell which; list what goes with it before taking it |
| G3 | "no i wanted do it, remove the roof i want to see how it look, after then i will take back" | 'I do not know the word "no"' (CLI: asked the model, 40 s, nothing) | find the instruction inside the sentence ("remove the roof"), say how it was read, act; never act on a negated clause |
| G4 | "take back" | asked the local model (40 s), which could not tell | the same as "take that back": the last change taken back |
| G5 | "take back means what ever previous recent pompt i have given you need to undo" | 'I do not know the word "take"' | the person is teaching a phrase: NEXA keeps it on this machine and reads it from then on |
| G6 | (the local model's reply) | "could not tell what you meant ... either (the model could not tell what to change either)" | one plain sentence; the model's closed form offers "remove" and "undo" too, so it can read other words for them |
| G7 | the first sentence | "starting the local model ... takes a few minutes", then "Took 0 s" | say that an answer the model gave before comes back at once, and say so when the whole build came from kept answers |

## 2. What practice says (read, not assumed)

- Deleting a host in a building model deletes what it hosts, and a destructive delete lists what goes with it and can
  be cancelled ([Autodesk, deleting levels](https://help.autodesk.com/cloudhelp/2023/ENU/Revit-Model/files/GUID-118C3D05-EE56-45DA-9A1D-00C5BB4DEC86.htm);
  [hosted elements](https://speckle.community/t/deleting-hosted-elements-e-g-doors-windows-in-revit-via-speckle/8744)).
  So: taking the Walls away first says "they hold the doors and the windows" and asks.
- Negation cannot be resolved reliably by a reader; a system should not act on it but ask
  ([negation in queries, 1998](https://ideas.repec.org/a/bla/jamest/v49y1998i8p686-692.html);
  [intent resolution with negation](https://patents.justia.com/patent/11531821)). So: a clause with "not", "don't",
  "never" before its action is never acted on.
- One question at a time, choices explicit, "yes" takes the offered sentence (the asking plan, section 2).

## 3. Design (one mechanism each; no per-sentence keywords)

1. **Taking away is the inverse of adding** (G2). The understanding records what the person took away:
   copies of a counted part on a floor and a side (`PhysicalPart.taken`, the inverse of `placed`), and whole parts with
   their relations (`PhysicalGraph.taken_away`). Where each copy of an opening stands is ONE function in the planning
   layer (`planning/opening_copies.hpp`), used by the storey planner to build and by the reader to know which window is
   "the one on the Ground Floor at the front" - so what is said and what is built cannot disagree.
2. **The gate is judged twice** (G2). A requirement that fails only because the person took its part away (the gate
   passes with the taken parts put back) is met by the person's word, said as such; completion then does not refill it,
   and the envelope does not invent an assumed roof or assumed openings in its place. A floor is not taken away (as a
   floor is not added): said plainly.
3. **The reader of removals** reads count, thing and place with the add's own pieces (count words, `levelForPhrase`,
   side words); the thing is the longest run of words that names a part. It asks which floor or side when the copies
   that match are in more than one place; it lists what goes with a part (what is in it or fixed to it) and asks.
4. **The instruction inside a sentence** (G3): when a whole sentence is not read, each clause (split at , ; . and
   "then") is tried from its first action word - the reader's own action words, nothing new - and the first clause the
   rules read is the instruction. Negated clauses are skipped. The reply starts 'Read as "..."'.
5. **Take back** (G4): "take ... back" with nothing or a pointing word between is undo, as "take that back" was.
6. **Taught words** (G5): "X means Y" - Y read with (4) to an instruction NEXA knows; X kept in
   `builds/learning/taught-words.json` (a person's runs only: scripts and Studio automation write nothing) and read
   from then on when a sentence is not read otherwise. A phrase NEXA already reads that way is said to be known.
7. **The closed form** (G6): actions "remove" and "undo" join resize, reshape, add; the reply is one sentence.
8. **Kept answers** (G7): the first reply no longer promises minutes; the build line says when every answer came from
   what the model said before.

## 4. Tests and evidence

- Unit: removal (copies by place, whole part, ask which, list what goes with it, a floor refused), the planner's copy
  places unchanged for every frozen home, the gate judged twice, the clause reader (and negation), "take back",
  teaching, the closed answer for remove/undo.
- CLI: the owner's 18:51 sentences on the six frozen homes (`qa/tools/cli-owner-run-1851.ps1`).
- Studio: the owner's 18:51 run as it must now go (P10_26).
- The full chain; the frozen asking script (72 of 72) still passes.
