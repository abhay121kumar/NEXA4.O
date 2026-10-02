# One card with tabs, on the owner's 13:04 sentences (2026-10-02, 18:00)

The owner's ruling of 2026-10-02: "there should be only one card, and in it multiple tabs, like Chrome ... don't remove
anything, don't remove the information, just present it nicely in one place". The cards that floated on their own are
now the tabs of one card at the left, with the box you type in at its foot:

| tab | what it holds (nothing was removed) |
|---|---|
| Conversation | what you said and NEXA's answers, its questions with one-click sentences; Copy and Save |
| Steps | the seven steps of a model run with their stopwatch (shown once a run has happened) |
| Understood | every part NEXA understood, who said it, how big it was built |
| Part | the part you clicked: what it is, how many, material, size, Show how it works, Explore parts, Make it bigger, "..." for engineers |
| Parts | every piece, the search, Only this / Show all / Go to, what it is made of, what you asked for, Take back / Put back |

A-, A+ and "Full view" (the card as large as the window allows, and back; nothing is hidden) work in every tab. The
card's right edge makes it wider or narrower and its top edge taller or shorter. The Timeline button, the time strip
and "Show how it works" are always shown again, as in the owner's committed interface.

The real NexaStudio, no model, frozen answer `qa/tests/fixtures/baseline-v4-20261001/run1-20261001-0054.json`, the
owner's 14 sentences of 13:04 (`third_party/ai_agent_debugging/harness/pictures-owner1304.ps1`). `small-*` is the
owner's 1200x572, `large-*` was asked for at 1920x1080 and came out 1840x980. `*-step<k>` is after sentence k;
`*-tab-<name>` is each tab after the conversation (the Steps tab appears only after a model run, so with no model its
picture shows the Conversation tab). `first-screen-1120x560.png` is the empty first screen (the warm-up run, which
comes out 1120x560): only the box to type in, no bar in the middle. Chain on this code:
`logs/build/friday-chain-20261002-175326.md` (native 52 of 52, dependencies 141 files 0 violations, Studio 27 of 27).
Every sentence was answered as in `studio-pictures-20261002-round4-pass2/README.md`.
