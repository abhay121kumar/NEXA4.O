# A brief builds a house: the first part (record, 2026-10-29, evening)

Written for: the owner, and any AI agent that works on NEXA after this.

The owner typed their brief in the app at 21:40 ("Make a house for a family of 4 on a 60 by 30 feet plot beside the
road, budget 30 lakh.") and saw "NEXA understood the house but has not built it yet; it has a question for you". The
owner: "you have not make the what i said ... now start fixing this time don't make any mistake". This is the first
part of that fix. Plan: `docs/roadmap/NEXA-DESIGN-FROM-ANY-BRIEF-PLAN-2026-10-29.md` (G3 to G5).

## 1. Why the brief was not built (read in the code, reproduced with no model)

The model's answer for the brief (saved by the app run of 20:24 as
`third_party/ai_agent_debugging/pictures/live-verify/brief-1920x1080-20261029-202451/understanding-0.json`) names a Foundation, a
Structural Frame, a Roof, Exterior and Interior Walls, Windows, Doors and six rooms - Bedroom, Kitchen, Bathroom,
Living Room, Attic, Basement - and no floor. From that:

- the planner requires a storey stack only when the answer has a floor or the sentence states how many floors
  (`backend/libs/application/include/nexa/application/planning_service.hpp`, deriveRequirements);
- the one provider that builds walls, openings, a roof and lays rooms out (`storey-envelope`) is considered only when a
  storey stack is required, and adds floors only for a stated count
  (`backend/libs/creation/include/nexa/creation/procedural/storey_envelope.hpp`, describe and demands);
- so the plain box builder was chosen; it needs a size for every part and cannot lay rooms out: "occupied spaces need
  their own boundaries, placement and access", and 11 questions.

`nexa converse` on the saved answer gave the same refusal in seconds, with no model
(`third_party/ai_agent_debugging/scratch/brief/fix/replay-before`).

## 2. What changed (each rule generic; no word or size of the brief is in the code)

