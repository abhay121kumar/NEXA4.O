# Stage 7 D4 truth-set size and review load

**Status:** D4 CLOSED BEFORE FIRST TRUTH ROW  
**Date:** 11 August 2026

## Frozen size

The Stage 7 truth set shall contain exactly **250 unique atomic semantic units**.
Duplicate paraphrases do not count. If the frozen semantic sources cannot support 250
honest units without splitting or repetition inflation, C3 fails and D4 must be
reopened before authoring continues; rows may not be manufactured to hit the count.

At a truth denominator of 250, the exact recall gate permits at most two false
negatives because `floor(0.01 x 250) = 2`. The allowed false-positive count remains
calculated from the actual predicted-unit denominator, not assumed to be 250.

## Critical proportion and Abhay workload

The planning expectation is **60-70 critical rows (24-28%)**, with a wider alert band
of 50-75 rows (20-30%). This is a workload forecast, not a quota or cap. Every unit
that meets the criticality rule remains critical even if the count exceeds 75.

Abhay reviews:

- 100% of critical rows; and
- a deterministic 20% sample of non-critical rows, rounded up, with a minimum of 32.

Within the expected 60-70 critical range, this produces approximately 98-106 row
judgments, grouped into reusable evidence panels. Within the wider alert band it is
approximately 90-110. If the critical count falls outside 50-75, authoring stops for
a pre-C4 workload and classification audit; critical rows may not be downgraded to
avoid review.

The non-critical sample is selected after row IDs, criticality and candidate truth
bytes are frozen, using a deterministic sampler seeded from the SHA-256 of the
candidate truth-set manifest. The sampling code, seed, sorted population and selected
IDs are retained. Neither author nor reviewer may substitute rows.

## Interval method

The report uses two-sided **95% Wilson score intervals without continuity correction**
for observed precision and recall, with `z = 1.959963984540054`. Intervals report
uncertainty and never replace the BRD exact-integer pass gate.

## Index-curation countermeasure

The truth author must review the complete ten-file semantic corpus independently of
the participant SOURCE-INDEX. The final set must contain at least 25 direct-source
units whose primary locator is outside the pages explicitly named in that index,
spanning at least five semantic source IDs. This is a minimum anti-curation check, not
permission to ignore the rest of the full-source coverage ledger.

The four `X01-X04` workbooks remain exchange fixtures and cannot establish semantic
truth units.
