# N6 — Constraint and alternative solver: checkpoint record

> **Status, corrected by the owner's review of 2026-09-13 evening: LIMITED PROTOTYPE PASS - a storeyed-envelope
> consistency solver, not a general physical or structural solver.** Three limits are now on the record:
>
> 1. Several hard checks pass when the element is absent: with no staircase `stair_connects_levels` reads "no stair is
>    planned"; with no named roof `roof_supported` is satisfied because the envelope adds an assumed one; with no
>    foundation `foundation_below` is satisfied because the lowest storey rests on the ground. That separation is only
>    sound because N7's construction gate judges completeness first, on what was UNDERSTOOD. The solver proves
>    consistency of the elements present; it never proves the house is complete or physically correct.
> 2. `support_continuity` checks that generated walls reach the floor above. It does not prove a semantic load path
>    from the upper storey through structural elements to the foundation; that check is added in N7A.5.
> 3. There is no optimisation among alternatives, no circulation clearance, no accessibility, no structural analysis.
>    The repairs are reorder, clamp, spread and move.

Date 2026-09-13. Objective (owner's programme, verbatim): turn semantic requirements into physically consistent
arrangements. Status: **exit gate met** on the evidence below. Not a product claim.

## 1. Frozen input

- The frozen failure (N0 row 21, review "We already let the solver produce geometry" → not really): geometry came from
  defaults and placement rules; nothing checked overlap, support, clearance or bounds; the saved world had 0 constraints.
- Fixtures unchanged; the four saved home runs are the real inputs. No model run, no prompt or schema change.

## 2. The solver (creation/procedural/storey_solver.hpp, inside the building capability)

Deterministic evaluate-repair rounds over the laid-out `ConstructionPlan`, seeded only for ties. Exactly the owner's
initial list for the home, each named, hard or soft, with an explanation and the repair made:

| Hard | Soft |
|---|---|
| level_ordering (what the plan says is above stands higher) | min_clearance (0.3 m between openings) |
| support_continuity (each storey on the walls of the one below; the lowest on the ground) | storey_height_in_range (2 to 6 m) |
| opening_in_wall_bounds | footprint_aspect |
| openings_non_overlapping | stated sizes honoured (a clamped or replaced stated size is a recorded trade-off) |
| stair_connects_levels (adjacent storeys, inside the footprint) | |
| roof_supported (on the top storey) | |
| foundation_below (under the lowest storey; a storey never carries its foundation) | |
| units_and_dimensions (finite, positive, metres) | |

The envelope provider lays out, **solves**, then raises; a hard constraint no repair satisfies refuses the construction
(`CONSTRAINTS_UNSATISFIED`, with every unsatisfied constraint named); the report travels with the creation plan
(`solver_report`), and the CLI prints it constraint by constraint.

## 3. Frozen expected outcome (the owner's exit gate)

| Gate | Result | Evidence |
|---|---|---|
| Solver receives no coordinates from the model as authoritative values | met | S8: the universal plan the solver reads has no coordinate; stated sizes are hints, checked and recorded when rejected (S4: a 9 m window and a 50 m storey clamped or replaced, each a named trade-off). |
| All hard constraints satisfied or construction refused | met | S1 (the home: 8 hard, 3 soft, all satisfied, each explained); S5 (a plan whose storeys are each above the other: `level_ordering` unsatisfied, the provider refuses with `CONSTRAINTS_UNSATISFIED`, the service reports the refusal and builds nothing else). |
| Soft-constraint trade-offs recorded | met | S2/S4: every shrink, move or replaced stated size is a `trade_offs` line and an assumption on the plan; S6: a soft constraint left standing is listed. |
| Same inputs and seed reproduce the same result | met | S3: identical plan and report JSON on a second run; another seed still satisfies every hard constraint. |
| Solver timeout returns the best validated partial result, marked incomplete | met | S6: at `max_iterations = 0` with forced overlaps the report is incomplete and lists what stands unsatisfied; with only a soft constraint left, the plan is built and marked incomplete in its limitations. |

## 4. Implementation boundary

New: `storey_solver.hpp`, `tests/unit/storey_solver_tests.cpp` (15 checks, 2 controls). Changed: `plan.hpp`
(`solver_report`), `storey_envelope.hpp` (solve before raise; refuse; report and trade-offs on the plan), the CLI
(prints the solver's verdict), `tests/unit/CMakeLists.txt`.

## 5. Tests and real application test

Native 32 of 32 enabled; in-engine 22 of 22 (16:39); dependency checker 115 files, 0 violations. The four saved runs
rebuilt through the solver (`builds/bench/n6-20260913/`): owner's 7B (8 hard + 3 soft satisfied, 6 of 6 world
criteria), the 3B run of 14:45 (8 of 8), the 3B house run (7 of 8: the door and window hang under the storey's runs,
not under the wall part, see §7), the 3B live run of 09:14 (7 of 7). In every case 0 rounds were needed: the layout
step already produced consistent arrangements; the solver's repairs are proven on injected violations (S2, S4, S7).

## 6. Retained raw evidence

`builds/bench/n6-20260913/` with `SHA256SUMS.txt`: four worlds with selection, system and world-evaluator files,
`unit-storey-solver.json`, studio-check log, automation index.

## 7. Explicit non-achievements

- The solver arranges the storeyed envelope only: no rooms, no interior circulation route, no grid, no accessibility,
  no kinematic compatibility. The repairs are reorder, clamp, spread and move; nothing is optimised among alternatives
  beyond the deterministic tie-break.
- A defect found in the solver during its own tests (repair notes lost between rounds) was fixed under the anti-loop
  rule; the four real runs needed no repair, so the repairs are proven on injected cases only.
- The 3B house run's door and window are hosted on the storey's runs because that model gave the wall part no relation
  to them; the solver keeps them within bounds but cannot invent the `opens_through` the model did not state.
- The UI still says "built" for a concept (N7, next).
