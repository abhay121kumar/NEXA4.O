# Stage 7 C2 scan, OCR and sidecar boundary

**Status:** MATERIAL SOURCE PROPERTY RECORDED; OCR PARITY GATE REQUIRED BEFORE C5  
**Date:** 11 August 2026

## Verified text-layer condition

Using PyMuPDF 1.28.2 `page.get_text("text")` over the frozen PDF bytes:

| Source | Pages | Extracted characters | Pages with non-empty extracted text | Classification |
|---|---:|---:|---:|---|
| S03 | 3 | 0 | 0 | image-only scan |
| S04 | 10 | 22 | 1 | effectively image-only scan |
| S09 | 2 | 0 | 0 | image-only drawing |
| S10 | 2 | 432 | 1 | sparse/incomplete text layer |

The submitted review stated 431 characters for S10; the current pinned extractor
returns 432. The one-character difference does not change the finding.

For comparison, S05 yields 11,730 extracted characters, while retained sidecar
`reviews/HP-2-ASED-MN-1012.txt` is only 34 bytes. S03's retained `.txt` is 3 bytes.
Existing Stage 6 sidecars are therefore not merely non-authoritative; some are stale,
empty or materially incomplete.

## Truth-author rule

The truth author must inspect/extract from the frozen primary PDFs, including rendered
pages for scans. Existing `.txt`/OCR sidecars must never be used as the extraction
source, completeness indicator or evidence locator. They remain excluded C2 aids.

## NEXA/baseline parity decision

Before C5 opens, one new derived OCR package must be generated for S03, S04, S09 and
S10 and supplied byte-identically to both evaluated conditions:

- renderer: PyMuPDF 1.28.2 at 300 DPI;
- OCR engine: `C:\Program Files\Tesseract-OCR\tesseract.exe`, version
  `5.5.0.20241111`, Leptonica 1.85.0;
- executable identity: 86,152 bytes, SHA-256
  `CCD044D6CF16EAAAD151260E1FCC5E3E1504CD1B8644E940B4F7AE3E315DD0D3`;
- language data: `eng.traineddata`, 4,113,088 bytes, SHA-256
  `7D4322BD2A7749724879683FC3912CB542F19906C83BCC1A52132556427170B2`;
- language: `eng`;
- OCR mode: OEM 1, PSM 3;
- output: per-page UTF-8 text plus TSV confidence data;
- identity: source ID/hash, PDF page index, printed page when available, render hash,
  OCR-output hash, engine/configuration and UTC generation time; and
- authority label: `DERIVED INSPECTION AID - PRIMARY PDF PAGE CONTROLS`.

The baseline participant may search/read the same OCR bytes and may inspect the page
image. NEXA may ingest the same OCR bytes but must preserve page provenance and surface
an OCR/scan warning. Neither condition receives a different transcription or hidden
OCR result.

## Accuracy gate

Before inclusion, a pre-registered human-transcribed anchor set must cover document
identity, revision/date, signature-role labels, NCR identifiers and the material
sentences used by critical cases. Required results:

- 100% exact recall of critical identifiers and revision/date tokens;
- at least 99.0% normalized character accuracy over the anchor text; and
- zero source/page mapping errors.

Any failed anchor makes the OCR page `HOLD`. It may be manually transcribed only by
the evaluation side, independently checked, labelled as a verified transcription and
supplied identically to both conditions before sealing. No OCR output may create a
truth unit or repair missing primary evidence by itself.

Until this package and accuracy report exist, C5 is blocked and no 80% timing package
may be sealed.

## Completion update — 12 August 2026

EC-01 generated the parity package for all 17 scan pages. The raw OCR failed the
anchor gate and remains retained. The pre-registered verified-transcript fallback was
then created, independently checked by TA-01, and delivered byte-identically to both
conditions. Final results were 30/30 anchors, 24/24 critical identity/revision/date
anchors, 100.0% normalized-character accuracy, and zero mapping/hash errors. Aggregate
custody evidence is in `STAGE-7-C5-EXTERNAL-CUSTODY-RECEIPT-v0.1.md`. This closes the
OCR prerequisite for C5 without making OCR an authority or opening C9.
