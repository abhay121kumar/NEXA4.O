# N1 — Composition and dependency repair: checkpoint record

> **Status, corrected by the owner's review of 2026-09-13 evening: PASS for the current architecture scope.** The
> registry, the typed selection and the composition root hold for the two construction capabilities and the one
> behaviour capability that exist today. This is not a proof that the boundaries survive a mechanism, a vehicle or an
> environment capability; N12 tests that.

Date 2026-09-13. Objective (owner's programme, verbatim): remove concrete construction decisions from application
mapping. Status: **exit gate met** on the evidence below. Not a product claim: the home is still a `CONCEPT_ONLY`
result and the UI still says "built" (N7's truth defect, untouched here).

## 1. Frozen input

- The frozen failure (N0, G4): `plan_from_understanding.hpp:24` constructed `StoreyEnvelopeProvider`; suitability was a
  boolean on "any level plus a footprint".
- Fixtures, unchanged and hashed in N0: `tests/fixtures/knowledge/home-understanding-7b-20260912.json`,
  `home-understanding-7b-20260913.json`, `home-understanding-3b-20260912.json`; the owner's runs `builds/bench/home-runs/owner-0810/last.json`, `live-0914/last.json`.
- No model was run. No prompt, schema or evaluator changed.

## 2. Frozen expected outcome (the owner's exit gate)

| Gate | Result | Evidence |
|---|---|---|
| Application includes no concrete provider header | met | `tools/validation/check-dependencies.ps1`: 108 files, 0 violations, with `application` no longer allowed to include `creation` and a new rule that no libs module but creation may include a provider header. Test `N1_9` scans `libs/application` for `nexa/creation/`: none. |
| Storey provider instantiated only in the composition root | met | `creation/standard_providers.hpp` is the factory; constructed in `NexaComposition.h` (Studio), `nexa_cli.cpp` `Composition` (CLI) and tests. Grep for `StoreyEnvelopeProvider` outside those: none in `libs/application`, `apps/studio`, the subsystem. |
| Provider selection explainable and deterministic | met | `ProviderSelection{kind, provider, satisfied, missing, quality, cost, degraded_output_kind, reason, considered}`; `N1_2`, `N1_3` (same JSON twice), `N1_4` (subject renamed to "xyz-thing" and "engine": identical selection). |
| Removing the storey provider makes the home honestly unsupported | met, as Partial | `N1_5`: with only the primitive provider the home is `Partial` by `primitive-concept`, `missing_requirements` names `construction.storey-stack/v1`, `assembly.host-opening/v1` and the rest, the reason says "leaves unsupported: …", the plan's limitations carry each as "unsupported: <id> (<because>)". With no provider at all: `Unsupported`, `CAPABILITY_UNAVAILABLE` (`N1_6`). |
| Existing world/runtime regression tests still pass | met | native ctest 27 of 27 enabled (was 26; `unit_planning_service` added, `unit_physical_graph_to_plan` became `unit_primitive_concept`); in-engine 22 of 22 (`builds/ue/automation/index.json`, 14:26). |
| Pivot rule: selection never checks subject names | held | Selection reads requirement ids against declared ids only; `N1_4`. The storey-by-name rule remains a *derivation* with provenance (`derivations.hpp`), applied by the planner before conversion, never by the registry. |

## 3. Implementation boundary (what changed, and only that)

New:
- `libs/planning/include/nexa/planning/physical_system_plan.hpp` — the seed (schema v0) of N5's domain-neutral plan: semantic parts, systems, relations, motions, cycle, typed capability requirements with a `because`.
- `libs/planning/include/nexa/planning/vocabulary.hpp` — word helpers and storey ordinals shared by planner and providers.
- `libs/planning/include/nexa/planning/capability.hpp` — `IConstructionProvider`, `IBehaviourProvider`, `ICapabilityRegistry`, `ProviderSelection`; descriptors declare `provides`, `needs`, roles, relations, quality, cost, degraded output kind; every id typed and versioned (`isTypedCapabilityId`).
- `libs/creation/include/nexa/creation/procedural/storey_planner.hpp` — the layout step, ported to the neutral plan, now inside the building capability.
- `libs/creation/include/nexa/creation/primitive_concept.hpp`, `motion_behaviours.hpp`, `standard_providers.hpp`.
- `libs/runtime/include/nexa/runtime/projector.hpp` — `IWorldProjector`, `NullProjector`.
- `libs/application/include/nexa/application/planning_service.hpp` — `IPhysicalPlanner`, `SemanticPlanner`, `WorldPlanningService`, `PlanOutcome`.
- Tests: `tests/unit/planning_service_tests.cpp` (17 checks, 2 controls), `primitive_concept_tests.cpp` (19).

Changed: `storey_envelope.hpp` (an `IConstructionProvider`; `build(PhysicalSystemPlan)` = layout + `raise(ConstructionPlan)`; classified experimental), `nexa_application.hpp` (validator injected by the root), `NexaComposition.h` (owns validator, planner, registry, providers, kernel, projector), `NexaProjectionSubsystem.{h,cpp}` (kernel held by pointer, implements `IWorldProjector`, builds through `PlanWorld`), `nexa_cli.cpp` (its own composition root), `derivations.hpp`, `construction_tests.cpp`, `CMakeLists.txt`, `tests/unit/CMakeLists.txt`, `check-dependencies.ps1`, `DIRECTORY-AND-DEPENDENCY-CONTRACT.md`.

Deleted: `libs/application/include/nexa/application/mapping/{physical_graph_to_plan,plan_from_understanding,spatial_planner}.hpp`, `tests/unit/physical_graph_to_plan_tests.cpp`.

## 4. Focused tests and negative controls

`unit_planning_service`: N1_1 (typed declarations, typed requirements), N1_2 (Supported with explanation), N1_3
(determinism), N1_4 (blind to names), N1_5 (storey provider removed), N1_6 (no provider), N1_7 (engine never gets the
envelope; Partial pending a mechanism capability), N1_8 (behaviour selected on its own; flow explicit), N1_9 (no
creation header in the application). Controls: a provider declared with the free word "box" is reported misdeclared;
"thread" and "gear_teeth" are not typed capability ids.

## 5. Real application test

- In-engine `P10_9_AnUnderstandingIsBuiltIntoAWorldOfItsParts` through the subsystem, the composition root and the
  registry: passes (22 of 22 at 14:26).
- CLI `nexa build` on the owner's 7B run (`owner-0810/last.json`): `construction: Supported - storey-envelope …`,
  112 entities; the world evaluator gives the same 3 of 3 applicable as N0 (roles still absent in that saved file; see
  N0 G6). On the 3B live run: Supported, 87 entities, the two model-authored words `thread`, `gear teeth` still surface
  as limitations (N2 removes model authorship).

## 6. Retained raw evidence

`builds/bench/n1-20260913/` with `SHA256SUMS`: the two rebuilt worlds, `studio-check.log`, `index.json` (in-engine),
`unit-planning-service.json`, `unit-construction.json`, `unit-primitive-concept.json`. Build log of the editor target:
`builds/ue/logs/` (UBT 14:21 to 14:26).

## 7. Explicit non-achievements

- "Honestly unsupported" is reported as `Partial` when a degraded concept exists and `Unsupported` only when no provider
  covers anything. The unsupported requirements are explicit in both; the word "Unsupported" alone is reserved for the
  latter.
- The model still authors `required_capabilities`; the 3B's `thread, gear teeth` still reach the plan's limitations. N2.
- Two composition roots exist (Studio and CLI) sharing one provider factory; the CLI's holds no kernel.
- The physical system plan is a v0 seed (N5 completes it); `ConstructionPlan` stays inside the building capability as N5 requires.
- The validator is injected by the Studio root; the CLI's `NexaApplication` still makes its own from the config.
- Provider descriptors declare `roles` and `relations` as words for a person; N5 will check plans against them.
- The Studio's "Done - your home is built" wording is unchanged (N7 truth defect).
- No model run, no prompt change, no evaluator change, no UI layout change.
