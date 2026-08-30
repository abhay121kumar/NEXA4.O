> **CURRENT STATUS — BLOCKED / INVALIDATED DOWNSTREAM 29 AUGUST 2026:** Graph
> mechanics are retained; authored implication meaning is not promoted. See
> `AUTOMATIC-SEQUENCE-INDEPENDENT-SEMANTIC-AUDIT-2026-08-29.md`.

# P2R-06 — consequence and relationship discovery

**Proposed stage:** 13  
**Status:** CLOSED — `DEMONSTRATED` — 29 August 2026, machine closure under standing
rule v2. Closure record `STAGE-13-CONSEQUENCE-CLOSURE-2026-08-29.md`. Route:
`experiments/stage13/consequence/v1.0/` (freeze aggregate `9DBE72A4…D027`; 14/14
detection tests; 4/4 injected faults caught). Result: versioned machine-built
relationship graph (33 edges); 22 consequences derived only by named-path traversal
(authored instances structurally impossible); 8 responsible surprises computed as
cross-dimension coupling; live edge-removal falsification 8/8 (the explicit
completion condition, executed). Promotable artifact:
`CONSEQUENCE-STATE-v1.0.json` (SHA-256 `890F3D20…A2EB`).
**Superseded status lines:** NOT STARTED — BLOCKED BY P2R-05 (sweep invalidated);
NOT STARTED — BLOCKED BY P2R-05
**Depends on:** constraint-evaluated possibilities

## Research question

Can NEXA surface material recorded consequences the human did not know to ask about,
using explicit relationships rather than developer-authored warnings?

## Own work

This stage researches relationship identity, direction, time, graph versions,
consequence relevance, uncertainty, propagation boundaries and edge-removal tests.

## Excludes

No world-complete impact claim, authority decision or final possibility selection.

## Complete when

At least one responsible surprise is derived through a named path and disappears or
becomes undetermined when a required edge is removed in a copied test graph.

The bounded run closes honestly as `DEMONSTRATED`, `FALSIFIED` or `UNDERDETERMINED`;
it never waits for world-complete consequence discovery.
