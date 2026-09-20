# Bridge B — the missing space-layout capability

Checkpoint: item B of `docs/architecture/BRIDGE-ARCHITECTURE-REVIEW-2026-09-19.md`.
Status: **implemented, unit-tested, integrated. Not product-accepted** — no world with rooms has been rendered.

## 1. The defect

The planner demands `spatial.space-layout/v1` whenever any part has the role `Space`
(`planning_service.hpp:122`). No provider in the repository supplied it:

| provider | supplies space-layout? |
|---|---|
| `primitive-concept` | no |
| `storey-envelope` v2 (12 capabilities) | no |
| `motion-behaviours` | no |

`ICapabilityRegistry::select()` picks **one** construction provider that `providesAll(hard)`. There is no
composition. So the request was refused before geometry, and **every prompt naming rooms could never build,
whatever the model answered**. The owner's 45×60 request with 3 bedrooms, a kitchen, 3 bathrooms and a store room
was refused for this reason, not because the model answered badly.

Spaces reached geometry only through `PlacedInside`, whose own comment reads: *"A part the plan could not lay out."*
A labelled cube is not a room: no boundary, no door, nothing can be inside it.

## 2. What was built

| File | Role |
|---|---|
| `libs/planning/.../space_programme.hpp` | **New.** `RequestedSpace` (quantity, storey, area), `SpaceRegion` (stable id, bounds, access, adjacency), `LayoutPlan` (regions, partitions, doors, `unresolved`). `checkLayout()` — containment, non-overlap, exact quantities, one door per space — run **over the finished result**, independent of the algorithm that made it. |
| `libs/creation/.../space_layout.hpp` | **New.** `layoutSpaces()`: a circulation spine along the longer axis, bands either side sliced in proportion to requested area, a partition and a door per space. Reusable and generic — no category word in the file. |
| `libs/creation/.../storey_envelope.hpp` | **v2 → v3.** Declares `spatial.space-layout/v1`. `spaceProgramme()` reads the programme from the understanding. `build()` lays out, **refuses with reasons if it cannot**, merges partitions into the wall runs and doors into the openings, and raises each space as its own floor region. |
| `tests/unit/space_layout_tests.cpp` | **New**, 31 checks. |

The layout module is separate from the provider because the registry cannot compose two providers; the capability
must be declared by the provider that already covers storeys and walls, while the solver stays independently
reusable and independently tested.

## 3. Verification

| Check | Result |
|---|---|
| `unit_space_layout` | **31/31** |
| Owner's programme (3 bedrooms, kitchen, 3 bathrooms, store room, 13.7×18.3 m, 3 storeys) | **8 regions, laid out, complete** |
| exact quantities / no overlap / inside the envelope / one door each | all hold |
| impossible footprint, area that does not fit, no storey | **refused with reasons, no rooms invented** |
| determinism (same request twice) | identical |
| `unit_construction_gate` B3 | room **admitted**, laid out, with floor area and a way in |
| Native suites | **42/42 enabled**, 43 registered, `models_smoke` disabled |
| Dependency checker | **125 files, 0 violations** |
| Studio editor build | **exit 0**, `spatial.space-layout` present in the shipped DLL |

### The product path, through the real CLI binary

`nexa build tests/fixtures/relations/7b-home-diag-understanding.json` — a saved 7B answer with seven rooms:

```
space-layout was required:          True
provider selected:                  storey-envelope v3   (Supported)
spatial.space-layout/v1 satisfied:  True
unsupported_requirements:           []            <- was [spatial.space-layout/v1]
capability_coverage:                PASS
```

## 4. Limits — what this does NOT establish

- **No world with rooms has been rendered, and no picture has been looked at.** Nothing here may be described as
  looking like a home.
- **Both saved model answers still refuse** — and this is the honest headline. They now fail on *relations*, not on
  capability:
  - `7b-home-diag`: windows and doors are not said to open through a wall; 4 storeys for a 2-storey request.
  - `home-understanding-7b-20260913`: the staircase is not said to connect two storeys; door and window pass
    through nothing; three parts connect to nothing.

  The capability wall is gone. **The next wall is relation completeness** — the same N7 failure as before, now
  standing alone as the thing between a request and a built home.
- Declared limits of the solver: rectilinear regions on horizontal storeys, one door each, reached from a straight
  spine. Curved, open-plan, split-level and nested spaces are reported unresolved, never approximated.
- Two tests were changed, and neither was weakened:
  - `O3` asserted `provider_version == "2"`; the provider is now v3.
  - `B3` asserted a room must be **refused**. That was only true while nothing supplied the capability. It now
    asserts the room is **admitted, laid out, with real floor area and a door** — a stronger claim than before.
