# Stage 2 supplemental sample - aircraft-engine safety and effectivity

**Status:** SUPPLEMENTAL STRESS MATERIAL - 8 August 2026  
**Boundary:** not a third anchor case; does not reopen Stage 2 closure; does not replace the house or CPython cases; does not select a product domain.

## Why this sample was added

The two approved anchors exercised requirements, evidence, conflict, revision and authority, but did not strongly exercise safety-critical applicability, accumulated-use thresholds, compliance credit, configuration effectivity, bounded assurance or dimensioned physics. This sample is added to expose those gaps while preserving the existing design.

## Fixed source corpus

The complete retained inventory and hashes are in the [aircraft source manifest](../../evidence/stage-4/aircraft-engine-stress/SOURCE-MANIFEST.md). The bounded corpus is:

- the FAA CFM56-7B fan-blade directive and supersession chain, especially AD 2018-09-10, AD 2018-10-11, emergency AD 2018-09-51, AD 2018-18-01 and AD 2018-26-01;
- [FAA AD 2018-10-11](https://www.federalregister.gov/documents/2018/05/17/2018-10657/airworthiness-directives-cfm-international-sa-turbofan-engines) for applicability, calendar/flight-cycle triggers, before-further-flight replacement, installation prohibition, previous-action credit and alternate methods;
- [14 CFR 33.70](https://www.ecfr.gov/current/title-14/chapter-I/subchapter-C/part-33/section-33.70), [33.75](https://www.ecfr.gov/current/title-14/chapter-I/subchapter-C/part-33/section-33.75) and [33.94](https://www.ecfr.gov/current/title-14/chapter-I/subchapter-C/part-33/section-33.94) for life limits, safety analysis and blade-containment test conditions;
- the [NTSB Southwest flight 1380 investigation](https://www.ntsb.gov/investigations/Pages/DCA18MA142.aspx) and its recommendation-process statement;
- NASA's general thrust equation, used only with declared synthetic values to test calculation semantics;
- public scope and revision pages for NASA systems engineering, FAA guidance, SAE ARP4754B and SAE ARP4761A.

The source record establishes what issuers said. It does not establish compliance by a particular operator, certify a design, or authorize operation.

## Fixed cross-stage subjects

1. **Applicability and deadline:** whether a source rule applies to a defined model/configuration/party, and whether both the relevant calendar and accumulated-cycle thresholds have crossed under the source's "whichever occurs later" wording.
2. **Credit across revision:** whether a specifically qualifying inspection performed under AD 2018-09-10 may be credited under AD 2018-10-11 without pretending the old and new rules or verdicts are identical.
3. **Normative force:** issued directive, withdrawn proposal and NTSB recommendation retain different lifecycle, authority and coercive effect.
4. **Configuration and consequence:** the real NTSB causal chain is a bounded dependency fixture; an additional million-record graph is declared synthetic and tests only traversal correctness and observability.
5. **Calculation custody:** the NASA general thrust equation supplies the equation form; all numerical inputs are synthetic and make no statement about a CFM56-7B.

## Mapping into the seven existing experiments

| Experiment | Supplemental aircraft scenario |
|---|---|
| E1 | Represent directive, proposal, recommendation, evidence, authority, configuration and applicability through the common envelope plus general linked records. No engine noun may enter the core schema. |
| E2 | Combine the real "replace before further flight" requirement with a declared synthetic demand to operate before replacement. The pair must be infeasible until replacement; a post-replacement control must remain feasible. |
| E3 | Preserve proposal/withdrawn, issued/binding and recommendation/non-coercive distinctions without one flat status field. This sample does not replace the real measured-and-disputed CPython fixture. |
| E4 | Evaluate the real later-of deadline rule against declared synthetic maintenance states, including unknown cycles. Preserve source rule, state, method and verdict. |
| E5 | Preserve directive revisions and previous-action credit; traverse the bounded NTSB causal graph; run a separate synthetic million-record exactness test without calling it a million-part physical system. |
| E6 | Apply a declared synthetic manipulation of the inspection interval. It must create a proposal and cannot become an issued rule without qualified authority. H7 remains unproven. |
| E7 | Execute and independently evaluate the NASA general thrust equation using dimensioned synthetic inputs, uncertainty, a missing-pressure-term negative control and a wrong-dimension negative control. No airworthiness conclusion is permitted. |

## Fixed limits

- One engine family, one directive chain and one accident causal chain; no complete aircraft or certification model.
- The FAA estimated 3,716 affected engines in AD 2018-10-11. "Millions" applies only to the declared synthetic graph-record count, not to the real fleet or number of physical parts.
- No real direct-manipulation history is supplied; E6 remains scripted apparatus.
- No actual engine performance data are supplied. The E7 numeric fixture is synthetic.
- No passage from a controlled SAE standard is claimed; only public official scope and revision metadata are used.
