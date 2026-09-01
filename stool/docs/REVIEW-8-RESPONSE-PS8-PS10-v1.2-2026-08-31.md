# Eighth review response — visibility measured, capture real, graph typed

**Date:** 31 August 2026 · All nine defects accepted; both reproduced
failures reproduced again here before fixing. **No git operations were
performed — version control is the owner's alone.**

## Defect-by-defect

**1. Engine lighting error on screen.** Two `UDirectionalLightComponent`s
were competing for forward shading and the warning was printed over the
evidence text. Now exactly ONE directional key light plus a POINT fill
light. Capture log: **zero** directional-light warnings.

**2. The render check did not measure stool visibility.** Accepted — the old
51.4% counted the floor. Replaced by `render_check_v11.py`, which segments
geometry by **differencing real frames the application captures**
(all / minus-base / minus-column / minus-seat / minus-stool / t=0) with no
color heuristics, and localises overlays inside **projected screen regions
the app itself writes**. Receipt `PS8-RENDER-CHECK-RECEIPT-v1.1.json`:
- base 12 585 px, column 11 483 px, seat 4 938 px — all three separately
  visible;
- stool-only coverage **3.49%**, counted inside the exact projected article
  box so neither the floor nor the cast shadow can stand in for geometry;
- no clipping (projected box 732–1043 × 176–600 inside 1280×720);
- arrow: 3 499 of 3 877 red pixels inside its predicted region;
- **zero** arrow pixels at t=0, whole-frame.

**3. Performance verdict contradicted its measurement.** Accepted. Render
capture and performance sampling are now **separate modes** that never run
together, and `budget_met` requires the **minimum** frame rate to meet the
frozen 30 fps rule. New receipt: **min_frame_fps 37.09**, avg 77.44,
p99 49.45 → budget met on the minimum, with the rule printed in the receipt.

**4. Nonzero arrow at zero load.** The `Max(0.06, …)` floor is gone; length
is strictly `0.002 m/N × force`, and the arrow is not drawn at zero load.
Tests assert zero length, zero draw flag, coincident endpoints at t=0,
proportionality at t=0.5, and 2× at t=1 — plus the pixel-level zero above.

**5. "Real session in the ledger" was false.** Confirmed: the old capture
held exactly one line. Now the application runs a bounded
`-NexaQualifySession` that drives the **real input handlers** (raycast
selection, play, pause, full-load, replay, view switch, explanation, decision
request), and the capture contains every material class. It is labelled
`session_kind: MACHINE_QUALIFICATION` — never presented as an owner session.
It lives in its own route: `run-v1.1/REAL-SESSION-LEDGER-v1.1.json`,
**15 real events + the acceptance request**, verified with
`require_full_session=True`. The old `run-v1.0` ledger keeps a
`LEDGER-SUPERSESSION-NOTE.md` stating plainly that nine of its events were
API demonstrations and only one came from the application.

**6. Ingest was not atomic.** Reproduced. v1.2 parses and validates the
WHOLE session, builds the batch in memory, verifies the resulting chain, and
persists **once**. Tests: a refused new session leaves no file at all; a
refused append leaves the existing ledger **byte-identical**. Honest note on
mutation coverage: atomicity has no single guarding conditional, so it is
recorded as **structural claim S1** with behavioural proof and a retained
probe (falling back to the non-atomic v1.1 turns 10 of 12 tests red, with 3
crashes — which is why it is not counted as a mutation case under the
campaign's "a crash is never detection" rule).

**7. Decision request bound the wrong definition.** Now records
`baseline_definition_sha256` (6CDC61FF…) **and**
`proposal_definition_sha256` (09E82E2F…), resolves the named proposal to its
exact bytes via the PS7 state, and binds both into the judgment. The
verifier flags a forged proposal hash and an unbound judgment.

**8. PS10 was not semantically typed or fail-closed.** Both attacks
reproduced (unit substitution → no findings; deleted operand → IndexError).
Now every formula has an **exact arity and ordered input-unit signature**
(re-declared independently in the verifier), leaf units are checked against
the units recorded in their sources, node names must be consistent, and
every structural problem is a **named finding** — the deleted-operand case
now reports "arity violation" and does not raise.

**9. PS10 explained only the baseline.** Now **four trails** — baseline and
proposal × both scenarios, 49 nodes each — with proposal trails recomputed
from the proposal definition and its own mass artifact, each margin anchored
live in its own artifact:

```
BASELINE/S1               SATISFIED       102.833512 N*m
BASELINE/S2               NOT_SATISFIED    -9.851400 N*m
PS001-PROPOSAL-1/S1       SATISFIED       117.684914 N*m
PS001-PROPOSAL-1/S2       SATISFIED         5.000001 N*m
```

**Presentation boundary.** The HUD now wraps text with the real font, draws
a translucent panel, scrolls (PageUp/PageDown) and prints "lines X–Y of N"
so no evidence line is silently off-screen; the camera frames the article
beside the panel so geometry and text never occlude each other. The
comparison is named precisely: **"SYNCHRONIZED NUMERICAL COMPARISON … Tab
switches the displayed geometry without losing t — not a side-by-side visual
view"**, and a test asserts that wording.

## Evidence

C++ **22/22** · PS9 v1.2 **12/12** · PS10 v1.2 **17/17** · chain fault
campaign v1.8 **34/34 mutations detected** + structural claim S1 · render
check **PASSED** · perf **min-fps** rule met · zero engine warnings.

New artifacts: real-session ledger (16 events), EXPLANATION-STATE-v1.2
`679823AD…`; freezes PS8 v1.2 `A6B63A10…`, PS9 v1.2 `8E07E98A…`,
PS10 v1.2 `0DE93244…` (v1.1 freezes remain history).

## Status

PS8/PS9/PS10 are corrected and re-verified. Per the review's closing
instruction, the purpose sentence and the proposal judgment stay withheld
until the owner has observed the corrected application themselves.
