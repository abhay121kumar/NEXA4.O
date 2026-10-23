# machine-learning/language: the NEXA language-model track

The owner's instruction of 2026-10-21 asks for two separate model tracks. This folder holds the second one:

1. **Numerical learner** (`backend/libs/learning`, adapters in `backend/libs/application`). This is the existing small network. It learns bounded relationships from numerical measurements to numerical outcomes: the layout band shares (checkpoint L1) and the ask-or-act decision. It is not a language model and is never called an LLM.
2. **NEXA language model** (this folder). It works towards a NEXA-specific local model that maps a person's request and the world context to a structured proposal: intent, entities, relationships, uncertainty and provenance. A proposal never creates or approves anything. NEXA's existing reader, validator, planner and admission decide every change, as they decide the local model's closed reading today (`backend/libs/application/closed_reading.hpp`).

Nothing in the product includes, links or reads this folder. It holds data and tools that run beside the product.

## The first bounded task: `nexa.change-proposal/v1`

**Input.**
- One sentence a person said about a thing NEXA has built.
- The context NEXA held when it was said:
  - the thing's name;
  - its floors, from the ground, by id;
  - its parts, each with id, name, kind, count, what it is in or on, and its shape when stated;
  - the last change made;
  - what NEXA said last, because the person may be answering NEXA's question.

**Output.** One proposal per sentence. Every value is chosen from closed lists built from the context:

| field | values |
|---|---|
| `intent` | add, remove, resize, reshape, undo, redo, question, view, teach, new_thing, none |
| `part` | a part or floor id from the context, `new`, or `none` |
| `new_part_name` | the name of a new part as said (up to 40 characters), else empty |
| `count` | the number said (a, an, one, another, one more = 1), else 0 |
| `storey` | a floor id said, or `not_said` |
| `side` | front, back, left, right, or `not_said` |
| `host` / `relation` | the part it goes on or in (by id), and `on` or `in` as said; else `none` |
| `measure` / `direction` / `amount` / `unit` | length, width, height, size or elevation; more or less; the number and unit said |
| `shape` | flat, round, square, or `none` |
| `missing` | the **uncertainty**: what NEXA needs that neither the sentence nor NEXA's last words settle (storey, side, count, part, host, amount). A field listed here is asked, never guessed. |
| `said` | the **provenance**: the fields the person's own words state. Every other field is inferred from the context. |

**Why the task is bounded.**
- One sentence gives one change to the thing that stands. A request for a different thing is only flagged (`new_thing`).
- All vocabularies are closed and come from the context, so the model cannot name a part that does not exist.
- The proposal is only what was said. Whether it can be built is NEXA's to decide. For example, "add 50 windows on the first floor at the front" is proposed as 50 windows, and the planner then says only 2 fit.

## The data (`data/`)

- **Sources.** Every sentence the owner typed into the packaged Studio, read from `logs/app/run-nexa-app-*.log`: 13 sessions from 2026-10-02 to 2026-10-21. The first sentence of each session is excluded, because it made the thing and nothing stood before it. `sessions-v1.json` keeps every turn as the log holds it, with NEXA's reply at the time.
- **Contexts.** `contexts/<id>.json` holds the thing as NEXA understood it when each sentence was said. It is rebuilt by `tools/build_examples.py`: NEXA's own CLI (`nexa amend`) replays the session's earlier changes, and takes back and puts back the same way, starting from the frozen home the session began with. These are today's rebuilds, not the bytes the Studio held that day. Where today's reader differs, the session record says so (`replay_note`).
- **Labels.** `labels-v1.json` holds the expected proposal for each example. Each label records its provenance:
  - `owner_ruled`: the behaviour is fixed by the owner, in a frozen acceptance file the owner approved or a recorded ruling.
  - `owner_confirmed_next`: the owner's own next sentence said the same thing in words NEXA read.
  - `agent_drafted`: the AI agent's reading.

  **No label has been reviewed by the owner as a structured proposal.** Every label waits for that review. Labels are never produced by NEXA's rules or planner.
- **Examples.** `examples-v1.jsonl` has one line per sentence: id, session, turn, subject, split, request, context id, NEXA's reply then, source and label.
- **Split.** `split-v1.json` divides by **session (the source) and by subject, never by row**:
  - The frozen test split is the four newest sessions plus every session of the second subject (the "two-floors house"). That subject is never seen in training.
  - Validation is the three sessions before those. The rest train.
  - A sentence already said in an earlier split is removed from later ones (7 removed).
  - The file records the counts and the sha256 of the examples.

## The tools (`tools/`, Python standard library only)

| tool | does | writes |
|---|---|---|
| `build_examples.py` | sessions, contexts (through the `nexa` CLI), examples, split | `data/` |
| `eval_base_model.py --model 7b\|3b --split test` | starts the local llama-server with the unchanged base model, asks every example in the closed form (temperature 0, seed 1), and compares field by field | `docs/results/language/lm0-<stamp>-<model>-<split>/` (identity, the exact messages and schema sent, raw answers, scores) |

## Modules: each one's job, and the direction of dependency

| module | job | depends on | never depends on |
|---|---|---|---|
| `backend/libs/learning` (numerical learner) | a small network, its training loop and its examples: numbers in, numbers out | foundation | anything that knows homes or sentences |
| `backend/libs/application` task adapters (`layout_learning.hpp`, `ask_decider.hpp`) | turn facts into the learner's numbers and read its answers back; a learned answer is checked by the hard rules | learning, planning, knowledge, intent | creation |
| `machine-learning/models` (language-model runtime) | starts llama-server and talks to it | foundation, intent | worlds, plans, renderers |
| `backend/libs/application/closed_reading.hpp` (the product's language seam) | asks the model one closed question and turns the answer into a sentence the rules read; never applies it | intent (the model seam), knowledge | the runtime adapter, which the composition root injects |
| `machine-learning/language` (this track) | the task, the data, the split and the evaluation | nothing in the product (it calls the `nexa` CLI and llama-server as programs) | nothing depends on it |
| planner: `backend/libs/planning` (contracts) and `backend/libs/creation` (providers, solver) | from a validated understanding to a plan that can stand | foundation, world, intent, planning | learning, language, application |
| validator: `backend/libs/knowledge` (the validator), `application/construction_admission.hpp`, the provider's gate | decide what may be built; the only place that says yes to a change | foundation; application for admission | any model |

A future trained adapter would be served by the same runtime, with `llama-server --lora`. It would reach the product only through the closed seam. From there the path is: rules, validator, planner, admission. The dependency checker (`qa/tools/check-dependencies.ps1`) enforces the C++ edges above.
