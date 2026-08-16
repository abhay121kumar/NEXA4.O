# Stage 6 - CATIA ecosystem research v0.1

> **Vision correction — 16 August 2026:** this preserved research note studies the
> engineering-centric dependency NEXA intends to break. CATIA/PLM/BIM/generative
> systems are not NEXA components or replaceable capabilities beneath it. Their
> retained artifacts may be evidence about historical reality only.

**Status:** PRIMARY RESEARCH FRAME, NOT SELECTED, 10 August 2026. This note does
not approve a product domain, BRD, technology, interface, safety claim, or Stage 7.
It corrects the earlier mistake of treating a small CAD artefact as an adequate
first proof of the NEXA vision.

## Finding in one sentence

CATIA is not a drawing application.  A serious CATIA-era engineering outcome is
spread across knowledge rules, part and assembly structure, configuration identity,
change authority, simulation, manufacturing, and downstream records.  Replacing one
CAD screen would therefore not test the intended architecture.

The correct Stage 6 question is:

> Can a person begin with purpose, examples, situations and partial preferences while
> NEXA maintains the accountable relationship to reality and solves without requiring,
> integrating or invoking the CATIA/PLM/BIM/generative ecosystem?

That is a stronger claim than "generate a CAD model." It does not license NEXA to
invent a requirement from a reaction: preferences, binding requirements, factual
observations, authority and releases remain separate. It is still a candidate claim,
not a demonstrated result.

## What the retained CATIA corpus actually establishes

| Layer that a real engineering change crosses | Retained evidence | Concrete finding | NEXA consequence |
|---|---|---|---|
| Design intent / knowledge | `catia-v5-knowledge-advisor-official-doc.pdf`, pp. 5, 16, 19-20, 110 | Knowledge Advisor describes formulas, rules and checks embedded in a design; a failed check is visibly reported. | A geometric result alone is insufficient.  Intent, constraints, check result and source must remain separate records. |
| Parts, mates and propagation | `catia-v5-assembly-design-official-doc.pdf`, pp. 18, 22, 30, 32, 34 | Assemblies carry coincidence/contact constraints; a changed part parameter updates the product; replacement has an impact prompt; broken constraints can be analysed. | A requested change needs an explicit affected set and unresolved/broken relationships, not merely a new picture. |
| Product identity / configuration | `catia-v5-product-structure-official-doc.pdf`, pp. 10, 34, 51, 217 | The manual distinguishes one reference from multiple instances, context-dependent parts, reload conflicts, and BOM output. | Stable identity must survive revisions and instances.  A new version cannot silently erase what was previously true. |
| Change responsibility / release | `plm-engineering-change-process-user-guide.pdf`, pp. 3-6 | The separate PLM guide uses ECR/ECO/implementation records with reason, affected items, responsibilities, review, design work, release and notifications. | A proposed change is not an authorized release; authority and its scope must be recorded independently of the design result. |
| Systems requirements / verification | NASA SP-2016-6105 Rev. 2, pp. 6, 79, 89, 96; NASA-HDBK-1009, pp. 10-12, 19, 30-31 | NASA separates requirements, logical decomposition, design solution, configuration/data management, implementation, verification and validation.  Its MBSE handbook separates structure, behavior, requirements and parametrics. | The core must preserve why, what was built, what was observed, and what was verified rather than placing all facts in one CAD/PLM state. |
| Cross-tool analysis | RAX MBSE paper, pp. 4-5, 9-10, 13, 16 | The Radio Aurora Explorer example combines SysML, STK, MATLAB and ModelCenter; it explicitly reports tool-to-tool flow and says some simulations were still separate. | A capability result needs source, assumptions, applicability and evaluator.  Tool integration is evidence of a run, not an automatic truth. |

### Custody and provenance correction

All retained hashes match `evidence/stage-6/desk-research/SOURCE-MANIFEST.md` as
of this review.  However, file identity is not publisher verification:

- the three CATIA V5 PDFs have 2001 creation dates and 2004 modification dates in
  their metadata and were retained from `catiadesign.org`, not directly from a
  current Dassault Systèmes document service;
- the change-process PDF identifies itself as a 2016 SYMETRI/SOVELIA guide.  It is
  valid evidence of a PLM-style ECR/ECO process, not evidence that this exact
  workflow is ENOVIA or CATIA V5; and
- these sources establish the described mechanisms, not that the historical manuals
  represent a current product release.

Current vendor material confirms that CATIA is presented as a portfolio spanning
design, simulation and systems engineering, while ENOVIA separately presents
requirements, product-data and engineering-change management.  Those are vendor
claims about products, not independent proof that the products solve the NEXA goal.

## The complete ecosystem boundary

