# Stage 7 frozen source-folder/index baseline

**Status:** C2 FROZEN CANDIDATE BASELINE  
**Frozen:** 11 August 2026  
**Corpus manifest:** `evidence/stage-7/source-custody/C2-CORPUS-MANIFEST.csv`

## Participant-facing boundary

This index is a neutral navigation aid. It identifies documents, revisions and likely
sections; it is not an answer key and does not say whether a requested conclusion is
true. The same index bytes must be available in both the source-folder baseline and
NEXA conditions.

It is not a truth-author discovery scope. The clean-context truth author must complete
a full-source coverage pass before receiving this index, then demonstrate units beyond
the explicitly named locators under the C3 authoring protocol.

The measured baseline is only the frozen source-folder/index workflow. It is not
CATIA, EDMS, an employer toolchain or an incumbent engineering process.

## Semantic source documents

| ID | Document identity | PDF pages | Neutral navigation locator |
|---|---|---:|---|
| S01 | `HP-2-ASED-TN-0113`, issue 2.1, 15 February 2006 | 63 | PDF p.2: revision identity; pp.53-55: harness source documents and CATIA/routing context |
| S02 | `SPIRE-RAL-PRJ-001079`, issue 9.0, 16 May 2006 | 33 | PDF p.1: identity/approvals; PDF p.9 (printed p.8): NCR rows around 0896 and 0941 |
| S03 | `SCI-PT/09884`, 27 September 2001 | 3 | pp.1-3: IID release/change process and approval routes |
| S04 | `HP-2-ASED-MN-0970`, 11 May 2005 | 10 | PDF p.1: meeting identity; PDF p.3: configuration and NCR/RFW status |
| S05 | `HP-2-ASED-MN-1012`, 15 July 2005 | 12 | pp.2-8: reports, actions and test preparation; p.10: schedule and conclusion |
| S06 | `HP-2-ASED-MN-1018`, 19 July 2005 | 6 retained PDF pages | p.1: identity/summary; pp.3-5: test records, NCR review and open work |
| S07 | `HP-2-ASED-IC-0016`, issue 2.1, 3 August 2006 | 666 | p.1: signed cover; p.2: issue/change history; p.3: contents; later pin-allocation tables by connector/bundle |
| S08 | `HP-2-ASED-TN-0124`, issue 2.0, 17 July 2006 | 325 | p.2: issue history; p.9 (printed p.7): column definitions; pp.198 onward: SPIRE Annex 3 tables |
| S09 | `HP-2-ASED-ID-0081-01`, issue C | 2 | sheets 1-2: released CVV external harness drawing and drawing-change information |
| S10 | `HP-2-ASED-ID-0081-01`, issue E | 2 | sheets 1-2: later released drawing and drawing-change information |

All paths, lengths and SHA-256 values are in the frozen CSV manifest. Printed page
labels and PDF page positions are both recorded where they differ.

## Exchange-only fixtures

`X01-X04` are the four SPIRE Annex 3/4 legacy `.xls` attachments listed in the frozen
manifest. They are reserved for C6 spreadsheet import/loss tests. They are not a
hidden semantic answer source and are not part of the participant task baseline unless
the sealed task specification explicitly makes the same workbook available in both
conditions.

## Allowed baseline tools

- read-only access to these frozen source bytes, this index and the CSV manifest;
- ordinary PDF and legacy-spreadsheet viewers selected and versioned before C9;
- operating-system file browsing, file-name search and document text search;
- participant-created notes and copy/paste during the timed task; and
- only the frozen facilitator clarifications.

## Prohibited baseline aids

- NEXA or another semantic/retrieval assistant;
- web search, unstated external knowledge or files outside the frozen package;
- a prepared answer, evidence panel, truth row, expected result or forbidden-answer
  list;
- facilitator research, coaching or task substitution; and
- any write to a source document or external engineering system.

Viewer identities, workstation configuration, folder presentation, search facilities,
task packet and answer form remain C5/C8/C9 seal items. Timing cannot begin until they
are identical or explicitly controlled across participant conditions.
