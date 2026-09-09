# Owner roadmap — 2026-09-06 (verbatim copy; the machine does not modify this text)

> NEXA is a generic real-time 4D creation system where an ordinary person describes any physical thing, sees it created immediately, explores every part, changes it conversationally, and observes its behaviour and state through time.

It is not a CAD application, not a 3D generator, and not a governance product. Accountability may later support the product, but it must not consume the main development effort now.

## 1. Corrections to the Phase 0–1 report

The implementation is a useful foundation, but the report overstates what is complete.

### Correct Phase 0 status

Incorrect:

> Phase 0 complete.

Correct:

> **Phase 0 — product direction established; measurable contract drafted; final technical acceptance criteria still need correction and freezing.**

Reasons:

- The creation contract is explicitly named `DRAFT-UNAPPROVED`.
- Its real-time requirements are not yet tied to hardware and workload classes.
- “Generic” cannot be proven by scanning for eight category words.
- The previous R0 governance decision does not need to block development of the generic creation core.
- D1 and D3 should remain historical administrative matters, not gates blocking application development.

Recommended disposition:

- Keep existing R0 records truthful.
- Do not spend another development phase extending R0–R8 governance.
- Replace the old project gate with a focused **Product Foundation Gate PF-0**.
- PF-0 asks whether the generic 4D product contract is technically testable—not whether governance paperwork is complete.

### Correct Phase 1 status

Incorrect:

> Phase 1 complete and the universal 4D representation is proven.

Correct:

> **Phase 1 prototype implemented and its saved test suite passed. It demonstrates a domain-neutral representation candidate across four manually authored examples. It does not yet prove a universal representation or generic prompt-to-anything creation.**

What is genuinely established:

- A C++20 world representation exists.
- Stool, room, piston assembly and skeleton fixtures can use the same public API.
- Hierarchy, geometry, materials, relations, state, behaviour, time and transformations are represented.
- Saved results report 66 passing checks.
- Seven negative controls were detected.
- JSON round-trip and undo/redo work for those fixtures.

What is not yet established:

- Prompt understanding.
- Automatic creation.
- Arbitrary physical categories.
- Real-time generation.
- Rendering.
- Physics or engineering constraints.
- Large worlds.
- Concurrent modification.
- Persistent schema compatibility.
- Correct dependency propagation.
- Production-quality editing.
- Universal representation.

### Numerical correction

The description of the 66 checks is inaccurate.

The correct breakdown is:

- 60 checks: P1–P15 across four fixtures.
- 4 fixture-level aggregate checks.
- 1 seven-layer presence check.
- 1 domain-word scan.

Total: **66**.

### Evidence limitations

These claims are recorded but cannot be independently proven from Git history because `nexa4d/` is currently untracked:

- Tests were written before implementation.
- The suite was executed only once.
- No earlier failed execution existed.
- No C: write happened anywhere in the compiler process.

Redirecting `TEMP` and `TMP` to D: is good protection, but it is not complete evidence that every process wrote only to D:.

### Contract corrections required

Several requirements should be rewritten before freezing:

1. **Real-time measurement**

“Any frozen frame longer than 1/30 second fails” is too absolute.

Use workload and hardware classes:

- Interactive frame time: p95 ≤ 33.3 ms for the minimum profile.
- Target frame time: p95 ≤ 16.7 ms for the recommended profile.
- Main-thread stall: no stall over 100 ms during background creation.
- Input acknowledgement: p95 ≤ 200 ms.
- First visible coarse result: based on workload tier.

2. **Generic capability**

A forbidden-word scan is only a structural safeguard. It does not prove generic creation.

Generic must mean:

- One core representation.
- One creation pipeline.
- Domain capability supplied through replaceable providers.
- Unseen prompts tested after implementation is frozen.
- No category-specific conditional logic inside the core.
- Unsupported requests return a structured limitation instead of fake output.

3. **Editable requirement**

“Byte-identical unaffected world” must exclude legitimate global metadata such as transaction number and timestamps.

Test instead:

- Semantic content outside the declared affected set remains identical.
- Persistent entity IDs survive permitted edits.
- Undo restores canonical world content.
- Dependency-driven changes are explicitly reported.

4. **4D requirement**

Seven fields being present is insufficient.

4D must require observable change through time:

