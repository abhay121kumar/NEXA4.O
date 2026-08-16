# Stage 6 research and evidence register

> **Vision correction — 16 August 2026:** every engineering case in this register is a
> bounded evidence sample, not a NEXA domain, ontology, workflow or tool layer.

**Status:** EVIDENCE ACQUISITION CLOSED; FIRST-PROOF SELECTION PROPOSED FOR OWNER APPROVAL  
**Opened:** 11 August 2026  
**Last updated:** 11 August 2026  
**Purpose:** preserve why each Stage 6 evidence family was collected, what it establishes, what it does not establish, and what decision it may inform.

## Governing question

Can a bounded historical sample help test whether NEXA can move from incomplete human
purpose toward accountable reality without requiring the engineering-centric
representations or ecosystem that produced the sample records?

The proof case is an entry point for testing the generic core. It is not NEXA's permanent domain and does not make any vendor ecosystem the centre of NEXA.

## Evidence-state vocabulary

| State | Meaning |
|---|---|
| `VERIFIED` | The stated fact is present in retained primary evidence and its scope is bounded. |
| `CONFORMANCE ONLY` | An apparatus followed its specification; this does not establish that the design works in unselected reality. |
| `CANDIDATE` | Evidence is strong enough for comparison but no Stage 6 selection has occurred. |
| `DEFERRED` | The evidence remains useful but is not the current research priority. |
| `FROZEN GAP CASE` | Searching stopped because the public record was too fragmented for the target relation; the fragmentation itself remains relevant. |
| `NOT FOUND` | The searched public sources did not supply the target. This is not proof that it is non-public or never existed. |

## Research tracks

### 1. Cross-ecosystem foundation

**Purpose:** establish the lifecycle surface that a serious proof must cover rather than testing whether NEXA can draw an object.

**Retained material:** official CATIA manuals, change-process material, NASA systems-engineering guidance, SysML material, GE bracket constraints, and SimJEB design/analysis samples.

**Finding:** a serious engineering result crosses purpose and rules, configured design identity, change, authority, analysis, manufacturing or construction, issued records, and observed outcome. A generated model is only one intermediate proposal.

**Limit:** the corpus is composed from different programmes. It may define the search standard but must not be presented as one historical end-to-end project.

**Disposition:** `VERIFIED` for narrow source claims; retained as comparison material.

### 2. CATIA ecosystem proof screens

**Purpose:** determine whether the Stage 5 contracts can represent a composed CATIA-class problem without importing CATIA vocabulary into the generic core.

**Finding:** the corrected screen passed its frozen conformance checks and mutation controls.

**Limit:** all fixtures were authored with knowledge of the design; no CATIA/PLM product was invoked; no real user, native industrial execution, scale, or commercial replacement was tested.

**Disposition:** `CONFORMANCE ONLY`; explicitly insufficient for Stage 6 selection.

### 3. CERN CATIA/PLM chain

**Purpose:** search for one public mechanical programme linking design, controlled change, approval, manufacturing/test evidence, and later outcome.

**Finding:** CERN publicly documents a CATIA/PLM environment, real engineering-change records, controlled drawings, manufacturing/test-folder practice, and the fragmentation problem itself. The 11 T magnet history also demonstrates that an approved direction can later be reversed by test and operational evidence.

**Limit:** the exact item/change identities do not remain connected through every public layer. Important records remain split across EDMS, committee records, drawings, and manufacturing/test systems.

**Disposition:** `FROZEN GAP CASE`; valuable proof of ecosystem fragmentation, not the active complete-chain candidate.

### 4. LIGO public chains

**Purpose:** test whether the full lifecycle shape can be recovered from a public controlled-document system when CATIA is not required.

**Finding:** the Advanced LIGO timing system and HEPI Pier Interface expose requirements, native Altium design, controlled change, manufacturing information, authority, test, and operational evidence. The HEPI case includes a numerical decision-to-build-to-test link.

**Limit:** the native environment is electronics/Altium, not CATIA or Autodesk AEC. It cannot answer the vendor-ecosystem comparison requested for the first proof.

**Disposition:** `DEFERRED`; retained as a generic-core control case.

### 5. Herschel/SPIRE CATIA-world chain

**Purpose:** find one real public CATIA-world programme covering rules, CATIA-derived design, named change, approval/release, and verification evidence.

**Finding:** the Herschel PFM cryogenic-harness record supplies all five layers at controlled subsystem resolution. NCR 0941 enters signed released EICD issue 2.1; CATIA-derived and as-built values are later compared with measurements. NC-1772 separately demonstrates an NCR attributed to exact grid-located edits in released drawings.

