# Stage 6 - CATIA ecosystem research v0.2

> **Vision correction — 16 August 2026:** this preserved research record studies an
> external engineering-centric dependency. The named systems are not downstream NEXA
> capabilities, adapters or required execution paths. Their retained artifacts may be
> bounded evidence about historical reality only.

**Status:** ACTIVE PRIMARY RESEARCH · NOT A DOMAIN SELECTION, BRD, OR STAGE 7 START · 10 August 2026

This successor keeps `v0.1` as the initial composed-corpus record.  It resumes the
research priority explicitly set by Nandha: understand the CATIA-class ecosystem
deeply enough to test whether NEXA can replace its *process architecture*, without
turning NEXA into a CATIA, ENOVIA, SIMULIA, or DELMIA wrapper.

## The question being researched

The question is not, "Can NEXA produce a 3D model faster?"

It is:

> Can a person express partial purpose, examples, situations and reactions; have NEXA
> progressively make the unresolved choices visible; reconcile that evolving model
> against reality; and carry the accountable result through design, analysis,
> manufacturing, change and release without making the person operate a fragmented
> CATIA-class toolchain?

CATIA is therefore the primary **reference ecosystem**, not NEXA's product centre.
The LIGO electronics material is retained as a secondary generic-core case only; see
`STAGE-6-DEFERRED-LIGO-HEPI-PROOF-CASE.md`.

## What the ecosystem actually contains

Current Dassault material describes a connected but specialised set of responsibility
areas.  These are vendor-declared capabilities, not proof that a particular industrial
programme has used every one correctly.

| Ecosystem responsibility | Public evidence | Why it matters to the NEXA question |
|---|---|---|
| Mission, stakeholder needs, systems architecture, verification | CATIA Systems Engineering | A finished geometry is downstream of purpose, requirements, cross-disciplinary analysis and verification. |
| Parametric knowledge, rules, checks and reusable know-how | CATIA Knowledgeware | A model must preserve rules and their evidence, not only resulting surfaces. |
| Part/assembly structure, constraints, collision and associativity | CATIA Assembly Design | A one-part change can propagate through an assembly and must expose affected relationships. |
| Product data, configuration, versions and governed change | ENOVIA Engineering Data Management and Engineering Change Management | A request, an analysis, an approval, implementation and release are distinct records with different authority. |
| Simulation and validation | CATIA Systems Engineering and the 3DEXPERIENCE platform material | A simulation is a bounded capability result with assumptions, applicability and independent evaluation; it is not authority to make reality. |
| Manufacturing planning and factory execution | DELMIA | The candidate design must remain linked to production consequences; CAD completion is not outcome completion. |
| External systems, suppliers, service and later operation | ENOVIA's stated open integrations and lifecycle scope | NEXA must model evidence and obligations beyond one vendor data store, even where a public full programme is unavailable. |

The important result is not that Dassault already has an ecosystem.  It is that the
ecosystem divides one engineering outcome into tool-owned fragments.  NEXA's proposed
replacement layer is above those fragments:

```text
partial human purpose and reactions
             <-> evolving, explicitly uncertain intent
                              |
purpose / constraints / evidence / authority / history / physical consequences
                              |
           candidates, warnings, decisions, release and later observation
                              |
historical records / observed reality / people / organisations
          (bounded evidence and real-world actors, not a tool layer beneath NEXA)
```

Incumbent artifacts may remain useful as evidence during transition. The originating
tools are not admitted as NEXA architecture and do not mediate purpose to reality.

## Critical distinctions the research must preserve

1. **A generator is not a decision-maker.** CATIA/generative tools may produce or
   modify candidates.  They cannot turn one candidate into approved reality.
2. **A PLM workflow is not a complete understanding of purpose.** A formal change
   request is often downstream of a person discovering what matters through examples,
   trade-offs and consequences.
3. **A simulation is not the physical world.** Its inputs, assumptions, scope,
   uncertainty and evaluator must remain visible.
4. **An assembly graph is not world-complete.** It can report impacts complete over
   recorded relationships at a stated version, never every physical or commercial
   consequence.
5. **A release is not proof of safety or success.** Authority, evidence adequacy and
   verification must remain separately queryable.
6. **Simple interaction is not hidden complexity.** NEXA should default to a
   human-level answer, then allow a drill-down from answer to reason, evidence,
   calculation, source and underlying model.

## Current evidence boundary

The research has established the CATIA-class problem surface.  It has **not** found a
single public, reproducible CATIA/ENOVIA/SIMULIA/DELMIA programme containing native
assembly semantics, requirements, real change approvals, simulation data, supplier or
manufacturing impacts, and later operational evidence for one product.

