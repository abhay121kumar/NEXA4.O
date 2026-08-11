# Herschel/SPIRE NCR and released-baseline evidence

**Status:** independently verified, bounded evidence set  
**Retrieved and reviewed:** 10 August 2026  
**Source boundary:** public ESA Herschel Science Archive legacy tree, no login  
**Question:** can a named SPIRE harness NCR be followed into an authorized released baseline and later verification evidence?

## Corrected result

- NCR `HP-121432-ASED-NC-0896` and NCR `HP-121432-ASED-NC-0941` are present in the digitally signed V9 nonconformance register.
- NCR `0941` is also named in the change log of released EICD `HP-2-ASED-IC-0016`, issue 2.1. The issue-2.1 cover carries handwritten approvals for preparation, checking, product assurance, configuration control, and project management.
- NCR `0896` is named in the signed 11 May 2005 test-readiness review as open, non-blocking for the warm-unit integration test, and required to be resolved before the later system functional test. The signed 15 July 2005 review says no identified open NCR blocked SIH mating or the functional test, but it does not state the individual closure decision for `0896`.
- `SCI-PT/09884` is a three-page signed IID release-and-approval instruction. It defines the approval route and the meaning of approval; it is not minutes approving the April 2005 NCRs.
- NCRs `0995` and `0999`, the original NCR disposition forms, and released drawing issue D were not found in the public archive search. “Not found publicly” must not be rewritten as “confirmed non-public.”

## Principal retained sources

| Local file | SHA-256 | Bytes | Verified use |
|---|---|---:|---|
| `NCR-status-V9-latest.pdf` | `EE659B0FEBCD9515BA7940E1D06AE2E008825261EE53CAE8D295B718C1822806` | 434,346 | Signed register containing NCRs `0896` and `0941`, their titles, dates, affected harness class, and register-level disposition text. |
| `IID-APPROVAL-SCI-PT-09884.pdf` | `FFC6DCDCC431041320B7F98F76C360221F0CEF061F2E401F66862A7305ACBF08` | 408,374 | Three-page signed instruction establishing the IID baseline and change/approval process; not a target-NCR approval record. |
| `reviews/HP-2-ASED-MN-0970-TRR-11MAY05.pdf` | `67C7F37D6069ABE49B00E503DA8D117F1C4B1DCA18ACCE48A6A58B1134DFA4B2` | 1,530,814 | Signed readiness review naming NCR `0896`, its then-open state, and the required resolution boundary. |
| `reviews/HP-2-ASED-MN-1012.pdf` | `5223DBF531546DECED5BEF8F607FBFBF9600536FBE7F9AE4D36657C7E7774F20` | 382,204 | Signed/digitally signed 15 July 2005 PTR/TRR: named open NCR set, approved procedures, authority roles, and decision that no identified NCR blocked mating/test. |
| `HP-2-ASED-MN-1018-SPIRE-SIH-ELECTRICAL-INTEGRATION-PTR.pdf` | `EF74F4D045ABF155471FFDF53FB2D8333906E147A85EBDB3C3877B83E151A892` | 186,610 | Post-test review reporting successful SIH mating/warm functional testing within its stated scope. |
| `interface-control/HP-2-ASED-IC-0016_2_1.pdf` | `1FC02A8A3324F64B7727DA986E57544C446CE22A166CD9DDBDE273BA4650FD57` | 3,296,926 | Signed released EICD. Its change log states that issue 2.1 implements NCR `0941` and updates the PFM/EQM SPIRE pin allocation. |
| `HP-2-ASED-TN-0124-ISSUE-2.0.zip` | `39FC53136A1E827C223E42733934DBED980A3952B0713A0AF1B12B561B1B4B74` | 3,622,346 | Controlled verification package with the technical note and source spreadsheets. |
| `HP-2-ASED-TN-0124-ISSUE-2.0/HP-2-ASED-TN-0124_issue_2_0.pdf` | `766FADA220212C299FE3E4D7F672819EA670ADEEE6E68BF939478858A2500FE4` | 1,574,204 | Issue 2.0, 17 July 2006: CATIA-length prediction, as-built length, manufacturer measurement, and ASED/IDAS measurement for the instrument harnesses. |
| `released-drawings/HP-2-ASED-ID-0081-01_C.pdf` | `AB65265CA3492B0A219D5B8D33C99C50902CE563649F7F160ACADC033A3BB209` | 1,228,617 | Released issue-C CATIA-derived CVV external harness drawing and B-to-C drawing change list, dated 16 March 2005. It predates NCR `0896`. |
| `released-drawings/HP-2-ASED-ID-0081-01_E.pdf` | `6B64A271F5A8557A8DCE8CD0BF4035FE3D2857502AABA47811CF8B02C4AE90B1` | 800,164 | Later released issue-E CVV external harness drawing and D-to-E change list. Public issue D was not found, so this does not prove which drawing edit implemented NCR `0896`. |

