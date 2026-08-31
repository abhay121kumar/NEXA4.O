# PS2 closure — owned benchmark-article reality

**Status:** CLOSED — `DEMONSTRATED` (disposition: `COMPLETE_WITH_DECLARED_MISSING`)  
**Date:** 30 August 2026  
**Artifacts:** `experiments/ps001/ps2-article/` (+ `run-v1.0/`)

## What was established

An **owned, versioned benchmark article** — `PS001-STOOL-BENCHMARK` v1.0
(definition SHA-256 `99C1C471C7A9A683…`, full value in the state file) — with
every value typed (`DECLARED_BENCHMARK_ASSUMPTION` / `SOURCED` / `DERIVED` /
`MISSING`), not one screenshot-derived number:

- **Geometry (SI, z-up, origin at base centre):** steel base disc r 0.20 m ×
  0.02 m; steel column r 0.03 m × 0.63 m; plywood seat disc r 0.175 m × 0.03 m;
  seat top at 0.68 m; support boundary = base rim (0.20 m). Stacking verified
  exactly (each part sits on the previous top face; declared total matches).
- **Materials:** steel 7850 kg/m³, plywood 700 kg/m³ — declared benchmark
  assumptions with provenance.
- **User/load proxy:** 75 kg point mass at the seat-top plane; two frozen
  quasi-static scenarios — S1 (offset 0.10 m, 60 N push) and S2 (offset 0.17 m,
  150 N push), lean direction +x.
- **One deliberately MISSING decisive value:** the friction coefficient µ —
  typed `MISSING`, so downstream it can only produce an `INFORMATION_REQUEST`,
  never a silent default. (The honest-missing path is built into the benchmark.)
- **Promoted state:** `run-v1.0/ARTICLE-STATE-v1.0.json` (SHA-256
  `C49BE6A2C3A94F495F639D2E51C204AF491E6649765EDCBB006BD86DD3B2D252`), binding
  the definition bytes by hash so substitution/staleness fails closed.

No mass, centre of mass, or verdict is stated anywhere — PS4/PS5 must derive
them. No value may be tuned after this closure; a change is a new article version.

## Verification and detection power

17/17 tests; all seven contract attacks A-PS2-01…07 implemented as named tests
(unit substitution, omitted mass basis, subject substitution, coordinate
reversal, stale version, state/hash mismatch, fabricated material property),
plus structural fail-closed checks (false contact, floating column, non-unit
lean vector, untyped values, MISSING-with-payload). Fault injection: 5/5 engine
faults caught by named red tests, 0 crashes. Freeze aggregate
`265C1ED047F39E54BAA0A6BFAC4B7B664A1EF4043204CD291FAC25674D8404F2`.

**Two honesty notes (the discipline working as intended):**
1. The validator first refused **my own benchmark** — scenario S2 placed the
   person proxy 0.18 m from centre, beyond the 0.175 m seat rim (a physically
   impossible seat position). Corrected pre-freeze to 0.17 m. The check, not
   the author, won.
2. One injected fault (stack-total check disabled) initially went undetected —
   a real suite gap. A uniquely-dependent test was added and the fault
   re-injected red before freezing.

## Exit

PS2 closed. Per standing rule v2, advance to PS3 (minimum accountable universal
core). Nothing here claims physical truth about any real stool, person, or floor.
