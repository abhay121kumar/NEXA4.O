# Owner checkpoint programme — 2026-09-13 (verbatim copy; the machine does not modify this text)

The proposed direction is partly correct, but the order and several technical decisions would push NEXA into another loop.

The correct next programme is not "add knowledge, improve the house, then continue categories." It is:

> Freeze the truth → repair architectural boundaries → establish provenance and capability contracts → build grounded planning and solving → pass one complete home slice → prove the architecture on an engine.

No code should be changed until Checkpoint N0 produces the frozen baseline described below.

## 1. Review of the supplied analysis

### Correct conclusions

These are valid:

- `StoreyEnvelopeProvider` is constructed directly inside the application mapping.
- Provider selection is extremely weak: the existence of a level/storey effectively selects the envelope path.
- The 3B model copied inappropriate capability examples such as `thread` and `gear_teeth`.
- The application says "built" although the result is `CONCEPT_ONLY`.
- The knowledge source is empty.
- Generated entities lack structured lineage.
- The house has no meaningful behaviour.
- Geometry modification must target stable semantic entities, then regenerate dependent geometry.
- LLM output should describe semantic and functional requirements—not directly become trusted geometry.

Research supports using semantic/spatial constraints followed by optimization. Holodeck explicitly avoids direct numeric LLM layouts because they can overlap or violate physical plausibility, while Infinigen Indoors uses a constraint language and solver for contextual placement. [Holodeck paper](https://openaccess.thecvf.com/content/CVPR2024/papers/Yang_Holodeck_Language_Guided_Generation_of_3D_Embodied_AI_Environments_CVPR_2024_paper.pdf), [Infinigen Indoors paper](https://openaccess.thecvf.com/content/CVPR2024/papers/Raistrick_Infinigen_Indoors_Photorealistic_Indoor_Scenes_using_Procedural_Generation_CVPR_2024_paper.pdf)

Stable semantic references are also important. FreeCAD documents how downstream features can break when they depend on generated face or edge names that change after recomputation. NEXA should regenerate geometry from stable semantic IDs and constraints, not treat generated faces or pieces as authoritative objects. [FreeCAD topological naming documentation](https://github.com/FreeCAD/FreeCAD-documentation/blob/main/wiki/Topological_naming_problem.md)

### Incorrect or incomplete conclusions

#### "We already let the solver produce geometry"

Not really.

NEXA currently applies deterministic heuristics and defaults. It does not have a general constraint solver performing:

- collision avoidance;
- support satisfaction;
- opening containment;
- accessibility;
- load-path continuity;
- alignment;
- clearance;
- kinematic compatibility;
- optimization among alternatives.

The research lesson is therefore a future design direction—not an already achieved NEXA capability.

#### "Replace capabilities with one closed enumeration"

A single global enum such as:

```text
box
extrude
revolve
thread
gear_teeth
soft_tissue
```

mixes different abstraction levels:

- `extrude` is a geometric operation.
- `gear_teeth` is a feature capability.
- `soft_tissue` is a material/physical domain.
- `host_opening` is a relationship operation.

That enum will become another rigid trap.

Use typed, versioned capability identifiers:

```text
geometry.primitive.box/v1
geometry.profile.extrude/v1
geometry.axisymmetric.revolve/v1
feature.thread/v1
assembly.host-opening/v1
physics.rigid-body/v1
physics.deformable-tissue/v1
behaviour.rotational-cycle/v1
```

More importantly, the model should not decide required implementation capabilities. It should describe the requested physical structure and behaviour. The planner derives capability requirements deterministically.

That prevents a house model response from requesting `gear_teeth`.

#### "Add 30 home claims as knowledge"

Acceptable only as a frozen evaluation reference.

It must not become the production knowledge source or be included in model prompts during the evaluated home run. Otherwise the test becomes circular.

Separate:

```text
tests/reference_truth/
    externally sourced expected facts

tests/fixtures/
    malformed and known model responses

runtime knowledge/
    independently versioned local knowledge packs
```

#### "B4-minimal before knowledge and universal planning"

Wrong order.

Building more home output before correcting knowledge, provenance and planning boundaries will add new building heuristics to the current coupling.

The home slice should be re-run only after those contracts exist.

#### "3B for development, 7B for acceptance"

Use deterministic fixtures for normal development. Models are too slow and nondeterministic for every engineering loop.

Use:

- Unit and contract development: fixed recorded fixtures.
- Focused integration: 3B only where its licence permits the intended use.
- Acceptance: the intended shippable local model, presently the 7B front-runner.
- Final gate: multiple clean runs, because one successful model response is insufficient.

#### "UI fixes after backend changes"

Only the false status wording is allowed now because it is a truth defect.

The steps-card and narrow-bubble layout are product polish and should remain frozen until the backend slice passes.

#### "Building should be the second category"

Use the engine second.

Another building is too similar to the storeyed-envelope provider and would not reveal architectural overfitting. A single-cylinder engine exercises:

- assemblies;
- rotational and linear motion;
- joints;
- kinematics;
- operating cycles;
- dependency propagation;
- non-building geometry.

## 2. Frozen checkpoint roadmap

## N0 — Product and evidence baseline

Objective:

Freeze exactly what NEXA means and what the current implementation actually does.

Produce:

```text
NEXA-VISION-CONTRACT-v1
CURRENT-CAPABILITY-TRUTH-MATRIX-v1
CURRENT-SYSTEM-ARCHITECTURE-v1
CURRENT-HOME-FAILURE-BASELINE-v1
EVALUATION-SEPARATION-RULE-v1
```

Required truths:

- NEXA creates persistent editable physical worlds, not merely pictures.
- Generic means common orchestration and representation—not one universal geometry algorithm.
- Providers may contain domain expertise.
- Model output is an untrusted proposal.
- Evaluator answers never enter runtime prompts.
- `CONCEPT_ONLY` can never be shown as "built."
- Static semantic geometry is not sufficient evidence of 4D.

Exit gate:

- Current live house is recorded as 8/14, not 10/14.
- Every current claim is classified as proven, partial, absent or contradicted.
- Baseline files and test inputs have hashes.
- No implementation changes occur during N0.

## N1 — Composition and dependency repair

Objective:

Remove concrete construction decisions from application mapping.

Required architecture:

```text
CompositionRoot
├── model runtime
├── knowledge sources
├── validator
├── planner
├── capability registry
├── construction providers
├── behaviour providers
├── world kernel
└── projection adapter
```

Implement interfaces:

```text
IPhysicalPlanner
ICapabilityRegistry
IConstructionProvider
IBehaviourProvider
IKnowledgeSource
IWorldProjector
```

Provider selection returns:

```text
Supported {
    provider,
    satisfied_requirements,
    estimated_quality,
    estimated_cost
}

Partial {
    provider,
    satisfied_requirements,
    missing_requirements,
    degraded_output_kind
}

Unsupported {
    missing_requirements,
    ordinary_language_reason
}
```

Exit gate:

- Application includes no concrete provider header.
- Storey provider is instantiated only in the composition root.
- Provider selection is explainable and deterministic.
- Removing the storey provider makes the home honestly unsupported.
- Existing world/runtime regression tests still pass.

Failure/pivot rule:

If provider selection requires checking subject names, stop. Improve semantic requirements and provider descriptors instead of adding category switches.

## N2 — Capability contract repair

Objective:

Stop the model from hallucinating implementation operations.

Changes:

- Remove `required_capabilities` from model-authored output.
- Model emits semantic needs:

```text
part roles
functional relationships
spatial relationships
required behaviour
material behaviour
precision requirement
```

- Planner derives typed capability requirements.
- Registry compares requirements with provider declarations.

Exit gate:

- A house cannot request thread or gear generation unless the semantic graph actually contains a threaded or geared feature.
- Unsupported capabilities point back to the graph requirement that caused them.
- Every capability identifier is typed and versioned.
- Capability examples cannot leak from schema prose into model output.

Detection control:

Inject `gear_teeth` into a house model response. The parser must ignore it as implementation authority, and the planner must not request that capability.

## N3 — Provenance and generated-lineage model

Objective:

Make every fact and visible entity traceable.

Do not immediately add many flat fields to `Entity`. First design a provenance component:

```text
OriginRecord
├── origin_id
├── origin_kind
│   ├── user_stated
│   ├── retrieved_claim
│   ├── model_hypothesis
│   ├── validated_derivation
│   ├── provider_default
│   ├── provider_assumption
│   └── generated_piece
├── semantic_entity_id
├── source_claim_ids
├── provider_id/version
├── assumption_id
├── confidence
└── generation_revision
```

World migration:

- Introduce world v3 only after this contract is frozen.
- Migrate v2 entities to explicit `legacy_unknown`, never fabricated provenance.

Exit gate:

- Every world entity has an origin record.
- Every generated wall segment points to its semantic wall and provider revision.
- Assumed doors/windows are distinguishable from understood doors/windows.
- Save/load and undo preserve lineage.
- No stray or untraceable entity passes validation.

## N4 — Grounded knowledge subsystem

Objective:

Provide candidate physical knowledge without pretending retrieved facts are automatically true.

Pipeline:

```text
SourceAdapter
→ RawClaim
→ NormalizedClaim
→ LocalClaimStore
→ Retriever
→ ApplicabilityFilter
→ ConflictDetector
→ EvidenceBundle
```

Claim contract:

```text
claim_id
subject
predicate
object/value
scope
applicability conditions
source URL/document
source version
source hash
licence
retrieved date
confidence
known limitations
```

Source capability must be declared:

```text
taxonomy only
part-whole
spatial
functional
structural
dimensional
behavioural
```

Commonsense sources should be treated as complementary, not complete engineering truth; research surveys show that such resources vary substantially in semantics and coverage. [Dimensions of Commonsense Knowledge](https://www.sciencedirect.com/science/article/pii/S0950705121006092)

Exit gate:

- Retrieval is local and free.
- Every retrieved claim has source and licence metadata.
- Parts-only sources cannot satisfy structural-relation gates.
- Contradictions produce uncertainty.
- Runtime knowledge and frozen evaluation truth remain physically separate.
- Removing the knowledge store causes an honest coverage failure.

Failure/pivot rule:

If the home passes only because expected test answers were copied into runtime knowledge, reject the checkpoint as circular.

## N5 — Universal Physical System Plan

Objective:

Create the domain-neutral representation between understanding and specialized construction.

```text
PhysicalSystemPlan
├── semantic assemblies
├── semantic parts
├── interfaces
├── containment graph
├── support graph
├── flow graph
├── kinematic graph
├── spatial constraints
├── behavioural requirements
├── state variables
├── uncertainty
├── capability requirements
└── unresolved questions
```

Specialized translations:

```text
PhysicalSystemPlan
├── BuildingPlan
├── MechanismPlan
├── VehiclePlan
├── EnvironmentPlan
└── PrimitiveConceptPlan
```

`ConstructionPlan` remains inside the building capability rather than becoming the universal plan.

Exit gate:

- The same universal plan can represent both the frozen home and frozen engine.
- Neither plan contains render-engine actors or coordinates.
- No provider default is written back as an understood fact.
- Invalid support, containment and kinematic graphs are rejected before synthesis.

## N6 — Constraint and alternative solver

Objective:

Turn semantic requirements into physically consistent arrangements.

Initial solver capabilities for the home:

- Level ordering.
- Support-path continuity.
- Opening hosted inside wall bounds.
- Staircase connection between levels.
- Non-overlapping openings.
- Minimum clearance.
- Roof supported by upper structure.
- Foundation below and supporting the structure.
- Unit and dimension consistency.
- Hard versus soft constraints.
- Explanation of unsatisfied constraints.

Use deterministic solving first. Do not train a layout model yet.

Research supports this hybrid approach: House-GAN++ operates from a functional graph and produces room/door segmentation, while systems such as Infinigen Indoors still require explicit contextual constraints and optimization. [House-GAN++ paper](https://openaccess.thecvf.com/content/CVPR2021/papers/Nauata_House-GAN_Generative_Adversarial_Layout_Refinement_Network_towards_Intelligent_Computational_Agent_CVPR_2021_paper.pdf), [Infinigen Indoors paper](https://openaccess.thecvf.com/content/CVPR2024/papers/Raistrick_Infinigen_Indoors_Photorealistic_Indoor_Scenes_using_Procedural_Generation_CVPR_2024_paper.pdf)

Exit gate:

- Solver receives no coordinates from the model as authoritative values.
- All hard constraints are satisfied or construction is refused.
- Soft-constraint trade-offs are recorded.
- Same inputs and seed reproduce the same result.
- Solver timeout returns the best validated partial result, marked incomplete.

## N7 — Home construction capability v1

**Status: MET and closed by the owner, 2026-10-02 22:10.** The exit gate below was superseded on 2026-09-29 (programme
plan, decision D1) by the owner's definition of 2026-10-02: N7 is the whole conversational loop - the person asks, NEXA
understands, reasons, resolves what it can and builds; the person corrects in plain sentences; NEXA rebuilds. Evidence:
the owner's live run of 2026-10-02 21:44 (`logs/app/run-nexa-app-20261002-214441.log`: built in 8 min 3 s, every
correction built again), the record `docs/baseline/N7-CONVERSATIONAL-LOOP-RECORD-2026-10-02.md`, and the check chain
`friday-chain-20261002-181631` (native 52 of 52, dependencies 0 violations, Studio 27 of 27). What N7 did not do is
carried into N8 in `docs/roadmap/N7-AI-AGENT-MISTAKES-AND-RULES-FOR-N8.md`.

Objective:

Create one complete, coarse but structurally coherent home.

Required semantic content:

- Foundation.
- Ground and first floors.
- Exterior walls.
- At least one interior circulation route.
- Door.
- Windows.
- Staircase.
- Roof.
- Hosted openings.
- Support path to foundation.

Generated geometry:

- Stable semantic-to-generated lineage.
- Regeneration from plan.
- No direct editing of wall fragments or generated faces.
- Provider assumptions clearly visible.
- Recognizable geometry without claiming engineering certification.

Exit gate:

- Frozen home criteria: 14/14.
- Capability coverage: PASS.
- Physical completeness: checked for the frozen scope.
- Zero unexplained generated entities.
- No irrelevant capabilities.
- Save/reload produces the same semantic graph and equivalent generated world.
- The application says "coarse concept ready" unless the construction gate passes.

Minimum repeated evidence:

- Three clean 7B runs.
- At least two must pass all semantic criteria.
- Any failure must retain its raw response and classification.
- No prompt/schema modification between those acceptance runs.

## N8 — Dependency-aware modification

**Status: MET and closed by the owner, 2026-10-18 ("i N8 approve"), after their own Studio runs of 14, 17 and 18 October and the fixes recorded in the N8 record, section 8.** (Earlier: built out 2026-10-03, awaiting the owner's run and ruling (started the same day, early: Cycle 2 was planned
from 23 Nov). The engineering plan, cycle and checkpoints are in `docs/roadmap/N8-ENGINEERING-PLAN-2026-10-03.md`; what
was built, how it is proven and what is not done are in `docs/baseline/N8-CHANGE-THE-HOME-BY-TALKING-RECORD-2026-10-03.md`.
In short: a sentence changes the home in place and says what it changed ("... Nothing else."); "take that back"
restores the exact previous home; "what would change if ..." answers first; one floor can be made bigger on its own; a
window goes on the floor and side said; a size NEXA would not build is refused in words; words the rules do not know are
read by the local model in a closed form and offered, never applied by themselves. The kill test's "stairs and upper
openings" move with the ground floor, not the first (RAID I15), and both sentences are tested.

Frozen instruction:

> "Make the first floor 50 cm taller."

Expected changes:

- First-floor wall height.
- Roof elevation.
- Stair geometry.
- Hosted upper openings.
- Relevant bounding volumes.

Expected non-changes:

- Foundation footprint.
- Ground-floor height.
- Unrelated materials.
- Semantic entity IDs.

Exit gate:

- Modification targets semantic IDs.
- Generated pieces are regenerated from the updated plan.
- Impact analysis is shown before application.
- Only the dependency closure changes.
- Undo restores the exact prior semantic graph and generation revision.
- Redo produces the equivalent new world.

## N9 — Meaningful 4D home proof

**Status: MET and closed by the owner, 2026-10-19 ("N9 approve"), after their own Studio run of 19 October 07:29-07:47 (record, section 8).** (Earlier: built out 2026-10-18/19, awaiting the ruling) (plan `N9-ENGINEERING-PLAN-2026-10-18.md`; record `docs/baseline/N9-THE-HOME-THROUGH-TIME-RECORD-2026-10-18.md`; the exit gate below is tested in unit `construction_schedule_tests`, `modification_tests` V9, Studio P10_21 and the frozen `ACCEPTANCE-TIMELINE-HOME-v1.json` through `nexa timeline`).

Frozen instruction:

> "Show the home being constructed from foundation to roof."

Required states:

```text
site/preparation
foundation
ground-floor structure
first-floor structure
roof enclosure
openings/finish
```

This is not merely a visibility animation. Each stage must have:

- participating semantic parts;
- prerequisites;
- state transitions;
- timeline interval;
- persistent identity;
- deterministic scrubbing.

Exit gate:

- Scrubbing changes world state correctly.
- Dependency order is valid.
- Returning to an earlier time restores the correct state.
- Modification of first-floor height changes future construction states.
- Static zero-behaviour output cannot pass the 4D gate.

## N10 — Performance architecture

**Status: MET and closed by the owner, 2026-10-19 ("i approve N10"), after their own Studio runs of 12:49 and 15:35.** (plan `N10-ENGINEERING-PLAN-2026-10-19.md`; record `docs/baseline/N10-SPEED-RECORD-2026-10-19.md`; targets frozen in `qa/tests/prompts/ACCEPTANCE-SPEED-TARGETS-v1.json` and measured by `qa/tools/measure-run.py`; the cold run is model-bound and cannot reach 5 s or 10 s, the warm run does).

Targets:

- Acknowledgement: under 200 ms.
- First honest semantic outline: under 5 seconds where cached knowledge exists.
- First coarse visible proposal: under 10 seconds.
- Ordinary modification preview: under 2 seconds.
- Interaction: at least 30 FPS.
- Selection response: under 100 ms.

Architecture:

```text
request anchor
→ local knowledge/cache
→ minimal semantic proposal
→ provider feasibility
→ coarse construction
→ background model refinement
→ incremental validation/regeneration
```

Rules:

- Do not wait for six model passes before showing anything useful.
- Do not show unsupported geometry merely to meet latency.
- Cache only validated graphs with model/knowledge/provider identities.
- Invalidate caches when any relevant version changes.
- Use recorded fixtures for engineering loops.
- Run the slow model only at defined integration gates.

Pivot rule:

If two attempts miss the same latency threshold without a newly measured bottleneck, stop tuning prompts and profile the complete pipeline.

## N11 — Packaged home acceptance

Prerequisite added by the owner on 2026-10-19: the learning checkpoint L1 (`PRE-N11-LEARNING-CHECKPOINT-PLAN-2026-10-19.md`)
comes first. The acceptance below is unchanged.

The packaged application must:

- Start its owned local runtime.
- Accept the unseen frozen-equivalent home prompt.
- Build the validated concept.
- Show assumptions and limitations.
- Save and restart.
- Modify the first floor.
- Undo/redo.
- Run the construction timeline.
- Survive malformed model output.
- Shut down only its owned runtime.
- Require no paid API or developer action.

The acceptance prompt must be semantically equivalent to the frozen prompt but not byte-identical.

Exit gate:

> **Generic Creation Core — first vertical slice PASS**

Only here can the home be described as the first completed NEXA slice.

## N12 — Engine anti-overfitting proof

Use:

> "Create a single-cylinder four-stroke engine and show one operating cycle."

Required:

- Cylinder/block.
- Piston.
- Connecting rod.
- Crankshaft.
- Intake and exhaust valves.
- Correct core connections.
- Piston translation.
- Crank rotation.
- Valve opening/closing.
- Four-stroke state sequence.
- One conversational dimensional modification.

The engine must use the same:

- intent boundary;
- knowledge system;
- universal plan;
- capability registry;
- world model;
- provenance;
- transaction system;
- projection.

It must use a different mechanism provider.

Exit gate:

- No building vocabulary or storey-envelope path is involved.
- No engine-specific branch exists in `NexaApplication`.
- Semantic and kinematic gates pass.
- Modification updates dependent motion.
- Packaged execution succeeds.

## N13 — Breadth ladder

Only after home and engine pass:

1. Building with interior programme.
2. Park/environment.
3. Stool without the historical template.
4. Car.
5. Motorcycle.
6. Spacecraft.
7. Anatomy.

Each new rung must either:

- reuse an existing provider;
- add a reusable capability;
- or produce an honest unsupported result.

Never add a one-object provider merely to pass one prompt.

## 3. Decisions resolved

You do not need to answer the ten proposed engineering questions.

My recommendations are:

| Question | Decision |
|---|---|
| Order | N0 → N1 → N2 → N3 → N4 → N5 → N6 → N7; do not build B4 early |
| Home claim file | Yes as evaluator/reference truth; no as hidden runtime knowledge |
| Capability vocabulary | Typed versioned capability IDs; model does not author them |
| World v3 | Yes, only after the provenance contract is frozen |
| Acknowledgement | Use honest concept wording; "built" requires construction PASS |
| Modification case | Accept the 50 cm first-floor-height case |
| Time case | Accept foundation-to-roof construction sequence |
| Model use | Fixtures normally; 3B for limited integration; shippable 7B for acceptance |
| UI freeze | Fix false claims only; postpone layout polish |
| Second category | Engine, because it exposes building-specific coupling |
| Frozen home file | Preserve v1 unchanged as superseded; freeze and hash v2 |

## 4. Reliability rules preventing another loop

Every checkpoint must have:

```text
frozen input
frozen expected outcome
implementation boundary
focused tests
negative controls
real application test
retained raw evidence
explicit non-achievements
```

A checkpoint cannot pass through:

- line counts;
- entity counts;
- screenshots alone;
- schema validity alone;
- fixture-only execution;
- a disabled model test;
- a hand-authored expected response passed into runtime;
- changing the evaluator after seeing the result;
- calling assumptions "understanding";
- calling a concept "built."

No human approval is required between these engineering checkpoints. Human evaluation is needed only after N11, when the complete packaged home experience is ready for ordinary-use judgement.

The immediate next action is therefore:

> Execute N0 as a documentation-only architecture truth baseline. Then implement N1 and N2 with focused tests before touching retrieval, home geometry, another model run, packaging or UI layout.
