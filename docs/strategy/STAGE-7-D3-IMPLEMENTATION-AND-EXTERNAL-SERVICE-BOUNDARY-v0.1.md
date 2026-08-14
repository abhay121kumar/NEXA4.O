# Stage 7 D3 implementation and external-service boundary v0.1

**Status:** PUBLIC READ-ONLY INVENTORY COMPLETE; EVALUATED IDENTITY UNRESOLVED  
**Date:** 12 August 2026  
**Decision:** local-only, no-network evaluated slice is preferred and is the only
currently eligible direction

## Scope and method

This is a read-only inventory of public project files and locally reported executable
versions. It excludes held-out truth, prompts, panels, keys, reviewer answers and all
evaluated outputs. No external service was contacted and no private record was read.

The inventory inspected the public root layout, tracked Stage 5 v0.2 source manifest,
public Stage 5-7 Python imports, and public Python source for network/service markers.
It is a boundary record, not a security proof or an evaluated-system seal.

## Present public components

| Component | Location / identity | Execution boundary | Data it may see | Private-record eligible now? |
|---|---|---|---|---|
| Stage 5 contract prototype and engine | `experiments/stage5/*.py`; immutable v0.2 copies and per-file SHA-256 values in `v0.2-source/SOURCE-MANIFEST-v0.2.json` | Local Python; standard library | Synthetic/development records only unless separately admitted later | **No**; not an evaluated build and no privacy protocol seal |
| Stage 6 research/audit scripts | `experiments/stage6/*.py` | Local Python; historical planning/research apparatus | Public research fixtures and run records | **No**; not part of the proposed evaluated slice |
| Canonical tree digest | `experiments/stage7/evaluation/tools/canonical_tree_digest.py`; public digest identity recorded in relocation map | Local Python; filesystem read only | An explicitly selected package root | **No by default**; private paths need separate authorization and minimization |
| Reviewer timing/blind-sequence apparatus | `experiments/stage7/evaluation/human-protocol/review_timing.py` | Local Python; no network | Reviewer identity, timing events, reasons, public gate state | **No** until access, retention and reviewer-data controls are sealed |
| Domain-neutral semantic scorer | `experiments/stage7/evaluation/scoring/semantic_scorer.py` and `score_cli.py` | Local Python 3.13.7; standard library; no network | Custodian-normalized atomic records and aggregate gate counts | **No**; private data must not enter this public apparatus tree |
| PDF renderer used by the public OCR specification | PyMuPDF 1.28.2, as recorded in the C2 OCR boundary | Local process | Frozen public PDF pages when the evaluation custodian builds parity aids | **No** for private records under current controls |
| OCR engine proposed by public C2 boundary | Tesseract 5.5.0.20241111 / Leptonica 1.85.0; executable and language-data hashes are recorded in the public C2 boundary | Local executable; no service required | Only custodian-authorized rendered pages | **No** until the private-record protocol explicitly permits it |

## Absent or unresolved evaluated components

| Identity needed before C9 | Current finding | Required resolution |
|---|---|---|
| Evaluated NEXA build/version/hash | **ABSENT / UNRESOLVED** | Create a versioned local build, then freeze every participating file and canonical package identity |
| Interpretation model/provider/version | **UNSELECTED** | Prefer a locally runnable, pin-able model; record exact weights, runtime, tokenizer, prompt/config and seed controls |
| Model invocation identity | **UNRESOLVED** | Every invocation must record the actual component identity; an unrecordable identity is ineligible |
| Dependency lock/environment | **ABSENT** at repository root; no `pyproject.toml`, lock file or requirements file found | Freeze interpreter executable identity, dependency versions/hashes and environment construction |
| OCR parity derived package and accuracy result | **EXTERNAL FROZEN PASS** under EC-01; aggregate receipt public | Preserve identical aids and external hashes through C9; implementation must not inspect source-bearing transcript content |
| Evaluated configuration/prompt/capability identities | **CUSTODIAN-HELD / NOT IMPLEMENTATION-VISIBLE** where truth-bearing | Seal without exposing exact held-out prompts or answers to implementation |
| Audit import/export schemas for evaluated use | **NOT YET FROZEN** | Version schemas, canonical serialization and allowed non-semantic exclusions before C9 |

## Network and external services

The inspected public Python surfaces contain no HTTP client, cloud SDK, model API
client, socket call or websocket runtime path. Stage 5 uses `subprocess` only to run
local Python scripts; link verification recognizes URL text but does not fetch it.

No external service is proposed for the evaluated slice at this time. An external
service may not be introduced silently. Any proposal requires a versioned amendment
recording provider, model/service version, endpoint, authentication boundary, every
data field sent, retention/training terms, geographic/legal constraints, availability,
failure behavior and per-invocation identity. If its actual identity cannot be
recorded, it is ineligible for evaluated use.

## Data-path boundary

| Data class | Allowed path / consumer | Prohibited path or action |
|---|---|---|
| Public development fixtures | `experiments/stage7/development/` or explicitly public apparatus fixtures | Counting them as evaluated evidence |
| Public scorer fixtures | `experiments/stage7/evaluation/scoring/fixtures/` | Truth-bearing or source-specific content |
| Held-out evaluation material | Evaluation-custodian external custody only | Project tree, implementation context, logs, caches, prompts or debugging output |
| Evaluated output | Sealed-run custody only after C9 authorization | Implementation tuning/debugging context or pre-C9 scoring |
| Private participant/current records | Restricted location to be defined by the approved privacy protocol | Public tree, external services, model training, public corpus, unrestricted caches/logs |

Private records are therefore **INELIGIBLE** for every currently present component.
Eligibility requires owner authorization, written data-owner permission where needed,
restricted storage, access control, redaction, retention/deletion rules, and proof that
no bytes reach an unapproved external service.

## D3 decision and gates

1. Continue with a local-only/no-network design unless a pre-seal owner-approved D3
   amendment establishes a necessary external service and its full identity/data path.
2. Do not represent the Stage 5 prototype as the evaluated NEXA slice.
3. No component with an unresolved or unrecordable actual identity may enter C9.
4. Do not ingest private records under the current state.
5. This inventory does not open C5, C7, C9 or evaluated execution.
