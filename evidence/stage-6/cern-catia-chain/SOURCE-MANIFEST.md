# Stage 6 — CERN CATIA-class ecosystem chain (in progress)

**Retrieved:** 10 August 2026 · all files fetched over HTTPS from public URLs · no login, no account
**Programme:** CERN LHC / HL-LHC — a real CATIA + PLM mechanical engineering environment (CATIA managed by SmarTeam, drawings in CDD, records in EDMS; PLM now migrating to ARAS Innovator)
**Status:** CANDIDATE EVIDENCE, chain **incomplete** — see "Missing layers". Not an approved Stage 6 decision.
**Custody:** files retained unmodified; SHA-256 is the identity.

---

## Why CERN

CERN is the strongest public CATIA-class environment: mechanical CAD is CATIA, drawings are controlled in CDD, engineering data in EDMS, and changes go through a formal ECR→ECO process with named authority. Because CERN is publicly funded, a meaningful part of this record is public.

## Retained files

| Layer | File | SHA-256 (16) | Bytes | What it proves |
|---|---|---|---|---|
| 4 — change request + authority | `ECR-LHC-TC-EC-0013-collimation.pdf` | `e153b6c61ea18167` | 1,544,109 | Real mechanical ECR (install TCLD collimators in IR7; replace a standard dipole with 11T magnets). Named preparers (R. Bruce, A. Mereghetti, S. Redaelli), ~35 named checkers, approvers **with authority roles**: "P. Collier (on behalf of the LMC)", "L. Rossi (on behalf of the HL-LHC project)". Rule printed on the form: *"When approved, an Engineering Change Request becomes an Engineering Change Order."* **Validity of this copy: DRAFT 0.1** |
| 4 — change request (current, 2026) | `ECR-LHC-XRP-EC-0020-roman-pots.pdf` | `2acad0ae950da88b` | 7,503,008 | HL-LHC CMS-PPS Roman Pots ECR rev 1.4, *"update released in spring 2026"* — live current process. References integration drawings `LHCLSXH_0009`, `LHCLSXH_0010`; CI responsibles M. Deile, J. Baechler, D. Druzhkin. **Validity of this copy: Draft** |
| 4 — change request (review stage) | `ECR-LHC-LE-EC-0005-draft-with-comments.pdf` | `79e7595b266049e4` | 790,973 | An ECR **with reviewer comments visible** — the deliberation layer itself, rarely public anywhere |
| context — ecosystem self-description | `CERN-new-PLM-platform-paper.pdf` (IPAC2023, **CC BY 4.0**) | `ae3584ce4cf70a9a` | 618,039 | CERN's own engineers describe the ecosystem: CATIA managed by SmarTeam, drawings in CDD, *"After the vendor announcement of SmarTeam being discontinued, it was decided to launch a PLM project"* → ARAS Innovator, digital thread, change items with history, dedicated CATIA connector |
| (extracted text for audit) | `*.txt` | — | — | pdftotext extractions of the above |

## The second live exhibit — this one is current and in the CATIA world

The IPAC2023 paper documents that **SmarTeam — the PLM that managed CERN's CATIA data for ~15 years — was discontinued by its vendor (Dassault)**, forcing CERN to build a new platform and migrate millions of documents. Same shape as EAGLE (June 2026) and LOTAR: the record had to be rescued from the tool. This is a 2023 CERN statement about the CATIA ecosystem itself, not a 2013 anecdote.

## Missing layers — the chain is NOT complete

| Missing | Why | Next lead |
|---|---|---|
| **Released-validity ECR** | All three retained copies say DRAFT (public PDFs mirror pre-approval versions; released versions live in EDMS behind SSO) | EDMS document 1973028 is the released record; check public visibility per-document |
| **Public CATIA drawing with title block / revision table** | CDS blocks scripted downloads (Anubis bot-check); CDD access rights vary per drawing | `LHCLSXH_0009/0010` via EDMS; CDS record 1068844 (Layout Drawings of the LHC Collider) via browser |
| **BOM / manufacturing record** | CERN MTF (Manufacturing and Test Folder) is referenced publicly but folders are internal | LHC magnet test reports on CDS; MTF papers |
| **Test/verification for the changed item** | not yet searched for the TCLD/11T items | 11T magnet + TCLD collimator test papers (likely public on CDS/IPAC) |

## Added 10 August 2026 — retrieved by Nandha via browser (CDS blocks scripted downloads), moved to project and verified by agent

