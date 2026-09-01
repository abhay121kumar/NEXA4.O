# Seventh review response — visible experience, real capture, complete graph

**Date:** 31 August 2026 · All seven issues accepted (the screenshot itself
was the evidence for issue 1) and fixed; every fix carries a named test
and, where a guard exists, a detected mutation. **No git operations were
performed — version control is the owner's.**

## Issue-by-issue

1. **Invisible stool → VISIBLE.** Presentation lighting (key+fill), a
   floor/contact plane (it belongs to the frozen article boundary),
   contrasting per-material colors (labelled as encodings in the HUD
   legend), camera framing derived from the verified article bounds.
   Machine-proven by the new **rendered-image check** (retained tool +
   receipt): 51.4% scene coverage, boundary ring, both COM markers, force
   arrow and HUD all detected in the actual screenshot
   (`PS8-RENDER-CHECK-RECEIPT.json`, screenshot retained).
2. **Interaction completeness.** Click **selection** (raycast → stable
   component identity → subject panel: identity → geometry → derived
   values → formula → source hash), **Space play / pause**, **R replay**,
   **E explanation drill-down** (the complete formula chain rendered
   in-app, live-recomputed, matching the frozen −9.851400), and a
   **SYNCHRONIZED baseline/proposal comparison** at the same t. All HUD
   duties are pure-model and tested (`SubjectAndExplanationPanels`).
3. **Ambiguous overlays.** The force arrow is applied at the **declared
   person offset** along the lean direction (tested numerically); TWO
   labelled COMs — cyan ARTICLE-ONLY, magenta ARTICLE+PERSON (its x
   recomputes as m_p·offset/(M+m_p), tested); the legend names the arrow's
   scenario. A 2 cm visual lift keeps the arrow unoccluded (presentation
   only, commented).
4. **Geometry rebuild on scrub → build-once.** `RebuildGeometry` runs only
   on verify and on article switch; scrub/play refresh load state only;
   `GetBuildCount()` exposes the guarantee.
5. **Real interaction capture.** The app writes material events
   (session start with all four artifact hashes, selections, play/pause/
   replay marks, full-load, switches, explanation opens, decision-request
   intents) to `PS8-SESSION-EVENTS.jsonl`; orbit is deliberately not
   material. PS9 v1.1 `ingest_session_log` validates every line (stale
   hashes refused, unknown actions/subjects refused) and lifts it into the
   hash-chained ledger. **The real rendered session's capture is now IN
   the real ledger** (10 → 11 events, verified, sha `32F7E854…`).
6. **Owner gate honesty + rejection.** `owner_resolve(request, ACCEPT |
   REJECT, words, actor)`: both verdicts bind the owner's verbatim words,
   the exact request, and the request's exact evidence hashes; every
   resolving judgment carries the explicit note **"owner-declared local
   identity; no stronger authentication exists in this slice"** (its
   absence is a verifier finding). REJECT is recorded through the frozen
   PS3 vocabulary as HUMAN_JUDGMENT{verdict CORRECT, intent
   REJECT_PROPOSAL} plus a REJECTED successor record — full trace enforced.
7. **Complete derivation graph.** PS10 v1.1: 49 typed nodes per scenario —
   π as an explicit constant node, volume [F-VOL-CYL], mass [F-MASS],
   per-component moment terms with lean-direction projections
   [F-TIP-MARGIN.term], the person term, restoring (sum), overturning
   (F×h), the explicit margin subtraction, threshold, verdict. The
   verifier **recomputes every intermediate from the declared leaves**
   (forged volume/π/term/overturning each caught by name; a removed
   decomposition step is a finding). Open acts and pending judgments come
   from the **live ledger**, never hard-coded (omitted AND invented open
   acts are findings).

## Evidence

- C++ suite **22/22**; render-check receipt **PASSED**; perf receipt
  avg 86.12 fps (worst frame 2.50 fps is the one-off screenshot hitch,
  retained honestly).
- Python suites: PS9 v1.1 **11/11** (including ingest of the real capture),
  PS10 v1.1 **13/13**.
- Fault campaign v1.7: **27/27** guard mutations detected.
- New artifacts: ledger `32F7E854…` (11 events, request-0010 still
  PROPOSED), EXPLANATION-STATE-v1.1 `87CBF968…`.
- Superseding freezes: PS8 v1.1 `F40542B3…`, PS9 v1.1 `DA5A7645…`,
  PS10 v1.1 `577BEEAD…` (v1.0 freezes remain history).

## Status

```text
PS8 visible experience     FIXED and machine-verified (render receipt)
PS9 real capture           BUILT and running (real session in the ledger)
PS10 complete graph        BUILT (49-node trails, all intermediates)
PS11                       waits, as the review directs, until the owner
                           has observed the corrected application
```

Per the review's own closing instruction: the purpose sentence and the
proposal judgment stay withheld until the owner has run the corrected
application and has a visible, accountable basis for both.