```text
Outcome + constraints + authority
              |
      requirements / trade decisions / evidence
              |
knowledge rules -- part definitions -- assemblies -- product/BOM identity
              |              |                  |
      simulation/analysis ----+------ manufacturing / suppliers
              |                                  |
      observation, verification, evaluation -- ECR/ECO/release/history
```

CATIA V5 covers major design-side nodes.  ENOVIA/PLM covers governed product data and
change.  Analysis and manufacturing use further capabilities.  This is why a changed
bolt can fan out to mates, washers, brackets, stresses, drawings, suppliers and
release records: the graph crosses *semantic, physical, commercial and authority*
relationships.  The graph must report completeness only relative to the recorded
relationships and version; it must never claim that it has discovered every physical
effect in the world.

## Revit and generative design are comparison cases, not substitutes

Revit is a different BIM ecosystem, not a CATIA module.  Autodesk documents that its
building model coordinates drawings, schedules and views; it supports IFC exchange and
cloud worksharing.  Its generative-design workflow requires a Dynamo author to define
a study type, then a user supplies inputs/goals, explores outcomes and explicitly
integrates a selected outcome into the Revit model.

This is valuable counter-evidence:

1. A tool can propagate a parametric change across its own representations and still
   be a tool-centred interaction model.
2. Generative design produces alternatives under a graph and selected criteria.  It
   does **not** settle authority, evidence adequacy, physical safety, downstream
   impact or whether an outcome may be released.
3. NEXA must not pretend a generated shape is an accountable engineering answer.
   It may only treat it as a capability proposal until appropriate evidence and
   authority exist.

## The open generative-design corpus: useful, but bounded

The GE Jet Engine Bracket challenge and SimJEB are the best retained public material
for a repeatable generative-design subcase:

- the challenge page records 628 entries, load/size/performance conditions and a
  simulation then fabrication/test selection process;
- SimJEB v1.0 retains metadata for 381 brackets and, for sample #148, a STEP file,
  FEM mesh, OBJ/VTK representations and field data.  The retained metadata identifies
  #148 as `#4 Assy.stp`, designer Rad Siderius, with stress/displacement values for
  several load cases; and
- the data uses millimetres, newtons and GPa, with a stated ODC-By dataset licence and
  a stricter non-commercial limitation stated for the underlying GrabCAD CAD files.

It supports a bounded test: given declared load cases, interfaces and material
constraints, can the environment preserve source, units, assumptions, candidate
geometry, analysis run and evaluation separately?

It does **not** supply the full CATIA ecosystem: no native CATIA construction history,
assembly context, ECR/ECO history, named approval chain, supplier impact record or
production configuration.  The challenge required a neutral STEP/IGES submission.
Calling it a complete CATIA or full-product proof would be false.

## What the evidence refutes

The following statements must not be used in Stage 6:

| Withdrawn statement | Why it fails |
|---|---|
| "CAD is easy to replace in one hour, so it is enough as the first proof." | The retained CATIA material shows that CAD-side work includes knowledge, assemblies, identity and downstream structure; the surrounding PLM/MBSE/analysis work is larger still. |
| "Nobody already connects this information." | Dassault describes connected CATIA/ENOVIA workflows, and OpenBOM publicly describes CAD, BOM, revisions, ECOs, suppliers and ERP in one workspace.  These claims require comparison, not erasure. |
| "Generative design is the replacement architecture." | The Revit workflow and SimJEB show it is a bounded search/evaluation capability.  It does not itself represent authority, disagreement, evidence provenance or release. |
| "The retained corpus is one complete public CATIA program." | It is an evidence-rich **composed corpus** from multiple real sources.  No retained item joins all layers for one real product. |

## Honest result: one real example has not yet been found

I searched the supplied CATIA/PLM/MBSE/generative material and public open-hardware,
PLM and LOTAR leads.  I have **not found a single public, reproducible program** that
contains all of these together: native CAD/assembly semantics, requirements, actual
authority decisions, ECR/ECO history, BOM/supplier impact, simulation inputs/results,
manufacturing evidence and later observation.

This is not evidence that no such program exists.  It is an evidence boundary: the
available public material is fragmented, and industrial end-to-end records are often
proprietary.  A customer-story page is not an auditable substitute for the missing
artefacts.

## Recommended next experiment before any Stage 6 selection

Keep CATIA/PLM as the **primary reference ecosystem**. Do not select LifeTrac or any
small CAD artefact first. Build a pre-registered `CATIA-ECOSYSTEM-PROOF-SCREEN` using
the composed public corpus. Its intake must start with deliberately incomplete human
purpose and include at least one reaction/comparison that refines a typed preference;
it must never treat that reaction as an automatically binding requirement. The screen
then exercises five independent tracks:

