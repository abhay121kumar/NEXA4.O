# Stage 6 evidence cleanup record — 11 August 2026

**Authorized scope:** `D:\personal project\NEXA-4\evidence\stage-6`

**Boundary rule:** no path outside the authorized scope may be deleted or modified by this cleanup.

## Pre-deletion audit

- Stage 6 contained 227 files occupying approximately 1,113.20 MiB.
- Current Stage 6 documents still cite the unique CATIA, CERN, LIGO, SimJEB, and desk-research evidence. Those primary sources are retained.
- The approved deletion set contains 63 files and 56,638,781 bytes (54.01 MiB).
- Every approved target resolves inside the authorized Stage 6 directory.
- No unique primary source is included.

## Approved deletion set

| Exact target | Files | Reason | Recovery source retained |
|---|---:|---|---|
| `D:\personal project\NEXA-4\evidence\stage-6\catia-candidate-work\herschel-spire\ncr-hunt\iid-approval-images\` | 3 | Reproducible page renders used only for visual inspection | `IID-APPROVAL-SCI-PT-09884.pdf` |
| `D:\personal project\NEXA-4\evidence\stage-6\catia-candidate-work\herschel-spire\ncr-hunt\interface-control\rendered\` | 6 | Reproducible page renders | Original interface-control PDFs |
| `D:\personal project\NEXA-4\evidence\stage-6\catia-candidate-work\herschel-spire\ncr-hunt\released-drawings\rendered\` | 16 | Reproducible drawing renders | Original released-drawing PDFs |
| `D:\personal project\NEXA-4\evidence\stage-6\catia-candidate-work\herschel-spire\ncr-hunt\reviews\HP-2-ASED-MN-0970-TRR-11MAY05-images\` | 10 | Reproducible review-page images | `HP-2-ASED-MN-0970-TRR-11MAY05.pdf` |
| `D:\personal project\NEXA-4\evidence\stage-6\catia-candidate-work\herschel-spire\ncr-hunt\reviews\HP-2-ASED-MN-1012-images\` | 1 | Reproducible review-page image | `HP-2-ASED-MN-1012.pdf` |
| `D:\personal project\NEXA-4\evidence\stage-6\catia-candidate-work\herschel-spire\ncr-hunt\reviews\HP-2-ASED-MN-1012-rendered\` | 12 | Reproducible review-page renders | `HP-2-ASED-MN-1012.pdf` |
| Seven `*.pdf` files in `...\ncr-hunt\drawings-E\` | 7 | Byte-identical duplicates of the retained normalized files in `...\ncr-hunt\released-drawings\` | The seven retained `HP-2-ASED-ID-0081-*_E.pdf` files; equality verified by full SHA-256 |
| Seven two-byte `*.txt` files in `...\ncr-hunt\released-drawings\` | 7 | Failed empty text extractions | Useful text extracts remain in `...\ncr-hunt\drawings-E\`; original PDFs remain in `released-drawings` |
| `D:\personal project\NEXA-4\evidence\stage-6\catia-candidate-work\herschel-spire\ncr-hunt\ECR-status-iss3-SIGNED.pdf` | 1 | Byte-identical duplicate | `D:\personal project\NEXA-4\evidence\stage-6\catia-candidate-work\herschel-spire\SPIRE-ECR-REPORT-ISS3-SIGNED.pdf` |

## Explicitly retained

- All manifests and Stage 6 research records.
- Every unique downloaded primary source.
- The Herschel NCR register, reviews, EICD issue 2.1, verification package, released CATIA-derived drawings, and NCR-governance minutes.
- The OCR text for image-only governance minutes because it remains a useful inspection aid.
- CERN evidence, including the owner-retrieved EDMS files, because it is the frozen CATIA/PLM fragmentation case.
- LIGO evidence because it is explicitly retained as a deferred generic-core case.
- SimJEB and desk-research evidence because current Stage 6 specifications and audits cite them.

## Recovery characteristics

The deleted renders and failed extracts are reproducible from retained primary files. Every deleted downloaded PDF has a hash-identical retained copy inside Stage 6. No unique evidence must be re-downloaded to reverse this cleanup.

## Execution result

- Completed on 11 August 2026.
- 63 files deleted; 56,638,781 bytes (54.01 MiB) removed.
- Post-cleanup Stage 6 inventory: 165 files, approximately 1,059.19 MiB.
- All six explicitly targeted render/image directories are absent.
- All seven duplicate issue-E PDFs and the duplicate ECR PDF are absent.
- The seven retained issue-E PDFs exist and their full SHA-256 hashes match the evidence manifest.
- No deletion target was outside `D:\personal project\NEXA-4\evidence\stage-6`.