That absence is neither a defect in NEXA nor proof that no such programme exists.
It reflects a real research constraint: the high-value records that join geometry,
configuration, authority and production are usually proprietary.  Marketing pages,
customer stories and isolated public CAD files cannot be silently promoted into an
auditable full-programme history.

## Active research route

Research now proceeds in two deliberately separate tracks:

1. **Ecosystem map:** retain and verify current official documentation for CATIA,
   ENOVIA, SIMULIA and DELMIA, plus independent standards/public archives.  Record
   what each source actually establishes and label vendor claims as vendor claims.
2. **Public mechanical evidence search:** look through indirect public routes—public
   research programmes, government or university projects, standards/archival
   repositories, released engineering packages and open manufacturing records—for a
   CATIA-class mechanical assembly/change chain.  A result may use neutral exchange
   formats, but must not be misrepresented as native CATIA evidence.

The search stops for a candidate when it lacks a clear source/custody boundary or
requires guessing proprietary approvals.  A composed proof case remains legitimate
only when its separate origins are explicit.

## Indirect public evidence: CERN and ESA

The first indirect route is stronger than a product brochure because it documents
actual public engineering-support practice around CATIA-class work.

### CERN: a real CATIA/PLM mechanical environment

CERN's Engineering Information Management group states that it supports CATIA,
SmarTeam/Aras PLM, engineering-data management and enterprise asset management across
its technical installations.  Its stated goal is lifecycle traceability and change
management, while it also develops tailored interfaces for work permitting and other
processes.  This confirms that even an organisation using CATIA requires a larger
network of systems and local bridges.

The CERN CAD/PLM documentation exposes concrete relationships that matter to NEXA:

- Changing a CAD document's authoring tool can create a minor or major document
  version according to lifecycle state and can also trigger a part version.
- A CATIA `.CATPart`, `.CATProduct`, or `.CATDrawing` has distinct classification;
  an incompatible native predecessor is discarded and requires a new native upload.
- The PLM engineering BOM is derived from positions and quantities in the CATIA
  assembly tree, subject to representation-type rules and manual override/sync paths.
- CATIA assembly work can have partial loading, cached geometry that is not in PDM,
  alternative states, constraints and updates to linked components.

This is direct evidence that "change one bolt" is not a graphics event.  It changes a
versioned, partially loaded configuration network, possibly a related part version,
an EBOM, and further records.  It also shows a limit: even tightly integrated tools
need users to know which state, representation, connector and synchronisation path
they are operating.  NEXA must make those consequences intelligible without hiding
their provenance or authority boundaries.

### ESA: mapping, not meaning

ESA's public CATIA v5 adapter documentation describes an adapter between a systems
model and a live CATIA product tree.  It can map geometry, element usages and
definitions in either direction, preview impact, select what transfers and retain a
mapping configuration.  This confirms the importance of an adapter boundary.  It
does **not** show that the mapping determines human purpose, evidence adequacy,
authority, safety or release.  A transfer remains an operation needing accountable
interpretation.

### Independent control principle

NASA's configuration-management guidance supplies an independent, non-vendor control
principle: change control separates proposal, justification, evaluation, approved
incorporation and verification; it requires unique identity and current/historical
status.  It also distinguishes a documented waiver from a baseline change.  This
supports NEXA's separation of assertion types and authority without importing CATIA
or NASA terms into the generic core.

## Direct precedent: CERN's CATIA/PLM integration did not remove the ecosystem problem

A CERN engineering paper from 2008 is especially important because it is neither a
Dassault marketing claim nor a hypothetical tool comparison.  It describes integration
of CATIA/SmarTeam into CERN's engineering/equipment data-management environment for
accelerator installations and technical infrastructure.

The paper reports a real lifecycle network: project/assembly/work-breakdown
structures; BOMs; workflow tasks; supplier-entered manufacturing and test information;
non-conformity reports; installation/commissioning follow-up; asset tracking;
documentation; and approval/distribution processes.  It also records the design
offices' own failure modes: too many tools causing confusion, ECRs and approvals not
sufficiently visible to designers, loss of control after drawing approval and
manufacturing start, large approval distributions, and a need to join specifications
to asset tracking.

The response was valuable but still tool-centred:

```text
CATIA/SmarTeam design data
       -> export drawing, structure and neutral 3D view
       -> corporate EDMS approval
       -> versioned design changes back in CATIA/SmarTeam
       -> manufacturing/test folders and asset tracking
```

This proves several things relevant to NEXA:

1. The fragmentation is not imagined.  A serious public engineering organisation
   had to construct bridges among CAD, PDM/PLM, approval, manufacturing/test and
   physical-asset systems.
