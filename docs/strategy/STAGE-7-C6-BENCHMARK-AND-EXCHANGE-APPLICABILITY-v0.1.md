# Stage 7 C6 benchmark and exchange applicability v0.1

**Status:** PRE-REGISTRATION DRAFT — NO BENCHMARK RUN COUNTS AS EVALUATION  
**Date:** 12 August 2026

This register routes every Stage 5 benchmark question to Stage 7. `Applicable` means
the smallest slice implements the risk. `Deferred-scale` means the contract remains
mandatory but a full-scale run waits for the relevant component candidate. `N/A` is
permitted only with recorded architectural evidence before C9.

## Stage 5 question routing

| Question | Stage 7 state | Frozen failure rule / required disposition |
|---|---|---|
| `Q-SCALE-CONFIG` | deferred-scale, mandatory Q8 | fail above 30 minutes or 32 GB at 1e6 subjects |
| `Q-FANOUT` | applicable, mandatory Q8 | fail above 60 seconds for six hops/1e4 direct dependents |
| `Q-MISSED-IMPACT` | applicable, mandatory Q8 | recorded-edge traversal recall must equal 1.00; withheld edges reported separately |
| `Q-FALSE-POSITIVE` | applicable, mandatory Q8 | fail if median change creates over 50 human-review items |
| `Q-TRAVERSAL-LATENCY` | applicable, mandatory Q8 | fail if typical-fan-out p95 exceeds 1000 ms |
| `Q-INVALIDATION` | applicable, mandatory Q8 | fail above 5 seconds for a single-edge change over 1e5 evaluations |
| `Q-REEVALUATION-COST` | applicable, mandatory Q8 | 10% criteria change must not recompute over 20% of verdicts |
| `Q-RECOVERY-TIME` | deferred-scale, mandatory Q8 | fail above four hours at 1e7 events or on any deterministic-layer divergence |
| `Q-GROWTH` | deferred-scale, mandatory Q8 | total storage must not exceed 2x raw appended bytes |
| `Q-CONCURRENT-APPEND` | conditional on multi-writer store | zero lost updates; at least 100 appends/s at 64 writers if applicable |
| `Q-CONFLICT-BEHAVIOR` | applicable | zero silent merges |
| `Q-BITEMPORAL-LATENCY` | applicable | single-subject as-of p95 at or below 2000 ms |
| `Q-HISTORY-COST` | applicable | reconstruction scans at most 10x subject record count |
| `Q-CAPABILITY-ISOLATION` | applicable | zero corruption; timeout at most 2x declared budget |
| `Q-DETERMINISTIC-REPLAY` | applicable to governed deterministic layer | zero governed-record/audit-export divergence; interpretation text uses frozen semantic comparison, not byte identity |
| `Q-EVALUATOR-INDEPENDENCE` | applicable | zero successful self-evaluations across every call path |
| `Q-WORKSPACE-DELTA` | conditional on streamed workspace | p95 at or below 500 ms if implemented; otherwise evidence-backed N/A |
| `Q-DUPLICATE-DELIVERY` | applicable | zero duplicate governed records |
| `Q-ISSUED-REPRODUCIBILITY` | applicable | byte-identical deterministic issued-record regeneration rate 1.00 |
| `Q-AUDIT-EXPORT` | applicable | independent one-year export verification at or below 24 hours |

The two-layer replay rule is mandatory: model wording or candidate-interpretation text
is never forced into the byte-identity threshold. The retained governed records,
normalized semantic outputs after adjudicated selection, manifests, hashes, and audit
exports remain deterministic and byte-comparable.

## Stage 7 exchange pre-registration

| Exchange | Fixtures | Required observations | Failure threshold |
|---|---|---|---|
| PDF admission | frozen `S01-S10` | path, bytes, SHA-256, page count, source identity/revision, extraction/OCR provenance | any source-byte/hash mismatch, silent page loss, or unresolved identity mapping |
| Scan/OCR aid | `S03`, `S04`, `S09`, `S10` | pinned renderer/OCR identities, render/OCR hashes, confidence, direct original-page check | below 100% critical-anchor recall, below 99.0% normalized-character accuracy on anchors, or any source/page mapping error |
| Spreadsheet admission | frozen `X01-X04` CFB workbooks | bytes/hash, sheet inventory, formulas/values/types, unsupported/lossy features | any silent unsupported/lossy feature; these fixtures may not establish semantic truth |
| Attachment round trip | all 14 frozen source files | exported retained binary compared to admitted bytes | less than 14/14 byte-identical retained attachments |
| Normalized export | governed JSON/CSV records | schema/version, stable IDs, explicit null/missing/unsupported fields, deterministic ordering | schema failure, silent field drop/coercion, identity loss, or nondeterministic deterministic-layer bytes |
| Audit packet export | source manifest, governed records, evaluation identities, event log | all references resolve; independent hash verification; no private/unapproved bytes | any broken reference/hash, undeclared exclusion, private-data leak, or unverifiable producer/evaluator identity |

