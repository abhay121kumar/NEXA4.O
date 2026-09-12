# Which local model, measured against NEXA's own task

2026-09-09. Both models were already on this machine under `D:\personal project\NEXA-3\.toolchain`, with a portable
CPU llama.cpp runtime (build 9964). Nothing was downloaded for this. Five frozen prompts, one schema, same runtime,
same settings.

## The question

Not "does a local model run" - it does. The question is whether a model can supply the knowledge NEXA has never
had. NEXA can already carry a subject and its named parts through the pipeline without knowing what they are; that
was never the gap. Nothing in NEXA can turn *"a single-cylinder four-stroke engine"* into piston, rod, crank and
valves. Four of the five prompts name almost none of their own parts, and the engine names none at all, so anything
that comes back for it is the model's own knowledge.

## Results

**Qwen2.5-7B-Instruct Q4_K_M, Apache-2.0** — 5 of 5 documents valid, 27.8 s to load, ~3.6 tok/s

| Prompt | Parts | Expected found | Supplied beyond the prompt | Relations | Behaviours | Cycle stages | Sizes | Hierarchy | Seconds |
|---|---:|---:|---:|---:|---:|---:|---:|:--:|---:|
| door, two hinges | 8 | 75 % | 8 | 9 | 0 | 4 | 0 | no | 250 |
| bicycle drivetrain | 10 | 50 % | 9 | 7 | 0 | 5 | 0 | no | 312 |
| **four-stroke engine** | 11 | **100 %** | 11 | 8 | 0 | 4 | 0 | no | 324 |
| classroom for thirty | 22 | 43 % | 22 | 19 | 0 | 0 | 0 | no | 399 |
| human knee | 9 | 50 % | 9 | 12 | 0 | 5 | 0 | no | 304 |

**Qwen2.5-3B-Instruct Q4_K_M, Qwen Research (non-commercial)** — 4 of 5 valid, 3.5 s to load, ~8 tok/s

| Prompt | Parts | Expected found | Relations | Behaviours | Seconds |
|---|---:|---:|---:|---:|---:|
| door, two hinges | 5 | 25 % | 5 | 1 | 82 |
| bicycle drivetrain | 19 | 83 % | 7 | 0 | 129 |
| **four-stroke engine** | — | **failed** | — | — | 403 |
| classroom for thirty | 17 | 14 % | 16 | 0 | 153 |
| human knee | 8 | 17 % | 5 | 3 | 79 |

The 3B failed the one case that matters, and it failed by running out of tokens after 403 seconds - it is not
faster in practice on the hardest prompt, only on the easy ones. It is also research-licensed and cannot ship.

## What the engine result actually contained

From a sentence naming no parts at all:

```
cylinder, piston, connecting rod, crankshaft, intake valve, exhaust valve, spark plug,
flywheel, fuel injection system, oil pump, oil sump

piston        slides_in     cylinder
connecting_rod attached_to  piston
connecting_rod rotates_about crankshaft
flywheel      attached_to   crankshaft

cycle: intake -> compression -> power -> exhaust
```

That is the capability the roadmap has been missing since Phase 5. It is worth being precise about why it counts:
no part of it came from the sentence, and no part of it is in NEXA's source.

## Three gaps, and they are the same gap

Every case, on both models:

- **No sizes at all.** `dimensions` came back empty five times out of five. Without them NEXA has no scale and
  everything lands at a placeholder size, which is exactly the failure the placeholder provider was demoted for.
- **No behaviour.** `behaviours` empty on all five 7B runs. The cycle *stages* are named, but nothing says the
  piston reciprocates or the valves open in time. A named cycle with no motion is not 4D.
- **No hierarchy.** Every document is a flat list; `parent` was never filled. The milestone asks for parent-child
  structure and none arrived.

These are one fault, not three: **an optional field is a field the model skips**. Proven on this run - with
`relationships` optional the engine came back with zero, and after making it required with `minItems: 1` the same
model and prompt returned ten. The schema is the lever, not the prompt.

Two of those ten relationships pointed at `valve` and `valve2`, which are not part ids. That is exactly why NEXA
validates every reference instead of trusting the document, and it happened on the first real run.

## Decision

**Qwen2.5-7B Q4_K_M, Apache-2.0, on the existing NEXA-3 llama.cpp runtime.** It is the only candidate that answered
the decisive prompt, the only one licensed to ship, and 5 of 5 valid against 4 of 5.

Not yet settled: whether Qwen3-4B would match it at half the size and twice the speed. That is worth measuring
later against these same five prompts, and only because the licence is equally clean - not because 7B failed.

## What this costs

Between 250 and 400 seconds per object on this CPU, at 3.6 tok/s. A person watching a thing appear will not wait
five minutes, so the runtime shape matters as much as the model: decomposition has to begin the moment the sentence
is submitted, the coarse structure has to appear as it streams rather than at the end, and a result once computed
has to be kept. None of that is a model problem.

## Next

> Done on 2026-09-10: items 1-3 below became the three-pass contract, the typed graph, the validator and the
> bounded repair, and the 7B ran inside the packaged application. The record is
> `GENERIC-CREATION-CORE-V1-RECORD-2026-09-10.md`. Item 4, geometry, is still ahead.

1. Make `dimensions` and `parent` required, the way `relationships` was, and re-measure. This is the cheapest test
   of whether the three gaps really are one gap.
2. A second pass for motion, aimed only at things that move - a classroom does not, and forcing behaviour on
   everything would produce invention.
3. The validator: resolve units, check every reference, assign persistent ids, reject what does not hold together
   with a reason a person can read.
4. Then, and only then, geometry.
