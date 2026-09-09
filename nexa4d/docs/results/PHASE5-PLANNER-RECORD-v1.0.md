> **CORRECTED 2026-09-07: infrastructure prototype only. The generic provider is a placeholder copier (identical boxes on a grid), not a physical creation planner; its part-key state was never cleared between plans. See PROGRAMME-STATUS-CORRECTION-2026-09-07.md.**

# Phase 5 record: generic creation planner — VERDICT PASS

Gate: `docs/results/PHASE5-VERIFICATION-20260907-020214.json`, six of six checkpoints.

## What it does

A typed intent goes in. A creation plan comes out: an ordered set of planned parts with keys, names, semantic types
and parents, the links between them, and the strategy chosen to build them. Domain knowledge lives in replaceable
capability providers. The planner itself knows nothing about chairs, rooms, engines or bones. Each provider declares
what it can do and scores its own suitability for a request; the registry picks the highest score and never inspects
the subject.

## Checkpoints

| Checkpoint | Verdict | How it was decided |
|---|---|---|
| One planner serves unrelated domains | PASS | one registry planned a chair, a classroom, an engine and a skeleton, choosing a different provider for each |
| Provider selection is by declared suitability | PASS | the higher-scoring provider wins; purpose and strategy survive into the plan |
| No category switch controls the pipeline | PASS | two planning source files scanned: no switch, no comparison against a hard-coded category, no domain word |
| Unsupported capabilities are named precisely | PASS | an unplannable request returns CAPABILITY_UNAVAILABLE with detail; an invalid provider plan returns INVALID_CREATION_PLAN |
| Plans can be inspected and resumed | PASS | a plan round-trips through storage unchanged and still validates; progress determines exactly the remaining work |
| Dependency direction still one way | PASS | checker exit 0 |

Suite: 8 checks pass, 4 detection controls all went red as required.

## How the category check works

The gate reads the planning source and fails if it finds a switch statement, a comparison against a hard-coded
subject or category string, or any of nine domain words. This is checked mechanically on every run rather than
asserted in prose, because "no category logic" is a property that decays silently.

## Plan validation

A plan is rejected before it can be used if it has an unknown schema, no purpose, no strategy, no provider, a part
with an empty key, name or semantic type, two parts with the same key, a part whose parent does not exist, or a link
whose ends do not exist.

## What is not claimed

- The four domains are exercised through test providers, not shipped capability packs. What is proven is that one
  planner serves four unrelated subjects without knowing anything about them. It is not a claim that furniture,
  rooms, mechanisms and anatomy are implemented.
- Resumption is proven at the level of the plan and its progress record: a reloaded plan plus progress yields
  exactly the unfinished work. Resuming a partly built world through the kernel is Phase 6.
- Strategy selection is declared by the provider. The planner does not yet reason about cost or quality between
  procedural, asset-based, parametric and generated construction.
