# Stage 7 C4 pre-open reviewer controls

**Status:** PROVISIONAL HARDENING - C4 NOT OPEN  
**Date:** 11 August 2026

These controls independently close the reviewer-side gaps visible in the current
packet specification. They do not claim to reproduce an unseen “Part B”; that material
must still be supplied and reconciled before C4 opens.

1. **Frozen population and sample.** Abhay reviews every critical row plus the D4
   deterministic 20% non-critical sample (minimum 32). Population, seed, code and IDs
   are frozen before he receives the packet.
2. **Blind judgment.** The packet excludes author rationale, proposed reviewer answers,
   evaluated NEXA output and prior adjudication discussion. `SUPPORTS` and
   `DOES NOT ESTABLISH` are claims being reviewed, not instructions to pass.
3. **Panel fidelity.** Every OCR-derived panel is source-fidelity checked. In addition,
   20% of unique non-OCR panels, minimum 10, are deterministically selected for direct
   comparison with the original PDF and adjacent context.
4. **Per-row accountability.** Shared panels reduce navigation, but Abhay records
   `PASS`, `FIX` or `HOLD` for every assigned row; one panel-level pass cannot silently
   pass all linked propositions.
5. **Repair and re-review.** Every changed row/panel returns to Abhay. Original,
   finding, repair and second judgment remain in the history. An unresolved `FIX` or
   `HOLD` blocks C4/C9 and cannot be overridden by owner preference.
6. **Exposure and completion seal.** Abhay renews his conflict/exposure declaration at
   C4 start and signs the final assigned-row list, panel list and finding ledger before
   any evaluated output exists.
7. **Skill calibration.** Abhay passes four non-evaluation practice panels, including
   a deliberately overstated approval/authority claim, before seeing review rows.
8. **Informed workload consent.** Abhay freshly accepts 105 judgments in 75 panels and
   the estimated 5-9 active-hour load; generic readiness is not reused as consent.
9. **Continuity.** A named, independently qualified and calibrated backup human is
   recorded before C4. An unnamed or AI backup does not pass.
10. **Timing integrity.** Immutable panel-open, per-row decision, pause and session
    events make batch passing and implausibly rushed review auditable.
11. **Limit-first cases.** NCR 0941 closure/approval and NCR 0896 disposition are
    judged from neutral evidence first; author wording is revealed only after the
    independent limit is locked.
