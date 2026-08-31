# PS7 closure — versioned proposals with computed before/after consequences

**Status:** CLOSED — `DEMONSTRATED`  
**Date:** 30 August 2026  
**Artifacts:** `experiments/ps001/ps7-proposal/` (+ `run-v1.0/`); freeze aggregate
`E7507194DC5FC0957EC1945CA34DDA86B3407007E72DFC0DF7C4B044BAC48E16`

## What the machine produced

Each PS6-derived candidate became a **PROPOSAL** — a new versioned definition
file (article_version `1.1-proposal-N`, baseline untouched, hash necessarily
different) — with before/after consequences recomputed through the full frozen
chain in both directions:

**PS001-PROPOSAL-1** (base/support radius 0.20 → 0.209887 m)
- S2: −9.851 → **+5.000 N·m** (NOT_SATISFIED → SATISFIED); S1: 102.834 → 117.685 N·m
- Adverse (mechanically enumerated, cannot be omitted): footprint +9.9 mm; total mass 35.73 → 37.73 kg

**PS001-PROPOSAL-2** (column mass ×1.541520)
- S2: −9.851 → **+5.000 N·m** (NOT_SATISFIED → SATISFIED); S1: 102.834 → 117.685 N·m
- Adverse: total mass 35.73 → **43.30 kg** (footprint unchanged)

The identical S1 improvement (+14.851 N·m) on both proposals is itself a
physics cross-check: for both change types the margin delta is
scenario-independent (`Σm·g·ΔR` and `Δm·g·R` do not involve the scenario
loads), and both routes computed exactly that. The missing-µ
INFORMATION_REQUEST is carried on every proposal. No proposal is accepted —
`PROPOSAL` is the only status this checkpoint can emit; acceptance is a
recorded human judgment (PS3 ledger, mediated at PS9).

Promoted artifact: `run-v1.0/PROPOSAL-STATE-v1.0.json`, SHA-256
`94EFA3E15E1453EC038A470F9153E4275021B5268D8FFB595DFCCC1348FC4DB8`.

## Independent recomputation — PASS

The verifier re-derives all before/after margins on the PS5 verifier route and
all metrics (diameter-form masses) directly from the definition files, re-checks
every delta, direction word, verdict pair, adverse enumeration (omitted AND
invented), status vocabulary, and hash separation. 0 differences.

## Verification and detection power

14/14 tests covering attacks A-PS7-01…05 (baseline overwrite, silent promotion
to accepted, unchanged hash after a geometry change, false improvement summary,
omitted adverse consequence). Fault injection: **7/7** faults caught by named
red tests, clean-copy control green, scratch on D:/.tmp. Honesty note: the
engine's first unchanged-hash guard was hollow — the version bump alone changed
the bytes, so a geometry-identical "proposal" would have passed; caught by the
suite pre-freeze and fixed with a version-stripped content comparison (in both
engine and verifier).

## Exit

PS7 closed. Per standing rule v2, advance to PS8 (4D time-aware experience,
Unreal Engine C++) — expected to surface an environment/tooling blocker for the
owner if Unreal Engine is not installed on this machine.
