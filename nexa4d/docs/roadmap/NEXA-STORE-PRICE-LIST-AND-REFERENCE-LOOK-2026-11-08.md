# The owner's requirements of 2026-11-07 night and 2026-11-08: the finished reply as an item price list, everything bought where the deal is best, and the house as the reference

Written 2026-11-08 so nothing is lost again (mistake 205). The owner's words are quoted as typed.

## 1. The reply when a house is finished: an item price list, not the long message

> "i am not saying cost section ... in this intial when user give the prmpt then nexa wrte the replty message about how
> much house masde instead of that message that table format it will reply when house get compltd in the reply"
>
> "the format is like key value pair only ... sofa - Rs5000 / 4window - Rs10k / only this format i am saying in the
> converstation chat ui it will show"

- The reply to the request, once the house is done (drafted and drawn), is only lines of `item - Rs amount`.
- The long account (Requested / Assumed / Verified / Cost / Now) is no longer that reply; it stays whole on "explain"
  (`Dialogue::read`, `last_.explain()`), so nothing NEXA said before is lost. (Assumption, said to the owner.)

## 2. Prices: every material and product bought where the deal is best

> "take any open soruce from indian retail store and then identify which store have better price and better product you
> can take from that it is not necessary that every product buy from one store, which ever store give better deal buy
> stuff product from that store for our house making. thinking like human being it will search all the best pissiblity
> and then buy anthing same like you need to do."

The owner's choice of 2026-11-08 (asked, answered "Everything from stores"): a full shopping list - cement, steel,
bricks, sand, tiles, windows, doors, paint, fittings and furniture, each bought where cheapest - plus labour per m2, with
material quantity norms from official documents.

The work:
1. **Store prices** (four researchers, 2026-11-08): `third_party/ai_agent_debugging/scratch/prices/` -
   structure materials, finishes and openings, services and furniture: at least three Indian stores per item, product,
   price per unit, rating, link, date; never a blog.
2. **Official norms and wages**: materials and labour days per unit of work (CPWD analysis of rates, IS codes, a state
   PWD), daily wages (Odisha / central sphere), each with its document, clause and date.
3. **Quantities from the house NEXA draws** (2026-11-08, the owner's 3 BHK built from the live answer of 20:01:
   `scratch/prices/owner-3bhk-world.json`, `scratch/prices/world-materials.py`): every piece has its layer, material and
   size, every fitting its kind in its key; the quantities are computed from the plan's own pieces (rule 169), by rules
   kept as data (layer + material -> the work it is), never per house.
4. **The choice of store**: for each item the cheapest offer that shows decent quality (a rating over a stated floor with
   enough ratings, or a quality mark), the rule itself in data.
5. **The list**: `item (quantity) - Rs amount (store)`, then `Total`, `Budget`, and what is left only when every line is
   priced; an item with no price is `not priced`, never Rs 0 (mistakes 101, 102).

## 3. The house looks like the owner's reference, never the old house

> "mother fucker don't frget about the ui what i have told you to build , the old ui dpn't make understand if you have
> doubt you can aks ... D:\personal project\NEXA-4\nexa4d\third_party\ai_agent_debugging\pictures\modern-house-design\selection
> example of house i have attached in the screenshot it look like same"

The screenshot is reference 3 with its corner framed in red (`scratch/five-views/references/reference-3-wood-stone-sunset-pool.png`):
a flat roof with a deep dark overhang, vertical wood cladding, stacked-stone piers and chimney, big dark-framed glass on
both floors, a dark band between the floors, warm light inside. The look is data already (`styles-v1.json`, style
"modern"); today only its flat roof and the corner section are built, and only when the brief says "modern".

**The owner's ruling of 2026-11-08 (asked "the whole house or only the red part?"):** "yes the whole house not only
part. whenever you stop its means what the screenshot i have given to you as a sample my house look ecactly same in the
ui. again i am repeating each and every part same and exact matching with that ui". So: the WHOLE house of reference 3,
every part, exactly, in the app; the red frame was only the first piece; the garden (path, deck, pool, trees) is not the
house. I stop only when the house in the app matches the screenshot part by part, shown side by side.

**The owner's ruling of 2026-11-08 ~17:10 (supersedes "the garden is not the house" above), with the picture attached
again:** "i want nexa to build exact this screenshot how it is looking. each and every part in the house it sowing, light,
inside house, outside, gaden everything, again i am rpeating everything. don't forget ... so don't miss anything"
(reference: `third_party/ai_agent_debugging/scratch/five-views/references/reference-3-wood-stone-sunset-pool.png`).

**The owner's answers of 2026-11-08 ~17:15** (asked: "your plot is 30 x 40 ft ... which should NEXA build?"): "i never said
make the house 30*40, this should be dyanmic ... don't hadcode the length, breadth anything ... next time i am not going to
prompt to build using 30*40 i will give differne number any number 1000* 2000, 10* 40 etc ... it should be generic, dynamic
... code should follow SOLID principle, producer consumer, problem, design pattern". And: "Yes, download free" (free,
licensed 3D models, plants and a sky image, each recorded with its licence, to D: only).

