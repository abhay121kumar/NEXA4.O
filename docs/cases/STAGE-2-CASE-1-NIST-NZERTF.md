# Stage 2 Case 1 — NIST Net-Zero Energy Residential Test Facility

**Status:** APPROVED — STAGE 2 CLOSED · Decider: Nandha · Approved: 6 August 2026 · Selected: 5 August 2026

**Classification:** **RESEARCH CASE — NOT A PRODUCT OR MARKET DECISION**

## What it is

The NIST Net-Zero Energy Residential Test Facility (NZERTF) is a real, extensively instrumented laboratory building in Gaithersburg, Maryland, constructed as a 250 m² single-family house. Its stated purpose is to evaluate technologies and operating strategies for energy-efficient homes while maintaining healthy and comfortable indoor conditions. NIST ran two year-long test configurations with a simulated family of four and recorded the facility's physical behavior.

For later experiments, the bounded case is: represent the facility's annual net-zero goal and indoor-environment constraints; selected spaces, systems, and responsibilities; predicted/simulated performance; measured performance and known data-quality problems; and the documented revision of the supplemental-dehumidification operating rule between test years. The case does not require modeling the entire house or dataset.

## Real source material available

- A bounded local acquisition package is inventoried in [`evidence/stage-2/SOURCE-MANIFEST.md`](../../evidence/stage-2/SOURCE-MANIFEST.md), with fetch date, byte size, SHA-256, source URL, inspection results, and custody limits. Only artifacts listed as retained in that manifest are treated as local evidence.
- [NIST program objective and facility description](https://www.nist.gov/programs-projects/measuring-performance-net-zero-energy-homes), created 2011 and currently maintained; accessed 5 August 2026.
- [NIST project details](https://www.nist.gov/el/net-zero-energy-residential-test-facility/project-details), updated 23 June 2025; provides three sets of architectural plans, utility/site design, fire/plumbing/electrical/mechanical plans, an indoor-air-quality compliance checklist, and the IAQ design specification.
- [Open NZERTF data portal and data dictionary](https://pages.nist.gov/netzero/data.html), accessed 5 August 2026; provides nearly 400 measured channels across 11 subsystems, minute and hourly data, metadata, known gaps/anomalies, and citations for both test years.
- [Year 2 dataset record](https://data.nist.gov/pdr/lps/3C53B142D0C3268EE0531A570681EA991497), version 1.0, 2016; identifies the measured parameters, operational period, provenance, and public dataset.
- NIST, [NZERTF Changes in Operational Strategy](https://www.nist.gov/el/nzertf-changes-operational-strategy), created 3 December 2014 and updated 27 May 2026; names the planned second-year dehumidification, ventilation, thermostat, and resistance-heating changes. NIST's later [Journal of Research article](https://doi.org/10.6028/jres.122.014), 2017, records the alternative dehumidification approach and other changes as having occurred in Year 2.
- [NIST Technical Note 1869: Research and Development Opportunities for the NZERTF](https://www.nist.gov/publications/research-and-development-opportunities-nist-net-zero-energy-residential-test-facility), 2015; records building characteristics, modeled energy requirements, system configuration, and research opportunities.
- Building Science Corporation, [RR-1401: Design Challenges of the NIST NZERTF](https://buildingscience.com/documents/reports/rr-1401-design-challenges-nist-net-zero-energy-residential-test-facility/view), 18 September 2014; records BSC's work with NIST on the architectural and mechanical design, the requirements and trade-offs, and procurement/communication constraints.
- NIST, [Building Envelope Airtightness](https://www.nist.gov/el/net-zero-energy-residential-test-facility/building-envelope-airtightness), accessed 5 August 2026; records tests performed by BSC, a local contractor, and NIST at different construction stages.
- U.S. Green Building Council, [residential certification process](https://www.usgbc.org/tools/leed-certification/residential), current guidance accessed 5 August 2026; establishes the distinct Green Rater, Energy Rater, and GBCI review roles. A [published NZERTF profile](https://www.hpbmagazine.org/nist-net-zero-house-gaithersburg-md/) reports the facility as LEED Platinum; a project-specific certification record must be obtained before a LEED verdict is used as experiment evidence.

The public corpus is unusually complete for a real building: intended requirements, spatial and system plans, specifications, simulation/model assumptions, operational schedules, sensor observations, configuration history, known failures, and published results. The local package is deliberately bounded and is not a complete offline mirror. Inspection also found that the locally retained NIST-linked IAQ DOCX contains template/editor material: it is real requirements material, but not by itself proof that every clause was issued, installed, accepted, or verified for the final facility.

## Parties and non-identical authority

- **NIST** is the facility owner/sponsor, requirements setter, research operator, measurement custodian, and publisher. It has decision authority over the research facility and assertion authority over its own measurements and analyses; those roles do not make every NIST conclusion automatic ground truth.
- **Building Science Corporation (BSC)** worked with NIST to develop the architectural and mechanical design and performed documented construction-stage airtightness quality-control tests. BSC therefore has scoped design authorship and technical assertion authority, but it is not the facility owner or final research-data custodian.
- **External raters and GBCI within the LEED process** have certification-review authority under criteria distinct from NIST's research goals. The reported Platinum certification is useful as a third authority context only after its project-specific record is sourced.

These roles satisfy Stage 1's requirement that the case contain at least two parties with non-identical authority. Stage 3 must preserve their different authority sources and scopes rather than flattening them into one project owner.

## Why it is a strong stress test

- **Spatial and physical:** rooms, roofs, equipment, ducts, circuits, sensors, and their relationships matter.
- **Normative versus factual:** the annual net-zero and indoor-environment objectives can be compared with measured operation without overwriting either side.
- **Mixed epistemic evidence:** the record must distinguish design intent, assumed occupant schedules, modeled predictions, physical measurements, known sensor/data gaps, and evaluated conclusions.
- **Conflicting constraints:** energy reduction, comfort, ventilation, humidity, equipment behavior, and cost/operability can conflict.
- **Stable identity through change:** the facility remains the same subject while configurations, equipment, measurements, and conclusions change between test years.
- **Capability invocation:** an energy-balance calculation or bounded simulation can consume versioned inputs and return an independently evaluated result.
- **Honest uncertainty:** NIST publishes known outages, missing values, sensor anomalies, and subsystem failures, preventing a falsely clean test.

## Fixed Experiment 2 conflict

Experiment 2 will use one conflict already selected from the record, not a convenient conflict chosen after the representation exists. BSC RR-1401 section 3.1.3.1 records that the deep front porch improved the building's appearance, supplied temperate-weather living space, and added south-facing roof area for photovoltaic panels, but prevented the four first-floor south-facing windows from realizing their maximum winter solar heat gain. BSC records an explicit design trade-off in favor of the porch benefits. The retained dated HTML snapshot and its hash are in the source manifest.

## Experiment 3 dispute boundary

The retained NZERTF material supports intended, assumed, simulated, measured, tested, and **qualified** assertions. No independently attributable contradiction of a particular NZERTF assertion has been verified in this bounded corpus. Qualification is not dispute, so this case will not be represented as supplying the mandatory disputed fixture. Experiment 3's required assertion with simultaneous measured and disputed dimensions is fixed in the CPython case. NZERTF may still test the other simultaneous dimensions, but cannot by itself satisfy Stage 1's dispute criterion.

## Fixed Experiment 5 requirement revision

Experiment 5 will use a named normative operating-rule revision, not an unnamed configuration change:

- **Year 1 rule:** when the dry-bulb temperature requirement was satisfied but the wall humidistat was above its set point, supplemental dehumidification used the air-to-air heat pump's dedicated dehumidification mode.
- **Year 2 revision:** disable that dedicated heat-pump mode; instead, use the whole-house dehumidifier when the heat pump is not running and the humidistat remains unsatisfied.

The experiment must preserve the stable identities of the facility, humidity-control objective, heat pump, whole-house dehumidifier, and relevant sensors; retain the Year 1 rule as history; create a traceable Year 2 requirement revision; and produce a minimal explainable affected set covering control state, HVAC/dehumidifier energy observations, and indoor-humidity observations. The retained evidence package now includes the NIST operating-strategy snapshot, both dataset periods, Year 1 and Year 2 HVAC data, both years' indoor-environment and electrical data, both metadata files, and both anomaly logs. These observations support before/after evaluation but do not replace the requirement-revision test itself. The manifest records an unresolved mismatch between the currently served Year 2 files and NIST's published hash list.

## Fit to the seven Stage 4 experiments

1. Represent the bounded building case using the shared core.
2. Represent and explain the documented front-porch-benefits versus maximum-winter-solar-gain trade-off, including the affected windows, benefits, authority, and source.
3. Store intended, assumed, simulated, measured, tested, and qualified NZERTF assertions without flattening them; do not falsely label qualification as dispute. Use the CPython fixture for the mandatory measured-and-disputed assertion.
4. Compare intended net-zero/indoor conditions with measured reality and create explicit discrepancies.
5. Apply the documented supplemental-dehumidification operating-rule revision while preserving identities, the old requirement record, revision lineage, and a minimal explainable affected set.
6. Replay one **synthetic interaction over a real sourced plan, specification, or measurement record** and lift it into the correct typed assertion rather than assuming it is intent. No raw NZERTF workspace-edit event has been found in the public corpus.
7. Invoke and evaluate one energy-balance or simulation capability.

## Experiment 6 material boundary

The NZERTF corpus supplies real content and real documented design/configuration changes, but it does **not** presently supply a raw CAD or other direct-manipulation event with actor, timestamp, before/after delta, and interpretation. Neither Stage 2 anchor corpus supplies such an event. Experiment 6 must therefore wait for a provisional workspace and use a declared synthetic direct-manipulation stimulus applied to a real sourced artifact. The generated event is test apparatus, not historical evidence, not proof of H7, and not part of the real-source count. If a real direct-manipulation event log is later obtained, it may replace the synthetic stimulus with provenance preserved.

## Selection provenance and domain-drift check

The original proposal did not record physical-case alternatives. The following comparison was performed after owner review on 5 August 2026; it is a provenance correction, not a claim that these alternatives were evaluated before the initial selection.

| Candidate | Evidence strength | Why it was not selected as the Stage 2 anchor |
|---|---|---|
| [FHWA Long-Term Bridge Performance / InfoBridge](https://infobridge.fhwa.dot.gov/) | Real bridge inventories, inspection/performance data, field measurements, and documented collection methods | Strong asset-performance corpus, but a single bridge's originating brief, design decisions, configuration changes, and operational evidence are not bundled as coherently in one public case |
| [NIST AM-Bench](https://www.nist.gov/ambench) | Real controlled manufacturing measurements, challenge problems, models, multi-organization participation, and public datasets | Excellent for model-versus-measurement evaluation, but deliberately narrow benchmark specimens provide less continuing operational history and human authority/change context |
| [NASA Mars 2020 / Planetary Data System](https://pds.nasa.gov/datastandards/dictionaries/index-missions.shtml) | Real mission, physical system, public science products, formal data dictionaries, and extensive evaluation records | Richer but far larger and more distributed; bounding a small case without requiring specialist mission knowledge or losing decision context is harder |

**Selection conclusion:** NZERTF is retained because, among these reviewed public candidates, it offers the most compact combined corpus of intended requirements, spatial/MEP plans, simulation assumptions, instrumented observations, known data defects, configuration change, and multiple authority contexts. Its residential form is a known domain-gravity risk, not a product-domain signal. The non-spatial CPython case, the core-admission rule, and the prohibition on selecting a product domain before Stage 6 remain mandatory counterweights.

## Relation to Charter S1 breadth

This case and the CPython case are two deep anchor corpora. They do not replace Charter S1's approximately 20-real-brief sample. As recorded in the roadmap mapping clarification, those real briefs must be sourced and enumerated across both domain families before Stage 4 experiments 1 and 2 run; synthetic interactions do not count.

## Scope controls

- Use a deliberately small slice of spaces, systems, requirements, and data channels.
- Treat NIST's published records as evidence, not as automatically correct ground truth.
- Do not turn building-specific terms into universal core concepts without the cross-domain test.
- Do not interpret selection of this case as selecting buildings, housing, energy, BIM, or digital twins as the first product domain.