| Layer | File | SHA-256 (16) | Bytes | What it proves |
|---|---|---|---|---|
| context — CERN's own problem statement | `CERN-TS-2008-012-plm-integration-problems.pdf` | `2D7B649EB9CA4898` | 214,746 | Verbatim: *"The excessive number of tools creates confusion"* · *"Engineering change requests (ECR) and the subsequent approvals are not sufficiently visible"* · *"Loss of control when drawing approved"* · *"Approval of too many drawings simultaneously"* — CERN naming NEXA's target problem in its own CATIA/SmarTeam environment |
| drawing-control law | `CDD-drawing-directory-manual-est-96-004.pdf` | `EB86C4E4962EC379` | 287,057 | CERN Drawing Directory manual: archive → approval cycle; *"the control of a drawing is simply a 'signature'"*; creation/control/approval/retrieval lifecycle for all CERN drawings |
| (extracted text for audit) | `*.txt` of both | — | — | pdftotext extractions |

Custody note: files downloaded by Nandha (signed-in browser session, 10 Aug 2026) from `cds.cern.ch/record/1151312` and `cds.cern.ch/record/322384`, moved unmodified from `C:\Users\Lenovo\Downloads` into this folder; headers verified `%PDF` by agent before hashing.

## Added 10 August 2026 — the 11T reversal: test evidence overturning an approved change

The retained ECR `LHC-TC-EC-0013` (2018) approved replacing standard dipoles with 11T magnets plus TCLD collimators. What happened next is fully public, and it is the strongest possible material for NEXA: **an authorized change that reality overturned, with the history preserved**.

| Chain step | File | SHA-256 (16) | Bytes | Evidence |
|---|---|---|---|---|
| test evidence (early demonstrator) | `11T-dipole-experimental-results-arxiv-1401.3958.pdf` | `CEFD8540BBC38F96` | 1,639,255 | experimental results and analysis of the 11T Nb3Sn DS dipole, incl. performance degradation after a thermal cycle |
| authority reversal (2021) | `CMAC-17th-review-11T-decision-2021.html` | `7842FC5B337E83A9` | 35,535 | CMAC review, 11 March 2021: *"some magnets have shown to exhibit erratic quenches close to nominal current which may point to a performance degradation driven by thermo-mechanical effects"* → *"the decision not to install the 11T units during LS2 and to launch an in-depth program to understand the root causes"*; CMAC advice: *"no change to the 11 T program or approach to collimation should be made before the end of 2022"* |
| final outcome (2025 review) | `LHC-operation-HL-upgrade-arxiv-2505.03535.pdf` | `4D468AE99E6056C4` | 7,908,970 | line 549-551 of extracted text: *"The current setup with crystal collimators in IR7 therefore has proven to be an adequate upgrade path for the moment, confirming the decision to **descope the installation of 11 T dipole magnets and dedicated DS collimators in IR7**."* |

**The complete public arc, all retained here:**

```text
2018  ECR LHC-TC-EC-0013: install TCLD, replace dipoles with 11T magnets
      (named preparers, ~35 checkers, approvers on behalf of LMC / HL-LHC project)
2014- test evidence: thermal-cycle degradation, erratic quenches near nominal current
2021  CMAC review: DO NOT install in LS2; root-cause programme launched
2025  confirmed descoped; a different solution (crystal collimators) adopted
```

This is the scenario NEXA's record model exists for: the 2018 approval is not "wrong" and must not be deleted — it was the correct decision on the evidence of 2018. The 2021 reversal and 2025 descope are later authority decisions on later evidence. A tool-centric record overwrites; the honest record keeps all three states with their dates, evidence and authorities. **No composed fixture could be built this well — and it is all real.**

## Still to retrieve / failed scripted downloads

- **Layout Drawings of the LHC Collider** (`cds.cern.ch/record/1068844`, report CERN-TS-2004-011, 2 pages, EPAC'04): record page confirmed by Nandha; PDF not yet saved. Note: this is a **paper about producing layout drawings from CDD/CATIA**, not the drawings themselves — useful context, not the missing drawing layer.
- `cds.cern.ch` direct file URLs return an Anubis bot-challenge HTML page (7,517 B) to scripts; browser download works. One unrelated CERN thesis was downloaded in error and deleted.

## Comparison with the LIGO chain (`../ligo-hepi-pier-chain/`)

| | LIGO (deferred generic case) | CERN (active CATIA case) |
|---|---|---|
| Tool ecosystem | Altium (electronics) | **CATIA + SmarTeam/CDD/EDMS (mechanical — the target ecosystem)** |
| Native CAD public | **yes** (Altium source) | not yet (CATIA models internal; drawings partially public) |
| Change record | DCN, approvals partly blank | ECR with named authority roles; public copies are DRAFT validity |
| Authority process law | ECR/DCN process docs public | ECR→ECO rule printed on every form; PLM paper describes workflow |
| Currency | change from 2012 | **ECR updated spring 2026 — live** |

## Boundary

These files show CERN's CATIA-class change process and its own description of the fragmentation NEXA targets. The chain lacks a released ECR, a public drawing, BOM and test evidence for one changed item; no claim of a complete chain is made. Nothing here selects a domain or approves Stage 6. All work inside `D:\personal project\NEXA-4`.