So: every part of reference 3 - house, inside, garden, lights - is produced from data by generic rules for ANY plot and ANY
house: what fits on the plot beside the house is placed by priority and sized by the space, what does not fit is said
plainly; no size of one brief anywhere in code. Tested on many plot sizes (tiny to huge), not on one example.

Everything in reference 3, read from the picture on 2026-11-08:
- House: (H1) flat roofs - the upper a thin slab with a deep overhang and a thin dark edge, the lower over the left wing;
  (H2) the upper floor clad in vertical dark-brown wood; (H3) stacked-stone piers at the entrance bay and a stone chimney
  mass above the roof, stone at the right end's base; (H4) a dark band between the floors and a strip of wide dark-framed
  windows above it on the right; (H5) full-height dark-framed glass on the ground floor's right; (H6) the left wing clad in
  wood with glass sliding doors, an open terrace above it with a slim rail; (H7) the entrance door between the stone piers,
  with steps; (H8) the large upper windows (two tall ones on the right).
- Inside: (I1) the living room seen through the glass - a sofa, a person, a fireplace, floor and table lamps, art on the
  wall; (I2) a bedroom through the left wing's glass; (I3) warm light in every room.
- Outside: (O1) a wooden deck on the left with an outdoor sofa set, a low table, lanterns; (O2) string lights on posts over
  the deck; (O3) a flagstone path with low path lights; (O4) a pool on the right with a stone edge, lounge chairs and a
  side table; (O5) plants and ornamental grass around the house, a lawn; (O6) trees - pines and a red maple - around it;
  (O7) wall lights on the wing; (O8) the sky at sunset - orange to purple - with hills in the distance; (O9) dusk light.
1. Flat roofs: a thin slab with a thin dark edge and a deep overhang, deepest over the right; no parapet.
2. The upper floor clad all round in vertical dark-brown wood boards, with large dark-framed windows (two big ones right).
3. Stacked-stone piers, and a stone chimney mass rising above the roof at the front-left.
4. A dark horizontal band between the floors, a row of wide dark-framed windows above it on the right.
5. The ground floor's right: full-height glass walls with dark frames, the lit living room behind.
6. The ground floor's left: a wood-clad wing with glass sliding doors; above it an open terrace with a slim rail.
7. Warm light inside at evening; wall lights outside.

The work, every part, each shown beside the reference (the owner's process of 2026-11-05 23:05, now run to the end
without stopping between parts):
1. The reference look for every home whose brief names no other style; the usual pitched house only when asked for.
2. The deep roof overhang and dark fascia. 3. Wood cladding on the upper walls. 4. Big dark-framed glass on both floors.
5. Stone piers. 6. The balcony with its rail. 7. Warm light inside at evening and night.

## 4. The one test script (item 11 of 2026-11-07, and "like leetcode, codeforces")

`qa/tools/nexa-test-cases.ps1` (one verdict per case), `qa/tools/test-cases-verdict.py`; the cases from the owner's past
runs: `scratch/owner-run-1715/cases-draft.json` (28, to be cleaned: the approve-every-proposal setting, reset steps,
superseded cases). Nothing is reported done until every case is Accepted.

## 5c. State (2026-11-08 17:50) - part H2 (and the band of H4) built

- H2 the upper floor clad all round (`storey_planner.hpp`, "the style's cladding all round"; data `styles-v1.json` modern
  surfaces.upper_walls = "wood siding"): one textured panel per stretch between openings (the texture is laid by real
  size), below sills and above heads; the dark band at the floor line on every upper run. First drawn board by board:
  547 -> 1161 pieces and two timing tests failed (P10_23, P10_32); as panels: in-engine 56/56, touched suites 6/6.
- Pictures (both sizes): `third_party/ai_agent_debugging/pictures/live-verify/accept-look-ref3-owner-brief-1920x1080-20261108-174500`
  and `...-1200x572-20261108-174324` (journey spec `qa/tests/prompts/LOOK-REF3-v1.json`).
- Journeys, re-judged on the run of 16:11 with the piece-count checks: all pass (owner-brief-live 91/91 live, 88/88 kept;
  other-brief 29/29; two-storey 52/52). CLI scripts all pass. Clean-up: 389 items, 165.3 MB freed (manifest in scratch).
- Next, in this order: H1 roof (thin slab, deep overhang, dark edge), H8 + H4 windows (big, dark frames, the strip),
  H5 full-height glass, H3 stone piers + chimney, H6 wing + terrace rail, H7 entrance + steps; then the site planner
  (O1-O9, generic for any plot), the free assets (approved), the inside (I1-I3) and the lights.

## 5b. State (2026-11-08 15:40)

Done in code since 5a (all native touched suites pass; Studio not yet rebuilt on the last of it):
- "make the ground floor bigger" on the reference look: the facade measures each storey's front run on its own (fixed;
  cli-modification 48/48 in the run of 14:45).