Generated normalized representations are not claimed to reproduce the original Office
or PDF file format. The original admitted binary remains the round-trip authority;
losses in derived views must be explicit and machine-detectable.

## Required executable artifacts before C6 PASS

- component/contract applicability manifest with reasons and pinned identities;
- deterministic synthetic fixtures for every applicable question;
- positive and threshold-crossing negative cases;
- exchange fixture manifest and loss detector;
- per-run environment/capability identity record;
- machine-readable verdicts with raw observations; and
- evidence-backed N/A decisions made before measured results.

C6 cannot pass from this prose alone.

## Public executable apparatus update — 12 August 2026

**Current state:** SYNTHETIC PREFLIGHT IMPLEMENTED; ALL REAL BENCHMARKS `NOT_RUN`;
C6 OPEN / NOT PASS.

## Current-state registry reconciliation — 12 August 2026

`experiments/stage7/benchmarks/applicability-v0.1.json` remains the immutable
pre-run applicability and threshold registry, so its `NOT_RUN` fields are historical
preregistration state and must not be edited. Current development result state is
recorded in `applicability-v0.2.json`, which binds and mechanically reconciles v0.1
against `runs/development-v0.2/run-manifest.json`: 5 `RUN/PASS`, 2 pre-result
`NOT_APPLICABLE`, and 13 `BLOCKED_NOT_RUN`. C9 must validate v0.2; it may not infer
current run state from v0.1 alone.

The following public, domain-neutral apparatus now makes the pre-registration
structure executable without running NEXA or any measured benchmark:

- applicability and threshold registry:
  `experiments/stage7/benchmarks/applicability-v0.1.json`;
- registry, threshold, exchange and two-layer replay validator:
  `experiments/stage7/benchmarks/c6_preflight.py`;
- deterministic JSON CLI:
  `experiments/stage7/benchmarks/c6_cli.py`;
- synthetic positive and threshold-crossing fixtures:
  `experiments/stage7/benchmarks/fixtures/`; and
- focused verification:
  `experiments/stage7/benchmarks/test_c6_preflight.py`.

The registry contains all 20 Stage 5 questions and identifies all nine mandatory Q8
questions. Every entry is locked to `NOT_RUN` and `required_before_c9: true`. The
validator rejects a missing question, incorrect mandatory-Q8 classification, missing
or non-executable threshold, unsupported `N/A`, missing reason/evidence, any result or
verdict field, and any pre-registration state other than `NOT_RUN`.

The exchange preflight verifies synthetic PDF/CFB admission identity, byte-identical
retained-attachment round trip, explicit unsupported/lossy markers, JSON/CSV required
fields and deterministic bytes, plus audit reference/hash resolution. It does not
claim semantic fidelity for a derived view and does not inspect frozen evaluation
attachments. The replay preflight compares normalized semantic sets at the
interpretation layer and exact bytes at the governed layer.

Ten synthetic tests pass. This proves only that the public preflight detects its
injected faults. It is not a measured component result and does not pass C6.

## Honest run state and blockers

- `Q-SCALE-CONFIG` at 1e6 subjects: **NOT_RUN — REQUIRED BEFORE C9**.
- `Q-RECOVERY-TIME` at 1e7 events: **NOT_RUN — REQUIRED BEFORE C9**.
- `Q-GROWTH` full retained-history scale: **NOT_RUN — REQUIRED BEFORE C9**.
- All other 17 benchmark questions: **NOT_RUN — REQUIRED BEFORE C9**, subject to an
  evidence-backed pre-result `N/A` only where the public routing permits it.
- Frozen PDF/CFB and OCR exchange runs: **NOT_RUN**; synthetic bytes do not substitute.
- Evaluated component/environment identities remain unresolved under D3.
- C6 is **OPEN / NOT PASS**; C9 and evaluated execution remain forbidden.
