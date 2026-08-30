# Stage 10 gap-determination controls v1.1 (corrected route)

Frozen corrected controls for the Stage-10 gap run. They replace the invalidated
v1.0 route (`../GAP-CONTRACT-v1.0.json`, `../gap_engine_v10.py`,
`../run-v1.0/`), which is preserved unchanged as history.

`HUMAN -> PURPOSE / INTENT -> NEXA -> REALITY`

## What v1.1 corrects (per AUTONOMOUS-SWEEP-INDEPENDENT-AUDIT-2026-08-23)

1. **No gap from absence.** A recorded-reality dimension can return only
   `PURPOSE_ALREADY_SATISFIED` or `GAP_UNDETERMINED(reason)`. The v1.0
   `gap_if_absent` mapping is a forbidden contract field; the engine refuses any
   contract that declares it, and a structural run-time guard additionally raises
   if a reality dimension ever yields `GAP_ESTABLISHED`. `GAP_ESTABLISHED` remains
   reachable only for capability dimensions, where the independently accepted
   record itself states the deficiency.
2. **Family vs variant separation.** Engine-family identity is dimension `D2a`
   (`DESIRED_CONDITION_VS_RECORDED_REALITY`); variant/version/configuration
   identity is dimension `D2b` (`PURPOSE_ELEMENT_RESOLUTION`). They are computed
   independently and can reach different outcomes.
3. **Exact typed vocabulary.** The engine consumes the promoted
   `RUN2-TYPED-SEMANTIC-RESULT-v1.0.json` verdicts
   (`SUPPORTED_AS_SOURCE_LITERAL`, `UNDETERMINED_SEMANTIC_PRESENCE`,
   `LEGAL_ACCESS_STATUS_UNDETERMINED`) and treats every other status — including
   the superseded v1.0 vocabulary — fail-closed as `UNRECOGNIZED_STATUS` →
   `GAP_UNDETERMINED`.

## Contents

- `gap_engine_v11.py` — corrected engine
- `GAP-CONTRACT-v1.1.json` — frozen contract (D1, D2a, D2b, D3, D4) with all six
  input files hash-bound
- `test_gap_engine_v11.py` — 20 detection-power tests
- `STAGE10-CONTROLS-FREEZE-v1.1.json` — freeze manifest; aggregate SHA-256
  `D9C9D355F1360D18AD75078FD78AF891ACE24E72CB099FA95ADA389B17B709CA`

## Measured pre-freeze state

- Suite: 20/20 PASS, rerun 20/20 after the freeze.
- Fault injection (scratchpad copies only, frozen files untouched): 3 injected
  faults — absence-to-established reintroduction, resolution-kind collapse, and
  legacy-status acceptance — each detected by named red tests (6/4/1 red rows
  respectively), with zero suite import crashes.

Run:

```powershell
python -B -m unittest discover -s experiments\stage10\gap\v1.1 -p test_gap_engine_v11.py
```

## Boundary

This freeze does **not** run Stage 10 and does not authorize running it. The
contract's `run_preconditions` require input reverification with a run-start
receipt binding the freeze hash, a passing detection suite in the frozen state,
and a separate owner authorization to execute the gap run.
