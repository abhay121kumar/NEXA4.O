# Stage 11 possibility-discovery controls v1.0 (corrected machine route)

Frozen controls for the Stage-11 run, prepared under the owner's standing
machine-execution rule (`OWNER-DIRECTION-MACHINE-STAGE-EXECUTION-2026-08-29.md`)
after Stage 10 closed `DEMONSTRATED`. The invalidated combined-sweep Stage-11
artifacts under `experiments/stage11-16/` are preserved unchanged as history and
are not consumed here.

`HUMAN -> PURPOSE / INTENT -> NEXA -> REALITY`

## The corrected design (audit checkpoint 4)

The sweep's possibilities were authored constants; its validator checked only
resolvable IDs and accepted nonsense. Here **no authored register exists**: the
engine generates every possibility by applying the frozen generation rules in
`POSSIBILITY-CONTRACT-v1.0.json` to the promoted Stage-10 gap state
(`C4C82FEB…6AA14`), with every basis inherited from the gap state's own traces
and cross-checked against the promoted Run-2 typed reality (`2A469586…CABD69`).
A separate verifier re-derives the register with its own implementation and any
difference fails the run closed.

Structural boundaries: kinds are contract labels, never an engine taxonomy; any
ranking/scoring/selection field anywhere is a refusal; a satisfied dimension can
generate only a `context` NO_CHANGE possibility, never a gap-closing candidate;
`GAP_ESTABLISHED` requires a positive capability-record basis; the P2R-04
completion coverage (no change, existing sufficient thing, missing information,
non-obvious alternative) is measured on the output and fails closed if
unreachable.

## Contents

- `possibility_engine_v10.py` — universal generation engine (domain-erased,
  mechanically scanned)
- `verify_possibility_v10.py` — independent recomputation verifier (separate
  implementation, no shared generation code)
- `POSSIBILITY-CONTRACT-v1.0.json` — frozen rules + hash-bound inputs
- `test_possibility_engine_v10.py` — 19 detection-power tests (synthetic fixtures
  only; running the suite does not execute Stage 11)
- `run_stage11_v10.py` — fail-closed run harness (freeze verify → input verify →
  suite gate → receipts → generate → independent recompute → outputs)
- `STAGE11-CONTROLS-FREEZE-v1.0.json` — freeze manifest; aggregate SHA-256
  `2DC05C89DDCDD598D6730157290DE3CE98C80C088235F2C53480C6AFAA1D723A`; freeze file
  SHA-256 `AA23995CDAA7FF1B1E6BD7EDD15E6EF965AA3A002A18567FD228FBA40971D6F3`

## Measured pre-freeze state

19/19 tests; rerun 19/19 after freezing. Fault injection on scratchpad copies:
5/5 faults (consistency skipped, ranking accepted, coverage unenforced, hollow
verifier, satisfied-dimension candidates) each detected by named red assertion
failures, 0 crashes.

Run the suite:

```powershell
python -B -m unittest discover -s experiments\stage11\possibility\v1.0 -p test_possibility_engine_v10.py
```

## Boundary

This freeze does not execute Stage 11. Execution happens alone in its own run
(`python -B experiments\stage11\possibility\v1.0\run_stage11_v10.py`), produces
`run-v1.0/POSSIBILITY-REGISTER-v1.0.json` plus receipts, and stops for the
Stage-11 closure record. No possibility it lists is feasible, safe, authorized or
selected by being listed, and no external contact or acquisition is authorized.
Stages 12+ are untouched.
