# Stage 6 — CERN EDMS retrieved evidence (owner-retrieved, agent-verified)

**Retrieved:** 10 August 2026 by Nandha via signed-in CERN EDMS browser session (agent cannot reach EDMS — JavaScript app, separate session)
**Moved to project and verified by agent:** headers checked, contents listed, hashes recorded
**Status:** CANDIDATE EVIDENCE. Not an approved Stage 6 decision.

---

## Two of my earlier statements were WRONG. Corrected here.

| I said | Truth, proven by this retrieval |
|---|---|
| "No public CATIA drawing with title block" | **FALSE.** Two revisions of drawing `LHCLSXH_0010` retrieved, both with full title block AND revision table |
| "MTF manufacturing records are internal, never public" | **FALSE.** MTF description doc is `Public access`; heat-treatment records with real serial numbers, coil-control procedures, and an MTF/BOM presentation are all listed and many are `Released` |

## Retained files

| Layer | File | SHA-256 (16) | Bytes |
|---|---|---|---|
| 2/3 — drawing, released-TDR revision | `02-DRAWING-LHCLSXH_0010-v1.3.23-extracted-from-released-TDR.pdf` | `8c7507795f1edc78` | 169,540 |
| 2/3 — drawing, earlier revision | `02-DRAWING-LHCLSXH_0010-v1.3.5-extracted.pdf` | `292b96560de5d7fe` | 181,552 |
| 5 — 11T measurement report | `05-TEST-11T-collar-pack-measurements-1387744.pdf` | `cd60b2b19cd5a95c` | 1,077,956 |
| source container — released HL-LHC TDR V0.1 (Yellow Report) | `02-DRAWING-...-in-released-TDR-1833445.zip` | `a61a49ce88a5091b` | 286,058,894 |
| source container — cancelled layout update doc | `02-DRAWING-...-in-cancelled-layout-1687089.zip` | `156d0259f3db5876` | 2,440,974 |
| 3 — MTF (Manufacturing & Test Folder) description | `03-MTF-description-manufacturing-test-folder-307159.zip` | `a35aaf7c7caad0af` | 1,878,785 |
| context — survey/coordinate reference | `06-coord-points-reference-cancelled-1606587.zip` · `06-COORD_POINTS_REFERENCE.pptx` | `de1557c7b02a6d0a` · `fb78c5185c52f7ff` | 8,187,993 · 7,480,156 |

## The drawing title block — the layer I said didn't exist

From `LHCLSXH_0010-v1.3.5.pdf`, verbatim:

```
HL LHC LONG STRAIGHT SECTIONS                SCALE 1/75    CONTROLLED  APPROVED
DROITE DU POINT 5                            LHC\LSXH_0\LHCLSXH_0010
IND.  DATE        NOM/NAME                   MODIFICATION
AC    2015/11/05  S. Chemli                  Update Optics Version 1.2
AB    2014/10/16  C. Collazos Gonzalez       LAYOUT APPROVED HL_HLC_PLC_12 14/10/2014
CERN            NON VALABLE POUR EXECUTION / NOT VALID FOR EXECUTION      QAC
```

Note row `AB`: **"LAYOUT APPROVED HL_LHC_PLC_12 14/10/2014"** — approval by a *named committee* (HL-LHC Parameter and Layout Committee), *meeting number 12*, *on a date*, recorded **inside the drawing's own revision table**. That is drawing-level change authority, on the face of the drawing.

The later revision inside the released TDR carries a longer table:

```
AF 2017/07/17 D. Layouts                HC
AE 2016/11/07 D. Layouts                Update Optics Version
AD 2016/10/06 D. Layouts                Update Optics version
AC 2015/11/05 D. Layouts                Update Optics Version
AB 2014/10/16 C. Collazos Gonzalez      LAYOUT APPROVED HL...
```

Two retained revisions of the same drawing therefore show the revision table **growing over time** — the identity/revision layer, evidenced rather than described.

## Full lifecycle of the drawing, from the EDMS search Nandha ran

`LHCLSXH_0010` — "LSSR5 Machine HL-LHC 1507 LS3", author `D. Layouts`:

| Version | Status | Last modified |
|---|---|---|
| v.0 | Replaced | 2014-09-19 |
| v.AA – v.AJ (10 revisions) | Replaced | 2022–2025 |
| **v.AK** | **Approved** | 2026-04-16 |
| v.AL | In Preparation | 2026-04-16 |

~13 revisions, 2014 → 2026, with explicit lifecycle states. `LHCLSXH_0009` (the sibling drawing cited in our 2026 Roman Pots ECR) likewise shows **v.AJ Approved** and **v.AK In Preparation**.

## ECR approval lifecycle — including a REJECTION

From the same EDMS searches, `LHC-_-EC-0024` "HL-LHC ECR — WP2. New optic parameters since TDR V.0.1", authors GL. Arduini, R. Tomas:

| Version | Status | Date |
|---|---|---|
| v.0.2 | **Approval Rejected** | 2017-11-29 |
| v.1.0 | Obsolete | 2017-12-13 |
| **v.1.1** | **Approval Accepted** | 2017-12-13 |
| **v.1.2** | **Released** | 2018-02-23 |

**An ECR rejected, revised, accepted, then released — the complete authority decision cycle including a negative decision.** This is the layer-4 evidence that was missing from both the LIGO and earlier CERN material.

Other ECRs observed with lifecycle states: `LHC-K-EC-0041` (v0.9 Cancelled → v1.0 Released), `LHC-_-EC-0041` (Released), `LHC-_-EC-0031` (Released), `LHC-BPMQ-EC-0002` (Cancelled).

## MTF / manufacturing layer — partially public

The `MTF 11T` search returned 198 results. Notable, with statuses:

- `MTF` (307159 v.1) — **Public access** — retained here
- `11T MTF STATUS` (2008009 v.1) — In Work
- `11T Dipole Model 1in1 / 2in1 Drawing Folder` (LHC-MBHSP-DF-0003, LHC-MBHDP-DF-0001) — In Work, author "11T Team"
- **Heat-treatment records with real hardware serial numbers**, Released/Obsolete: `HCMBHSP003-CR000120`, `HCMBHSP003-CR000124`, `HCMBHSP003-CR000109`, `HCMBHSP258-CR000210/211/212/214`, `HCMBH_C022-CR000016`
- `11T-2 Magnet: 2m length model (MBHSP101) Mechanical Measurements` (1387744) — **Released** — the report retained here
- `2015-06-17-presentation-MTF-BOM-11T` (1577034) — Released — **MTF BOM for 11T**
- `Gestion des approvisionnements du projet 11T` (LHC-LBH-QA-0001, v0.2 Cancelled → v2.0 Released) — **procurement/supplier layer**
- Coil-control procedures `LHC-MBH_C-FP-0072 / 0073 / 0078` — many revisions across Cancelled / Approval Accepted / Obsolete / Released

## Confirmed boundary (recorded, not worked around)

`LHC-TC-EC-0013 v.1.0` (EDMS 1973028) — the 2018 TCLD/11T ECR — shows **`Released` · `CERN Internal` · `Access denied`**. The released version exists and is deliberately not public. No access request was submitted: we are not CERN staff and had no legitimate justification. The public draft copy already retained in `../cern-catia-chain/` carries the full content and named approvers.

## Boundary

Owner-retrieved under a personal CERN-linked login; retained for research evaluation only, not redistribution. Nothing here selects a domain or approves Stage 6. All storage inside `D:\personal project\NEXA-4`.