Selected text extracts and extracted source spreadsheets are retained as inspection aids. Disposable page renders, failed empty extracts, and hash-identical duplicate PDFs were removed on 11 August 2026; see [`../../../CLEANUP-RECORD-2026-08-11.md`](../../../CLEANUP-RECORD-2026-08-11.md). Inspection aids do not add authority beyond the retained primary files.

## Exact evidence chains

### NCR 0941 — exact released-baseline link

1. The signed V9 register identifies `HP-121432-ASED-NC-941` as a Major SIH SVM-internal double-pin allocation nonconformance dated 11 April 2005.
2. EICD `HP-2-ASED-IC-0016` issue 2.1 says it implements `HP-121432-CASA-NC-0941` and describes the same “Pin 7 Bundle C3” defect for PFM and EQM.
3. The issue-2.1 cover is signed by the preparer, checker, product-assurance representative, configuration controller, and project manager. This is release authority for the revised interface baseline, not merely an engineer’s proposal.
4. The later verification package records CATIA-derived lengths, as-built lengths, and measured electrical values across the SPIRE harness configuration.

This is an exact `NCR identity -> released controlled design` link and a subsystem-level `released design -> measured verification` link. The retained evidence does not isolate a single signed test row that explicitly says “this row closes NCR 0941.”

### NCR 0896 — bounded temporal link only

1. The signed register identifies the C4-to-C9 pin-47 connection defect.
2. The signed 11 May 2005 TRR says it was open, did not affect the warm-unit test, and had to be resolved before the later system functional test.
3. The signed 15 July 2005 TRR lists the then-open NCRs and concludes that no identified open NCR blocked SIH mating or the functional test; `0896` is absent.
4. The post-test review reports successful mating and functional testing.

It is reasonable to infer that `0896` ceased to be a blocking precondition before the later test. It is not valid to infer its exact disposition, approver, drawing revision, or closure date without the missing NCR form or issue-D change record.

## Official source locations

