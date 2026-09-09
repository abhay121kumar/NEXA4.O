# NEXA 4D: product statement

Verbatim from the owner's roadmap of 2026-09-06:

> NEXA is a generic real-time 4D creation system where an ordinary person describes any physical thing, sees it
> created immediately, explores every part, changes it conversationally, and observes its behaviour and state
> through time.

It is not a CAD application, not a 3D generator, and not a governance product.

## What that sentence demands of the application

| Clause | What must be true in the running application |
|---|---|
| an ordinary person describes any physical thing | a sentence typed in everyday words is understood: what the thing is, how many of what, how big, what it is made of, what it should do |
| sees it created immediately | something recognizable appears at once and gets better while they watch |
| explores every part | every visible piece is a named part that can be found, selected, inspected and isolated |
| changes it conversationally | "make the seat wider" works, in words, with the consequences shown and reversible |
| observes its behaviour and state through time | the thing moves, has states, and can be scrubbed through time deterministically |
| generic | one pipeline; domain knowledge lives in replaceable providers; no category logic in the core |
| real-time | interactive frame rates on the minimum hardware profile while creation continues in the background |

## The two gates every phase carries

A **framework gate** proves the mechanics on prepared data. A **product gate** proves the sentence above: a real
prompt entered through the application produces a recognizable, editable 4D thing on screen that ordinary words can
modify. Only the product gate is ever reported as a phase passing.

## Where the honest status lives

`docs/results/PROGRAMME-STATUS-CORRECTION-2026-09-07.md` governs the programme status. Phase records under
`docs/results/` carry a correction notice where an earlier verdict overclaimed.
