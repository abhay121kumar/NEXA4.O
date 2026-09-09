# DR-002: prompt understanding is built in, with an external model as an optional adapter

Date: 2026-09-07. Status: in force.

## Facts measured on the development machine

No language model credential exists in the environment (ten common variable names checked, all absent), no local
inference runtime is installed (ollama, llama.cpp, LM Studio, KoboldCpp all absent) and nothing answers on the usual
local port. This was checked, not assumed.

## Decision

1. The application's default intent producer is a real interpreter written in the core: it reads the person's
   sentence and extracts what is asked for, how many of what, how big, what it is made of, what it should do and
   what states it should show. It is deterministic, testable on unseen prompts, and works offline on any machine.
2. Domain knowledge (what a stool is made of and how its parts sit) lives in capability providers, as the roadmap
   requires. The interpreter carries a lexicon of ordinary-language mechanics: numbers, units, quantity words,
   materials, motion words, request verbs. It does not carry object knowledge.
3. An external model is an adapter under `adapters/models`, configured from the environment or a configuration file
   on D:, and used when present. It returns structured intent through the same contract, and its output is validated
   by the same schema before it can reach the planner. Its absence is reported plainly in the capability report and
   never stops the application from working.

## Why

The owner ruled that model access is engineering, not owner input, and that its absence must not stop
implementation. A configurable adapter plus a built-in interpreter satisfies both: the product understands ordinary
words today, and a better model can be connected later without changing anything downstream of the intent contract.

## What this decision does not claim

The built-in interpreter is not a language model. It will misread sentences a model would read. Where it cannot
understand, it says so and asks, rather than guessing.
