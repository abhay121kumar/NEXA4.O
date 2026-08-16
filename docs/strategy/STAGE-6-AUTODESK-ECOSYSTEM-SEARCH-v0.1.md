# Stage 6 Autodesk AEC ecosystem search v0.1

> **Vision correction — 16 August 2026:** Autodesk is an external example of the
> engineering-centric dependency NEXA exists to break, not a process architecture to
> integrate or replace inside NEXA. This closed search is retained as comparison
> evidence only.

**Status:** SEARCH CLOSED BY OWNER DIRECTION, 11 AUGUST 2026 - NO AUTODESK CASE SELECTED  
**Started:** 11 August 2026  
**Last updated:** 11 August 2026  
**Scope:** AutoCAD and Revit authoring, Dynamo and Generative Design, analysis, coordination, Autodesk Docs/Build, handover, Tandem, and operational evidence.

## 1. Why this search exists

NEXA is not better AutoCAD, better Revit or another generator. It breaks the premise
that purpose must pass through drawings, models, scripts, analyses, issue systems and
the Autodesk ecosystem at all.

The question is therefore not, "Can Autodesk generate geometry?" It is:

> Can one real public Autodesk AEC project show a connected, accountable path from what people wanted, through what was generated and selected, to what was approved, built, observed, and later changed?

## 2. Required chain

`purpose and requirements -> information model -> generative exploration -> evaluation -> change and coordination -> review/approval -> construction/as-built -> measured or operational outcome`

| Layer | Required public evidence | What does not count |
|---|---|---|
| A. Purpose and requirements | real brief, stakeholder inputs, constraints, codes, or outcome definition | invented prompt or vendor feature list |
| B. Authored information model | identifiable Revit/AutoCAD/BIM model, model-derived record, or released model documentation | screenshot with no configuration identity |
| C. Generative mechanism | retained Dynamo graph, study definition, source logic, or exact recorded generation method | statement that AI or optimization was used |
| D. Evaluation | named metrics, formulas/algorithms, assumptions, limitations, and outcomes | unexplained score or "best design" |
| E. Change and coordination | version, issue, clash, RFI, revision, or traceable model/document change | generic collaboration capability |
| F. Authority | named selection, review, approval, rejection, permit, or release decision | generator ranking or author recommendation |
| G. Construction and as-built | built configuration, handover record, field evidence, or traceable issued result | rendering or proposed design |
| H. Operation and observation | measurement, post-occupancy evidence, sensor data, inspection, or documented real outcome | predicted performance only |

## 3. Evidence rules

1. A product page can define software behavior but cannot fill a missing project layer.
2. A later recreation cannot be merged with an earlier real execution.
3. A firm's general construction capability does not prove that one generated option was built.
4. A ranking is not a decision; a decision is not an approval; approval is not construction; construction is not verified performance.
5. "Selected outcome integrated into Revit" means a model mutation. It does not by itself establish who had authority, why the option was accepted, or whether it was safe to build.
6. A candidate can be retained at six of eight layers. It can be called complete only when stable identities or explicit source relations connect all eight.
7. **Autodesk ecosystem boundary:** the active proof candidate must use Autodesk products for the relevant authored model and lifecycle chain. Archicad, Solibri, Tekla, Synchro, CATIA, or another vendor's project cannot supply a missing Autodesk layer. An exchange file such as IFC may count only when its provenance leads back to an identified Autodesk project; a non-Autodesk IFC project remains outside the candidate set.
8. An outside-ecosystem case may be retained only as an explicitly excluded control. Its evidence must not raise an Autodesk candidate's layer score.

## 4. Ecosystem map

