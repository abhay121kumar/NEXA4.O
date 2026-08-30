# Recorded-reality Run 2 semantic correction proposal v1.1

**Status:** PROPOSED — NOT FROZEN — NOT A CLOSURE  
**Date:** 23 August 2026  
**Scope:** Run 2 only; Stage 10 and later stages remain blocked

## Why a correction is required

The v1.0 mechanical verifier proves file identity, exact quote location, scan counts and
corpus composition. It does not prove that a predicate follows from its quote or that a
keyword scan exhausts a semantic category. Independent adversarial audit demonstrated
that an opposite predicate attached to a true quote still passes.

## Assertions retained for independent semantic review

R2A-001 through R2A-008 remain candidate `SUPPORTED` assertions because their
predicates materially restate their exact quotations and retain appropriate
source/time limitations. They are not promoted by this proposal; the independent
reviewer must still judge the predicate-to-evidence relationship.

R2A-011 remains candidate `LEGAL_ACCESS_STATUS_UNDETERMINED`. The corpus contains no
admitted access-status authority, so neither permission nor restriction can be
established.

## Required correction to R2A-009

### v1.0 overclaim

> design-grade engine data ... is not present in the approved three-source corpus

Three regular expressions cannot prove absence of the semantic category
“design-grade engine data.”

### v1.1 bounded assertion

- **Status:** `UNDETERMINED`
- **Subject:** presence of design-grade engine data in the approved corpus
- **Predicate:** cannot be established by the declared scans; the scans establish only
  zero occurrences of the named drawing/blueprint, bounded CAD/3D-model/digital-twin,
  tolerance and dimensional-specification expressions.
- **Promotable measured fact:** the exact regexes and their per-source hit counts.
- **Not promotable:** absence of design-grade data as a category or outside the corpus.

## Required correction to R2A-010

### v1.0 overclaim

> an existing virtual working design model ... is not recorded in the approved corpus

A scan for only `virtual model|virtual engine`, plus PDF/HTML MIME composition, cannot
exclude descriptions using other words or references to external artifacts.

### v1.1 bounded assertion

- **Status:** `UNDETERMINED`
- **Subject:** whether an existing virtual working design model of the purpose subject
  is established by the approved corpus
- **Predicate:** remains undetermined; the approved corpus contains zero occurrences of
  the two declared phrases and consists of two PDFs and one retained HTML response,
  but those observations do not establish semantic absence.
- **Promotable measured fact:** exact phrase-scan counts and corpus MIME composition.
- **Not promotable:** model non-existence, model absence from the wider world or a
  purpose-to-reality gap.

## Acquisition-provenance gate

Before v1.1 can be frozen, the owner must answer one factual custody question:

> Did you personally download R2-S01 and R2-S03 from the exact approved URLs in your
> browser and save those exact files into the D-drive custody directory, as the custody
> manifest claims?

If `YES`, preserve the owner's exact words, date, scope and the two existing hashes in
an append-only receipt. If `NO` or `UNSURE`, the retrieval method remains
`UNVERIFIED`; the bytes may be reviewed as retained local artifacts, but exact-URL
owner acquisition cannot be claimed.

## Independent review required before closure

After the provenance answer and a frozen v1.1 assertion package, the independent
reviewer checks only Run 2:

1. R2A-001–R2A-008: does each predicate follow from the cited quotation and boundary?
2. R2A-009/R2A-010: do the corrected `UNDETERMINED` statements avoid semantic absence
   claims?
3. R2A-011: does the corpus composition support only legal/access indeterminacy?
4. Do source identity/time/variant limitations remain visible?

Only after that reply may the owner close Run 2. Stage 10 then receives a separately
frozen corrected question; no downstream stage inherits the invalidated v1.0 gap.

