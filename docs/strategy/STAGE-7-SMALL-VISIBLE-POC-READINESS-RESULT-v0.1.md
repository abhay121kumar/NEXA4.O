# Stage 7 small visible PoC readiness result v0.1

**Status:** COMPLETED — SEE `STAGE-7-SMALL-VISIBLE-POC-CLOSURE-2026-08-14.md`  
**Formal evaluation status:** DEFERRED / NOT PASSED  
**Date:** 14 August 2026

## Delivered workflow

The local interface visibly executes:

`user question -> interpretation -> deterministic search -> evidence assembly -> answer/HOLD panel -> human PASS/FIX/HOLD`

Exactly four fixed representative cases are available:

1. direct document fact;
2. ECR/DCN process relationship;
3. missing disposition evidence returning `HOLD`; and
4. scoped temporary-change authority with a permanent-change boundary.

The interface is in `experiments/stage7/poc/`. It is offline, Python-standard-library
only and bound to localhost. It chooses an available port and prints the exact URL.
Human judgments append only to the requested project-local D-drive JSONL file.

## Evidence verification

The deterministic search indexes and authoritative retained PDFs are separately
identified and hash-bound.

| Source | Index SHA-256 | Authoritative PDF SHA-256 | Demo pages |
|---|---|---|---|
| M1200274-v4 | `72F43BAB26E5A7A19F834AA4FF299E824A3BB514C2BA8FAF4E16793268DBF5BD` | `BECBC35ABBDF9AE71EF417EE202566762E0AC7EBCF15ECC3B4F64A08750378C7` | 1 and 3 |
| E1800041-v1 | `8943156718E6E808EF7DD7326837C03FE138F281392EB04F3619F217226F8A46` | `E1F3097E10DC151729401BD9666CFF1C7235C018562CF3962DA38B1E2AC869A7` | 2, with identity/date on page 1 |

Automated startup verification resolves both index and PDF hashes and corroborates
the short evidence anchors on authoritative PDF pages. Independent visual inspection
of the rendered original pages confirmed the displayed date, process relationship,
missing-disposition boundary and temporary-authority boundary.

## Verification results

- focused PoC tests: 8/8 PASS;
- complete public Stage 7 suite: 108/108 PASS across 15 test files;
- live API: exactly four cases and evidence verification `PASS`;
- local browser render: PASS;
- automatic free-port selection: PASS after a real collision was detected on the
  former fixed port `8765`;
- live smoke server: stopped after inspection; and
- smoke test created no human judgment record.

## Honest scope

This is a non-evaluated four-question demonstration over two declared public sources.
The search is deterministic lexical matching over four fixed index entries. It is not
a language model, general corpus search, Herschel-specific validation, C4/C9 PASS,
99% evidence or production readiness.

The formal evaluation machinery and stopped 4/105 C4 checkpoint remain preserved and
deferred under `STAGE-7-SMALL-VISIBLE-POC-CLOSURE-CONTRACT-v0.1.md`.

## Remaining closure action

The owner completed all four panels. The resulting JSONL passed mechanical validation
with four unique cases, no duplicates and no schema errors. Stage 7 is closed under
the bounded PoC closure record. No further truth-set review, participant study, deep
benchmark or formal evaluated run is required for this PoC closure.