2. A CAD product tree and BOM are necessary but insufficient.  CERN explicitly
   allowed a CAD structure and an item/BOM structure to differ, then required
   synchronisation and conflict resolution.
3. Tool integration does not automatically make purpose, authority and consequence
   understandable to the person.  CERN's reported issues are precisely around
   visibility, control and the burden of many specialised systems.
4. NEXA cannot simply repeat CERN's architecture with a nicer user interface.
   NEXA must retain a unified, explainable model of evolving purpose, evidence,
   uncertainty, decisions and consequences without rebuilding those adapters or
   specialised systems as a layer beneath it.

Modern CERN PLM guidance confirms the risk has not disappeared.  It documents
manually managed BOMs, migration paths that can create duplicate dependencies, and a
requirement that a CAD document be included as a workflow root before the structure
can become approved.  These are useful real cases for NEXA's rules about identity,
time, record-vs-record conflicts, bounded impact, explicit authority and no silent
last-write-wins behaviour.

This is still not a public complete source package for one CERN assembly.  It is a
high-quality, independent description of the actual CATIA-class ecosystem and its
integration limits.  It strengthens the research direction; it does not close Stage 6.

## Current conclusion after the indirect pass

CATIA-class evidence is worth the investment because it exposes the exact *whole
system* NEXA intends to replace.  But the target is not a single CATIA command or an
equivalent PLM workflow.  It is the burden placed on a person to coordinate purpose,
configuration, geometry, analysis, production, evidence and decisions across these
specialised systems.

The public evidence is now sufficient to continue the ecosystem research.  It is not
sufficient to claim that NEXA has a replacement architecture, a public end-to-end
mechanical proof case, or a usable human interaction model.

## Immediate next evidence tests

Before any Stage 6 proof case or selection is proposed, the CATIA research must answer
these concrete questions with source-backed evidence:

- What does one requirement change affect across a real multi-part mechanical
  assembly, configuration, analysis, BOM and manufacturing record?
- Which consequences are direct graph relationships, which are calculated, and which
  remain unknown pending an evaluation?
- What source records the difference between a request, a proposal, a decision, an
  approval, an implementation and a release?
- What information is needed for a human to understand a material trade-off without
  becoming a CATIA/PLM operator?
- Which records must retain valid time, record time, revision identity, authority and
  evidence so a later answer can explain "what existed, where, and when?"

No claim about NEXA's usability, safety, scale, domain selection or replacement of
the CATIA ecosystem follows until those questions are tested.

## Sources accessed 10 August 2026

- [CATIA Systems Engineering](https://www.3ds.com/products/catia/systems-engineering)
- [CATIA V5 Knowledgeware overview](https://3dswym.3dexperience.3ds.com/wiki/catia-user-community/product-synthesis-solutions_fOcpbazWS1OqiDOKZcaKXA)
- [CATIA V5 Assembly Design overview](https://3dswym.3dexperience.3ds.com/wiki/catia-user-community/catia-assembly-design-1-as1_GQmdKcigQu2gq4NhK_hpSQ)
- [ENOVIA Engineering Change Management](https://www.3ds.com/products/enovia/engineering-change-management)
- [ENOVIA Engineering Data Management](https://www.3ds.com/products/enovia/engineering-data-management)
- [3DEXPERIENCE platform capability summary](https://www.3ds.com/products/enovia/elevate/3dexperience)
- [DELMIA digital manufacturing](https://www.3ds.com/products/delmia/3dexperience)
- [CERN Information Management group](https://en-7ddaf540.web.cern.ch/group/im)
- [CERN CATIA/PLM authoring-tool version behaviour](https://cad-support.web.cern.ch/node/514)
- [CERN CATIA assembly and PLM/BOM behaviour](https://cad-support.web.cern.ch/how-to/catia-assembly)
- [ESA CATIA v5 systems-model adapter](https://comet.io.esa.int/content/7-dehp/04-catia/00-intro.html)
- [NASA configuration management](https://www.nasa.gov/reference/6-5-configuration-management/)
- [CERN 2008 CATIA/SmarTeam and EDMS integration report](https://cds.cern.ch/record/1151312/files/CERN-TS-2008-012.pdf)
- [CERN CATIA/PLM BOM exception and approval workflow](https://cad-support.web.cern.ch/index.php/node/479)
- [CERN migrated CATIA structure/BOM reconciliation](https://cad-support.web.cern.ch/node/544)
- [CERN multicad PLM note](https://cds.cern.ch/record/2841964)

## Decision boundary

This research advances understanding of the target ecosystem.  It does not select a
first commercial user, narrow NEXA to mechanical CAD, approve a technology stack, or
start Stage 7.
