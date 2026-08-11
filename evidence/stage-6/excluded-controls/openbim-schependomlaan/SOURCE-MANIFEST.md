# Schependomlaan — excluded openBIM control with an IFC exchange model and schedule-outcome log

**Retrieved:** 11 August 2026, by agent, from GitHub `openBIMstandards/Archive-DataSetSchependomlaan` (raw.githubusercontent.com) — public, no login
**Project:** Schependomlaan, Nijmegen, Netherlands — a real constructed residential building
**Data owners:** Hendriks Bouw en Ontwikkeling (contractor), ROOT bv (modeller), TNO, RAAMAC; assembled in the MSc thesis of Stijn van Schaijk, ISBE group, TU Eindhoven
**Licence note (verbatim from the dataset README):** *"All data owners have given permission to use the data for scientific and academic purposes."* Research/evaluation use only.
**Status:** EXCLUDED NON-AUTODESK CONTROL. Not an Autodesk candidate, not an approved Stage 6 decision, and not a selected domain.

---

## Why this is retained as a control

| Layer | CERN / ESA / PANYNJ | Schependomlaan |
|---|---|---|
| Native design model, public | ✗ never (CATIA/Revit models internal) | README says a native Archicad `.PLA` exists publicly, but it is not retained here; the retained 49 MB file is IFC exchange data, not a native model |
| Element identity | ✗ | 2,358 nonblank GUID values occur in the event log, but none was found in the retained IFC; stable cross-file identity is therefore not established |
| Formal approval authority | **✓ signed ECRs/DCNs, board votes** | ✗ weak — see limits |
| Measured verification | partial | partial: retained schedule outcomes and a comparison workbook; point clouds and drone material are described but not retained here |

Neither side is complete. In the cases searched so far, the public record repeatedly separates authority records from native artefacts and measured outcomes. This is a bounded observation about the searched corpus, not a universal claim about organisations and not evidence that NEXA already solves the separation.

## Retained files

| Layer | File | SHA-256 (16) | Bytes | What it is |
|---|---|---|---|---|
| 0 | `00-README-project-description.md` | `e49a22a5b087cb28` | 6,787 | dataset description, provenance, data-owner permission, known data errors |
| 2 — design | `02-design-model-IFC-Schependomlaan.ifc` | `2c3565ca1904f2aa` | 49,286,967 | the real design model, IFC2x3 CoordinationView, authored in Archicad by ROOT bv; header verified `ISO-10303-21`; 1,418 product instances (`IfcWall`, `IfcWallStandardCase`, `IfcSlab`, `IfcDoor`) plus 101 related type/property records |
| 3/4 — issues | `01-design-BCF-issues-ROOT-modelkwaliteit.bcfzip` | `53e7387665ea929a` | 177,722 | BCF 2.0 issue set from a Solibri model-quality check — 6 topics, each with GUID, author, timestamps, viewpoint + snapshot |
| 5 — verification | `04-eventlog-as-planned-incl-as-built.csv` | `9fc92df9f4d936d2` | 743,583 | 7,166 rows containing a GUID value, task, planned dates, and recorded schedule outcome; the GUID values do not occur in the retained IFC |
| 5 — verification | `05-comparison-as-planned-vs-as-built-all-weeks.xlsx` | `6ad986b5e213c93a` | 28,124 | week-by-week as-planned vs as-built comparison |

## The event log — the strongest artefact here

Columns, verbatim:
`BuildingGUID, GUID, IfcClass, Nl-sfb, Material, TaskID, Resource, TaskName, TaskStart, TaskFinish, Element on time or not`

Measured by agent from the retained file:

- **7,166 rows**, **2,358 distinct nonblank element GUIDs**, **72 distinct nonblank task IDs**
- the earlier counts 2,359 and 73 included the blank value as a distinct value; they were not valid counts of identified elements or tasks
- Outcome distribution: **`On time` 3,467 · `Too late` 194 · blank 3,505**
- cross-file check: **0 of the 2,358 nonblank event-log GUID values were found in the retained IFC**

Example row (verbatim):
```
2CKEPCy9T9zQMKorZoDrni, 3iHy1LOhfAtfLt80$LZBqn, IfcSlab,
1320_vloeren op grondslag - constructief, IFC_betonvloer_ihw_300mm,
ST00060, liftputvloer_(#5715), Stellen bruggetjes, 26-2-2015, 27-2-2015, On time
```

That row carries an event-log GUID value, classification, material, task, planned interval, and recorded schedule outcome. Its `Resource` text includes `#5715`, which matches an IFC STEP line named `liftputvloer`, but STEP line numbers are file-local references rather than durable global identity. Because the row's GUID is absent from the retained IFC, this package does **not** yet prove a stable design-model-to-outcome join. `On time`/`Too late` is also not proof of complete physical conformance, quality, safety, or approval.

Note honestly: 3,505 of 7,166 rows have a **blank** outcome. The verification is incomplete, and the dataset README itself warns *"Some files contain some errors and therefore have to be treated carefully."*

## BCF issues — what they are and are NOT

All 6 topics, verbatim from `markup.bcf`:

| Type | Status | Author | Created | Title |
|---|---|---|---|---|
| Error | Open | SvS | 2016-04-21 | 04 Zink and Type Dak |
| Error | Open | SvS | 2016-04-21 | Intersections Between Door and Slab |
| Error | Open | SvS | 2016-04-21 | (B) Covering.1.294 … are inside each other |
| Error | Open | SvS | 2016-04-21 | (B) Building Element Part.3.211.1 … are inside each other |
| Error | Open | SvS | 2016-04-21 | (B) Covering.1.157 (04 Zink) … are inside each other |
| Error | Open | SvS | 2016-04-21 | (B) Covering.3.136, Covering.3.41 and Roof.3.1 … are inside each other |

**These are automated clash/quality findings, all `Open`, all authored by one initials-only actor (`SvS` — the thesis author), all on one date.** They are *not* the project's real change-approval workflow. Claiming otherwise would be false: there is **no disposition, no approver, no closure** in this file.

## Honest limits

1. **Excluded from the active target.** This is Archicad / Solibri / Tekla BIMsight / Synchro — **openBIM, not Autodesk**. It cannot supply, substitute for, or close any missing layer in the Revit/Dynamo/Forma/Autodesk Construction Cloud search.
2. **No authority layer.** No signed approval, no named decision-maker, no change-order record, no permit or client sign-off. The BCF issues are research artefacts.
3. **No generative-design layer at all.** Nothing here shows option generation or option selection.
4. **Verification incomplete** — 49% of event-log rows have a blank outcome.
5. **Cross-file identity is unproven** — no event-log GUID was found in the retained IFC. The log may derive from a later planning-enriched/exported model, but that relation is not established by the retained package.
6. Additional dataset content not retained here (native Archicad PLA, point clouds, drone imagery, Synchro as-planned weekly models, subcontractor models, planning XML/PDF) exists in the same public repo and can be pulled if a later non-Autodesk control needs it.

## Boundary

Retained for research evaluation under the data owners' stated academic-use permission. This does not select a Stage 6 domain, does not satisfy the Autodesk-ecosystem search target, and proves no NEXA capability. All storage inside `D:\personal project\NEXA-4`.
