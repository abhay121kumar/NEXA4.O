# Stage 7 C2 corpus and baseline record

**Status:** C2 PASS — CANDIDATE CORPUS AND BASELINE FROZEN BY HASH  
**Date:** 11 August 2026  
**Execution state at C2 freeze:** no truth set, evaluated NEXA run or measured trial  
**Current note:** a later C3 candidate now exists in external custody; no evaluated
NEXA run or measured participant trial has occurred

## 1. Frozen package

C2 freezes 14 retained source files totalling 12,814,693 bytes:

- 10 semantic primary PDFs totalling 10,317,669 bytes; and
- 4 SPIRE-only legacy `.xls` exchange fixtures totalling 2,497,024 bytes.

The canonical machine-readable inventory is
`evidence/stage-7/source-custody/C2-CORPUS-MANIFEST.csv`. The canonical neutral
participant navigation aid is
`experiments/stage7/evaluation/corpus/SOURCE-INDEX.md`.

| C2 control artifact | Bytes | SHA-256 |
|---|---:|---|
| `evidence/stage-7/source-custody/C2-CORPUS-MANIFEST.csv` | 3,462 | `B4EE68A0BA3413D21680205E359BE7CD521B99E8A60EECCA953A137DB86728A6` |
| `experiments/stage7/evaluation/corpus/SOURCE-INDEX.md` | 3,906 | `DBC4CDC00A0BCA5E6B3719E5790B289C1A6CD8185418E8444E180C899423C249` |

The source files remain at their Stage 6 custody paths. C2 freeze is enforced by path,
byte length and SHA-256, not by making untracked duplicate binaries. A mismatch blocks
later use until explained and versioned. C9 must package or reference the same bytes
in a read-only sealed version.

## 2. Inclusion rule

The semantic corpus is the smallest retained set that jointly exposes:

- CATIA-derived harness context;
- NCR identity and register state;
- general approval/governance routes;
- the NCR 0896 time sequence across readiness and later test records;
- NCR 0941's link to a signed released EICD revision;
- later controlled verification tables; and
- two released drawing revisions needed to preserve the missing-intermediate-revision
  boundary without pretending the absent issue D was found.

The four exchange fixtures are restricted to SPIRE Annex 3/4. HIFI/PACS attachments
are outside the selected proof case.

## 3. Authority classes

| Class | Meaning | Permitted use |
|---|---|---|
| A1 | signed/released register, instruction, review record, interface control or drawing | primary evidence within the document's stated identity, time and scope |
| A2 | controlled technical or verification note | primary technical evidence within its stated configuration and limits; not independent closure authority |
| A3 | source workbook attached to the controlled verification package | exchange/fidelity fixture and technical source; not standalone approval or release authority |

Hash identity proves retained bytes only. It does not make every statement true,
upgrade a technical source into approval authority or prove that the public search was
exhaustive.

## 4. Explicit exclusions

The following retained material is outside the C2 evaluated source package:

- NCR status V1/V7 and EICD issues 1.0/redline/2.0: superseded comparison versions;
- EICD issue 3.0: a later out-of-scope revision that cannot replace the issue-2.1
  implementing record;
- TRR `HP-2-ASED-MN-0953`, interface meeting `HP-ASP-MN-3961`, the cryo-harness IIR,
  contextual ECR report and draft IQR proceedings: not required for the frozen four
  tasks and liable to add unrelated scope;
- 2007 NCR-board/washup/review minutes: governance-mechanism controls that do not
  contain the target 0896/0941 disposition records;
- issue-E drawing sheets 02-05, 09 and 10: useful broader drawing controls but outside
  the selected sheet-01 path;
- the ZIP container, source `.doc`, HIFI/PACS workbooks and other annex workbooks:
  redundant container/source or outside SPIRE scope;
- `.txt`, OCR and extracted-text files: inspection aids only, never independent
  evidence; and
- archive listings, manifests and research notes: custody/provenance records, not
  engineering truth sources.

Also absent—and therefore not silently treated as exclusions with known content—are
the original target-NCR disposition forms, drawing issue D and a pin-specific test
explicitly closing NCR 0941. C2 records them as missing evidence. “Not found in the
searched public archive” is not “confirmed non-public” and is not “never existed.”

## 5. Verification performed

- Recomputed SHA-256 and byte length for every included file: 14/14 resolved.
- Opened every included PDF with a local PDF parser: 10/10 opened and page counts were
  recorded.
- Visually inspected the key scanned/signed pages for the IID instruction, 11 May TRR,
  NCR register and EICD cover/change log.
- Confirmed exact neutral navigation locations for identity, revision, NCR rows,
  temporal review points, EICD change history and verification-table definitions.
- Confirmed all four `.xls` fixtures carry the legacy Compound File Binary signature
  `D0CF11E0A1B11AE1`; semantic import/loss testing is deliberately deferred to C6.
- Confirmed no evaluated output exists and no source was selected from NEXA answers.

### Material scan/text-layer property

The PDF-open check did not prove machine-readable text. A second audit with PyMuPDF
1.28.2 found S03 and S09 have zero extracted characters, S04 has only 22 characters,
and S10 has 432. These sources are image-only or have sparse/incomplete text layers;
they include authority/signature and released-drawing evidence material to the proof.

Existing Stage 6 sidecars are not safe substitutes. In particular, S05 yields 11,730
PDF-text characters while `reviews/HP-2-ASED-MN-1012.txt` is only 34 bytes; S03's
sidecar is 3 bytes. The truth author must extract/inspect the primary PDF, never these
stale sidecars.

`STAGE-7-C2-SCAN-OCR-AND-SIDECAR-BOUNDARY-v0.1.md` freezes the parity decision: before
C5, a pinned and accuracy-tested OCR package must be generated for S03/S04/S09/S10 and
supplied byte-identically to baseline and NEXA. OCR remains a derived inspection aid;
the primary page controls.

## 6. Baseline boundary

The baseline is exactly the frozen source-folder/index workflow described in
`SOURCE-INDEX.md`: same evidence bytes and neutral index, ordinary pinned viewers,
operating-system browsing/search and no NEXA, web search, hidden answer key, prepared
evidence panel or facilitator research.

Any future result may be described only as completion time versus this frozen
source-folder/index baseline. It must not be described as faster than CATIA, EDMS, an
incumbent process or engineering generally.

## 7. C2 verdict

`C2 PASS` because every included file resolves by path/length/hash, authority and
usage classes are explicit, exclusions and missing evidence are retained, the neutral
baseline is defined, the scan asymmetry has a mandatory pre-C5 parity gate, and the
search boundary is not represented as exhaustive.

This is an input-custody freeze, not the final C9 package seal. Any C2 source change
requires a versioned C2 amendment and affected downstream work must be repeated.
C3 may begin; C3-C12 remain unexecuted.
