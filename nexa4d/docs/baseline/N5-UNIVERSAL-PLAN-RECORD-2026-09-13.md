# N5 — Universal Physical System Plan: checkpoint record

> **Status, corrected by the owner's review of 2026-09-13 evening: PASS as an initial representation, not a proof of
> universal breadth.** The v1 plan carries a home and an engine and refuses invalid graphs. Two categories are not
> breadth: a park, a vehicle and anatomy have not been represented, and `VehiclePlan` and `EnvironmentPlan` do not
> exist. The breadth claim belongs to N12 and N13.

Date 2026-09-13. Objective (owner's programme, verbatim): create the domain-neutral representation between
understanding and specialised construction. Status: **exit gate met** on the evidence below. Not a product claim.

## 1. Frozen input

- The frozen failure (N0 row 19/20, review §3): `ConstructionPlan` was the only plan and is building-shaped; an engine,
  a park or anatomy would have been forced into it.
- Fixtures unchanged; the owner's 7B home run (`builds/bench/home-runs/owner-0810/last.json`) and the 7B engine bench
  run of 2026-09-11 (`builds/bench/7b-four-stroke-engine.json`) are the two real inputs. No model run.

## 2. The plan (physical_system_plan.hpp, schema nexa.physical-system-plan.v1)

Exactly the owner's list: semantic assemblies (systems and parts that hold parts), semantic parts, interfaces (opening,
connection, joint, support, contact, flow, containment), containment graph, support graph, flow graph, kinematic graph,
spatial constraints (above, below, adjacent, aligned, intersects, opens_through, inside: relations, never
coordinates), behavioural requirements (motions and the cycle), state variables (angle, displacement, opening, phase,
named state), uncertainty, capability requirements (typed, versioned, with `because`), unresolved questions.
`deriveStructure()` fills the derived parts deterministically from parts, relations, motions and states;
`validate()` refuses graph edges to unknown parts, containment cycles or two containers, support cycles, self joints.

Specialised translations: `ConstructionPlan` stays inside the building capability (`storey_planner.hpp`, unchanged
from N1); `MechanismPlan` (`planning/mechanism_plan.hpp`) with its translator `creation/mechanism/mechanism_planner.hpp`
(links, revolute/prismatic/gear joints, drivers, cycle, the fixed frame as a recorded assumption). The primitive
concept reads the universal plan directly. No vehicle or environment translation exists (§8).

## 3. Frozen expected outcome (the owner's exit gate)

| Gate | Result | Evidence |
|---|---|---|
| The same universal plan represents both the frozen home and frozen engine | met | U1 (both v1, both valid); U2 home: 8 assemblies, containment/support edges, opening and connection interfaces, above/opens_through constraints, named states; U3 engine: kinematic and flow edges, joint interfaces, angle/displacement state variables. Real runs: owner's home → 8 parts, 8 assemblies, 12 interfaces, support 7, kinematic 0; 7B engine → 11 parts, kinematic 6, 15 state variables, mechanism 10 links / 6 joints / 4 drivers. |
| Neither plan contains render-engine actors or coordinates | met | U4 scans every JSON key of both plans; the real runs' `.system.json` files hold no x/y/z/position/rotation/transform/actor/mesh/x_m/elevation_m/placement key. |
| No provider default is written back as an understood fact | met | U5: after the envelope build the universal plan's JSON is identical to the planner's output and no part carries a size; the 8 m by 6 m footprint lives only in the creation plan's assumptions. |
| Invalid support, containment and kinematic graphs are rejected before synthesis | met | U6: a support cycle → `INVALID_PHYSICAL_SYSTEM_PLAN … SUPPORT_CYCLE`, no entity planned; a containment cycle and a self joint fail `validate()`; control: an edge to a part that does not exist. |

## 4. Implementation boundary

New: `libs/planning/include/nexa/planning/mechanism_plan.hpp`, `libs/creation/include/nexa/creation/mechanism/mechanism_planner.hpp`,
`tests/unit/physical_system_plan_tests.cpp` (14 checks, 1 control). Changed: `physical_system_plan.hpp` (v1 structure,
`deriveStructure`, `validate`), `planning_service.hpp` (named states, structure, `deriveUnresolved`: unsupported upper
storeys, openings through nothing, drivers that are not parts), the CLI (`nexa build` writes `<world>.system.json`
and, when anything moves, `<world>.mechanism.json`), `tests/unit/CMakeLists.txt`.

## 5. Tests and real application test

Native 31 of 31 enabled (`unit_physical_system_plan` added); in-engine 22 of 22 (16:06); dependency checker 114 files,
0 violations. CLI `nexa build` on the owner's home and on the 7B engine: both plans written and inspected
(`builds/bench/n5-20260913/*.system.json`, `engine-7b.world.json.mechanism.json`). The engine stays honestly
`Partial` (kinematic joints unsupported); its mechanism translation reproduces the 7B's own oddities ("camshaft
rotates_about piston", "fuel tank drives fuel pump") without correcting them, which is the point: the plan represents
what was understood.

## 6. Retained raw evidence

`builds/bench/n5-20260913/` with `SHA256SUMS.txt`: both worlds, both `.system.json`, the engine `.mechanism.json`,
selection files, `unit-physical-system-plan.json`, studio-check log, automation index.

## 7. Explicit non-achievements

- `VehiclePlan` and `EnvironmentPlan` do not exist; no stub pretends to. They arrive with their categories (N13).
- No capability builds a `MechanismPlan`; the engine is Partial until N12.
- Spatial constraints are relations, not yet solved: N6 turns them into a consistent arrangement or a refusal.
- `unresolved` holds three rules (unsupported upper storey, opening through nothing, driver that is not a part); the
  owner's home run raised none because the storey-by-name derivation supplies its `above` and the 7B gave a support chain.
- The UI still says "built" (N7).
