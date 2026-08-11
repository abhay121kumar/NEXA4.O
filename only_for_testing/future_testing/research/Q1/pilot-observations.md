# Q1 Pilot Observations Log

> Pre-freeze pilot evidence. Every entry: date, observer, conditions, what was reported, what the manifest says, and the SD-13 outcome with validity domain. Pilot data NEVER enters confirmatory analysis; it tunes the instrument before the freeze (SD-14) and closes/keeps-open instrument assumptions.

## PO-1 (2026-08-09) — Informal perceptibility check, builder-observer, unblinded

**Conditions:** user (project owner; knows the design concept, did NOT know variant classes or which side was which class), engineer mode, stimset-seed20260809, three pairs viewed with full playback + inspection tools.

| Pair | Separation | Reported by observer | Manifest ground truth | Match |
|---|---|---|---|---|
| v001 vs v014 | med (S=0.396) | "both look the same" | main diff = base DEPTH 71→99mm (hidden from canonical view); behavior 4.7° vs 2.9° tap-rock (subtle) | expected-ish; flagged depth-visibility insight |
| v017 vs v027 | HIGH (S=0.785) | "B's stand height smaller; when object touches phone, B's movement is high vs A" | sup_len 129.7 vs 90.9mm ✓; tap_rock 2.6° vs 8.2° (stable vs rocks_large) ✓ | **EXACT — form AND consequence spontaneously perceived** |
| v004 vs v008 | LOWEST (S=0.085) | "B slightly smaller height, rest everything same" | sup_len 126.2 vs 118.0mm (8mm) ✓; both rocks_small, 7.0° vs 5.8° (1.2° diff) ✓ | EXACT — near-tie reads as near-tie |

**SD-13 outcome:** CONFIRMED — *within validity domain: one unblinded builder-observer, three pairs, this display/machine.* The rendered behavior differences at high separation are humanly perceptible and spontaneously attributed to the tap event; low-separation pairs read as equivalent (by design); lawfulness (seen ↔ modeled) held in both directions.

**Still OPEN for formal closure (SD-15 rule 8):** blind side-assignment runs (`--production --blind`), and ideally one naive observer who did not build the system, asked only "did you notice any behavioral difference? what happened?".

**Design insight recorded:** base DEPTH is under-communicated by the fixed canonical view (main reason v001/v014 read as identical). Mitigations if formal pilot confirms: slightly higher camera elevation, and/or visibility-weighting the S-score parameter distance. Pre-freeze tuning only (SD-14).

**Follow-up forced:** run PO-2 = blind protocol on ≥4 pairs (one per stratum + one calibration-vs-primary); recruit one naive observer.