- [V9 NCR register](https://archives.esac.esa.int/hsa/legacy/ADP/SPIRE/SPIRE_docs/SPIRE_Internal_Documents/001079_PRJ_RAL_NCR_Status_Report/SPIRE-RAL-PRJ-001079-V9%20NCR%20Status.pdf)
- [IID approval instruction SCI-PT/09884](https://archives.esac.esa.int/hsa/legacy/ADP/SPIRE/SPIRE_docs/SPIRE_Internal_Documents/000972_IID_Approval_27Sep01/SCI-PT%2009884.pdf)
- [11 May 2005 TRR](https://archives.esac.esa.int/hsa/legacy/ADP/SPIRE/SPIRE_docs/SPIRE_Internal_Documents/002450_MOM_AST_TRR%20for%20SPIRE%20Warm%20Units%20EI_11May0505/HP-2-ASED-MN-0970.pdf)
- [15 July 2005 PTR/TRR](https://archives.esac.esa.int/hsa/legacy/ADP/SPIRE/SPIRE_docs/SPIRE_Internal_Documents/002491_MOM_AST_WU_EI_PTR_SIH_EI_TRR/HP-2-ASED-MN-1012.pdf)
- [SPIRE SIH electrical-integration PTR](https://archives.esac.esa.int/hsa/legacy/ADP/SPIRE/SPIRE_docs/SPIRE_Internal_Documents/002466_MOM_AST_SIH-Elec-Int-PTR/HP-2-ASED-MN-1018%20-%20SPIRE%20SIH%20El%20Int%20PTR.pdf)
- [EICD releases, including issue 2.1](https://archives.esac.esa.int/hsa/legacy/ADP/SPIRE/SPIRE_docs/SPIRE_Internal_Documents/002178_AST_DOC-EPLM_SPIRE_SIH_ICD_PFM/)
- [PFM cryo-harness verification package](https://archives.esac.esa.int/hsa/legacy/ADP/SPIRE/SPIRE_docs/SPIRE_Internal_Documents/002730_NOT_AST_PFM_Cryo-Harness_Verification_SIH/HP-2-ASED-TN-0124_2_0.zip)
- [Released PFM cryo-harness drawings](https://archives.esac.esa.int/hsa/legacy/ADP/SPIRE/SPIRE_docs/SPIRE_Internal_Documents/002439_AST_DWG_Herschel_PFM_Cryo-Harness_HP-2-ASED-ID-0081-01to10/)

## Follow-on search, 11 August 2026 — three narrow targets

Targets: (1) NCR `0941` original disposition/closure record; (2) a pin-specific test tied to `0941`; (3) drawing issue D of `HP-2-ASED-ID-0081-01`.

**Outcome per target:**

| Target | Outcome |
|---|---|
| 1. `0941` disposition/closure | **NOT FOUND.** The public NCR-governance records retained below disposition *other* NCR families (EQM 1083–1812; FM 3204–4299). `0941` appears in none of them |
| 2. Pin-specific test tied to `0941` | **NOT FOUND** (unchanged) |
| 3. Drawing issue D | **NOT FOUND in the searched archive.** The inspected drawing folder supplied issue-C sheets 01–10 and issue-E sheets 01–05, 09 and 10; absence from that folder is not proof that issue D is non-public everywhere |

**New evidence gained while failing those targets — the NCR-governance mechanism itself, public:**

| File | SHA-256 | Bytes | What it is |
|---|---|---|---|
| `closure/NRB-telecon-open-NCRs-MN-1219.pdf` | `5E3F16B3D4B876596AB50FCD3AD68E9BB59E53A30FBB9B067F7ECF130A11E75D` | 347,773 | **Nonconformance Review Board telecon minutes** on open SPIRE EQM NCRs — names `ASED-NC-1083, 1248, 1297, 1340, 1375, 1662, 1688, 1800…` — the disposition mechanism in action (text-readable) |
| `closure/NCR-washup-MN-1379.pdf` | `AC2C30340642FC02C78285C9C6EFE78223C29D3DDE1C4B59A8E46DF5A7B54BD5` | 875,837 | **SPIRE NCR Washup**, 27.07.07, EADS Astrium minutes HP-2-ASED-MN-1379, chairman D. Hendry; participants incl. E. Sawyer (RAL, by phone) and U. Gageur (ESA); covers NC-3204…4299 (scanned; OCR text retained) |
| `closure/NCR-review-10Sep07-MN-1398.pdf` | `8DFD553D77343B2F5992597859811FD4F4D1C464669AE52B913E909ED9511038` | 797,326 | SPIRE NCR Review minutes (scanned; OCR retained); covers NC-1672…3271 |
| `closure/NCR-review-12Oct07-MN-1416.pdf` | `3085D4DE5D7B06CEA6732AFBF2B414E4E614D63EDE71DAB0E26F143400326B36` | 943,931 | SPIRE NCR Review minutes (scanned; OCR retained); covers NC-1672…3273 |
| `released-drawings/HP-2-ASED-ID-0081-01_E.pdf` | `6B64A271F5A8557A8DCE8CD0BF4035FE3D2857502AABA47811CF8B02C4AE90B1` | 800,164 | Issue-E sheet 01; Drawing Change List, Issue E vs Issue D |
| `released-drawings/HP-2-ASED-ID-0081-02_E.pdf` | `E4179396E2303AEA186F92CC56EDF4324F49632559495128F52EB0681B9BEADF` | 739,501 | Issue-E sheet 02; Drawing Change List, Issue E vs Issue D |
| `released-drawings/HP-2-ASED-ID-0081-03_E.pdf` | `563566A1A773E119A013D5A55578EDABED30BCF7F41B2B0FCD9B3C421B375AA4` | 653,081 | Issue-E sheet 03; Drawing Change List, Issue E vs Issue D |
| `released-drawings/HP-2-ASED-ID-0081-04_E.pdf` | `F23CC000C553C51C4505D59BF814EE52E10A5B1B5565A863FEA652D7EB1B1E8E` | 742,307 | Issue-E sheet 04; Drawing Change List, Issue E vs Issue D |
| `released-drawings/HP-2-ASED-ID-0081-05_E.pdf` | `AA96122F83A8178E02B725F4AA8CE0062668951A8EFB6D0625EE62527CD9EEFD` | 774,566 | Issue-E sheet 05; Drawing Change List, Issue E vs Issue D |
| `released-drawings/HP-2-ASED-ID-0081-09_E.pdf` | `6CF887AE70D55BAFA8CC84BF1EDF8F81ADF7D7DC4B3EE2BD042BDCED3CC8C3BB` | 651,500 | Issue-E sheet 09; Drawing Change List, Issue E vs Issue D |
| `released-drawings/HP-2-ASED-ID-0081-10_E.pdf` | `BBA9DEB4B3E339F4EF8D07E65F324237FC5D44986AB0F682291E5EDBB8D2B61D` | 471,828 | Issue-E sheet 10; Drawing Change List, Issue E vs Issue D |
| `closure/*-OCR.txt`, `drawings-E/*.txt` | — | — | Retained OCR/pdftotext inspection aids; authority remains with the PDFs |

**The one directly NEXA-relevant find:** every issue-E sheet's Drawing Change List records per-edit rows with grid coordinates and NCR attribution, verbatim:

```
main view  updated  C/D 14   PACS re routing acc. HP-2-ASED-NC-1772
main view  updated  E/F 3    LOU Baffle Harness implemented
```

That is a released CATIA drawing publicly stating *which grid location changed and which NCR caused it* — the `NCR → exact design edit` link class, demonstrated in this exact drawing set, albeit for NCR `1772` (PACS rerouting), not for targets `0896`/`0941`.

**Method note:** the three 2007 minutes are image-only scans; they were OCR'd with local Tesseract via a project-local pymupdf install (`.tmp/pylibs`); nothing was installed or written outside `D:\personal project\NEXA-4`. OCR text is an inspection aid, not a source of authority.

## Boundary

This evidence supports the CATIA-world public-chain test. It does not select a Stage 6 domain, prove native CATIA-file custody, or prove a pin-specific retest/closure for NCR `0941` or `0896`. The three narrow targets remain open in the public record; further generic Herschel collection is not warranted.
