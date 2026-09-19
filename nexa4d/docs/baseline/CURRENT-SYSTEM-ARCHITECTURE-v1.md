# Current System Architecture v1 (as built, 2026-09-13)

Checkpoint N0. This describes what the code does today, read from the files named, not what it should do. The
target architecture is the owner's N1 to N6 text; the gaps between the two are listed at the end.

## 1. Modules and the direction of dependency

```text
apps/           studio (Unreal game module, Slate UI)     cli (nexa.exe)
                     │                                        │
adapters/       rendering/unreal/NexaProjection            models/ (llama.cpp process, WinHTTP client, identity)
                     │  NexaComposition.h = composition root for the running application
libs/           application ─► intent · knowledge · planning · creation
                creation ─► planning · transactions · behaviour · constraints · world
                interaction ─► runtime · creation · planning · intent · transactions · world
                runtime ─► transactions · constraints · behaviour · world
                knowledge ─► foundation only
                world ─► foundation only
                foundation
```

Header-only C++20 under `libs/`; the checker `tools/validation/check-dependencies.ps1` enforces the table in
`docs/architecture/DIRECTORY-AND-DEPENDENCY-CONTRACT.md` (0 violations on 103 files).

## 2. The composition root as it exists

`adapters/rendering/unreal/NexaProjection/Source/NexaProjection/Public/NexaComposition.h` wires:

- `LlamaCppConfig::resolve` → `LlamaCppClient` → `NexaApplication(client, config, knowledge source)`
- `CapabilityRegistry` of `IPlanningProvider` holding only the hand-written stool templates
- `FileKnowledgeSource` when `NEXA_KNOWLEDGE_FILE` names a loadable file, else none
- `LlamaCppProcess` started lazily on the first request

It does **not** own: the validator (constructed inside `NexaApplication`), the spatial planner, the construction
provider (constructed inside `plan_from_understanding.hpp`), any behaviour provider (none exists), or the world
kernel (owned by `UNexaProjectionSubsystem`). The CLI (`apps/cli/nexa_cli.cpp`) repeats the wiring by hand.

## 3. The runtime flow of one sentence (Studio)

```text
NexaStudioPanel::Submit
 └─ UNexaProjectionSubsystem::Say
     ├─ template match (stool)      → CapabilityRegistry::createPlan → Synthesiser
     ├─ change to a selected part   → interaction/modification → TransactionLog → WorldKernel
     └─ unseen thing → BeginUnderstanding (worker thread)
         └─ FNexaComposition::Understand → NexaApplication::understand
             ├─ anchorFor(prompt)                     request_anchor.hpp
             ├─ knowledge source lookup (empty today)
             ├─ six model passes, each: completeJson(schema) → read → validate → field repair
             │    A1 subject+systems · A2 parts · B1 parents · B2 relations · C behaviour · B3 sizes/materials/roles
             ├─ deriveFromRoles(graph)                derivations.hpp  (storey role by name, opens_through, above)
             └─ progress snapshots after each pass
     PollUnderstanding (game thread, each tick)
      └─ BuildFromUnderstanding(preview|final)
          └─ planFromUnderstanding                    application/mapping/plan_from_understanding.hpp
              ├─ planConstruction(graph)              application/mapping/spatial_planner.hpp → ConstructionPlan
              ├─ StoreyEnvelopeProvider().suitability/build   ← constructed here, in the application layer
              └─ else planFromGraph                   application/mapping/physical_graph_to_plan.hpp
          └─ Synthesiser::runNext per tick → WorldChangeSet → TransactionLog → WorldKernel
     kernel deltas → NexaRenderModel → NexaEntityActor (one actor per entity)
     Panel: concept card, steps card, "Done - your <thing> is built"
```

## 4. Representations in flight

| Stage | Type | File | Carries provenance? |
|---|---|---|---|
| Request | `RequestAnchor` | `application/request_anchor.hpp` | user-stated phrases, classified |
| Understanding | `PhysicalGraph` / `ValidatedPhysicalGraph` | `knowledge/graph.hpp`, `validator.hpp` | per part and relation |
| Building plan | `ConstructionPlan` | `planning/construction_plan.hpp` | names and materials only; defaults not marked per field |
| Creation plan | `CreationPlan` | `planning/plan.hpp` | free-text `assumptions`, `limitations`; `provider_id` |
| World | `World` v2 | `world/world.hpp`, `entity.hpp` | none per entity |

## 5. Selection logic in force

- Template path: highest `IPlanningProvider::suitability(IntentDocument)`.
- Understanding path: `StoreyEnvelopeProvider::suitability(ConstructionPlan)` is 1.0 when the plan has at least one
  level and a footprint, else 0.0. Levels come from role `Level` or from storey-like names
  (`derive_detail::isStoreyByName`). There is one construction provider, so "selection" is a single boolean.
- Capability coverage: model-authored strings in `required_capabilities` compared with the list
  `{box, cylinder, sphere, cone, torus, disc, tube, plate, rod}` (`nexa_application.hpp:94`).

## 6. Time and behaviour in force

- `World` holds behaviours, keyframes and events; `behaviour/evaluate.hpp` evaluates them; the stool template uses
  them. The understanding path writes one event ("as understood") and no behaviour.

## 7. Gaps between this and the N1 to N6 target

| Target element | Today |
|---|---|
| CompositionRoot owning model, knowledge, validator, planner, registry, construction and behaviour providers, kernel, projector | Partly in `NexaComposition.h`; provider constructed in `plan_from_understanding.hpp`; kernel in the subsystem; CLI duplicates |
| `IPhysicalPlanner`, `ICapabilityRegistry`, `IConstructionProvider`, `IBehaviourProvider`, `IWorldProjector` | Only `IPlanningProvider`, `IConstructionCapabilityProvider`, `IKnowledgeSource` exist |
| Selection result Supported / Partial / Unsupported with requirements and a reason | A double 0.0 or 1.0 |
| Model emits semantic needs; planner derives typed capability ids | Model emits free-text operations |
| `OriginRecord` on every entity | None |
| Knowledge pipeline with claim contract and conflict detection | `IKnowledgeSource::lookup` returning flat claims; no store, no ranking, no conflicts |
| `PhysicalSystemPlan` above `ConstructionPlan` | `ConstructionPlan` is the only plan and is building-shaped |
| Constraint solver with hard and soft constraints | Defaults and placement rules |