**Current naming note (verified 11 August 2026):** [Autodesk's official help](https://help.autodesk.com/view/DOCS/ENU/?guid=About_Autodesk_Docs) now presents Autodesk Docs as **Forma Data Management**, and the current construction product is **Forma Build**. Historical project sources still use Project Refinery, Generative Design in Revit, BIM 360, Autodesk Docs, and Autodesk Build. The research keeps the source-era name when describing a historical event and the current name when describing today's platform; renaming is not evidence that the underlying records became one semantic model.

| Concern | Autodesk capability family | NEXA research question |
|---|---|---|
| Drawing and model authoring | AutoCAD, Revit and discipline toolsets | what is authoritative, and how are identity and revisions preserved? |
| Rule and parameter authoring | Revit parameters/families, Dynamo graphs | who authored the rule, for which situation, and what assumptions are hidden? |
| Candidate generation | Generative Design in Revit, Dynamo, former Refinery, Forma | what can be generated and scored, and what remains outside the study? |
| Analysis | Insight, Robot, energy/daylight tools and third-party solvers | are formulas, inputs, uncertainty, applicability, and evidence retained? |
| Coordination | Design Collaboration, Model Coordination, Navisworks and issues | can a conflict be traced to an accountable change? |
| Review and approval | Autodesk Docs reviews | does approval preserve the exact reviewed version, parties, comments, scope, and decision? |
| Construction | Autodesk Build RFIs, submittals, forms, issues and assets | does field evidence remain connected to purpose and design authority? |
| Handover and operation | as-built export, Tandem and IoT integrations | does the live asset retain why it exists, what changed, and when each state applied? |

## 5. Product-level findings

### 5.1 Generative Design in Revit

Autodesk's own workflow separates a design technologist who authors a Dynamo study type from the designer who runs it, explores outcomes, chooses one, and integrates it into Revit. Variables, constants, goals, and constraints come from the graph.

This establishes two important boundaries:

- the study is an authored and version-sensitive executable model, not a neutral reading of human intent;
- integrating a selected outcome creates or changes Revit elements, but does not itself create a governed decision, approval, or release record.

### 5.2 Autodesk Docs approval

Autodesk Docs supports multi-step workflows, participant assignment, Approved/Rejected statuses, copying approved files, and updating attributes/revisions. This is a real authority mechanism at the file-review layer.

It does not prove that the goals, assumptions, metric results, or reasons that created a candidate survive into the reviewed file or its approval.

### 5.3 Build handover and Tandem

Autodesk Build can export files, sheets, RFIs, submittals, issues, forms, and photographs. Tandem can carry model and asset information into operation. Autodesk also documents transfer limits where information not represented in the source model cannot appear in the twin.

The ecosystem can carry many records, but current evidence does not show one common semantic identity joining purpose, generator input, selected option, approved issue, as-built state, and operational observation.

### 5.4 Forma-to-Revit iteration

Current Revit documentation supports sending a Forma proposal into Revit and updating the proposal from selected Revit data. The same page documents asymmetric boundaries: multiple loads from Forma into Revit are unsupported; several Revit edits do not update back to Forma; linked Revit data is not updated; and some Forma objects have no Revit conversion.

This is not a minor file-format issue. It proves that "connected" still requires an explicit statement of which identities and meanings survive each transfer, in which direction, and at which version.

## 6. Direct source inspection: Project Rediscover

The public graph was inspected directly:

- graph: `Autodesk-MaRS-office-example-v3`;
- 724 nodes and 977 connectors;
- 24 top-level generative inputs;
- six metric outputs: adjacency, buzz, views, distraction, work style, and daylight;
- 328 code blocks, 270 DesignScript functions, 43 sliders, and 11 Python nodes;
- three declared package dependencies.

The graph is valuable because it exposes the machinery hidden behind a simple "generate options" command. It is not a direct Revit model, and Autodesk states that its boundary geometry is hard-coded. The recreation also omits the original employee data and altered at least one evaluation method.

Therefore:

`Project Discover built office != Project Rediscover public Dynamo execution`

## 7. Candidate results

### Candidate A - MaRS Toronto office / Project Discover

**Strong evidence:** real purpose; fixed constraints; 250-person survey; six metrics; 10,000 generated designs; human analysis; stakeholder discussion; constructed and occupied office.

**Critical limits:**

- the original used custom research code before Generative Design in Revit existed;
- the paper says substantial work remained after generation to reach a constructible design;
- cost and mechanical/electrical services were outside the generated evaluation;
- no controlled approval, as-built package, chosen-layout identity, or measured post-occupancy dataset has been retained;
- the public Dynamo graph is a later comparable reconstruction.

**Current state:** retain as the strongest famous built generative case, not as a full Revit ecosystem chain.

### Candidate B - Autodesk University 2017 exhibit hall

**Strong evidence:** real event; stated objectives and trade-offs; generated alternatives; 38 Pareto-dominant designs; three strategies discussed with the client; features synthesized into a plan handed to production management; built layout; observed congestion used to calibrate the simulation.

An indirect search also found the Autodesk-hosted production map. It is revision B, dated 4 August 2017, names Anthony Madden/NRDC, carries job number 448016, and exposes its source path ending in `AU 17 LEVEL 2.dwg`. This adds a real configured drawing identity between design synthesis and the event.

This is currently the closest public generative-to-built-to-observed chain.

**Critical limits:** no Revit-native source, no retained Dynamo graph, no controlled revision history, and no named or signed approval artifact. The revision-B map has no approval field and is not an as-built survey. The final layout was synthesized from several options, so no single generator result became reality unchanged.

**Current state:** leading connected process candidate, but not the requested Revit-native complete chain.

### Candidate C - Stamhuis liquor-store workflow

**Strong evidence:** one company includes designers, scanning, engineering, production planning, and construction; the retained handout documents:

`Revit boundary -> SAT -> Dynamo study -> filtered top five -> Revit design options -> client VR review/edit -> write back to Revit -> drawings and production data`

It also records validation against finished projects and the important failure that the first generated results were worse than one considered human design.

**Disqualifying fact for a completed chain:** PDF page 51 of 59 (page label 70) states that the generative tool was not yet operational. The finished projects were comparison fixtures, not identified projects whose generated option was selected, authorized, built, and measured.

**Current state:** strongest retained Revit-native workflow architecture; search for post-2020 operational proof.

### Candidate D - Van Wijnen Alkmaar

**Strong evidence:** real client problem; local-code and developer constraints; financial, solar, view, programme, and variety goals; explicit generative method and trade-offs.

**Critical limits:** no retained native Revit model, controlled approval, issued design, construction/as-built identity, or operational result.

**Current state:** retain as an urban-scale requirements/evaluation case, not a complete chain.

### Candidate E - SKETS headquarters and Turner Fleischer studio

Both are valuable downstream controls:

- SKETS documents Revit/Dynamo enrichment, mapped assets, Tandem, live sensors, operational findings, and physical responses.
- Turner Fleischer documents a real Revit-to-digital-twin/IoT path involving Tandem and Forma/BIM 360.

Neither documents a generative selection and governed release chain.

**Current state:** use to test the construction-to-operation side, never splice them into MaRS, AU 2017, or Stamhuis as though they were one project.

## 8. Candidate matrix

Legend: **S** strong, **P** partial, **O** open/absent in retained evidence.

| Candidate | A | B | C | D | E | F | G | H | Key reason it is not complete |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---|
| MaRS Project Discover | S | P | S | S | O | P | S | P | later Dynamo reconstruction; approval/change/as-built identities absent |
| AU 2017 exhibit hall | S | S | S | S | P | P | S | S | identified DWG-derived production state, but no Revit source or controlled approval/change history |
| Stamhuis liquor stores | S | S | S | S | P | P | P | O | retained handout says workflow was not yet operational |
| Van Wijnen Alkmaar | S | P | S | S | O | P | O | O | selected, approved, built, and observed continuation absent |
| SKETS headquarters | S | S | O | P | P | O | S | S | no generative study or governed selection chain |
| Turner Fleischer studio | P | S | O | P | P | O | S | S | no generative study or governed selection chain |

The matrix is a research index, not a score proving quality. A partial authority statement is not equivalent to a controlled approval record.

## 9. What this teaches NEXA

1. **A generator is downstream of interpretation.** Someone first converts purpose into variables, goals, constraints, formulas, and geometry.
2. **The executable study itself needs identity and provenance.** A changed Dynamo graph or package version can change the option space and the scores.
3. **Option identity must survive human synthesis.** Real teams combine and manually refine candidates; provenance cannot assume one candidate becomes reality unchanged.
4. **A model change is not an authorized reality change.** Revit integration must remain a proposal until the required authority and evidence gates pass.
5. **The missing middle is the main problem.** Public evidence is strongest around generation and final operation, and weakest around why a particular revision was accepted and released.
6. **Time is essential.** The system must distinguish when a design was proposed, valid, approved, built, observed, and superseded. A current digital twin alone cannot answer what existed at an earlier configuration.
7. **Human simplicity cannot mean hiding the chain.** The default view can be concise, but the user must be able to drill from an outcome to its goal, assumption, metric, source, decision, model revision, built state, and observation.

## 10. Current verdict

**Confirmed:** Autodesk's ecosystem contains real capabilities and real projects across all eight layers collectively.

**Not confirmed:** one public project currently connects all eight layers with stable identity and provenance.

**Best connected process case:** AU 2017 exhibit hall.  
**Best Revit-native generative workflow:** Stamhuis.  
**Best built generative case:** MaRS Project Discover.  
**Best downstream operational controls:** SKETS and Turner Fleischer.

This result does not mean the chain does not exist privately. It means the public evidence retained so far cannot prove it.

## 11. Closed search plan

1. Stamhuis post-2020 was searched and closed as `NOT FOUND IN SEARCHED SOURCES`; the primary 2020 handout says the tool was not yet operational.
2. Search MaRS/project-team and facility sources for the chosen layout identity, design-development revisions, construction issue, and actual post-occupancy data.
3. Search AU 2017 production/event records for the final floor-plan identity, production handoff, and accountable approval.
4. Search public BIM mandates, permit portals, university estates, and public-owner common-data environments for a Revit/Dynamo/ACC/Tandem project where records are disclosed by policy rather than marketing.
5. If no single chain appears, produce a formally bounded multi-case ecosystem test: one upstream generative case, one authority/change case, and one as-built/operational case, with no invented cross-project links.

## 12. Stop conditions

Stop or downgrade a lead when:

- its only evidence is a vendor summary;
- "real project" is actually a proof of concept or retrospective replay;
- the public graph is a reconstruction rather than the executed source;
- construction is described generally but the generated option is not identified;
- operation is predicted rather than observed;
- approval refers only to a software feature, not a project decision.

Stage 6 remains open. No product domain or BRD is selected by this research.

## 13. Search checkpoint - 11 August 2026

- A targeted English and Dutch search for post-2020 Stamhuis deployment found current evidence of Revit/BIM/VR delivery and high-volume construction, but no public identity for a store whose generated option was selected, approved, built, and measured. State: `NOT FOUND IN SEARCHED SOURCES`, not "did not happen."
- An indirect search for AU 2017 found the Autodesk-hosted revision-B production map and strengthened the chain with a real DWG-derived configuration identity.
- Searches for MaRS post-occupancy data found statements about ongoing monitoring and surveys, but no retained raw dataset or configuration-linked result. State: `NOT FOUND IN SEARCHED SOURCES`.
- The search now prioritizes public-owner and disclosure-driven records over additional vendor success summaries.
- Schependomlaan was inspected and **excluded from the Autodesk candidate set**. It is an Archicad/Solibri/Tekla/Synchro openBIM project. Its retained event log genuinely contains 7,166 rows, 2,358 nonblank GUID values, 72 nonblank task IDs, 3,467 `On time`, 194 `Too late`, and 3,505 blank outcomes. However, 0 of those 2,358 GUID values occurs in the retained IFC, so the package does not establish a stable design-model-to-outcome identity join. It supplies no Autodesk, generative, or governed-approval layer.
- Port Authority BIM/VDC requirements are **in-scope governance controls**: they require native Revit/Civil 3D workflows, an Authority-approved BIM Execution Plan, controlled changes, and an Authority-accepted as-constructed model. They are standards rather than one project's executed records, so they do not close the target chain.
- The repeated separation between public authority records and public artefacts is a finding only about the searched cases. A universal “never both” conclusion is unsupported, and the pattern does not itself validate NEXA.

## 14. Unexecuted leads retained at search closure

1. **Stamhuis after 2020:** find one named deployment where the Revit/Dynamo workflow was operational, then require the selected option, authorized issue, constructed state, and recorded result to share project/configuration identity.
2. **Autodesk University 2017 exhibit hall:** connect the retained generation/evaluation record to the revision-B DWG-derived production state through an accountable selection or approval record, then connect that state to the observed congestion evidence.
3. **Public Autodesk owners:** search disclosed Revit/Civil 3D/Dynamo/Forma/Autodesk Construction Cloud projects for actual project files and project-specific approval/as-constructed records. Owner standards such as PANYNJ are search maps, not substitutes.
4. Reject any attempted completion that imports a layer from Archicad, Solibri, Tekla, Synchro, CATIA, or an unrelated project.

These are historical unexecuted leads, not pending Stage 6 work. By owner direction, no further evidence acquisition will be performed. No result in this checkpoint changes the current best candidates or authorizes a bounded multi-vendor substitute.
