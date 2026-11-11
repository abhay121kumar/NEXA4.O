# nexa4d — directory and dependency contract (PF-0)

Source of truth: the owner's roadmap of 2026-09-06, sections 3–6. This file restates it as
checkable rules; it does not alter it.

## Production directory contract

```text
nexa4d/
├── README.md
├── CMakeLists.txt
├── CMakePresets.json
├── apps/            studio/ · cli/ · runtime-player/
├── libs/            foundation/ · world/ · transactions/ · constraints/ · runtime/ · intent/ · planning/ · creation/ · behaviour/ · interaction/ · evaluation/ · knowledge/ · application/
├── adapters/        rendering/unreal/ · models/ · assets/ · simulation/ · interchange/openusd/
├── services/        creation-service/ · asset-service/ · model-service/
├── schemas/         world/ · intent/ · plan/ · changeset/
├── assets/          fixtures/ · catalog/
├── tests/           unit/ · integration/ · acceptance/ · performance/ · compatibility/ · prompts/
├── tools/           build/ · validation/ · migration/ · profiling/
├── docs/            product/ · architecture/ · decisions/ · specifications/ · roadmap/ · results/
├── packaging/       windows/
├── third_party/     manifests/ · licenses/
└── builds/          GENERATED, git-ignored: windows-x64/{debug,release,distribution}
```

Rules taken from the company-repository lesson: no checked-in binaries, no duplicate
folders, no generated output in source directories, no user-specific IDE files, no
undocumented third-party runtime trees. Every third-party component is listed in
`third_party/manifests/` with its licence in `third_party/licenses/`.

Historical research (`stool/`, `nexa/`, `docs/`, `experiments/`) stays where it is. Nothing
is destructively moved.

## Dependency direction (one-way)

```text
apps
  ↓
use cases:  intent · planning · creation · interaction · application (composition root)
  ↓
domain:     world · transactions · constraints · behaviour · runtime · evaluation · knowledge
  ↓
foundation: ids · units · math · errors · serialization

external (Unreal, model SDKs, OpenUSD, assets, physics) → adapters only
```

Allowed `#include` edges (checked by `tools/validation/check-dependencies.ps1`):

| Module | May include |
|---|---|
| foundation | foundation, third_party |
| world | foundation, world |
| transactions | foundation, world, constraints, transactions (constraints is same-tier and one-way: constraints never includes transactions; a change set is rejected when it violates a constraint) |
| constraints | foundation, world, constraints |
| behaviour | foundation, world, behaviour |
| runtime | foundation, world, transactions, constraints, behaviour, runtime (`projector.hpp` is the IWorldProjector seam a renderer implements; the kernel never calls a renderer) |
| evaluation | foundation, world, runtime, evaluation |
| intent | foundation, world, intent |
| planning | foundation, world, intent, planning |
| creation | foundation, world, transactions, constraints, behaviour, intent, planning, creation (the synthesiser consumes a valid CreationPlan; the construction and behaviour providers consume planning's PhysicalSystemPlan; nothing here sees a knowledge graph, an assessment or model vocabulary. Concrete providers - `procedural/storey_envelope.hpp`, `primitive_concept.hpp`, `motion_behaviours.hpp`, `standard_providers.hpp` - may be included only inside creation, by adapters, apps and tests: never by another libs module) |
| interaction | foundation, world, transactions, runtime, intent, planning, creation, interaction |
| knowledge | foundation, third_party, knowledge (what a local model says about a thing, typed and validated; it must never see world, plan or renderer types) |
| application | foundation, intent, knowledge, planning, third_party, application (the understanding pipeline and the world planning service: `planning_service.hpp` converts a validated knowledge graph into a PhysicalSystemPlan and asks the capability registry which registered provider builds it; it never includes `creation` - no concrete provider header - and never an adapter. Providers and adapters are registered by the composition root of the running app: Studio `NexaComposition.h`, the CLI, a test. Checkpoint N1, 2026-09-13) |
| revision | foundation, world, transactions, intent, knowledge, planning, creation, application, third_party, revision (a sentence applied to the standing thing as a plan difference, proposed, priced, approved, taken back and put back: one change path for the Studio and the CLI, N8, 2026-10-14) |
| dialogue | foundation, world, transactions, intent, knowledge, planning, creation, learning, application, revision, third_party, dialogue (the one conversation NEXA holds about a thing: its state and what a sentence means in that state, once, for every front end - the owner's ruling of 2026-11-06, "brain should be one"; a front end includes it, shows what comes back and decides nothing) |
| adapters/* | any libs; never another adapter; may include its external SDK |
| apps/* | any libs and adapters |
| tests/* | anything |

Forbidden anywhere in `libs/`: Unreal headers, model SDK headers, adapter headers, app
headers. Forbidden in `libs/world`: everything except foundation and world.

## Change contract

Every modification of a world enters through a validated `WorldChangeSet`. Renderers,
model adapters and simulation adapters are consumers of `WorldSnapshot` / `WorldEvent`;
they never write world state directly.
