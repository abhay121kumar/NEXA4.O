# Stage 7 C4 Abhay main-review pre-open order v0.1

**Status:** PREPARATION AUTHORIZED — DELIVERY AND HUMAN REVIEW NOT AUTHORIZED  
**Date:** 14 August 2026

## Frozen workload

- reviewer: Abhay;
- assigned truth units: exactly 105;
- critical units: all 68;
- non-critical units: deterministic frozen sample of 37;
- evidence panels: exactly 75; and
- expected active effort: approximately 5–9 hours over reasonable sessions, not a
  speed target.

## Preparation tracks

EC-01 may assemble and verify the external assignment, targeted panels, sampling
proof and two limit-first packages. The clean implementation context may build and
test a content-blind, resumable public review interface. Neither track may inspect
the other's prohibited content.

## Mandatory limit-first sequence

For `NCR-0941` and `NCR-0896` only:

1. open a neutral evidence-only panel;
2. Abhay records and locks what the evidence establishes, what it does not establish,
   and `SUPPORTED`, `CONTRADICTED` or `HOLD`;
3. only after that lock, record a reveal event and open the separately controlled
   candidate assertion/author-boundary view; and
4. Abhay records the final per-row `PASS`, `FIX` or `HOLD` judgment and reason.

The first answer is immutable. The interface cannot reveal early, overwrite it or
infer a missing response.

## Pre-open PASS conditions

- 105/105 assigned units map to exactly one review obligation;
- 68 critical + 37 sampled non-critical IDs reproduce deterministically;
- all 75 panels resolve to frozen source identities, locators and hashes;
- author rationale, expected answers and evaluated NEXA output are absent from the
  initial reviewer views;
- both limit-first sequences pass synthetic blind-order preflight;
- the interface supports multiple sessions, atomic project-local checkpoints and
  immutable locked decisions;
- each of the 75 evidence panels is normally opened once and all of its linked row
  judgments are collected before moving to the next panel; a shared panel may not be
  reopened merely because it supports more than one of the 105 rows (explicit human
  `open` is separately recorded);
- all source-open, timing, pause/resume, reveal and decision events use
  interface-owned UTC;
- canonical output is written only inside `D:\personal project\NEXA-4`;
- panel references remain opaque under `D:\nexa4-heldout` and public code performs
  no existence/read/hash/stat/resolve/enumeration operation on them; and
- EC-01 freezes aggregate manifests/hashes before delivery.

Until every condition passes and the owner separately authorizes the human review,
no panel may be delivered to Abhay. C4 and C9 remain fail closed.
