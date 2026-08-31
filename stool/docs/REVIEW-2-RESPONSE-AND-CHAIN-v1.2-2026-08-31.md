# Second review response — corrected chain v1.2

**Date:** 31 August 2026 · Every finding was re-verified against the files
before acceptance; the decisive attack was reproduced first.

## Findings and dispositions

| # | Finding | My verification | Disposition |
|---|---|---|---|
| 1 | Custody was syntactic; F-COM with invented operands was accepted | **Reproduced the attack — it passed v1.1** | ACCEPTED. Engine v1.2 loads the formula vocabulary from the hash-pinned PS1 contract v1.1, resolves every operand to a typed non-MISSING value, checks operand units, refuses aggregate/verdict formulas in definitions, and **recomputes** every DERIVED value (tolerance-bounded). The exact attack is a named regression test and a registered fault case. |
| 2 | Retyping the nine values as assumptions dodged the rule | Agreed for the eight relationship values | ACCEPTED. Contract v1.1 adds structural formulas F-STACK-Z and F-EQ; definition v1.2 represents the eight relationships as DERIVED with resolvable operands the engine recomputes; base.base_z stays a declared assumption (the floor datum itself). |
| 3 | PS6's ONLY_ONE_REALIZABLE HOLD has no PS1 basis | Contract: "HOLD is emitted iff no candidate has sufficient basis" — confirmed | ACCEPTED. v1.2 removes it (holds now `[]`; the single candidate is presented, unselected). The verifier flags any scenario HOLD without contract basis, and any HOLD alongside a sufficient candidate. |
| 4 | The v1.1 freeze froze controls, not the artifacts PS8 consumes | Confirmed from the freeze contents | ACCEPTED. `PS8-INPUT-MANIFEST-v1.0.json` freezes the exact consumed package (contract, definition, state, mass, stability, possibility, proposal state + proposal definition), aggregate `D394DE8D45122B4A5687359F421DD7C99EBC7C400E53526F98A2DF75ADD3629F`. |
| 5 | Four closure files were modified in place by banners | Confirmed against the relocation map (4× MODIFIED) | ACCEPTED. All four restored to their exact original bytes (re-verified against the map); the corrections live in the separate `CLOSURE-SUPERSESSION-RECORD-2026-08-31.md`. Standing rule: closed records are never edited. |
| 6 | The 7/7 fault run existed only as authored prose | Confirmed — drivers were scratch-only | ACCEPTED. `stool/experiments/fault-injection/` now retains the case registry, the driver, and the machine-written `FAULT-RUN-RECEIPT-v1.2.json` (clean control 56 tests green; 7/7 detected, each by named red tests; crashes and no-op mutations classified and non-counting). |
| 7 | PS8 records internally stale | Confirmed | ACCEPTED. `PS8-ENVIRONMENT-SETUP-v0.2.md` is the current record (v0.1 kept as history); the plan header updated; UBT build receipts retained under `ps8-experience/build-receipts/`. |
| 8 | PS0–PS7 is 8 checkpoints, not 7 | Arithmetic | ACCEPTED. Correct phrasing: eight checkpoints closed (PS0 plus seven technical), out of twelve. |

## Chain v1.2 results (controls freeze `780C3EE08C282F1707AAE73C12A1D3F7AB5ABF262E79B79229CE7B8DEC74E007`)

Suites 56/56 green; independent verifications PASS at PS4/PS5/PS6/PS7;
identical physics: S1 +102.833512 SATISFIED; S2 −9.851400 NOT SATISFIED;
one realizable candidate (base radius 0.209887 m) → one proposal
(PS001-PROPOSAL-1); column ×1.541520 non-promotable
(PHYSICAL_MEANS_UNSPECIFIED); seat route insufficient in bounds; µ open
INFORMATION_REQUEST; **no scenario HOLD** (contract-consistent).

## Corrected status board

```text
PS0                 CLOSED
PS1                 CLOSED (contract v1.1 appended: structural formulas + semantic custody rule)
PS2 v1.2            CORRECTED — semantic custody enforced and fault-proven
PS3                 CLOSED
PS4–PS5 (run v1.2)  RECOMPUTATION PASS on the corrected custody chain
PS6 v1.2            CORRECTED — abstract direction held; no baseless HOLD
PS7 v1.2            CORRECTED — one realizable proposal; holds carried
PS8 environment     PROVISIONED (compile-proven, receipts retained)
PS8 inputs          FROZEN (PS8-INPUT-MANIFEST-v1.0)
PS8 implementation  DESIGN COMPLETE (PS8-SYSTEM-DESIGN-v1.0.md), coding next
PS9–PS11            WAITING
```
