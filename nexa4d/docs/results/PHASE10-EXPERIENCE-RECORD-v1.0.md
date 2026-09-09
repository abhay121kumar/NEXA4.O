> **CORRECTED 2026-09-07: FAIL as a premium experience (panel never photographed, ordinary language refused). Interface quality is engineering, not owner judgement, until a working product exists. See PROGRAMME-STATUS-CORRECTION-2026-09-07.md.**

# Phase 10 record: premium product experience — VERDICT CORE PASS, OWNER JUDGEMENT HOLD

Gate: `docs/results/PHASE10-VERIFICATION-20260907-031004.json`. Ten mechanical checkpoints pass. One is held for the
owner and is not claimed.
Core suite: 31 checks pass, 5 detection controls all went red. In-engine suite: 14 of 14, six of them Phase 10.

## The design decision that shaped the phase

Search, the inventory, explode offsets, inspection, edit history and progress are questions about the world, so they
were built beside the world rather than inside the interface. The interface asks and draws. Two consequences: the
experience is proven without a renderer, and a second front end would get all of it for free. The in-engine tests
check that the app asks the core rather than reimplementing it.

## What the person can now do

| Feature | Where it lives | Verdict |
|---|---|---|
| Find a part by name or kind | core, ranked | PASS |
| Pull the thing apart and see an inventory by kind | core offsets, actors displaced | PASS |
| Scrub the timeline | kernel clock | PASS |
| Inspect a part in plain words | core | PASS |
| Descend to technical detail on request | core | PASS |
| See what they asked for, and take it back | core history, kernel undo | PASS |
| See what is being built while it builds | core progress | PASS |
| Move the camera smoothly, go to a part | engine | PASS |
| Type an instruction | engine, refused honestly for now | PASS |

**Simple by default.** The plain inspection names the part, its material, what holds it, what moves over time and
what it is joined to. It is checked mechanically for the absence of identifiers, paths and types. The technical
answer adds entity and component identifiers, behaviour parameters, limits and dependency rules, and still opens
with the plain sentence.

**Nothing in the view can damage the world.** Exploding displaces actors and leaves the content hash untouched.
Scrubbing reads state at an instant and leaves the content hash untouched. Isolating is recorded in the history as a
view change, distinct from a world change.

**The camera eases and arrives.** A move interpolates exponentially, so it is frame-rate independent and cannot
overshoot; it is proven to still be travelling after one frame and to arrive exactly where it was sent. Dragging is
exempt, because a drag should feel direct.

## The honest part

The instruction box does not understand ordinary words, because no language model is configured. Typing "make the
piston wider" produces: no language model is configured, use the controls, or give me a structured instruction. It
changes nothing, and it still records what was asked. A structured instruction is carried out, takes effect, and
undoes exactly. This is checked in the engine as a first-class behaviour rather than left as an unhandled case.

## Defect found in this phase

The interaction library included the behaviour library directly, which the dependency contract does not permit. The
dependency checker caught it on the run after the code was written, and the Phase 3 gate went to HOLD because of it.
The include was unused and was removed; the checker is clean at 61 files and Phase 3 was re-gated to PASS. Nothing
was added to the contract to make the violation legal.

## What is not claimed

- **Whether the interface is good is not a mechanical question.** The controls, the wording and the layout exist and
  are proven to work. Only the owner can say whether it feels like a premium product, which is why that checkpoint
  is held rather than passed.
- The panel has not been photographed. The in-engine tests exercise the subsystem the panel calls, not the widgets.
- Search matches names and kinds. It does not understand descriptions.
- The inventory groups by semantic kind, which is what the plan gave each part. It is not a bill of materials.
- Explode fans parts outward from what holds them. It is not an assembly-order explosion.
- The instruction box accepts structured instructions, which is not a product feature for an ordinary person. It
  exists so the path is real and testable before a model is connected.