- One price everywhere: `OutcomeInputs::price_list` from `Dialogue::priceLinesFor`; take back / put back from
  `Dialogue::draftSummary`; the first reply's account too (acknowledgement).
- No broken offer ("make the roof pitched" no longer offered); "make roof flat" on the reference look builds the same roof.
- The owner's reference values carry the basis "owner's reference" (own heading in the account, never a document check;
  mistake 213).
- Windows past the corner section spread evenly (mistake 214), and an added window's side, on a tie, comes last on the
  side the style's facade stands on (`understanding_amendment.hpp`), the reply naming the side really chosen.
- In-engine tests: the first reply is the price list and the account is checked behind it (P10_30/32/34/37);
  P10_34/P10_38 add 2 windows instead of flattening a flat roof; P10_12/24/29/31/36/39 run in the usual look through
  `SetDefaultLookForTests` (kept over every reading of the styles file: `defaultStyleForcedForTests`).
- The journeys' roof steps rewritten from NEXA's real replies ("add 2 windows"; "make the roop flat" -> "already that way").

Last full run (14:42, before the newest fixes): Studio built; CLI scripts all pass; journeys two-storey-kept Accepted at
both sizes; owner-brief-live and other-brief-kept failed only on "add 2 windows" (the stacked windows, now fixed);
in-engine 24 passed, 9 failed (now addressed). Next: one full chain (native, Studio, CLI, the one test script), then the
whole house of reference 3, part 1 first.

## 5d. The owner's direction of 2026-11-08 evening: the parts, then how one part is built, before any code

- The parts of reference 3, one frame each, APPROVED: "good that is what i wanted" (39 frames in
  `third_party/ai_agent_debugging/pictures/modern-house-design/parts/`, from `parts.json` by
  `harness/five-views/mark-parts.ps1`: each part's own area tinted and outlined; the first set, ellipses round boxes, was
  deleted on the owner's word - mistake 217).
- Then, verbatim: "now don't start the code first we need to decide the fundamental thing which is very important to
  procedd. now tell me cladue when i say you to build this part how you are bulding this explain in simple short. because
  for saying build is very easy but in the backend very long process is running so if backend is not strong whatever you
  tell it will mislead only. so start with small to big. pick one part and then tell me how setps by steps nexa you are
  buidling for the part".
- So: no code until the owner rules on how a part is built. The answer given: part 6 (a window), today's chain read from
  the code (`storey_planner.hpp` sizes and places, `storey_envelope.hpp` wall pieces, pane and frame, `finishes-v1.json`
  and `textures-v1.json` looks, `NexaEntityActor.cpp` drawing, `NexaStudioGameMode.cpp` lamps), where it is weak, and a
  proposed chain for every part (recipe as data, sourced rules, real shape, real look, three checks, the person corrects).
  Awaiting the owner's ruling.

## 5a. State (2026-11-08 14:00), the chain of 13:05 on the batch

Built and checked: the reference look as the default (styles-v1.json "default": modern; `defaultStyleId`, unit_style
S6/S7); the price list as the request's reply (`quantities.hpp`, `bill_of_materials.hpp`, `price-book-v1.json` from
`scratch/prices/build-price-book.py`, `Dialogue::priceListReply`; unit_bill_of_materials BM1-BM6; the owner's 3 BHK through
`nexa converse`: `scratch/prices/converse-3bhk-2/stdout.txt`, total of what is priced Rs 18.47 lakh, steel and roof
waterproofing not priced with why). Chain `logs/build/friday-chain-20261108-130700.md`: native 82/82, dependencies 0,
Studio built, in-engine 46/56; CLI scripts: asking 72/72, 1851 138/138, timeline 48/48, conversation done, modification
42/48.

Open, to fix next (in this order):
1. REAL FAULT: "make the ground floor bigger" refused on all six frozen homes ("door of the Walls does not fit on the front
   of the First Floor") - the reference-3 facade section moves the door and breaks when the storeys differ in size
   (`storey_planner.hpp`, the facade block from "the corner section of the owner's reference 3").
2. In-engine tests that pin the old first reply (P10_30, P10_32, P10_34, P10_37): the first reply is now the price list;
   the account is on "explain" - the tests follow, checking both.
3. In-engine tests of look-independent mechanisms on the old pitched look (P10_12, P10_31 roofs; P10_36, P10_39 glass:
   real glass panes vs walls turned to glass; P10_24, P10_29 window placement and fit): check each against the new look
   first (a real fault is fixed, not pinned); only a mechanism test is pinned to the usual look, and says so.
4. The journeys' roof steps ("make roof flat" now changes nothing): rewritten from NEXA's real replies (rule 203).
5. Then the whole reference house, parts 1 to 6 (section 3), each built, pictured at both sizes, compared side by side.

## 5. State (2026-11-08 12:40)

- The Studio build of 2026-11-07 21:07 failed on my own line (`NexaStudioGameMode.cpp`: `Panel` undeclared); fixed in
  the source, not yet built. The native build of 20:46 passed 81 of 81 suites.
- Nothing above is built yet; nothing is committed.
