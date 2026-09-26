# The 8 × 6 world-geometry proof

Status: **implemented, unit-tested, integrated at the world level. Not product-accepted** — no live model run, no
change to the provider interface, no claim about a constructed home.

## 1. What was missing

Every geometric assertion in the suite read the **plan**. `construction_tests::zOf` sums placement values down the
parent chain and compares the total — it verifies what was *intended*. Nothing read the world back, so a synthesis
that produced something else would pass every check.

## 2. What was added

| file | role |
|---|---|
| `libs/foundation/include/nexa/foundation/geometry.hpp` | `Aabb`, `intersects`, `overlapAreaXY`, `restsOn`, `RectXY`, `Coverage`, `coverageOf` — domain-independent |
| `libs/world/include/nexa/world/geometry_query.hpp` | world-space bounds through the transform chain, `occupancy` (leaves only), `isCoarse`, `boundsAreExact`, `measureBetween` |
| `tests/unit/world_geometry_tests.cpp` | the proof, 27 checks |

**Declared limits, in the headers and the test:** axis-aligned boxes only; an AABB is a conservative over-estimate,
so a negative answer is sound and a positive one is exact only when nothing upstream rotates (`boundsAreExact`
reports which case the caller is in); `restsOn` is bounding-box adjacency and says nothing about load capacity; this
is **not a geometry kernel** — no mesh, no CSG, no swept volume, no exact solid containment.

## 3. Two corrections this work forced

**The perimeter counterexample broke my first predicate.** `storey_envelope.hpp:374` gives the `walls` part a
bounding of `X × Y × topZ` — an 8 × 6 box over a hollow ring. My AABB-coverage test would have passed
`Walls realizes level_1`, the exact case I claimed it caught. Fixed by taking occupancy from **geometry-bearing
leaves**, never a container's stand-in. `W6` now pins it.

**The 98% threshold was a fudge** hiding an unsettled question — does a slab cover the footprint or the interior?
From the code, the slab is `X + 2·reach` by `Y + 2·reach`, so it over-covers. The threshold is now **100% of the
interior at 1e-6**, with the uncovered area returned as actual rectangles.

## 4. Coordinate convention, established from the code

`storey_envelope.hpp:337-338` — the slab is `box(…, slabT)` centred at `elevation − slabT/2`, so it occupies
`[elevation − slabT, elevation]`. **A level's elevation is the top of its slab: the finished floor.**

| | expected | verified |
|---|---|---|
| ground floor slab | z ∈ [−0.250, **0.000**] | W3 |
| first floor slab | z ∈ [2.450, **2.700**] | W3 |
| slab thickness | 0.250 | W3 |
| slab span | ≥ 8.0 × 6.0 | W4 |
| clear height between slabs | **2.450** | W7 |

## 5. Result — 27/27, and it fails when the world is wrong

The decisive evidence is not that it passes. The `Stage::Geometry` refinement was **deliberately skipped** and the
suite re-run:

| suite | geometry stage skipped |
|---|---|
| `construction_tests` C3 — **plan-level** geometry | **10/10 passed — never noticed** |
| `unit_world_geometry` — **world-level** | **7 of 27 failed** |

The seven: `W1` (coarse stand-in survived), `W3` ×3 (elevations, thickness), `W4` (span), `W5` (realisation),
`W7` (measurement). The Geometry stage was then restored and the suite is green again.

That contrast is the whole point of the work: the plan can be correct and the world wrong, and only one of these
two suites can tell.

**`W1` uses a detector that already existed and nothing had ever read.** `coarseBox` writes `coarse: true` on the
stand-in every entity gets at creation; the Geometry stage replaces it. A surviving flag is therefore a free,
precise signal that refinement never ran.

**Deliberate-failure checks that are always on**, not only under neutering:

- `W6` — the walls must **not** realise a storey (uncovered area reported)
- `W8` — a storey moved 0.40 m off its elevation is detected, and no longer measures the storey height
- `W9` — a slab 9 m in the air rests on nothing
- `G3` — a 45° rotation is reported as conservative, not exact
- `G6` — a gap is not contact; a corner touch is not bearing

## 6. Verification

| check | result |
|---|---|
| `unit_world_geometry` | **27/27** |
| Native suites | **45/45 enabled**, `models_smoke` disabled |
| Dependency checker | **127 files, 0 violations** |
| Mutation test (geometry stage skipped) | **7/27 fail**, plan-level suite unaffected |

## 7. What this does NOT establish

- No live model run, no Studio run, no screenshot. This is a unit-level proof against a built world.
- No home was constructed. The 8 × 6 fixture is an authored two-storey block, not a model answer.
- `realized_by` still has **no geometric test wired into the gate**. The predicate that would power it now exists
  and is proven (`W5`/`W6`), but nothing calls it from the construction path.
- Nothing about load-bearing adequacy. `restsOn` is contact. The product wording must stay "rests on".
- Rotated parts, non-uniform scale and non-box primitives are excluded; the test asserts its own preconditions
  (`W2_bounds_are_exact_for_these_parts`) rather than assuming them.
- The provider interface is unchanged. Option B remains undecided.
