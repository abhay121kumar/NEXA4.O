# Finding: the provider fuses "level" and "slab" into one entity

Status: **investigation only. No code changed.** Tree verified green first: HEAD `39f0aed` + the uncommitted
`realized_by` predicate and world-geometry proof, **45/45 enabled suites**, uncommitted diff confirmed to contain
only those two pieces of work.

## What the code does today

`storey_envelope.hpp` `raise()`, one slab per storey:

```cpp
add(L.part_id, L.name, "understood.part", "root",
    Json{{"geometry", box(X + 2*reach, Y + 2*reach, slabT)}, ...},
    Vec{0, 0, L.elevation_m - slabT / 2.0});                       // :336-339
```

The slab entity **is the level part**. `level_1` carries the slab geometry directly. There is no separate slab.

A structural element that is neither foundation, wall nor roof, and is not attached as a layer or member, falls
through `storey_planner.hpp:284` into `cp.placed` with the reason **"not part of the envelope"**, and `raise()`
then emits it as:

```cpp
box(0.3, 0.3, 0.3)   at   Vec{x, y, level.elevation_m + 0.2}      // :546-547, "small blocks ... in a row"
```

## Why this matters for the agreed model

The agreed separation was:

```
Level (spatial)  --realized_by-->  slab / frame (structural, carries load)
```

The saved 7B answer's own load chain is `foundation -> structural_frame -> floors -> rooms`. Under the current
provider that chain becomes:

| model part | role in its own load chain | what the provider builds |
|---|---|---|
| `foundation_2` | bottom of the chain | real slab, `box(X+0.4, Y+0.4, 0.3)` |
| `structural_frame_2` | carries the floors | **a 0.3 m cube on the slab** |
| `floors_2` | carries the rooms | **a 0.3 m cube on the slab** |
| `level_1`, `level_2` (derived, spatial) | not in the model's chain | **the real slabs** |

The parts the model says carry the building are decoration; the load-bearing geometry belongs to the spatial
identities. This is the inverse of the agreed model, and it means:

- `realized_by(level_1, floors_2)`, wired geometrically, would **fail** against this provider — `occupancy(floors_2)`
  is a 0.09 m² cube, not a floor.
- The world-geometry proof's `W5_a_slab_realises_its_storey` passed by measuring `ownBounds(first floor)` — the
  **level entity's own** slab. It proves the coverage predicate. It does **not** prove the realisation model, and
  must not be read as if it did.

## The fork

**A. The provider honours the realisation.** When a structural part is designated as a level's realiser, the slab
is generated **as that part's geometry** (keyed `floors_2`), and the level becomes a spatial container with no
solid of its own (or a thin region marker). The model's load chain then lands on real geometry; `realized_by` has
a geometric meaning; rooms are contained by levels and stand on slabs that are structural parts. This matches
everything agreed so far.

**B. Keep the fusion.** Level = slab. Then `realized_by` is redundant for this provider and should not enter its
gate; the support path would have to treat a level as its own slab — which is the "a storey is load-bearing"
conflation already rejected.

**Recommendation: A.** It is the only option consistent with the agreed contract, and it is what makes the
`realized_by` predicate worth having. It is also a change to the provider's construction model, not a one-line fix,
so it belongs after a ruling.

## What has to be true for A, before Option B

1. The provider needs a way to know which part realises a level. Today nothing produces `realized_by` — which is
   the same gap Option B's `propose()` exists to fill. So A and Option B are coupled: A is what `propose()` proposes
   and what the geometry test verifies.
2. When no part realises a level (the model named none), the provider must still raise a slab — as a **provider
   assumption**, attributed with `OriginKind::ProviderAssumption`, not silently as the level.
3. The 8 × 6 proof gains one case: a designated realiser's `occupancy` covers the interior at the level's elevation,
   and a non-realiser (`Walls`, a 0.3 m cube) does not. The predicate for this already exists and is proven.

## Verification of the current state

| check | result |
|---|---|
| uncommitted diff = `realized_by` predicate + geometry proof only | confirmed by hunk inspection |
| native suites on the current tree | **45/45 enabled**, `models_smoke` disabled |
| files changed after the proof | none in source |
