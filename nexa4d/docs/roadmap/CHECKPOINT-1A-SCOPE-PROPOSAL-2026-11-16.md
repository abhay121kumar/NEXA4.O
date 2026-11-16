# Checkpoint 1a, what a home contains: proposed scope (2026-11-16, for the owner's review)

**Status: proposed, not started.** 1a starts only after the owner closes Stage 0's review and approves this scope (the
owner's decision of 2026-11-16, evening; `docs/baseline/RESOURCE-FIRST-CHECKPOINT-STATUS.md`).

## The checkpoint's words (`docs/roadmap/NEXA-RESOURCE-FIRST-CHECKPOINT-2026-11-11.md`, 1a)

- Building parts: foundation, walls, floors, roof, stairs, doors, windows, balconies and openings
- Materials and finishes: concrete, brick, stone, wood, glass, metal, paint, tiles and roofing
- Equipment and fittings: kitchen, bathroom, electrical, plumbing, lighting, furniture and appliances
- Outdoor: paths, garden, trees, fences, decks and pools
- For each item: what it is, what it is made of, and what it connects to or depends on

The owner's decision adds: "including the part and material classification". After 1a is approved, the reading tool's
work (checkpoint item 1d) is aligned with this classification.

## Problem statement

NEXA has no one list of what a home contains. Stage 0 found (`docs/baseline/STAGE-0-RESOURCE-INVENTORY-2026-11-11.md`,
1a): used today, 72 Wikidata "a house has this part" statements and 12 definitions of how spaces relate (A2); on the
machine but not used, 20 parts read from the documents (B3) and a pack of 162 statements (B2); missing, one catalogue
of everything a home contains with what each thing is made of and what it connects to, and the window (none of the 20
parts is a window). The later items need it: a store offer and a card per material (1b, 1c), statements organised by
part and material (1d), picture folders by kind (1e), a decision per part and material (3), a count of every material
in every part (5).

## What 1a delivers

1. **One catalogue**, data in git that no part of the app reads: `machine-learning/knowledge/home-contents-v1.json`,
   beside the documents' drafting conventions; a readable view of it in `builds/knowledge/home-contents.md`.
2. **Four groups, as the checkpoint names them**, each a tree: building parts; materials and finishes; equipment and
   fittings; outdoor.
3. **Every entry** has its name and the other names the documents use (English and Indian, for example a sunshade and
   a chajja), its group and its parent in the tree, and three facts, each with the document, page and exact words that
   give it:
   - what it is;
   - what it is made of (pointing to entries of materials);
   - what it connects to or depends on (holds up or rests on; is set in; joins; serves; needs).

   A fact that no document on the machine gives is written "no source on this machine yet", never filled from memory.
   Where documents disagree, every reading is kept and the entry is marked uncertain.
4. **Generic.** The kinds of things any home in India may contain, rural and urban, any size; no house, plot or brief
   is in it.

## Where the entries come from (on the machine now; nothing downloaded in 1a)

- Stage 0's lists: A2 (72 statements and 12 relations), B3 (20 parts), B2 (162 statements).
- `builds/knowledge/component-list-from-documents.md`: 558 terms the documents define, each definition word for word
  with its page (2026-11-16).
- The definitions the reading tool's stage 2 found, each at its exact place (read only; nothing of the reading tool
  changes).
- The Indian documents on the machine: the bye-laws of Delhi and Odisha and the model bye-laws, the NCERT mason and
  plumber books, the BMTPC house-building digests, the NDMA guidelines, the CBRI-BMTPC compendium, Earthquake Tips,
  Pahal.
- What NEXA already names, so that each has an entry: the picture library's kind folders (`resources/pictures/`), the
  price list's 37 items, and the words of the app's texture, finish and look lists.

## How (without a model; the owner reviews twice)

1. Collect the candidate terms from the lists above, each with where it came from.
2. Propose each group's top levels, from the checkpoint's words and the documents' own groupings (the mason books'
   chapters, the bye-laws' definitions). **The owner reviews the tree before any entry is filled.**
3. Fill each entry's three facts from the documents' own words, each with its pointer (document, page, exact span,
   from the reading tool's structure tree, which is read and not changed).
4. Checks that need no model: every pointer gives back its exact words on its page; every item the checkpoint names (31
   names: 9 parts, 9 materials, 7 equipment and fittings, 6 outdoor) has an entry or is listed "no source"; every
   part, material and picture kind NEXA already names has an entry; every "made of" and "connects to" names an entry
   that exists; the window is in.
5. A sample of entries with their quotes, for the owner to judge. **1a is done only when the owner approves.**

Measured: entries per group, and for each of the three facts how many are sourced, uncertain or without a source;
coverage of the checkpoint's 31 names and of what NEXA already names.

## Not in 1a

- Grades, sizes, counting rules, photos and reviews (1c); stores and prices (1b); pictures (1e); statements organised
  by part for 1d (after 1a is approved).
- No change to NEXA's code, its behaviour while it runs or its building generation; nothing in the app reads the
  catalogue; nothing of Problems 2 and 3; no download.

## Assumed, for the owner to correct

1. The catalogue's place: `machine-learning/knowledge/home-contents-v1.json` (knowledge data in git; read by no part
   of the app), its readable view in `builds/knowledge/`.
2. A fifth list, the spaces of a home (rooms, verandah, courtyard, terrace), names and what each is for only, no sizes:
   "what it connects to" needs them (a wash basin is in a bathroom). The checkpoint does not name spaces in 1a.
3. Only documents already on the machine are used; what is missing is listed for 1d, not fetched now.
4. Both English and Indian names are kept; an entry's name is the one the Indian documents use most.

## Time

About one working day once Stage 0 is closed and this scope approved: the candidates and the tree about 2 hours, then
the owner's review of the tree; the entries with their sources about 4 to 5 hours; the checks and the sample about 1
hour.
