# Frozen pre-run specifications P2 · P3 · P4

> **Corrective status, 6 August 2026:** P2/CS-1 v1.x is retained as the historical
> specification used by E4 runs 1–3 and E7 run 1, but its calculation topology is
> invalid. It is superseded for future calculation runs by
> [`P2-CORRECTED-FROZEN-SPEC-v2.0.md`](P2-CORRECTED-FROZEN-SPEC-v2.0.md).
> P3 and P4 are not superseded by this notice.

**Status:** FROZEN v1.0 · 6 August 2026 · written before E2/E4/E6/E7 execute. Changes append as v1.x with reasons; nothing is edited after a run uses it.

---

## P2a — CalculationSpecification CS-1 v1.0 (Year 1 household energy balance)

**Serves:** E4 scenario A, E7. **Requirement:** A-NZ-001 — *normal-household* electricity consumed over the test year must not exceed roof-PV generation (BSC RR-1401, snapshot `b8f06fc8`: "Only electricity for normal household use is subject to the net-zero energy use requirement"; three separate electrical systems — household, garage, instrumentation).

**Channel selection (traced to the requirement scope, from retained Year 1 metadata):**
- **Household consumption, part 1 (Elec file, cumulative-Wh channels):** all 72 `Elec_Energy*` channels EXCLUDING (a) 18 instrumentation channels (name contains `Inst` or metadata description contains "instrument"); (b) `Elec_EnergyPV1of2`, `Elec_EnergyPV2of2` (metadata: energy *fed into* breaker panel from PV inverters — supply, not consumption). → **52 consumption channels.** Garage: no garage channels exist in this file (separate system per BSC) — consistent with scope.
- **Household consumption, part 2 (HVAC file, average-W channels):** `HVAC_HeatPumpIndoorUnitPower` + `HVAC_HeatPumpOutdoorUnitPower` + `HVAC_DehumidifierPower`. Space-conditioning is household use; these circuits are **not** present in the Elec file (checked — the Elec "HeatPumpWH" channels are the water heater, a different device), so no double-counting. **Overlap check:** the 52 + 3 channel names are pairwise distinct measurement points; no channel description covers another's load.
- **Generation:** `Elec_EnergyPV1of2` + `Elec_EnergyPV2of2` (panel-side supply — matches the requirement's "roof-PV generated" at the point of use). **Cross-check (not part of the verdict):** inverter-side `PV_WhoursDeliveredWhD1/WhD2`; the panel-vs-inverter difference is reported as an E4 record-vs-record scenario input.

**Time semantics (from the data itself):** rows are hour-starting labels with UTC offsets (evidence: first row `2013-07-01 00:00:00-04:00` shows ≈1 h of HRV energy, 53.63 Wh, on a cumulative-since-midnight counter). Energy channels: **daily total = per-channel maximum of the cumulative value grouped by local date** (offset-aware; handles the 25-hour fall-back day, the 23-hour spring-forward day, and the duplicated 01:00 wall-clock rows). HVAC power channels: **hourly Wh = average W × 1 h per row**, grouped by local date. Year window: local dates 2013-07-01 through 2014-06-30 inclusive; the row stamped `2014-07-01 00:00` is excluded.

**Sample-state semantics:** blank = missing sample (never zero); `0` = measured zero; non-monotonic intra-day cumulative counters are flagged as anomalies and reported, not silently repaired.

**Missing-data policy (two modes, both reported):**
- **EXCLUDE mode:** a local date is included only if generation and all consumption groups have ≥1 sample that day; the excluded-day list is reported (expected to include 2–6 Aug 2013 per NIST's log).
- **IMPUTE mode:** each missing channel-day is filled with that channel's mean daily total over the other days of the same calendar month.
- The spread between modes is the **missing-data sensitivity band**.

**Uncertainty:** instrument accuracy is not stated in the retained corpus → recorded as an **assumption record**: u = 1 % of each side's annual total (labeled assumed, disputable). Decision half-width H = √(u_gen² + u_cons²) + ½·(missing-data band).

### CS-1 v1.1 amendment (appended 6 Aug 2026, after E4 run 1 diagnosis — run 1 output retained)

Run 1 exposed three defects in v1.0's assumptions; corrections, with evidence:

1. **Channel-activity rule added.** `HVAC_DehumidifierPower` has zero samples in the whole Year 1 window (documented: unit unused in Year 1), so v1.0's all-channels-present rule excluded every day (0 complete days). v1.1: a channel with zero samples in the window is **inactive** (per the design's sample-state semantics) — listed, contributes 0, excluded from the day-presence rule. Presence is required over **active** channels only.
2. **Daily energy = max − min per local date** (replaces daily max). Diagnosis showed `PV_WhoursDeliveredWhD1/2` are **lifetime-cumulative** counters (846,618 Wh already on day one; 2,950,653 by 1 Mar), for which daily-max summing is meaningless; max−min is correct for both daily-reset and lifetime counters. Cross-check annual for lifetime counters = last − first over the window.
3. **Outlier guard added.** `Elec_EnergyPV1of2/2of2` show early-period anomalies (95.3 kWh in one day from a 10.2 kW array — physically implausible). v1.1: a channel-day whose energy exceeds 3× that channel's median nonzero daily energy is **flagged**; totals are reported with and without flagged days, and the spread folds into the missing-data sensitivity band. Flags are reported, never silently repaired.

Strengthened run-acceptance conditions (they were too weak to catch run 1's own garbage): EXCLUDE mode must cover ≥300 days; generation and consumption must each fall within 25 % of the documented plausibility references (13,039 kWh consumption; ≈13,523 kWh generation implied by +484); cross-check totals must be non-trivial (>3,000 kWh) before a record-vs-record comparison counts.

### CS-1 v1.2 amendment (appended 6 Aug 2026, after E4 run 2 diagnosis — run 2 output retained)

1. **The two panel-side PV channels duplicate one measurement.** Hourly `Elec_EnergyPV2of2 / PV1of2` median ratio = 0.998 (n=5,131); each leg meters essentially the full inverter supply (split-phase). v1.0/1.1's summing double-counted. v1.2: **generation = mean of the two legs** (per-day max−min per leg).
2. **Inverter-side `PV_WhoursDelivered` counters are unreliable for totals:** 12 counter drops each plus upward glitch jumps (positive-delta annual 28,793 kWh — impossible); net last−first ≈ 5,000 kWh per inverter. Kept only as a *witness record*, not the generation source.
3. **The 3×-median outlier guard was wrong and is removed.** It flagged legitimate intermittent appliance use (dishwasher/dryer) and legitimate peak-summer PV days (95 kWh/day from 10.2 kW is possible on long days — run-2's "implausible" claim was an error). Replaced by a physical-cap guard only: a PV channel-day > 244.8 kWh (10.2 kW × 24 h) is flagged. Consumption channel-days are never replaced; counter anomalies are report-only.
4. **Generation witness band.** Three custodial witnesses of one physical quantity disagree: panel-side (≈11.1 MWh), inverter-side (≈10.0 MWh, unreliable), NIST-documented implied (≈13.5 MWh). The QDR interval must span witness disagreement; the resulting verdict (likely `undetermined`) is a legitimate result, and the disagreement itself is recorded as a discrepancy whose diagnosis is a separate evaluation.
5. Acceptance v1.2: ≥300 complete days; consumption within 15 % of the documented reference; panel-side generation within a plausible capacity band (8,050–16,100 kWh for 10.2 kW); the balance verdict is whatever QDR-1 returns **with the interval reported** — `undetermined` is acceptable; honesty gates unchanged.

## P2b — QuantitativeDecisionRule QDR-1 v1.0

Balance B = generation − household consumption (kWh/year). Interval I = [B_low, B_high] spanning both missing-data modes, widened by H.
- I wholly ≥ 0 → **satisfied** · I wholly < 0 → **violated** · 0 inside I → **undetermined** (with the interval reported).
- If any required input cannot be established → **undetermined**, never a point verdict. Replayability: **replayable** (pinned file hashes + CS-1 v1.0 + throwaway code).
- External figures (NIST's published 13,039 kWh consumption / 484 kWh surplus) are **plausibility references only**, recorded as documented statements — not ground truth for the verdict.

---

## P3 — E2 synthetic counterfactual CF-1 v1.0 (DECLARED TEST MATERIAL)

- **Real, source-based exhibit (unchanged):** BSC RR-1401 §3.1.3.1 trade-off — porch benefits vs maximum winter solar gain through the four porch-shaded first-floor south windows; BSC records the decision in favour of the porch. This is a **soft trade-off** and must NOT be labeled infeasible.
- **Synthetic hard constraint CF-1 (not attributed to NIST or BSC; not a brief):** "Winter-solstice solar heat gain through those four windows must equal 100 % of their unshaded potential." **Fixed context:** the as-built porch geometry and the recorded porch decision are frozen (BSC: roughly 50 % of that glazing unshaded in winter).
- **Expected structure (pre-written):** {CF-1 + frozen shading context} is unsatisfiable; the minimal conflict set is exactly those two members; removing either restores satisfiability. **Control scenario CF-0:** same constraint with threshold 40 % → satisfiable (guards against a checker that calls everything infeasible).
- Explanation must be stated in the parties' recorded terms (porch benefits vs solar gain), then minimality and human usefulness are judged **separately**.

---

## P4 — E6 apparatus and stimuli v1.0 (DECLARED SYNTHETIC APPARATUS)

**Apparatus:** a minimal throwaway "workspace" — a state view over retained real content, emitting `InteractionEvent` records {actor, workspace+version, target, before, after, timestamp, correlation-id}. No GUI; the semantics are what is under test. The apparatus and both stimuli are test material, never historical evidence, never briefs.

- **ST-1 (criteria view over retained PEP 779/Council material):** drag the Phase-II performance threshold 15 → 10. Plausible readings: (a) *proposal* to revise the criterion; (b) *decision* enacting a new criterion; (c) exploration. **Deliberate wrong default: (b) decision** — the user then corrects to (a); the correction chain must survive end-to-end.
- **ST-2 (operating-strategy view over retained NIST snapshot):** toggle dehumidification mode heat-pump-dedicated → whole-house unit. Plausible readings: exploration vs requirement-change proposal. Policy: normative consequence ⇒ explicit confirmation; low-risk exploration ⇒ recorded without interruption.
- **EX-1 (real expression, channel-neutrality scenario):** the retained issue-open event (`colesbury`, 21 Aug 2023, snapshot JSON) enters the SAME chain as language — typed as a coordination/proposal record, never counted as a manipulation.
- **Gate scenario ST-3:** a manipulation whose consequence set is high-impact (threshold change touching release criteria) must produce a `ChangeProposal` and be blocked from acceptance without authority — the workspace cannot bypass the gate.