- State at time `t`.
- Events.
- Behaviour.
- Causal/dependency relationships.
- Timeline navigation.
- Editable transformations.
- Deterministic playback where applicable.

## 2. What to learn from the company repository

The useful lesson is separation:

- Main product source.
- Independent applications/services.
- Shared modules.
- Deployment.
- Installer.
- Third-party dependencies.
- Architecture/configuration-specific builds.

We should **not** copy these weaknesses:

- Checked-in binaries.
- Duplicate folders such as `src - Copy` and `src-2`.
- Generated build output mixed with source.
- User-specific IDE files.
- Large undocumented third-party runtime trees.

The NEXA repository should be cleaner because it is starting fresh.

## 3. Proposed production structure

Keep old research and stool history where they are. Do not destructively move historical evidence now. All new product development should live under one clean product root:

```text
nexa4d/
├── README.md
├── CMakeLists.txt
├── CMakePresets.json
│
├── apps/
│   ├── studio/                  # Main user-facing desktop application
│   ├── cli/                     # Headless development and automation interface
│   └── runtime-player/          # Lightweight world playback application
│
├── libs/
│   ├── foundation/              # IDs, errors, units, math, serialization
│   ├── world/                   # Universal 4D world model
│   ├── transactions/            # Change sets, undo, redo, history
│   ├── constraints/             # Physical and logical constraints
│   ├── runtime/                 # Scheduling, state updates, streaming
│   ├── intent/                  # Human prompt → structured intent
│   ├── planning/                # Intent → creation plan
│   ├── creation/                # Plan → world/change-set
│   ├── behaviour/               # Time, events and behaviours
│   ├── interaction/             # Selection and conversational editing
│   └── evaluation/              # Quality and performance measurement
│
├── adapters/
│   ├── rendering/
│   │   └── unreal/              # Unreal projection adapter
│   ├── models/                  # GPT/Claude/local-model adapters
│   ├── assets/                  # Asset-store and retrieval adapters
│   ├── simulation/              # Physics/simulation adapters
│   └── interchange/
│       └── openusd/             # Import/export adapter
│
├── services/
│   ├── creation-service/
│   ├── asset-service/
│   └── model-service/
│
├── schemas/
│   ├── world/
│   ├── intent/
│   ├── plan/
│   └── changeset/
│
├── assets/
│   ├── fixtures/                # Small licensed test fixtures
│   └── catalog/                 # Metadata, never uncontrolled binaries
│
├── tests/
│   ├── unit/
│   ├── integration/
│   ├── acceptance/
│   ├── performance/
│   ├── compatibility/
│   └── prompts/
│
├── tools/
│   ├── build/
│   ├── validation/
│   ├── migration/
│   └── profiling/
│
├── docs/
│   ├── product/
│   ├── architecture/
│   ├── decisions/
│   ├── specifications/
│   ├── roadmap/
│   └── results/
│
├── packaging/
│   └── windows/
│
├── third_party/
│   ├── manifests/
│   └── licenses/
│
└── builds/                      # Generated and Git-ignored
    └── windows-x64/
        ├── debug/
        ├── release/
        └── distribution/
```

## 4. Dependency direction

The dependency direction must remain one-way:

```text
Applications
    ↓
Use cases: intent, planning, creation, interaction
    ↓
World, transactions, constraints, behaviour
    ↓
Foundation: IDs, units, math, errors, serialization

External models, Unreal, OpenUSD, assets and physics
connect through adapters only.
```

Rules:

- `world` never imports Unreal.
- `world` never imports GPT, Claude or another model SDK.
- Rendering never becomes the source of world truth.
- Model output never directly mutates the world.
- Every modification enters through a validated `WorldChangeSet`.
- Apps compose modules; modules do not depend on apps.
- Generated files never enter source directories.

## 5. Producer–consumer architecture

The central creation flow should be:

```text
Human prompt
    ↓
Intent Producer
    ↓ IntentDocument
Planning Consumer / Plan Producer
    ↓ CreationPlan
Creation Consumers
    ↓ WorldChangeSet
World Kernel
    ↓ WorldSnapshot + WorldEvents
Runtime / Renderer / UI / Simulation Consumers
```

Important contracts:

