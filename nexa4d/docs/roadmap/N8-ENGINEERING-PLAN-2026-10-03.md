# N8 engineering plan: change the home by talking (Cycle 2, started 2026-10-03)

**Status, 2026-10-18: N8 APPROVED by the owner.** Before that, 2026-10-14: the owner's run of 14 Oct was audited (record, section 8); the audit found one step-5 failure
(the model fallback hidden behind the creation path's refusal), the plan's shared application functions not built,
no rollback of a failed regeneration, and the reading uncapped; all four fixed the same day; N8 waits for the owner's
run of the unrun steps and the ruling.** The 3 Oct status ("all six steps built and closed") stands corrected by that
section. The record: `docs/baseline/N8-CHANGE-THE-HOME-BY-TALKING-RECORD-2026-10-03.md`.

Owner, 2026-10-03: "start N8 ... finish the cycle, checkpoint roadmap of N8 engineering development ... check the
dependency of the code ... multithreading, no deadlock, design pattern, SOLID ... test each scenario ... check each step
and layer that the previous working feature still works". This plan is that roadmap. The AI agent follows it step by
step and marks each step done in the tracker with its evidence. The rules in `N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md`
apply to every step.

## 1. Done when (the kill test, programme plan 2026-09-29)

> "Make the first floor 50 cm taller" changes the first-floor walls, roof, stairs and upper openings and nothing else;
> undo restores the previous world.

Measured on the built world, never on the plan alone. **What is physically so (found by the test on 2026-10-03):** the
first floor is the upper storey, so making it taller grows its wall pieces by 0.5 m and raises the roof by 0.5 m; its own
level does not move, so the staircase from the ground floor and the first-floor windows stay where they are, and only
the wall over each window grows. The kill text's "stairs and upper openings" move when the **ground** floor is made
taller: that sentence is tested too (the ground-floor walls taller; the first-floor walls, windows and roof 0.5 m
higher at the same size; the staircase reaching the raised floor from the same foot). In both, the foundation and the
pieces not named are the same entities in the same places; "take that back" gives back the previous world with the
same content hash. Test: `qa/tests/unit/modification_tests.cpp` (K0 to K2, U1, U2).

## 2. What N7 left for N8 (the starting point)

1. Every change rebuilt the whole home from scratch (every piece a new entity; the selection and the camera had to be
   kept by name).
2. No way to take a sentence back.
3. Nothing shown before a change is made.
4. A window asked for "on the first floor at the back" went where there was room.
5. "Make the ground floor bigger" grew both floors; a part drawn as a marker ignored a size said for it; the kitchen's
   card showed the whole house's size.
6. Sentences were read by hand-written rules only (risk R4).
7. Small: the sketches that cannot be built yet were logged as `Error`; "Only this" (isolation) was dropped by a rebuild;
   the gable leaves a small open corner under the eaves.

## 3. The mechanism (one design, five lanes)

The understanding is the single source of truth; a plan is derived from it; the world is derived from the plan. N8 adds
three things between them and changes nothing in that order:

- **Revisions.** Every accepted sentence makes a new revision of the understanding (the graph, the sentence, the time).
  `RevisionHistory` (application layer) holds them with a cursor. Undo moves the cursor back; redo forward. Nothing
  else in the application remembers "what changed": the revision does.
- **A plan diff.** The last plan that reached the world is kept with its key-to-entity map (the synthesiser's state).
  A new plan is compared to it by plan key: added, removed, changed (name, parent, geometry, material, placement,
  state), unchanged. `PlanDiff` is a value (creation layer, pure, no world access), so it can be computed on a worker
  thread, tested on its own, and shown before anything moves.
- **Applying a diff.** Unchanged entities are left alone (same ids: the selection, the camera, isolation all stay by
  themselves). Changed entities get one transaction of component updates through the kernel's existing ops. Removed
  entities are removed. Added entities are created by the existing synthesiser seeded with the kept key-to-id map (it
  already skips what exists). Every transaction of one change is recorded under the change's revision, so **undo is the
  kernel's own transaction log undone as a group**, which restores ids and content exactly (that is how the hash test
  can be exact), plus the revision cursor moved back.
- **Impact before action.** The diff in plain words, grouped by understood part: "This changes the first-floor walls,
  the roof, the staircase and 4 windows (31 pieces). Nothing else." It is a line in the conversation with one button,
  "Change it"; the person can also just say the next thing, which applies it (a second sentence is consent). The owner's
  rule stands: one column, plain words, no ids.
- **Targeted sizes.** The planner already lays each level out from its own height, so a level's height change moves
  exactly what stands on it. For a size that today has one value for the whole house (the footprint), the planner
  gets per-level values with the house's as the default, so "make the ground floor bigger" can widen one floor and the
  diff shows the others unchanged. Rooms get a layout of their own (a share of their floor), so a room's card shows the
  room's size.
- **Placement by floor and side.** An opening asked for on a floor and a side is recorded with that floor and side in
  the understanding (the person's words), and the planner's layout honours them; what is not said stays the convention.
- **Sentences: rules first, the model as a fallback in a closed form.** When the rule reader does not understand a
  sentence about the thing on screen, the local model is asked one bounded question with every answer an enumeration
  (verb, part id, measure, amount, unit, place), checked against the understanding, and then handed to the same rule
  path. Never free text; never a new thing started by accident (the N7 rule).

Threads and state: the model, the plan and the diff run on the worker thread as today (`UnderstandingFuture`); the
world changes only on the game thread through `Kernel->submit`, as today; the diff and revisions are values handed
across, never shared mutable state; no new locks. SOLID: `PlanDiff` and `RevisionHistory` are new, single-purpose
types; the synthesiser, the kernel and the amendment reader are extended by use, not modified in meaning; the Studio and
the CLI both go through the same application functions (`changeByDiff`, `undoRevision`), so the CLI tests prove what the
Studio does.

## 4. The steps (Cycle 2's six weeks, done in order, each closed with evidence)

Each step ends with: the full chain (`devops/build/friday-chain.ps1`, every native suite, the dependency contract, the
Studio automation), the frozen N7 conversation through the CLI (24 of 24 turns must still build, hash-checked script),
and, for a step that touches the Studio, pictures at 1200x572 and 1920x1080 read corner by corner.

| step | lane | deliverable | done means (tests) |
|---|---|---|---|
| 1 | BE | `PlanDiff` (creation): diff of two plans by key, with changed paths; `applyDiff` (application): unchanged kept, changed updated, removed removed, added created through the synthesiser; the last plan and state kept per world | unit: a diff of a plan with itself is empty; a height change diffs exactly the expected keys; applying a diff leaves unchanged ids and hashes equal; applying then its reverse restores the hash; the frozen home's 14 N7 turns applied by diff build the same worlds as the full rebuild (content equal) |
| 1 | QA | the kill-test instruction frozen with its hash (`qa/tests/prompts/ACCEPTANCE-MODIFICATION-HOME-v1.json`) and the kill test as a unit test on the built world (section 1), red on the old code | the test exists and is red before step 2, green after |
| 2 | BE | targeted sizes: per-level footprint with the house's as default; a level's height change moves what stands on it and nothing else; rooms laid out within their floor. How (3 Oct): each storey carries its own plan size when it states one; the plan marks the floor plan as SHARED by the storeys (the walls and the foundation are the whole), so one storey made bigger leaves the others at the size they were built at and says so, and the walls made bigger carry every storey; a floor's or a room's "size" is its floor plan (bigger is more floor, its height is "taller"); a room is the parent of its own partitions; and the plan declares the range it builds each measure in, so a size it would not honour ("50 metres taller") is refused in words instead of silently replaced | kill test green: first-floor pieces +0.5 m, ground floor unchanged by id and geometry; "make the ground floor bigger" changes ground-floor keys only and says "The First Floor stays 10 m long and 8 m wide, as NEXA built it. Its height stays 3 m."; the kitchen's built size is its laid-out room (K3, K4); a size outside the built range is refused with "too tall" and nothing changes |
| 2 | FE | the Studio applies changes by diff: no `NewWorld` on a change; selection, camera, isolation stay by themselves (the N7 keep-by-name code becomes a fallback only); what is on screen after a change is what a fresh projection of the same world shows (a changed entity's descendants are drawn again: their world place moved with it) | Studio automation: after "make the first floor 50 cm taller" the selected ground-floor piece keeps its id; the actor count changes by the diff's count only (P10_15); after each of the owner's 13:04 sentences every actor stands where a fresh projection puts it, none left coarse (P10_16) |
| 3 | BE | `RevisionHistory` + undo/redo: "take that back" / "put that back" restore the previous revision and undo the change's transactions as a group; the CLI gets `nexa undo` | unit: undo after the kill sentence restores the exact content hash; redo re-applies it; undo past the first revision says so plainly; save and reopen keeps the revisions |
| 3 | FE | Take back / Put back on the Parts tab work for understood things; the conversation says "Taken back: <sentence>. The home is as it was." | Studio automation: undo restores the hash and the card |
| 4 | BE | impact before action: the diff said in plain words, grouped by part and floor, with the count, ending "Nothing else."; "what would change if ..." answers without changing. As built (3 Oct): the frozen modification script, approved with the kill test, has a change APPLY at once and its reply name what it changed ("This changed the First Floor (1 piece), the Walls on the First Floor (16 pieces) and the Roof (1 piece). Nothing else."), so that is what a change does; asking first is "what would change if ...", answered from a copy, nothing moving | unit: the words for the kill sentence name the first floor's walls and the roof, not the ground floor, and end "Nothing else."; the ground-floor sentence names both floors' walls, the staircase and the roof; no plan key or code word reaches the person (I1-I4) |
| 4 | FE | the reply line after a change; "what would change if ..." answered, its sentence offered as the existing one-click suggestion (no new button) | Studio: P10_18 (the question answered, nothing moves, one click makes the change); pictures at 1200x572 |
| 5 | BE | placement by floor and side ("add 2 windows on the first floor at the back"); the rule reader's fallback: the closed-form model question, checked and handed to the rules. As built (3 Oct): a part keeps the placements a person stated (how many, which floor, which side in their word); the planner puts those copies there and every other copy where the convention put it; front is the door's side. The fallback's reading is checked by the rules and OFFERED as one click, never applied by itself (the person stays the one who changes the home, as with "Did you mean the Roof?") | unit: the owner's own sentence puts two windows in the first floor's back wall, no other window moves, the change touches that wall only, the placement survives saving (P1-P3); the closed form's every answer is a choice from lists built from the understanding, a real reading becomes a sentence the rules apply, and a missing part, "none" or free text gives no reading (C1-C4); measured time of the fallback on the 7B |
| 5 | ML | the fallback's closed form measured on the 7B (tokens, seconds), three runs; weekly run of the frozen home prompt continues | table in the weekly file |
| 6 | QA/DO | the acceptance: the frozen modification script through the CLI on the six frozen answers and in the real Studio on the owner's machine; the N8 record; the small carried items (log level of refused sketches, isolation kept, the gable's corner) | all green; the record written for the owner's ruling; the owner's own run |

As built, 2026-10-14 (after the audit of the owner's run): the "same application functions" of section 3 now exist, in
a module `backend/libs/revision` above application and creation (the dependency contract forbids application from
including creation, which is where the plan's `applyDiff (application)` could never have lived): `changeByDiff`,
`whatWouldChange`, and in application `undoRevision` / `redoRevision` over a small log contract. The Studio and the
CLI both call them. A regeneration that fails part-way is undone as one. The step-5 fallback is reached for a change
sentence the creation path's rule used to refuse first ("make it ..."), with `-NexaNoModel` for runs that must not
start the model, and the closed reading is capped at 20 fps like an understanding. Still as on 3 Oct, and said here
rather than hidden: the plan and the diff run on the game thread (17-19 ms per change on the owner's home), not on the
worker as the threads paragraph says.

Dependencies: 2 waits on 1 (the diff); 3 waits on 1 (transactions grouped per change); 4 waits on 1 (the diff's words);
5 is independent of 2-4; 6 waits on all.

## 5. What is not N8

Changing the built geometry by hand (dragging a wall), engineering-grade geometry, the construction timeline (N9, the
same cycle, planned after N8's step 3 so the stages can use the revisions), and any new kind of thing.

## 6. Checkpoints the owner sees

- After step 1: a diff printed by the CLI for "make the first floor 50 cm taller" on the frozen home, naming the pieces.
- After step 2: the kill test green; a picture of the home before and after, the ground floor the same pieces.
- After step 3: "take that back" in the Studio, the home as it was.
- After step 4: the impact line in the conversation, pictured.
- After step 6: the owner's own run with the modification script, and the ruling.
