# Stage 7 C4 four-panel PoC amendment

**Owner decision:** ROUTE 2 SELECTED  
**Run disposition:** INCOMPLETE FOUR-PANEL POC / SPOT-CHECK DEMONSTRATION  
**Full C4 validation:** WITHDRAWN FOR THIS RUN  
**Date:** 14 August 2026

## Decision

The owner intentionally ends the Abhay main review after 4 of 75 panels and 4 of 105
judgments. The original claim that this run would complete the frozen 105-judgment C4
acceptance-independent review is withdrawn.

The four committed judgments are preserved. Abhay independently reviewed the four
supplied evidence panels and recorded `PASS` on all four claims. This is accepted only
as a bounded demonstration that the targeted evidence-panel workflow can deliver a
source panel, collect a reasoned human judgment and commit a resumable audit record.

It does not establish that:

- the remaining 101 frozen judgments are correct;
- all 68 critical units were reviewed;
- the deterministic 37-row non-critical sample was reviewed;
- the complete truth set was acceptance-independently validated;
- NEXA achieved the pre-registered precision or recall threshold; or
- C4 or C9 passed.

No sealed-key correctness adjudication is claimed by this amendment. `PASS` here is
the independent reviewer's recorded judgment on each supplied claim, not a statement
that the four decisions were compared with and accepted against the sealed answer key.

## Preserved artifact

- checkpoint:
  `experiments/stage7/evaluation/human-protocol/runs/abhay-main-review-v0.1-checkpoint.json`;
- committed panels: 4/75;
- committed judgments: 4/105;
- judgment distribution: 4 `PASS`, 0 `FIX`, 0 `HOLD`;
- checkpoint `completed`: `false`;
- checkpoint bytes: 11,297; and
- checkpoint SHA-256:
  `AF558EB8E225F8738D4E010305637D45CF1B2F608686E7A695165297BD92BDA1`.

The checkpoint must not be deleted, rewritten, promoted to a complete export or used
to impute answers for the unreviewed rows.

## Reporting language

Permitted:

> A human reviewer completed a four-panel PoC spot check. All four supplied claims
> received reasoned PASS judgments, and the panel delivery, audit capture and
> checkpoint workflow operated as intended for those four panels.

Not permitted:

> C4 passed, the truth set was validated, all assertions are correct, or the 99%
> precision/recall gate was demonstrated.

The original 105-judgment review contract remains part of the frozen evaluation
history, but it is no longer the claimed deliverable for this stopped run. Any future
full validation must be treated as a separately authorized continuation or a new
pre-registered run; it must not relabel this four-panel artifact as complete.
