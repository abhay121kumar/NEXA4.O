# Stage 6 single-public-project search v0.1

**Status:** ACTIVE LEAD, NOT SELECTED, 10 August 2026. This is the requested Option 2 search: one real public project, not a composed example built from unrelated programmes. It does not approve a product domain, BRD, technology, Stage 7, or a claim that NEXA has replaced an engineering ecosystem.

## The strongest lead found

**Advanced LIGO Sample Clock Time Distribution / Timing System** is one real, mission-critical hardware programme whose public LIGO Document Control Center (DCC) record connects a requirement, system design, native electronic design, manufacturing preparation, review/release, change, test, and later operation.

This is not a CATIA project: its native electronics design is Altium. It is relevant because it exposes the whole engineering-life-cycle shape that a CATIA/PLM programme normally hides behind separate tools. It therefore tests NEXA's universal core without pretending CATIA is the product boundary.

## Evidence map

| Layer | Same-program public record | What it establishes | Evidence state |
|---|---|---|---|
| Purpose / requirement | `T070218-00`, *Timing Synchronization for Advanced LIGO Timing System* | The timing system demands synchronization better than one microsecond. | Direct |
| System design | `T070173-06`, *Timing System: Final Design* | A documented distribution design with primary and diagnostic systems. | Direct |
| Native design / configuration | `D070011-B.zip`, named by the integration plan as detailed Altium schematic, PCB design and manufacturing package; `E0900036` diagnostic-data definition | A native versioned design package and an operating configuration record that identifies Master/FanOut modules, serial index, module name, GPS time and status. | Public source; native-package local custody incomplete |
| Parts, assembly, acquisition | `E090002` integration plan and `E080543` assembly instructions | Mechanical parts lists, order/manufacturing package, FPGA code and deployment-ready assembly instructions. | Direct |
| Analysis / engineering test evidence | `T0900032` Final Design Review (FDR) checklist and `T0900050` test-results record | The review checked design analysis and engineering test data. The result record specifies inputs, equipment, sampling, filter and fitting method, and says the analysis code was validated through simulations. | Method and simulation validation direct; raw code/data files not found |
| Actual decision / release boundary | `T0900032-v1`, completed 19 February 2009 | A named review committee accepted results and determined fabrication readiness. | Direct |
| Change request / impact | `E1600261-v1`, *ECR Timing System: 0.5 Hz LED Fix* | A proposed FPGA change states reason, schedule impact, subsystem and six impacted release documents. | Direct |
| Versioned executable release | `E1200032-v5`, *Timing Master Fanout Software Release* | A public FPGA release records release 5, subversion revision 503 and tool versions. | Direct |
| Verification | `T080083` test procedure and `T0900050` test-results document | A fillable chassis-test procedure plus a separate result record. | Direct |
| Field observation | `T1700438-v1`, timing witnesses for GW170817 | An actual later operational timing check on the deployed system. | Direct |

The FDR matters especially. Its checklist names the same programme's block and functional diagrams, drawing package, final parts lists, design analysis and test data, acquisition plans, installation plans, and final hardware/software test plans. It records a completed review and readiness for fabrication. This is stronger evidence than a vendor case study saying that several products can integrate.

## Visible path

```text
timing accuracy requirement
  -> final design / native board package / parts and assembly
  -> review committee: fabrication ready
  -> test procedure and results
  -> deployed timing witnesses
  -> later ECR: observed 0.5 Hz spectrum problem
  -> proposed FPGA change with affected release records
  -> versioned FPGA software release
```

This is the type of relationship NEXA must preserve: purpose, what was believed and built, why a change was proposed, what it affected, what was tested, who could decide, and what operation later observed. It is not an instruction to reproduce an Altium, CATIA, PLM or test-tool command sequence.

## Gaps that prevent a premature Option 2 pass

The project is a high-value candidate, not yet a reproducible all-layer corpus.

1. **Custody:** the requirement, final design, FDR, ECR, test procedure, test results and operational witness are now retained locally with hashes. The native `D070011-B.zip` design/manufacturing package did not complete transfer and is explicitly excluded. Complete local custody of that package and the integration/assembly sources remains required before use as Stage 6 fixture material.
2. **Analysis custody:** the test-results record now establishes the actual measurement apparatus, sampled signals, 250 kHz acquisition, filtering and fitting method, and that its analysis code was simulation-validated. What remains absent is the raw data array and runnable code/model. A written method is not the same thing as a reproducible analysis artefact.
3. **Specific later change disposition:** `E1600261-v1` specifies Systems Engineering disposition and Project Management concurrence. Its public page does not expose the actual disposition/signature that links that ECR to a particular later release. The 2009 FDR is a real authority decision; that later ECR-to-release path remains unproven.
4. **Procurement / physical identity:** `E0900036` now demonstrates operating configuration identity (module serial index, name, time and status), and the test form provides fields for board serial and test signature. Neither is a filled, public manufacturing traveller. A public supplier response, physical board serial mapped to that configuration, and complete as-built configuration for one chosen unit remain unlocated.

**Current result:** Option 2 has produced a credible single real programme. It has not yet produced a full, locally reproducible all-layer fixture. Next work is limited to the four named gaps; unavailable evidence will be recorded as unavailable, not filled from another project.

## Indirect recovery finding

Following the citations inside the programme rather than searching vendor case studies found
`P080072-00`, a public timing-calibration paper cited by `T0900050`. It supplies equations
and a separately described measurement method. It is **supporting method evidence**, not a
substitute for the missing Advanced-LIGO raw code or data: it reports a measurement on the
earlier LIGO interferometer configuration. This distinction is deliberately preserved.

## Sources, accessed 10 August 2026

- [Timing System Document Map](https://dcc.ligo.org/LIGO-E090003/public)
- [Timing requirement paper](https://dcc.ligo.org/public/0027/T070218/000/T070218-00.pdf)
- [Timing System Final Design](https://dcc.ligo.org/public/0095/T070173/001/T070173-06.pdf)
- [Master/FanOut integration plan](https://dcc.ligo.org/LIGO-E090002/public)
- [Master/FanOut assembly instructions](https://dcc.ligo.org/LIGO-E080543/public)
- [Final Design Review](https://dcc.ligo.org/LIGO-T0900032/public)
- [Engineering Change Request E1600261](https://dcc.ligo.org/LIGO-E1600261/public)
- [Timing Master Fanout Software Release](https://dcc.ligo.org/LIGO-E1200032/public)
- [Master/FanOut test procedure](https://dcc.ligo.org/LIGO-T080083-v2/public)
- [Optical Timing Distribution test results](https://dcc.ligo.org/LIGO-T0900050/public)
- [Timing witness for GW170817](https://dcc.ligo.org/LIGO-T1700438/public)
- [LIGO controlled-document/release policy](https://dcc.ligo.org/public/0002/E010613/000/E010613-01.pdf)
- [Indirect supporting timing-calibration method, P080072](https://dcc.ligo.org/LIGO-P080072/public)
