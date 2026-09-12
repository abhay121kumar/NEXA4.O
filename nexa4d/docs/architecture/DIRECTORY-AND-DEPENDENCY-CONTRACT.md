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
| runtime | foundation, world, transactions, constraints, behaviour, runtime |
| evaluation | foundation, world, runtime, evaluation |
| intent | foundation, world, intent |
| planning | foundation, world, intent, planning |
| creation | foundation, world, transactions, constraints, behaviour, intent, planning, creation (consumes a valid CreationPlan only; it never sees a knowledge graph, an assessment or model vocabulary) |
| interaction | foundation, world, transactions, runtime, intent, planning, creation, interaction |
| knowledge | foundation, third_party, knowledge (what a local model says about a thing, typed and validated; it must never see world, plan or renderer types) |
| application | foundation, intent, knowledge, planning, creation, third_party, application (the composition root and the pipeline's mapper: `mapping/physical_graph_to_plan.hpp` converts a validated knowledge graph into a CreationPlan; it knows the model seam and knowledge, never an adapter - adapters are handed in by the running app) |
| adapters/* | any libs; never another adapter; may include its external SDK |
| apps/* | any libs and adapters |
| tests/* | anything |

Forbidden anywhere in `libs/`: Unreal headers, model SDK headers, adapter headers, app
headers. Forbidden in `libs/world`: everything except foundation and world.

## Change contract

Every modification of a world enters through a validated `WorldChangeSet`. Renderers,
model adapters and simulation adapters are consumers of `WorldSnapshot` / `WorldEvent`;
they never write world state directly.
