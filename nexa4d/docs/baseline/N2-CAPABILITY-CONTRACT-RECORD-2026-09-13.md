# N2 — Capability contract repair: checkpoint record

Date 2026-09-13. Objective (owner's programme, verbatim): stop the model from hallucinating implementation operations.
Status: **exit gate met** on the evidence below. Not a product claim: the home remains `CONCEPT_ONLY`; the UI still
says "built" (N7's truth defect).

## 1. Frozen input

- The frozen failure (N0, G3): the 3B live run `builds/bench/home-runs/live-0914/last.json` lists `thread, gear teeth`
  as required capabilities for a home, copied from the examples in the relationships contract's prose.
- Fixtures unchanged (hashed in N0). Frozen prompt file unchanged: `tests/prompts/CATEGORY-LADDER-FROZEN-v2.json`.
- The evaluator was versioned BEFORE the run it judges: `evaluate-outcome.py` v2-2026-09-13 (`EVALUATOR_VERSION`),
  written and regression-tested (7 new tests) before the 3B integration run at 14:40.

## 2. Frozen expected outcome (the owner's exit gate)

| Gate | Result | Evidence |
|---|---|---|
| A house cannot request thread or gear generation unless the graph contains such a feature | met | `N2_1`: `gear_teeth`, `thread` injected into a house relationships answer; the reader records them as `ignored_operations`, never a requirement; the plan requests neither `feature.thread/v1` nor `feature.gear-teeth/v1`; the envelope is still Supported. CLI on the 3B live file: "the model offered build operations (thread, gear teeth); ignored", coverage PASS. |
| Unsupported capabilities point back to the graph requirement that caused them | met | every `CapabilityRequirement` carries `because` (part ids, relation triples); `N2_3` checks `physics.deformable-tissue/v1` names the gasket; limitations read "unsupported: <id> (<because>)". |
| Every capability identifier is typed and versioned | met | `isTypedCapabilityId` on every derived requirement (`N1_1`, `N2_3`) and every shipped declaration (`N1_1`); the evaluator v2 fails an untyped id. |
| Capability examples cannot leak from schema prose into model output | met | `required_capabilities` removed from the B2 contract and instruction (v2 schema files); `N2_4` scans both contract texts and the B2 instruction for revolve, thread, gear teeth, weld, required_capabilities: none. |
| Detection control: inject `gear_teeth` into a house response; parser ignores it, planner never requests it | met | `N2_1` (planning), `F_a_build_operation_the_model_offers_is_ignored_not_authoritative` (knowledge reader: recorded, uncertainty written, coverage untouched). |

## 3. What changed

- Model emits semantic needs, not operations: B2 (`nexa/physical-relationships/v2`) has no `required_capabilities`;
  B3 (`nexa/physical-dimensions/v2`) adds `material_behaviours` (closed keyed object per part: rigid, flexible,
  soft_tissue, fluid, granular, unknown) and `precision` (coarse, fitted, machined, unknown). v1 schema files kept as
  history; `schemas/intent/*.v2.json` byte-identical to the embedded contracts (drift test).
- `PhysicalGraph`: `required_capabilities` removed; `ignored_operations`, `precision`, per-part `material_behaviour`
  added; old saved files load with their model-authored list demoted to ignored operations.
- Validator: `capability_coverage` is no longer computed from model words; it stays NOT_CHECKED until the planning
  service settles it from the registry's selection (PASS when construction and behaviour are both Supported).
- Planner derives typed requirements from roles, relations, motions, material behaviour and precision
  (`physics.deformable-tissue/v1`, `physics.fluid-volume/v1`, `physics.flexible-body/v1`, `physics.granular-volume/v1`,
  `precision.machined/v1`, `precision.fitted/v1` added). The application records `capability_requirements` at
  understanding time and `capability_selection` + `unsupported_requirements` after planning; the Studio saves the
  understanding after the build; the CLI writes `<world>.selection.json` beside the world.
- UI: the summary line reads the typed unsupported requirements (truth wording only; no layout change).

## 4. Focused tests and negative controls

`unit_planning_service` 26 checks (N1_1..N1_9, N2_1..N2_5, 2 controls); `unit_knowledge` 55 (new control
`F_a_build_operation_the_model_offers_is_ignored_not_authoritative`, `F_an_unknown_material_behaviour_is_reported_not_defaulted`,
K5b extended); `unit_primitive_concept` 19 (G6 now on machined precision and the settled coverage);
`unit_evaluate_outcome` +7 (v2 rule, leak fails, untyped fails, undeclared leftover fails, unplanned passes, old files keep v1).
Native 27 of 27 enabled; in-engine 22 of 22 (14:40 before the fix, 14:51 after).

## 5. Real application test (focused integration, 3B, research licence; not an acceptance run)

`builds/bench/n2-20260913/3b-home.json` + `transcripts-3b/` (every request and response), 14:40 to 14:45:
- The N2 contracts were answered in full by the 3B: material behaviours for all 13 parts (12 unknown, doors rigid),
  precision unknown, no ignored operations; outline 47 s, total 274 s, 2263 tokens.
- Evaluator v2: 10 of 14 (same failures as the best 3B bench run: staircase, its `connects`, the load path, 47 s).
- **Failure caught and fixed under the anti-loop rule**: the 3B said "windows slides_in walls, roof slides_in walls";
  the planner derived `assembly.kinematic-joint/v1` from the relation word alone; the home degraded to a Partial
  primitive concept (4 of 5 world criteria, door not hosted). Root cause: a joint requirement from a relation type
  without a moving part. Test `N2_5` frozen first; smallest fix: a joint needs a part with the role mechanism or a
  motion at one end. The same saved understanding rebuilt: Supported by storey-envelope, 43 entities, world evaluator
  5 of 5 applicable (`3b-home.after-fix.world.json`, `.selection.json`). No prompt or schema changed for the fix.

## 6. Retained raw evidence

`builds/bench/n2-20260913/` with `SHA256SUMS.txt` (112 files): the 3B understanding, transcripts, bench result, worlds
before and after the fix with their selection files, evaluator v2 reports, world-evaluator reports, both
studio-check logs and automation indexes, unit result files.

## 7. Explicit non-achievements

- The 3B answered "unknown" for 12 of 13 material behaviours and for precision: the semantic needs exist in the
  contract, but this model rarely fills them; N4's grounded candidates and N7's 7B runs will show what they yield.
- Coverage PASS means "the registered providers cover every derived requirement", not that the construction is
  correct or complete; `physical_system_completeness` stays NOT_CHECKED.
- The home's frozen score is unchanged (10 of 14 on the 3B; 8 of 14 was the live 7B house). N2 was never meant to move it.
- The evaluator's v1 rule still judges old-format files, so N0's baseline scores stand as recorded.
- One 3B run is one sample; no acceptance claim rests on it.
