# Historical: the circular breadth test (invalid)

Kept as a record of what not to do. `breadth_tests.cpp` fed the pipeline the prepared intent from
`PHASE9-FROZEN-PROMPTS-v1.json` through a provider that ignored the prompt, then searched the result for the same
part names. It proved copying, not understanding, and its verdict was withdrawn on 2026-09-07
(see docs/results/PROGRAMME-STATUS-CORRECTION-2026-09-07.md). It is not built. The replacement is
tests/acceptance/acceptance_tests.cpp with tests/prompts/ACCEPTANCE-PROMPTS-v1.json, whose expectations are held out
of the pipeline and used only to score the outcome.
