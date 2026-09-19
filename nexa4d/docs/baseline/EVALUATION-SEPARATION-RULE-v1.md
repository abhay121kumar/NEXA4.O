# Evaluation Separation Rule v1

Checkpoint N0, 2026-09-13. Binding on every checkpoint from N1 on. It exists because the home test becomes circular
the moment an expected answer reaches the model or the planner through any runtime path.

## 1. Three kinds of data, three places, three readers

| Kind | Where it lives | Who may read it | Who must never read it |
|---|---|---|---|
| **Reference truth**: externally sourced facts the evaluator expects (frozen expectations, and from N4 a small set of cited claims about the frozen home used only to judge coverage) | `tests/prompts/` (today) and `tests/reference_truth/` (from N4) | `tools/validation/*.py`, `tests/unit/*` | `libs/`, `adapters/`, `apps/`, any prompt, any runtime knowledge pack |
| **Fixtures**: recorded model responses, malformed responses, saved understandings and worlds from real runs | `tests/fixtures/` | unit and integration tests, evaluator regressions | product code at runtime (a fixture may be *loaded* by the CLI or Studio as an input file the person chose, never located by product code on its own) |
| **Runtime knowledge**: independently versioned local knowledge packs with source, licence, version, hash | a versioned pack directory chosen by configuration (from N4; today `NEXA_KNOWLEDGE_FILE`) | `IKnowledgeSource` implementations only | evaluators (they judge the answer, not the pack) |

## 2. Rules

1. No file under `tests/` is opened by anything under `libs/`, `adapters/` or `apps/`. The dependency checker's
   spirit extends to data: a runtime path that resolves into `tests/` is a violation.
2. Expected answers are never copied into a runtime knowledge pack. A pack entry needs an external source URL or
   document, a version, a hash and a licence; "the frozen expectation says so" is not a source.
3. Prompts and schemas shown to the model contain no example drawn from a frozen case (the N2 detection control:
   inject `gear_teeth` into a house response and the planner must not request that capability).
4. The evaluator is frozen before a run and not changed after seeing its result. A defect in an evaluator is fixed
   by a new version with the old one kept, and the run is re-scored under both.
5. A checkpoint that passes only with a pack containing the frozen home's expected parts and relations, where those
   entries have no independent source, is rejected as circular (N4 pivot rule).
6. Acceptance runs use the shippable local model (today the 7B) on an unseen but semantically equivalent prompt for
   N11; development loops use fixtures; the 3B is used only where its licence permits the use.
7. Raw model requests and responses of every acceptance run are retained under `builds/bench/` with a stamp and
   hashed in the checkpoint's manifest.

## 3. What passes and what does not

A checkpoint cannot pass through line counts, entity counts, screenshots alone, schema validity alone, fixture-only
execution, a disabled model test, a hand-authored expected response passed into runtime, changing the evaluator after
seeing the result, calling assumptions "understanding", or calling a concept "built".

## 4. Today's compliance

- `tests/prompts/` is read only by `tools/validation/evaluate-outcome.py` and `tests/unit/`. Product code does not
  reference it (grep for `tests/` in `libs/`, `adapters/`, `apps/`: the only two hits are test sources,
  `adapters/models/tests/models_smoke.cpp` and `apps/studio/Source/NexaStudio/Tests/NexaExperienceTests.cpp`, which
  load a recorded fixture as a test input).
- `tests/fixtures/knowledge/test-source.json` is loaded by tests K12, K13, A14 through `FileKnowledgeSource`; it is a
  door fixture, not a home answer.
- `tests/reference_truth/` does not exist yet; it is created in N4 together with the claim contract.
