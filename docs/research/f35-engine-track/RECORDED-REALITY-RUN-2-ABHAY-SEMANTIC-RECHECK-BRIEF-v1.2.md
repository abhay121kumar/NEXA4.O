# Recorded-reality Run 2 — Abhay semantic recheck brief v1.2

**Status:** PREPARED — NOT YET RELEASED  
**Supersedes for delivery:** `RECORDED-REALITY-RUN-2-ABHAY-SEMANTIC-RECHECK-BRIEF-v1.1.md`  
**Human scope:** 11 semantic judgments plus one combined boundary judgment  
**Mechanical scope:** automatic; no manual path/hash/JSON/quote/scan checklist

## Why a human is required

The remaining question is whether each written predicate is a faithful, bounded
semantic restatement of its cited evidence. Exact string occurrence can be computed;
whether the words preserve meaning without expanding identity, time, authority,
availability or absence cannot legitimately be self-approved by the producer of the
candidate package.

Abhay is therefore asked only for `ACCEPT`, `CORRECT` or `REVIEWER_HOLD` with a reason,
followed by one `PASS` or `HOLD` boundary judgment. He is not asked to certify that
files exist or that software ran.

## One command

From `D:\personal project\NEXA-4` run:

```powershell
python -B experiments\stage9\recorded-reality-run-2\run2_semantic_review_cli_v11.py --project-root . --config experiments\stage9\recorded-reality-run-2\RUN2-SEMANTIC-REVIEW-CONFIG-v1.1.json --freeze experiments\stage9\recorded-reality-run-2\RUN2-SEMANTIC-REVIEW-CONTROLS-FREEZE-v1.1.json --checkpoint experiments\stage9\recorded-reality-run-2\run-v1.1\ABHAY-SEMANTIC-REVIEW-CHECKPOINT-v1.1.json --output experiments\stage9\recorded-reality-run-2\run-v1.1\ABHAY-SEMANTIC-REVIEW-COMPLETE-v1.1.json
```

Before the first human question, the command automatically and fail-closed verifies:

- every frozen required path, byte length and SHA-256;
- JSON structure and the exact 11-assertion identity/order;
- the candidate and custody bindings;
- all three retained source hashes;
- 8 exact quotations against fresh PDF extraction or retained HTML bytes;
- 4 corpus scans and their measured counts; and
- that every candidate remains blocked from promotion.

If any mechanical check fails, no semantic session begins. The tool reports a named
red reason for correction by the producer; it does not ask Abhay or the owner to debug
the filesystem.

## Human interaction

For quote-grounded assertions, the tool displays the subject, predicate, limitation,
source/page and exact quote, then opens the retained source automatically. Abhay enters
only:

```text
ACCEPT reason
CORRECT reason
REVIEWER_HOLD reason
```

For scan/composition assertions, the tool displays the verified mechanical
observations and asks whether the bounded `UNDETERMINED` wording avoids an absence or
legal-status overclaim.

The session is resumable. Every completed judgment is atomically checkpointed inside
the D-drive project. `ABORT` stops without inventing completion.

## Boundary

Completion produces a semantic-review receipt, not Run-2 closure. Tooling will
automatically validate that receipt. The only subsequent owner question will be the
genuine promotion decision: close Run 2 within the independently accepted limits,
request a bounded correction, or leave it underdetermined. Stage 10 remains blocked
until that owner decision.