| rule | where |
|---|---|
| Rooms stand on a floor. A place the person's own words say people live in, whose answer names rooms and no floor, with nothing said of floors and no contradiction, requires the storey stack (the Building Topology Ontology: a storey "is intended to contain one or more spaces"). | `backend/libs/application/include/nexa/application/planning_service.hpp` |
| The storey builder then builds ONE floor. The ontology gives at least one; one is NEXA's assumption, not the ontology's (corrected after the review, mistake 73), said with its reason and how to have more: NEXA cannot add a whole floor to a built thing yet ("add a first floor" is refused in plain words), so a new request that says how many floors builds that many. | `backend/libs/creation/include/nexa/creation/procedural/storey_envelope.hpp` (demands), `backend/libs/planning/include/nexa/planning/capability.hpp` (a demand can be NEXA's own), `backend/libs/application/include/nexa/application/completion.hpp` (what the added floor says) |
| A room whose name is itself a storey below or above every floor built (a basement, an attic, by NEXA's storey vocabulary) is not laid out as a room on one of those floors; it stays a marker inside its floor and that is said. The size the MODEL gave the Basement, as big as the whole plot, had made the layout refuse the house; nobody asked for a basement. | `backend/libs/creation/include/nexa/creation/procedural/storey_envelope.hpp` (build) |
| A size the model gave a room is never an area the layout must give, and the layout does not use it at all yet: such a room gets an equal share of its floor, like a room nobody sized. A size the person, a document or NEXA's own working gave still must be given (the review, mistake 75). | `backend/libs/creation/include/nexa/creation/procedural/storey_envelope.hpp` (spaceProgramme) |
| The plot the person gave is held against the house as built. Its floors: inside the plot, the reply says the open space a city asks for is not known, so not checked; covering it, flagged; larger, failed. And, since 2026-10-30, every part the answer names, measured on its own built pieces in the world: a part that reaches past the plot fails the line, named with its reach (mistake 80: the first form held only the floors and said "covers the whole plot" while the foundation's slab, the walls' outer half and the roof's eaves reached past it). NEXA's own lines to the mains and the sewer hang on the thing itself, not on a part, and are not counted. The plot is never taken as the house's footprint by NEXA; here the model put the plot's size on the foundation, and the reply says so (the review, mistake 74). | `backend/libs/application/include/nexa/application/brief_reply.hpp`, `backend/libs/revision/include/nexa/revision/outcome_contract.hpp` (siteCheck), `backend/cli/nexa_cli.cpp`, `frontend/rendering/unreal/NexaProjection/Source/NexaProjection/Private/NexaProjectionSubsystem.cpp` |
| The reply's check line says what the check does: "the parts it needs are there; this checks what parts there are and what rests on what, not their strength" (it said "what it needs to stand is there"); the services' reason says the pipe and cable sizes are drawn, not sized for any flow or load (the review, mistake 77). | `backend/libs/revision/include/nexa/revision/outcome_contract.hpp`, `backend/libs/creation/include/nexa/creation/procedural/service_planner.hpp` |
| An added floor offers no sentence to remove it (the rooms would bring it back). | `backend/libs/application/include/nexa/application/assumptions_account.hpp` |
| The reply's Now line counts the rooms that stand once (four named rooms laid out read "10 rooms"). | `backend/libs/revision/include/nexa/revision/outcome_contract.hpp` |

What stays as before: a place nobody said people live in (an office) gets no floor invented; a request whose floors
contradict each other gets none; a stated count builds that many; every existing sentence that names floors.

## 3. Rechecked against sources (the owner, 22:30: "are sure ... is it correct recheck again do google search again")

| claim the change rests on | what the sources say | verdict |
|---|---|---|
| A storey contains rooms, so rooms stand on a floor | The Building Topology Ontology: "A bot:Storey is contained in one or more buildings, and is intended to contain one or more spaces that are horizontally connected" ([w3id.org/bot](https://w3id.org/bot); [W3C LBD list](https://lists.w3.org/Archives/Public/public-lbd/2020May/0001.html)) | holds |
| A basement or an attic is not a room on the ground floor | Codes count a basement as a storey only when it stands mostly above ground; an attic is roof space unless it can be lived in ([Brisbane guidance](https://www.brisbane.qld.gov.au/content/dam/brisbanecitycouncil/corpwebsite/building-and-planning/documents/interpretation-guidance-basement-vs-storey-and-calculatng-building-height-in-storeys.pdf.coredownload.pdf); [Edmonton bylaw](https://zoningbylaw.edmonton.ca/storey); [BC appeal board 1466](https://www2.gov.bc.ca/gov/content/industry/construction-industry/building-codes-standards/building-code-appeal-board/building-code-appeal-board-decisions/bcab-1466)) | holds: neither belongs on the ground floor; NEXA builds neither yet and says so |

What the same search shows the built house does NOT yet get right (each a later step of the plan, not this one):

- **It covers the whole plot.** Indicative setbacks for a plot of 100 to 250 m2 under Delhi's Unified Building Bye-Laws
  2016: front 3.0 m, sides 1.5 m (or 0), rear 2.0 m - a secondary source, to be checked against the notification
  ([InfraLens comparison](https://infralens.in/knowledge/setback-rules-india-hmda-bbmp-mcgm-dda-comparison);
  [Housing.com](https://housing.com/news/setback-for-residential-building/)). The official notification says open spaces,
  coverage and floor area ratio follow the applicable Master Plan's development controls
  ([DDA UBBL 2016](https://dda.gov.in/sites/default/files/2022-01/UBBL_2016_Notified.pdf)), so no single set of numbers
  holds everywhere and none is typed into NEXA. NEXA builds on the model's foundation, the whole 18.29 m by 9.14 m plot,
  and its reply now says so and that the open space is not checked. G2 and G3: the plot's location, then the controls
  that apply there, read from a document NEXA has, before any setback is used.
- **The roof.** A gable roof's ridge usually runs along the longer side, so the rafters span the shorter one
  ([roben.pl](https://en.roben.pl/tips/roof-tips/architect-s-advice/gabled-roof)); NEXA's roof always slopes along the
  plan's x side, here the 18.29 m length, so it rises about 5.4 m. Two builders' guides say flat RCC slabs are common in
  Indian cities and pitched roofs in heavy-rain regions ([Studio Matrx](https://www.studiomatrx.org/guides/flat-roof-vs-sloping-roof-india);
  [JSW One Homes](https://www.jswonehomes.com/blogs/All/choosing-between-flat-slabs-and-sloped-roofs-in-indian-homes));
  that is their claim, not a measured fact (corrected after the review, mistake 76). The roof's form, pitch, overhang and
  direction are NEXA's conventions, not the brief's; the form is said in the reply with "make the Roof flat" to change
  it. Not changed: the same roof rule shapes the two-storey home the owner approved.
- **The rooms.** Plans for a 30 by 60 feet plot are mostly 2 or 3 bedrooms, often on two floors
  ([Houseyog](https://www.houseyog.com/30x60-house-plans); [Brick&Bolt](https://www.bricknbolt.com/house-floor-plans/30*60-sq-ft-east-facing-2-floor-3-bhk-residential-house-plan-v1));
  NEXA builds the one bedroom the model named. And every room gets an equal share of the floor, because the model gave
  none of the four rooms a size and the layout shares a floor equally among rooms nobody sized
  (`backend/libs/planning/include/nexa/planning/band_layout.hpp`, baselineWeights): the bathroom is laid out as large
  as the living room, 8.89 m by 3.72 m each (section 6). G4: rooms, and their sizes, from the family and the budget.
- **The budget and the road side** are read (G1) and not used.

## 4. How far the change reaches, measured

543 saved understandings in the repository (fixtures, evidence, every app run's pictures folder) were read:

- rooms whose own name is a storey word (basement, attic, ...): only in tonight's brief runs;
- answers with rooms and no floor: tonight's brief, and three others whose sentence states its floors ("two-storey",
  "ground floor"), which the rule does not touch because the sentence says how many.

The rule that a model's room size is not used (2026-10-30, after the pictures): 2,159 files that hold an understanding
(fixtures, evidence, picture folders, replays and run outputs) were read by
`third_party/ai_agent_debugging/scratch/brief/measure-model-room-sizes.py`, which writes nothing. 21 rooms in them have
a length and a width; 18 of those came only from the model, so the layout used them before and does not now. 17 of the
18 are tonight's Basement, copied into each run and replay of the brief, and it is not laid out anyway; the other is a
"roof" that a 3B answer of 13 Sep (`third_party/ai_agent_debugging/evidence/bench/n4-20260913/3b-home-with-pack.json`)
listed as a room. So the equal rooms of section 6 are the layout's older rule for rooms nobody sized, not this change.

## 5. Checks, each named by what it is

| check | kind | result |
|---|---|---|
| the four suites the changes touch | unit suites, built with the CLI at 23:00 and 23:05 | unit_brief 76 of 76 (3 controls red as expected), unit_level_completion 45 of 45, unit_outcome_contract 41 of 41 (3 controls), unit_assumptions_account 14 of 14 (1 control), unit_no_domain_literals passed |
| the brief exam on the reader after the review's fixes | the CLI over my template exam, kept word list, no model | development 429 right, 14 said, 0 wrong, 0 missed with nothing said; held-out (totals only) 801, 67, 0, 0; probes 418/33/0/0 and 814/80/0/0. The first form of the "money or count" rule cost the held-out half one brief (a sum followed by a family that owns its own number); found by comparing the old and new readings by message kind only, fixed by two rules (a word for money just before the sum; "of" and a number after the counting word), T9b and T9c |
| the owner's brief, its saved answer | `nexa converse` replay, no model (`third_party/ai_agent_debugging/scratch/brief/fix/replay-after-review`) | built, 289 pieces, world fingerprint 2741946145332477304 as before the review's fixes; the reply flags that the house covers the whole plot; Now: 1 floor, 4 rooms, 5 openings |
| the owner's approved two-storey home is unchanged | `nexa converse` replay of the frozen answer with the journey's sentences (`third_party/ai_agent_debugging/scratch/brief/fix/journey-after-review`) | world fingerprints 5061379996908704920, 9790257410342765935, 5061379996908704920 - the same as recorded on 28 Oct |
| every native suite, the dependency contract, the Studio build and its 50 tests, before the site fix | the full chain, run 20261030-001131, started 00:11:31; the last source edit was at 23:10 | PASSED: native 79 of 79 suites, dependency contract 299 files and 0 violations, Studio build and automation 50 of 50 (`logs/build/friday-chain-20261030-001131.md`) |
| the owner's brief in the application, before the site fix | the app, typed by the pictures harness, with the model's answer kept from the run of 20:24 (cache 0/9/0: nine answers from disk, no model loaded), the same kept answer the owner's run of 21:39 used (`logs/runs/20261029-213919/nexa-run.txt`, line 95) | built: both runs "admitted, 289 entities in the world, hash 9448135585802668824" (`third_party/ai_agent_debugging/logs/app/brief-house-1920x1080-20261030-003253.log` and `third_party/ai_agent_debugging/logs/app/brief-house-1200x572-20261030-003419.log`, line 1756 of each); about 2,320 MB and 32 frames a second, as the approved home's runs of 28 Oct; on mains power. What the pictures show, and what is not right in them: section 6 |
| the site fix's test, on the old code first (mistake 80) | unit suite, built at 00:56 before the change | red as it must be: 41 checks passed and O5 failed, the old line saying the frozen home "covers the whole plot you gave (10 m by 8 m)" while its Foundation, Roof, Walls and First Floor reach past it on their pieces (`third_party/ai_agent_debugging/logs/build/targets-20261030-005644.log`) |
| the site fix's test, after the change | unit suite and the CLI, built at 01:00 | unit_outcome_contract 42 of 42, the 3 controls red as expected (`third_party/ai_agent_debugging/logs/build/targets-20261030-010030.log`) |
| the owner's brief after the site fix | `nexa converse` replay of the same kept answer (`third_party/ai_agent_debugging/scratch/brief/fix/replay-site-check`) | the world unchanged, fingerprint 2741946145332477304 and 289 pieces; the line: "NOT: parts of the house reach past the plot you gave (18.29 m by 9.14 m): the Foundation (18.69 m by 9.54 m), the Roof (18.99 m by 9.74 m), the Exterior Walls (18.54 m by 9.39 m); its floor covers the whole plot, with no open space around it". Each reach worked out again by hand from the world's pieces: the slab's box is 18.688 m by 9.544 m; each roof slope is 10.905 m by 0.2 m turned 30 degrees, reaching 5.4525 x cos 30 + 0.1 x sin 30 = 4.772 m each side of a centre 4.722 m out, 18.988 m in all, and 9.744 m across; the walls are 0.25 m thick, centred on the 18.288 m by 9.144 m plan, 18.538 m by 9.394 m |
| the owner's approved two-storey home after the site fix | `nexa converse` replay, the journey's sentences (`third_party/ai_agent_debugging/scratch/brief/fix/journey-site-check`) | world fingerprints 5061379996908704920, 9790257410342765935, 5061379996908704920, the same as on 28 Oct; it has no plot, so no site line |
| every native suite at two compiles, before the chain | `third_party/ai_agent_debugging/harness/native-build-watched.ps1 -Parallel 2`, 01:04 | 79 of 79 suites passed (`third_party/ai_agent_debugging/logs/build/native-20261030-010435.log`) |
| every native suite, the dependency contract, the Studio build and its 50 tests, after the site fix | the full chain, run 20261030-010606, started 01:06:06; no source file changed after it started | PASSED: native 79 of 79 suites, dependency contract 299 files and 0 violations, Studio build and automation 50 of 50 (`logs/build/friday-chain-20261030-010606.md`) |
| the owner's brief in the application, after the site fix, on the chain's Studio | the app, typed by the pictures harness, the brief and then "explain", with the same kept answer (cache 0/9/0, no model loaded) | built: both runs "admitted, 289 entities in the world, hash 9448135585802668824", the same world as at 00:32; the new line in the log of both (`third_party/ai_agent_debugging/logs/app/brief-house-site-1920x1080-20261030-011416.log`, `third_party/ai_agent_debugging/logs/app/brief-house-site-1200x572-20261030-011526.log`); about 2,320 MB and 32 frames a second; on mains power. The pictures: section 7 |

A brief worded differently makes the model answer anew; such an answer is not checked here.

## 6. What the 28 pictures of 00:32 show (each opened and read, 2026-10-30, before the site fix)

Folders: `third_party/ai_agent_debugging/pictures/live-verify/brief-house-1920x1080-20261030-003253` and
`third_party/ai_agent_debugging/pictures/live-verify/brief-house-1200x572-20261030-003419`, 14 pictures each.

What is there:

- a house on a foundation, with walls, a door and a window at the front, windows at the sides, a pitched roof, and the
  service lines outside (resting, from-front, from-above, from-below, both sizes);
- the reply in the panel (conversation-0, conversation-1, tab-conversation): the brief's numbers said back; "not used
  yet: NEXA read these from your words, but does not yet design from them"; "flagged: the house covers the whole plot
  you gave (18.29 m by 9.14 m)"; the added Ground Floor with its reason; "a check, not an approval" after the two
  document comparisons; "Now: House: 1 floor, 4 rooms, 5 openings; ... 289 pieces; 3 things not done yet; 14
  assumptions";
- the Understood tab (tab-understood): the Ground Floor "worked out by NEXA; built 18.29 m long, 9.14 m wide, 2.7 m
  tall"; the Basement and the Attic "shown as a small block, not laid out yet".

What is not right, seen in the pictures:

1. **The house is not designed from the brief.** It covers the whole plot, and its foundation, walls and roof reach past
   it (the reply says so after the fix of section 7); it has the one bedroom the model named for a family of four; the
   budget and the road side are not used (the reply says so).
2. **Every room is the same size.** The Understood tab lists the Living Room, Bedroom, Kitchen and Bathroom each
   "built 8.89 m long, 3.72 m wide, 2.7 m tall": the bathroom is as large as the living room (section 3, the rooms).
3. **The roof is 5.45 m tall** (tab-understood), its slope running along the 18.29 m side (from-front).
4. **The Part card says "A person, head, part of the a person (assumed)."** (selected, tab-part, both sizes). The card
   writes "part of the" before the parent's name
   (`frontend/studio/Source/NexaStudio/NexaStudioPanel.cpp`, line 1611), and the person NEXA adds is named "a person"
   (`backend/libs/creation/include/nexa/creation/procedural/service_planner.hpp`, lines 285 and 301). It dates from the
   inside-of-the-home work of 27 Oct; not changed, because the owner did not name it.
5. **The site line said less than the truth.** It said "the house covers the whole plot you gave (18.29 m by 9.14 m)"
   (conversation-0, 1920x1080) while the line below it said the house "reaches 18.99 m by 15.22 m by 9.85 m on its
   pieces", and the Understood tab gives the Roof as 18.89 m by 9.74 m. Mistake 80; the line was corrected the same
   night (sections 5 and 7).
6. **The Understood tab gives the Foundation as "built 18.29 m long, 9.14 m wide"** (tab-understood), the model's size,
   while the slab in the world is 18.69 m by 9.54 m, reaching 0.2 m past the walls on every side. Why the tab shows the
   smaller size is not traced here; it is older than this work and not changed (the owner did not name it). The site
   line measures the slab in the world.

About the pictures themselves: "creating" shows the house as built, so it does not show the build under way; "tab-steps"
shows the Conversation tab, because the card shows no Steps tab here; the part in "selected" is chosen by the harness
(the last entity in the world, `frontend/studio/Source/NexaStudio/NexaStudioGameMode.cpp`, line 839), not by a click.

## 7. The 28 pictures after the site fix (01:14 and 01:15, each opened and read)

Folders: `third_party/ai_agent_debugging/pictures/live-verify/brief-house-site-1920x1080-20261030-011416` and
`third_party/ai_agent_debugging/pictures/live-verify/brief-house-site-1200x572-20261030-011526`, 14 pictures each. The
pictures measure 1840 by 980 and 1120 by 560: the part of the window the application draws, at the sizes asked for
(1920x1080 and 1200x572), as in every earlier run of this harness.

- The house, every view and every tab are as at 00:32 (section 6), the world being the same.
- conversation-0 at 1920x1080 shows the new line in the panel: "NOT: parts of the house reach past the plot you gave
  (18.29 m by 9.14 m): the Foundation (18.69 m by 9.54 m), the Roof (18.99 m by 9.74 m), the Exterior Walls (18.54 m by
  9.39 m); its floor covers the whole plot, with no open space around it".
- At 1200x572 the panel shows the end of the reply, and the line stands above what is in view; the pictures at that size
  do not show it. The application's log of that run holds it.
- Still not right, as in section 6: the house is not designed from the brief (points 1 to 3); the Part card's "part of
  the a person" (point 4); the Understood tab's Foundation "built 18.29 m long, 9.14 m wide" beside the line's
  measured 18.69 m by 9.54 m (point 6).
