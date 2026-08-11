# P2 corrective calculation specification — CS-1 v2.0

**Status:** FROZEN FOR CORRECTIVE E4 RUN 4 AND E7 RUN 2 · 6 August 2026

**Why v2 exists.** Exploratory review of E4 runs 1–3 found that CS-1 v1.x:

- selected every `Elec_Energy*` name and therefore included nine thermal-emulator
  channels that metadata does not classify as electrical consumption;
- used `max−min` on counters documented as cumulative from midnight, discarding
  the first recorded interval of each day;
- inferred from a near-one leg ratio that two PV electrical legs were duplicate
  measurements, contrary to metadata stating that the other leg is needed for
  the total; and
- lacked the appliance and water-heating totals needed to calculate whole-house
  consumption from the bounded Stage 2 slice.

Those defects invalidate the v1.2 balance and its claimed generation discrepancy.
This corrective specification was frozen only after that exploratory diagnosis;
it is not presented as an untouched blind preregistration.

## Inputs

1. `evidence/stage-4/nzertf/all-subsystems-hour-year1-nist.csv` — 36,858,939
   bytes, SHA-256 `101a6ea26862254a30f2643d177fe2b346990f0f9d2514a7be0be30e19841b68`.
2. `evidence/stage-2/nzertf/metadata-year1-nist.csv` — SHA-256
   `03cf13236bdfcc9b2fd1c03d23b6a51d5c1e0bb22bc08271f6e711e565923b04`.
3. `evidence/stage-4/pmc6506832-detailed-energy-model-nzertf-snapshot-2026-08-06.html`
   — SHA-256 `51ad30f31b7510b7435feaed71da1c8dca9d668ec3104ef17d34a4a3dd1dcb7f`.

The year window is the 8,760 hourly rows whose local date is 1 July 2013 through
30 June 2014. Source timestamps and UTC offsets remain intact.

## Aggregation topology

All selected inputs are average-power channels. Each valid hourly value contributes
Wh for that recorded hour. This avoids mixing daily-reset and lifetime counters.
No selected aggregate is summed with its underlying member channels.

| Component | Selected channels |
|---|---|
| Lighting | `Load_1stFloorLightsPowerUsage`, `Load_2ndFloorLightsPowerUsage` |
| Plug loads | non-instrumentation `Elec_PowerPlugs*` room/receptacle channels, excluding `Elec_PowerPlugsBaseAHeliodyneHXs`, plus `Elec_PowerSpare1`, `Elec_PowerSpare2`, `Elec_PowerSumpPump` |
| Appliances | `Load_ClothesWasherPowerWithStandby`, `Load_DryerPowerTotal`, `Elec_PowerDishwasher`, `Elec_PowerGarbageDisposal`, `Load_MicrowavePowerWithStandby`, `Load_OvenPowerTotal`, `Load_RefrigeratorPowerWithStandby` |
| Air-to-air heat pump | `HVAC_HeatPumpIndoorUnitPower`, `HVAC_HeatPumpOutdoorUnitPower` |
| HRV | `Elec_PowerHRV` |
| Domestic/solar water heating electricity | `DHW_HeatPumpWaterHeaterPowerTotal`, `Elec_PowerPlugsBaseAHeliodyneHXs` |
| Roof-PV generation | **sum** `Elec_PowerPV1of2` + `Elec_PowerPV2of2` |

The PV leg descriptions are a mandatory semantic guard: both must state that the
other leg is needed for total supply. A ratio test cannot override that source meaning.

## Missing samples and uncertainty

- **Observed mode:** sum every populated hourly sample; missing remains missing.
- **Imputed mode:** replace a missing channel-hour with that channel's mean for the
  same calendar month and local clock hour; fall back to the calendar-month mean.
- The output retains both modes. No input is silently replaced.
- NIST's retained detailed-model table reports expanded measurement uncertainty
  (`k=2`, 95% interval) of 1.9% for consumption and 1.0% for PV. The decision
  interval spans all observed/imputed generation-minus-consumption combinations,
  widened by the quadrature of those two expanded bounds.

## QDR-1 v2.0

For balance `B = generation − consumption`:

- interval wholly at or above zero → `satisfied`;
- interval wholly below zero → `violated`;
- interval overlapping zero → `undetermined`;
- missing required input, failed hash, ambiguous overlap, or failed channel-semantics
  guard → `undetermined` with the failure recorded.

## Pre-run acceptance and failure conditions

The corrective run passes only if:

1. both input hashes and row count match;
2. both PV legs are summed and every selected channel is unique within the declared
   aggregation topology;
3. each imputed consumption component is within 5% of the corresponding NIST
   component statement used as a plausibility witness;
4. total imputed consumption and observed PV are each within 5% of NIST's documented
   annual statements, without treating them as ground truth;
5. the quantitative verdict follows QDR-1 v2.0 and retains its interval; and
6. comparison, authority, and preservation controls are implemented records/tests,
   not unconditional `PASS` assignments.

Failure is the honest result if any condition fails. Passing validates this corrected
scenario only; it is not a new independent discovery because the published component
table informed the corrective topology.
