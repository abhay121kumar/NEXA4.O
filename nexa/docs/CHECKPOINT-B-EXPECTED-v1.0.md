# CHECKPOINT B — ACCESSIBLE CONVERSATION SURFACE — EXPECTED BEHAVIOUR (frozen before implementation)

Date frozen: 2026-09-02. Owner finding: 9-11 px fonts, a fixed 430 px panel
at every resolution, a thin dark strip for input isolated under a large
empty region, no status hierarchy - the project's own 1280x720 acceptance
screenshot proves it unreadable.

## Expected behaviour (pass conditions, fixed now)

1. Normal text at least 16 px at 100% scaling; headings 18-20 px.
2. Buttons and the input row at least 40 px interaction height.
3. Contrast at least 4.5:1 for normal text; primary text white/off-white;
   colour reserved for accents - status is NEVER communicated by colour
   alone (every status carries words).
4. The panel is responsive: about 32-38% of viewport width, with a sensible
   minimum and maximum; it is collapsible, and its width is adjustable by
   the user.
5. The input sits immediately below the recent conversation - no large
   empty region between the last message and the box.
6. Human and NEXA messages are visually separate cards.
7. The current status is at the top of the panel and stays visible while
   the conversation scrolls.
8. The latest conversation, the current open question, the input box and
   the status are visible TOGETHER at 1280x720, 1600x900 and 1920x1080.

## Required evidence

- Automated screenshots at the three resolutions (evidence FOR review).
- A source-level style test pinning the minimum font sizes and button
  heights, so a regression is a failing test, not a surprise screenshot.

## What machine tests cannot prove here (owner walkthrough required)

Readability is a human judgement: the checkpoint passes only when the owner
(and, per the roadmap, unfamiliar users) can immediately identify where to
type, what NEXA understood, and what it needs next - without keyboard
instructions. Screenshots never substitute for that.

## Failure ledger (append-only; a failed run stays failed)

- 2026-09-02 owner audit of PS8-UI-1280x720.png: FAILED — text tiny, input a
  thin strip, panel mostly blank, no status hierarchy. Permanent entry.
- 2026-09-02 (later): machine-side assertions PASS (StyleFloorsHold:
  normal text 16 px, headings 19 px, buttons >=44 px, input >=56 px, panel
  35% of viewport clamped 420-760 px, every font behind named constants;
  literal sizes are a failing test). Surface rebuilt: status card at top in
  plain words, YOU/NEXA message cards, input directly below the
  conversation with a Send button, evidence drawer closed by default,
  Width and Hide controls, camera buttons. Screenshots at 1280x720 /
  1600x900 / 1920x1080 in `Saved/NexaTests/ui/`. NOT IMPLEMENTED: true
  drag-resize (width cycles three presets instead) - recorded, not hidden.
  CHECKPOINT B REMAINS OPEN until the owner (and unfamiliar users) judge
  the surface readable and self-explanatory.
- 2026-09-02 owner audit of the rebuilt panel (second look): FAILED —
  conversation squeezed into a small box with dead space beneath it, the
  input stranded in the middle of emptiness, text clipped mid-sentence,
  and the width fixed at three preset steps instead of being draggable.
  Permanent entry.
- 2026-09-02 (later): rebuilt again against that finding.
  - the panel now FILLS the column: status pinned top, conversation
    filling the middle, the open question in its own card, the input
    PINNED to the bottom, evidence drawer last;
  - the conversation is BOTTOM-ANCHORED (a shrinking spacer above the
    messages), so the newest message sits just above the input the way a
    phone chat does, instead of at the top of an empty column;
  - the width is DRAG-RESIZABLE from the panel's left edge (SSplitter
    handle); the preset-step button is gone;
  - rounded cards (FSlateRoundedBoxBrush, radius 10) with hairline
    borders, consecutive same-speaker lines merged into ONE card, human
    right-inset and NEXA left-inset, 1.15 line height;
  - Enter sends, Shift+Enter makes a new line, and the input says so;
  - rounded touch-sized buttons (44 px) with plain-text labels.
  A REAL defect was found and fixed during this pass: the initial splitter
  fraction was computed in Construct, when the viewport still reported its
  pre-resize size, so it hit the clamp ceiling and the panel covered 60%
  of the screen and hid the article (screenshot evidence
  `uishots-apple.log` pass). It is now applied on the first tick where the
  viewport reports a real size, and never again, so a human drag is never
  overridden. 76/76 tests; screenshots at all three resolutions re-taken.
  CHECKPOINT B REMAINS OPEN until the owner judges the surface.
