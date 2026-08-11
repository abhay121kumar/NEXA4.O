# Stage 6 single-public-project search v0.2

**Status:** SINGLE-PROGRAM CENTRAL-LAYER EVIDENCE PASS, NOT A STAGE 6 SELECTION · 10 August 2026

This is the successor to `STAGE-6-SINGLE-PUBLIC-PROJECT-SEARCH-v0.1.md`.  It preserves
v0.1's failed-transfer and gap history, but corrects its conclusion after an indirect
source recovery and complete, hash-verified acquisition of the native design package.

## Result

**Advanced LIGO Sample Clock Time Distribution / Timing System** is one public,
real, mission-critical engineering programme with a connected evidence path across
the central lifecycle layers NEXA must hold together.  This is not a CATIA project:
the native engineering source is Altium.  That is a strength for the research
question, because it tests the lifecycle relationship above any one CAD, PLM, BIM,
simulation, or generative-design ecosystem.

It is a **proof candidate**, not an endorsement of Altium or LIGO as NEXA's product
domain, and not evidence that NEXA is usable, safe, scalable, or ready for Stage 7.

## Same-program evidence path

| Lifecycle layer | Public controlled record | Bounded finding |
|---|---|---|
| Purpose / requirement | `T070218-00` | Timing synchronization is required to be better than one microsecond. |
| Design | `T070173-06`, *Timing System: Final Design* | The distribution architecture and diagnostic design are recorded. |
| Native, editable engineering source | `D070011-B.zip` | Retained validated Altium project: schematic/PCB material, BOM/assembly outputs and native analysis notebooks. |
| Design analysis | `doc/PLL.nb` and `doc/ImpedanceRouting.nb` inside `D070011-B.zip` | Actual Mathematica notebook sources contain parameterised calculations and plots; this is more than a prose claim that analysis occurred. |
| Manufacturing / integration preparation | `E090002-00-D` and the FDR checklist | The integration plan names the package; the completed FDR checks drawing, parts, acquisition and installation plans. |
| Authority / release boundary | `T0900032-v1` | A named review committee completed the FDR and determined fabrication readiness. |
| Configuration, state and time | `E0900036-001` | The diagnostics record identifies Master/FanOut units by indexed module/configuration identity with module name, GPS time and status. |
| Change and impact | `E1600261-v1` | A 0.5 Hz LED diagnostic FPGA change records its reason, reboot impact, system, and six impacted release documents. |
| Verification method and result | `T080083-02`, `T0900050-001` | A test procedure and a separate result record specify test apparatus, 250 kHz sampling, filter/fitting method, measurements and simulated analysis-code validation. |
| Later operation | `T1700438-v1` | A later real timing witness records deployed-system timing observation around GW170817. |

The resulting relationship is:

```text
required timing accuracy
  -> final design / native board and analysis source / manufacturing definition
  -> named review authority: fabrication ready
  -> test procedure and measured result
  -> operating configuration, time and state
  -> later observed timing witness
  -> later proposed change with named affected release records
```

This is precisely the relationship NEXA must make intelligible and accountable:
what was wanted, what was possible and built, why a change arose, what it affected,
what evidence supports it, what authority could decide, and what later operation
observed.  It must never be reduced to replaying a tool command sequence.

## What indirect search changed

Searching references inside the controlled programme, rather than searching only
vendor ecosystems, recovered three important links:

1. `T0900050` itself records the real test apparatus, sampling interval, filtering,
   fitting and a statement that its analysis code was simulation-validated.
2. `D070011-B.zip`, referenced by the integration material, was fully retrieved and
   archive-validated.  It contains two native Mathematica analysis notebooks as well
   as the Altium source, so design-analysis source is now locally retained.
3. `E0900036` records a configuration identity/time/state structure, making
   "what exists, where in the system, and when/state" a concrete evidence layer,
   rather than a theoretical addition.

An earlier-LIGO calibration document (`P080072-00`) remains supporting method
evidence only.  It is not silently substituted for Advanced-LIGO data.

## Boundaries that still matter

This is a central-layer evidence pass, not a claim that every historical artefact is
public or that the programme is fully reproducible.

- `T0900050` describes its raw measurement and analysis method, but its raw arrays
  and runnable analysis code/model have not been located.
- `E1600261-v1` records a proposed change and its impact.  Its public record does
  not expose the actual disposition/signature that proves this exact ECR entered a
  particular later FPGA release.
- The public sources establish indexed operational configuration identity and test
  form fields, not a complete public as-built traveller, supplier order, or physical
  serial-to-manufacturing history for one selected unit.
- No person has used NEXA; H7 remains unproven.  There is no claim here about user
  intuition, learning, trust, scale, concurrency, product safety, certification,
  exchange fidelity, or replacement of the engineering ecosystem.

## What this permits next

The corpus is now strong enough to design a **bounded Stage 6 proof case** without
inventing a corporate tool ecosystem: choose one outcome/change path within this
programme, pre-register what NEXA must preserve and what would falsify it, then test
the architecture against independently sourced controlled records.  It does not
select a product domain, write a BRD, select technology, or start Stage 7.

## Local custody

The retained files, hashes, source URLs and failed-transfer correction are in
`evidence/stage-6/ligo-advanced-timing/SOURCE-MANIFEST.md`.  The native source package
is `native-altium-design-D070011-B.zip`, SHA-256
`3CD8C1DBC3C31C162E3EBC4750A5A6556C8EFC7ABBFD67A6543E5DFA5AD70E0B`.

## Primary sources, accessed 10 August 2026

- [Timing requirement T070218-00](https://dcc.ligo.org/public/0027/T070218/000/T070218-00.pdf)
- [Final Design T070173-06](https://dcc.ligo.org/public/0095/T070173/001/T070173-06.pdf)
- [Native Altium package D070011-B](https://dcc.ligo.org/public/0021/D070011/000/D070011-B.zip)
- [Final Design Review T0900032](https://dcc.ligo.org/LIGO-T0900032/public)
- [Timing diagnostics definition E0900036](https://dcc.ligo.org/public/0000/E0900036/001/Diagnostic_Information_Transfer_Definition_001_LIGO-E0900036.pdf)
- [Engineering Change Request E1600261](https://dcc.ligo.org/LIGO-E1600261/public)
- [Timing-system test results T0900050](https://dcc.ligo.org/LIGO-T0900050/public)
- [GW170817 timing witness T1700438](https://dcc.ligo.org/LIGO-T1700438/public)
