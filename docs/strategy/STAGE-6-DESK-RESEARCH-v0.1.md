# Stage 6 desk research v0.1 - candidate proof screen

**Status:** preliminary evidence screen, 9 August 2026. No proof domain or workflow
is selected. Documentary evidence is not proof of universal usability.

## Question

Which public candidate family can first demonstrate replacement of a fragmented,
tool-centred process by the approved generic core without turning that core into a
domain-specific product?

## Evidence reviewed

| Candidate family | What public sources establish | What remains unknown |
|---|---|---|
| controlled engineering change and release | NIST describes an engineering change proposal moving through an engineering change board and then affecting technical data, manufacturing planning, quality, suppliers, tools, and work orders. FAA policy defines identification, change management, status accounting, verification/audit, and data management across a lifecycle. | whether a public corpus can demonstrate the full intent-to-outcome replacement rather than only a change-control form |
| software/runtime change governance | DORA defines measurable delivery stability and velocity outcomes; UK government guidance requires versioned, reviewed, tested configuration with a known current state. | whether an additional environment is needed rather than existing tools, and whether a software proof would distort cross-domain generality |
| regulated quality/configuration change review | FDA material requires design and production/process changes to be documented before implementation and treats modifications as design changes. | whether a public proof can avoid implying certification, legal compliance, or proprietary-data access |

## Provisional reading

| Family | Core fit | Measurable proof direction | Current disposition |
|---|---|---|---|
| controlled engineering change and release | strong: provenance, authority, revisions, impact, and independent review all matter | show an ordinary-language engineering outcome becoming an accountable result without CAD/PLM command knowledge | retain for proof design |
| software/runtime change governance | useful non-physical control | measurable, but must not become generic issue tracking | retain as control candidate |
| regulated quality/configuration change review | strong authority/evidence control | show boundaries and refusals without certification claims | retain as a non-certification control |

No candidate is selected. The full CATIA/PLM engineering ecosystem is now the current
research priority because it exercises knowledge rules, assemblies, configuration,
authority, analysis and downstream impact together.  Revit and generative design are
comparison cases, not substitutes for that ecosystem. See
`STAGE-6-CATIA-ECOSYSTEM-RESEARCH-v0.1.md`. This is a proof-design priority, not a
limitation of the intended generic product.

## Sources

- [NIST Advanced Manufacturing Series 100-22](https://nvlpubs.nist.gov/nistpubs/ams/NIST.AMS.100-22.pdf)
- [FAA Order 1800.66A](https://www.faa.gov/regulations_policies/orders_notices/index.cfm/go/document.information/documentID/1034069)
- [FAA COTS hardware guidance](https://www.faa.gov/sites/faa.gov/files/aircraft/air_cert/design_approvals/air_software/01-41_COTS.pdf)
- [DORA four-key metrics](https://cloud.google.com/blog/products/devops-sre/using-the-four-keys-to-measure-your-devops-performance)
- [HMRC configuration-management standard](https://engineering.hmrc.gov.uk/standards/configuration/)
- [FDA QMSR final-rule announcement](https://www.fda.gov/media/99812/download?attachment=)
- [FDA device-modification guidance](https://www.fda.gov/medical-devices/premarket-notification-510k/new-510k-required-modification-device)

## Evidence required before selection

For every retained candidate, obtain at least one real, bounded public workflow
artifact. The selection memo must state:

- the proof roles while preserving the universal intent-author model;
- the triggering intent, constraints, evidence, authority, and downstream impact;
- the truth set, failure classes, and falsifiable replacement metric;
- why existing toolchains force tool-operation knowledge into the work; and
- why the proposed proof does not force domain vocabulary into the generic core.

Until that evidence exists, the honest Stage 6 result is **shortlist only**.
