# NEXA checkpoint: resources first, then decide, then build

**For every stage:** a stage is finished and checked before the next starts, and each stage uses what the earlier stages made. Nothing is fixed in the code, nothing is random, and nothing is a default without a reason.

## Stage 0. Start from what the project already has

- [ ] List every resource already on the machine, and what NEXA actually uses of it today.
- What the 2026-11-09 check found:
  - 9 building-rule PDFs (8 from the UK, 1 Indian: the Model Building Bye-Laws) and 13 price and rate PDFs.
  - NEXA has read 71 sentences from them, and none of them sets a size for a house in India. The Indian window rule (Model Building Bye-Laws, pages 84-85) is not used.
  - The price list has 37 items and 254 store offers, all from one day, with one product type per item.
  - 14 textures were downloaded, 2 are used, and both are computer-made, not photos.
  - Every part is drawn as a plain box.

**Deliverable:** a list of what exists, what is used, and what is missing.

## Stage 1. Requirements and data (top priority)

### 1a. What a home contains
- [ ] Building parts: foundation, walls, floors, roof, stairs, doors, windows, balconies and openings
- [ ] Materials and finishes: concrete, brick, stone, wood, glass, metal, paint, tiles and roofing
- [ ] Equipment and fittings: kitchen, bathroom, electrical, plumbing, lighting, furniture and appliances
- [ ] Outdoor: paths, garden, trees, fences, decks and pools
- [ ] For each item: what it is, what it is made of, and what it connects to or depends on

### 1b. Shopping: every material from Indian stores
- [ ] For every material and product: which Indian stores sell it, the product, its price, its unit, and the date checked.
- [ ] Several products for each material (for example, a window frame in aluminium, uPVC or wood), so NEXA can choose within the budget.
- [ ] Everything is saved in the database, and NEXA builds only from it.

### 1c. One card per material
- [ ] What it is, its grade, and the sizes it comes in.
- [ ] Which parts use it, and which of its properties matter.
- [ ] How it is counted (by volume, area, piece or length), down to one brick, with where that rule comes from.
- [ ] Its material photo set (colour, bumps, shine) and its real size on the wall.
- [ ] Its reference pictures (from 1e).
- [ ] Its store offers (from 1b).
- [ ] What people say about it, from real reviews.

### 1d. The reference library: upgrade the PDFs, download more
- [ ] Download good open resources: house sizes, plans, and the examples architects study.
- [ ] Turn the existing PDFs and the new ones into searchable statements, organised by material and by part, each with its source and page.
- [ ] Keep these apart: rules, product details, design examples, and people's reviews.
- [ ] Cover Indian homes and the Indian way of building.
- [ ] While running, NEXA searches only these stored resources. No Google and no outside service.

### 1e. The picture library: how each thing really looks (the main requirement for the app)
- [ ] For every part, piece of equipment and material, download sample pictures.
- [ ] Folders go thing → material → style, for example `walls\wood-boards\modern\`.
- [ ] Each style folder holds these angles, each in **daylight and at night**: front, left angle, right angle, close-up, corner or edge, and top (top for floors and roofs).
- [ ] Every picture has its own information file:
  - what it shows (thing, material, style);
  - its angle and light;
  - where it came from, and the date;
  - the real size, if known;
  - which material photo set it uses.
- [ ] The pictures of one kind may come from different places. A missing angle is listed as missing, never faked.
- [ ] Material photo sets are stored once, under `materials\` (for example `materials\wood\teak\`).
- [ ] Your 39 frames of reference 3 are the first pictures, each in its kind's folder.

```
walls\
   wood-boards\
      modern\        front-day, front-night, left-day, left-night, right-day, right-night,
                     closeup-day, closeup-night, corner-day, corner-night  (each with its information file)
      traditional\
   brick-exposed\    modern\  traditional\
   stone-cladding\   ...