1. **Intent track:** one requirement and one conflict from the NASA/MBSE material.
2. **Knowledge track:** one CATIA formula/rule/check and its pass/fail condition.
3. **Configuration track:** one reference/instance assembly change with recorded
   affected relationships and a bounded impact result.
4. **Authority track:** one ECR -> ECO -> release sequence, including a refusal when
   approval or evidence is missing.
5. **Generative/evaluation track:** one SimJEB bracket candidate and its retained
   units, load case, analysis output and explicit limitation.

The screen passes only if one ordinary-language outcome can create a connected,
time-aware record across all five tracks while keeping each domain term in an adapter
or evidence layer.  It fails if the proof merely replays a CATIA, ENOVIA, Revit or
generative-design command sequence, or if it converts a candidate output into a
release without authority/evidence.

The original v0.1 screen is retained as insufficient history. Its separately frozen
v1.1 successor has a conformance pass, but remains insufficient for Stage 6 selection;
see `STAGE-6-CATIA-ECOSYSTEM-PROOF-SCREEN-v1.1-RESULT.md`.

**Evidence update, 10 August 2026:** the source-semantic audit at
`STAGE-6-SOURCE-SEMANTIC-AUDIT-v0.2-RESULT.md` verifies six narrow retained-content
claims behind this map. It does not authenticate the historical manuals' publisher
provenance or convert the composed corpus into a single real programme.

This is deliberately a composed proof screen, not a claim that five unrelated
documents describe one historical product.  If it holds, the next decision is whether
to seek a single auditable full-program corpus or use the composed screen as the first
Stage 6 proof boundary.  Nandha decides that decision.

## Sources

### Retained on D drive

- `evidence/stage-6/desk-research/SOURCE-MANIFEST.md` (hash/custody register).
- CATIA V5 Knowledge Advisor, Assembly Design and Product Structure PDFs cited by
  page above.
- SYMETRI/SOVELIA Engineering Change Process User Guide, pp. 3-6.
- NASA Systems Engineering Handbook SP-2016-6105 Rev. 2 and NASA-HDBK-1009.
- OMG SysML 1.6 specification and Radio Aurora Explorer MBSE paper.
- GE challenge HTML, SimJEB README, metadata and sample archive.

### Current primary web documentation, accessed 10 August 2026

- [CATIA portfolio](https://www.3ds.com/products/catia)
- [ENOVIA engineering-change management](https://www.3ds.com/products/enovia/engineering-change-management)
- [ENOVIA product-data management](https://www.3ds.com/products/enovia/product-data-management)
- [Autodesk Revit and IFC](https://help.autodesk.com/cloudhelp/2026/ENU/Revit-DocumentPresent/files/GUID-6708CFD6-0AD7-461F-ADE8-6527423EC895.htm)
- [Autodesk Revit generative-design workflow](https://help.autodesk.com/cloudhelp/2026/ENU/Revit-GDiR/files/GUID-8ACC2154-54C4-4929-951C-376CF3411A95.htm)
- [LOTAR mission and scope](https://lotar-international.org/why-lotar/mission-objectives-scope/)
- [OpenBOM change-management overview](https://help.openbom.com/bom-revisions/)

## Addendum - single-program lead found, 10 August 2026

The historical statement in this note remains true: the retained CATIA/PLM/MBSE
material is a composed corpus. Subsequent public research found a different,
single-program lead: the **Advanced LIGO Timing System**. Its public DCC record joins
one timing requirement, final design, native Altium package, assembly/manufacturing
plans, a completed fabrication-readiness review, test records, a later ECR, a
versioned release and later operational timing witnesses.

It is not CATIA and must not be relabelled as a CATIA programme. It is a stronger
candidate for testing NEXA's tool-independent lifecycle architecture precisely because
it is one real public programme rather than a collage. It remains unselected while
the remaining custody, analysis, ECR-to-release and as-built/procurement gaps are
checked. See `STAGE-6-SINGLE-PUBLIC-PROJECT-SEARCH-v0.1.md`.

## Addendum - central-layer evidence recovered, 10 August 2026

The later `v0.2` record supersedes the **lead-status conclusion only**: a validated
local copy of the same programme's native Altium package now supplies schematics,
PCB/BOM/assembly outputs and real Mathematica design-analysis notebooks.  This makes
the programme a single-project central-layer evidence pass, subject to its documented
limits.  The CATIA corpus remains a composed reference corpus, and neither note
selects a product domain or authorizes Stage 7.  See
`STAGE-6-SINGLE-PUBLIC-PROJECT-SEARCH-v0.2.md`.