- `IntentDocument`: what the user wants in ordinary language.
- `CreationPlan`: parts, relationships, behaviour, materials, constraints and creation strategy.
- `WorldChangeSet`: exact proposed additions, removals and modifications.
- `WorldSnapshot`: immutable readable state.
- `WorldEvent`: changes published to consumers.
- `CapabilityDescriptor`: what each generator or provider can produce.

This permits multiple producers:

- Procedural generator.
- Asset assembler.
- Model-based generator.
- Parametric generator.
- Simulation provider.
- Future learned 4D generator.

They all produce the same typed change contract.

## 6. SOLID and design-pattern requirements

Apply patterns where they establish boundaries:

- **Single Responsibility:** world storage, prompt interpretation, planning, generation, rendering and interaction remain separate.
- **Open/Closed:** add a new generator through a provider interface rather than modifying the core.
- **Liskov Substitution:** every renderer or generator adapter must satisfy the same behavioural contract.
- **Interface Segregation:** separate read-world, write-world, timeline, rendering and simulation interfaces.
- **Dependency Inversion:** use cases depend on interfaces; Unreal and model SDKs implement them.

Primary patterns:

- Adapter for Unreal, OpenUSD, model and physics integrations.
- Strategy for alternative creation methods.
- Command for reversible world edits.
- Event Bus for producer–consumer updates.
- Repository for world persistence.
- Factory/Registry for capability discovery.
- Snapshot for safe concurrent reads.
- Composite for entities and assemblies.
- Specification for constraints and validation.
- State Machine for creation jobs.
- Circuit Breaker for failing external providers.

Avoid pattern-heavy abstraction that has no immediate consumer.

## 7. Corrected roadmap

### PF-0 — Product foundation reset

Deliver:

- Corrected creation contract v0.2.
- Hardware and workload profiles.
- Defined meaning of generic, real-time, editable and 4D.
- Clean production directory contract.
- Module dependency rules.
- Initial CMake build structure.

Checkpoint:

- Every requirement is measurable.
- No governance package blocks application development.
- No source or build output outside D:.
- No implementation begins against contradictory requirements.

### Phase 1A — Production-ready world foundation

Refactor the current single header into focused modules.

Add:

- Units and dimensional types.
- Coordinate systems and local/world frames.
- Typed properties.
- Extensible component schemas.
- Asset references.
- Constraints.
- Dependency graph.
- Events.
- Transactions.
- Immutable snapshots.
- Schema versions and migrations.
- Canonical serialization.
- Compatibility tests.

Checkpoint:

- Existing four fixtures migrate without losing information.
- Large synthetic worlds validate and serialize.
- Unknown future component types can be preserved.
- Undo/redo works across dependency-driven edits.
- Old saved worlds can be migrated.

### Phase 2 — Real-time 4D world kernel

Build the engine that owns active world state.

Components:

- World storage.
- Incremental dirty-region calculation.
- Job scheduler.
- Timeline clock.
- Event dispatcher.
- Background creation jobs.
- Asset streaming.
- Snapshot publication.
- Transaction application.
- Save/load lifecycle.

Checkpoint:

- Runtime remains responsive during background generation.
- Thousands of entities update incrementally.
- Consumers cannot corrupt authoritative state.
- Performance is measured using fixed hardware profiles.

### Phase 3 — First interactive projection

Connect the world kernel to Unreal through an adapter.

Build:

- World-to-render representation.
- Entity selection.
- Camera navigation.
- Hierarchy panel.
- Timeline controls.
- Part isolation.
- Basic materials.
- Progressive replacement of coarse geometry.
- Smooth interaction during background work.

This is where NEXA begins visibly feeling like a product.

Checkpoint:

- The same stored world can render without Unreal-specific data inside the core.
- Every visible selectable part maps to a persistent world entity.
- Timeline movement visibly changes the world.
- Renderer restart does not destroy world state.

### Phase 4 — Prompt-to-structured-intent core

Convert ordinary language into a typed request.

Example:

> “Build me a small modern school for 300 children.”

The output should describe:

- Purpose.
- Requested object/world.
- Scale.
- Parts.
- Relationships.
- Behaviour.
- Time expectations.
- Known requirements.
- Missing information.
- Safe defaults.
- Uncertainty.

The language model produces structured intent—not source code and not direct Unreal operations.

Checkpoint:

- Paraphrased prompts produce equivalent intent.
- Invalid structured output cannot reach the world.
- The application can explain assumptions simply.
- Ordinary users do not need engineering terminology.