**Limit:** no native `.CATPart` or `.CATProduct` is public; no pin-specific test row closes NCR 0941; NCR 0896's exact disposition and drawing issue D were not found. Project-level completeness must not be restated as one uninterrupted target-NCR chain.

**Disposition:** `CANDIDATE`; strongest retained CATIA-world public case, but not selected.

### 6. Autodesk AEC ecosystem

**Purpose:** inspect the whole Autodesk AEC process, not AutoCAD drawing alone:

`purpose/requirements -> Revit information model -> Dynamo/generative exploration -> evaluation -> change/coordination -> approval -> construction/as-built -> operation/observation`

**Verified first-pass findings:**

- MaRS Project Discover is a real built generative office, but its public Dynamo graph is a later reconstruction and cannot be treated as the original execution.
- AU 2017 is the closest generative-to-built-to-observed chain: client discussion and synthesis led to a production handoff; an Autodesk-hosted revision-B DWG-derived production map identifies the issued layout state; the layout was built; and observed congestion later calibrated the model. It still lacks Revit-native source and controlled approval/change history.
- Stamhuis documents the strongest Revit-native loop, including Dynamo generation, Revit design options, client VR adjustment, and Revit write-back. Its retained 2020 handout says the tool was not yet operational, so it is not proof that an identified generated option was built.
- Van Wijnen provides a real urban-scale requirements and evaluation case but not a retained approval-to-built-to-operation continuation.
- SKETS and Turner Fleischer provide real Revit-to-operational-twin controls but no generative decision and release chain.

**Limit:** Autodesk's products and public projects collectively cover the eight layers, but no retained source yet proves one public project connects them with stable identity and provenance.

**Disposition:** `ACTIVE CANDIDATE SEARCH`; detailed protocol and source custody are in `docs/strategy/STAGE-6-AUTODESK-ECOSYSTEM-SEARCH-v0.1.md` and `evidence/stage-6/autodesk-ecosystem/SOURCE-MANIFEST.md`.

**Autodesk boundary correction, 11 August 2026:** Schependomlaan is a useful openBIM control but is excluded from this candidate search because its chain is Archicad/Solibri/Tekla/Synchro. The PANYNJ standards remain in scope only as Autodesk owner-governance controls; they do not constitute a project chain. No layer may be borrowed from either source to make AU 2017, Stamhuis, or another Autodesk candidate appear complete.

### 7. Evidence custody and cleanup

**Purpose:** make the research reproducible without retaining unnecessary copies and renders.

**Finding:** source manifests record primary-file identity and inference limits. The 11 August cleanup removed only reproducible renders, failed extracts, and hash-identical duplicate PDFs.

**Limit:** a hash proves byte identity, not truth or completeness of the source.

**Disposition:** `VERIFIED`; see `evidence/stage-6/CLEANUP-RECORD-2026-08-11.md`.

## Cross-track learning

Across CATIA, Autodesk AEC, and the generic LIGO controls, the public record is repeatedly weakest in the middle: the exact relation joining a proposed configuration, the reason for choosing it, the authorized release, and the later physical state.

This is evidence of fragmentation, but it is not by itself proof that NEXA's proposed architecture solves the problem. Stage 6 must turn this observation into a bounded workflow and measurable proof plan without selecting a product domain prematurely.

## Evidence-acquisition closure and proposed selection - 11 August 2026

By owner direction, further evidence searching and downloading stops. The retained corpus is sufficient for choosing a first falsifiable sample; remaining unsearched leads are preserved as unexamined rather than treated as disproven.

The proposed first sample is the **Herschel/SPIRE PFM cryogenic-harness NCR 0941 interface-change path**. It is selected because it is the leading retained CATIA-world chain and requires NEXA to connect purpose, configured design, change, authority, physical evidence and time while remaining honest about missing closure evidence. See:

- `STAGE-6-FIRST-PROOF-SELECTION-MEMO-v0.1.md`
- `STAGE-6-FIRST-PROOF-BRD-v0.1.md`

This is a proposal pending Nandha's approval. It does not make CATIA or aerospace the product centre and does not start Stage 7.

## Superseded decision boundary

Before the owner's evidence-acquisition closure, Stage 6 held that no selection memo or BRD should be drafted until the Autodesk search had either:

1. found a single connected public chain; or
2. exhausted the strongest targeted leads and justified a bounded multi-case ecosystem test without inventing cross-project links.

That research gate is now resolved by explicit owner direction to stop acquisition and organize/select from the retained evidence. The historical wording is preserved here so the change in decision basis remains visible.