floors\  roofs\      (+ top-day, top-night)
windows\  doors\  stairs\  railings\
equipment\   kitchen\  bathroom\  lights\
furniture\   sofa\  bed\ ...
outside\     deck\  path\  pool\  trees\  plants\  string-lights\
materials\   wood\teak\  stone\ledge-stone\  glass\clear\ ...
```

**Deliverable:** for anything NEXA builds, real pictures of that exact kind, from every angle, by day and by night.

## Stage 2. The prompt and the database

- [ ] Every prompt and its conversation is stored in the database.
- [ ] If the same prompt is already stored, from anyone on any day, NEXA reuses the stored work. Prices are read fresh.
- [ ] A new prompt is stored first, then worked on.
- [ ] Few details: NEXA builds its default home from the database. Good details: NEXA builds what the person described.
- [ ] The important questions, 10 at most, each with choices a, b, c and d (other, please specify).
- [ ] NEXA builds the first design straight from the prompt, then explains what it assumed. Any answer the prompt didn't give is taken from the default home and shown as assumed, and the person can change it. NEXA asks only when the person asks something, or asks for a change that can't be understood safely.

## Stage 3. Deciding: the heart of NEXA

For every material and every part, one by one, written down before any build:
- [ ] **What to decide:** size, count, place, material, shape, look.
- [ ] **What not to decide:** what the person stated is never changed, and what no resource covers is reported as not known.
- [ ] **How to decide:** which resources and pictures to use, and which of the person's limits apply, budget first.
- [ ] **Why:** the reason and its proof.

For each part it adds, NEXA must be able to answer:
- [ ] What did the person ask for?
- [ ] What do the resources and pictures say?
- [ ] Which options fit the design, the space and the budget?
- [ ] Why this option?
- [ ] What material, shape, size, position and equipment does it need?
- [ ] What could not be verified?

The rules for every decision:
- [ ] Every decision is written to the log and the database with its reason and proof, every time.
- [ ] The budget drives the choices: when the cost goes over, NEXA picks other materials and says why.
- [ ] **Size:** from the resources and the person's limits. Never fixed.
- [ ] **How many and where:** from the person's point of view and the Indian way of building. For example, a window goes where the bed, the racks and the walkway leave room, and where the person wants to look outside.
- [ ] **Wall:** built in the chosen material, not as plain boxes.
- [ ] **Window, glass and door:** each one chosen with a reason. That covers whether the glass is clear, a colour that suits the wall, its place, its cost, and what people expect.

## Stage 4. Build and draw

- [ ] Draw the chosen shape and sizes, not a plain box.
- [ ] Paint each surface with its material's photo set, at real size.
- [ ] Build each thing using its kind's reference pictures as the guide.
- [ ] Show doors, windows, equipment and fittings as objects people recognise.
- [ ] Compare NEXA's picture with the reference picture from the same angle and in the same light (day or night). Nothing is called "done" or "looks like" until it matches.
- [ ] Improve the Unreal drawing (your further points are still to be added).

## Stage 5. Quantities and prices (the main value of the product)

- [ ] Count every material in every part of the design, down to each brick, including parts no one sees.
- [ ] Match each quantity to its material card.
- [ ] Price each line from the store offers in the database.
- [ ] Show the item and price lines in the app ("sofa - Rs5000").
- [ ] Mark any item without a price as "not priced", never as zero.
- [ ] Recalculate when the person changes the house.

## Stage 6. Check the whole result in the app

- [ ] Type the prompt into the running NEXA app, in the owner's own words.
- [ ] Check the house against its reference pictures, every angle, by day and by night.
- [ ] Check the materials, equipment and prices against their recorded sources.
- [ ] Check that the prompt and the reply appear correctly in the app.
- [ ] Check that a requested change updates the current house and its cost.

**Main point:** NEXA can't build real-looking, well-reasoned, correctly priced homes while it lacks the materials, prices, pictures, references and shape knowledge to choose and draw them. First fill those gaps, then decide with reasons, then build.