### Phase 5 — Generic creation planner

Transform intent into an executable `CreationPlan`.

The planner chooses among:

- Procedural construction.
- Existing assets.
- Parametric assembly.
- Generated geometry.
- Retrieved components.
- Simulation templates.
- Hybrid construction.

The planner is domain-neutral. Special knowledge lives in replaceable capability providers.

Checkpoint:

- The same planner handles furniture, rooms, mechanisms and anatomy fixtures.
- No category switch statement controls the main pipeline.
- Unsupported capabilities are identified precisely.
- Plans can be inspected and resumed.

### Phase 6 — Progressive 4D synthesis

Create worlds progressively:

1. Immediate bounding representation.
2. Major systems and assemblies.
3. Semantic parts.
4. Geometry refinement.
5. Materials.
6. Constraints.
7. Behaviour.
8. Time/state model.
9. Detail refinement.

The user should see useful output while deeper generation continues.

Checkpoint:

- First meaningful preview appears within the specified workload limit.
- Refinement preserves entity identity.
- User edits made during generation are not overwritten.
- Failed providers do not destroy completed work.

### Phase 7 — Real-time conversational modification

Support instructions such as:

- “Make the seat wider.”
- “Move the classroom beside the library.”
- “Show how this engine behaves at 5,000 RPM.”
- “Remove the outer tissue and isolate the skeleton.”
- “Make the stadium hold 20,000 people.”

Pipeline:

```text
Modification prompt
→ target resolution
→ dependency analysis
→ proposed change set
→ incremental world update
→ immediate projection
```

Checkpoint:

- Correct target selected.
- Unaffected content remains semantically unchanged.
- Dependent changes are visible.
- Undo/redo is reliable.
- The user can continue speaking while refinement runs.

### Phase 8 — Behaviour, constraints and time

This phase converts generated scenes into real 4D worlds.

Add:

- Motion.
- State transitions.
- Events.
- Kinematic relationships.
- Constraint solving.
- Environmental changes.
- Operational sequences.
- Time-dependent inspection.
- Deterministic playback.
- Optional simulation adapters.

Checkpoint:

- A piston assembly operates through time.
- A building changes across construction or usage states.
- A body system can be inspected across defined states.
- A modification can change future behaviour, not only current geometry.

### Phase 9 — Generic breadth proof

Use frozen unseen prompts across at least these categories:

- Furniture.
- Home/building.
- School.
- Stadium.
- Vehicle.
- Engine/mechanism.
- Aircraft-related assembly.
- Anatomy/body structure.

Measure separately:

- Intent accuracy.
- Structural completeness.
- Semantic part coverage.
- Edit success.
- Time/behaviour coverage.
- Latency.
- Frame performance.
- Stability.
- Recovery from unsupported requests.

Checkpoint:

- One application and one core pipeline handle all categories.
- No fixture-specific product code is introduced.
- Stool is generated fresh from a prompt, not reused as the core.

### Phase 10 — Premium product experience

Only after the creation loop works:

- Minimal interface.
- Smooth camera and transitions.
- Search.
- Explode-to-inventory.
- Timeline scrubbing.
- Part inspection.
- Conversational edit history.
- Progressive creation indicators.
- Simple mode by default.
- Advanced technical descent only when requested.

The anatomy interface is a useful interaction benchmark, but NEXA adds generation, modification, behaviour and time.

### Phase 11 — Production hardening

Add:

- Crash recovery.
- Autosave.
- World migrations.
- Telemetry with user control.
- Installer and updater.
- Signed release artifacts.
- Performance profiling.
- Compatibility matrix.
- Provider failure recovery.
- Offline/minimum-capability mode.
- Long-duration testing.
- Dependency/license inventory.

Checkpoint:

- Release builds contain no development artifacts.
- Generated files stay under `builds/`.
- Old world versions migrate.
- Provider outages do not corrupt projects.
- Clean installation and upgrade paths are tested.

## Immediate next move

Do **not** start the old Phase 2 directly.

The next checkpoint should be:

The execution will therefore be:
PF-0
→ automated verification
→ Phase 1A
→ automated verification
→ Phase 2
→ Phase 3
→ ...
→ Phase 11
→ complete working product

Nothing should be written to the company repository or used from C: as project storage and don't do any type of git commit anywhere and don't use c-drive.
