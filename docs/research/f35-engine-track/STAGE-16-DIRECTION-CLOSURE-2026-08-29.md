> **INVALIDATED DOWNSTREAM — 29 AUGUST 2026:** The HOLD is mechanically
> reproducible from its saved inputs, but those inputs include invalidated route,
> consequence and authority semantics. It is not an accountable promoted direction.
> Closure and promotion are withdrawn. See
> `AUTOMATIC-SEQUENCE-INDEPENDENT-SEMANTIC-AUDIT-2026-08-29.md`.

# Stage 16 closure — accountable next direction or HOLD (machine route v1.0)

**Status:** CLOSED — `DEMONSTRATED` — result **HOLD**  
**Date:** 29 August 2026  
**Closure basis:** owner standing rule v2 — automatic closure on a fully verified
machine run; auto-advance to the integration rehearsals.  
**Run artifacts:** `experiments/stage16/direction/v1.0/run-v1.0/`

## 1. Demonstrated

Under the frozen v1.0 controls (aggregate
`3029A77ACCD91807B0BB3EABF9210E7882DD2EB8D7868B5CC5F54D6DC1517B8D`), fail-closed
verification (5/5 controls, 4/4 inputs, 15/15 detection tests) and independent
recomputation (0 differences):

**Result: `HOLD`** — computed as a pure function of the promoted chain (evidence
grades × authority coverage × derived consequences); no typed boolean or free
input exists in the engine. Every one of the 10 candidate routes holds on named,
typed gates:

- **9 routes:** `EVIDENCE_UNDETERMINED` (exact undetermined claims exposed) plus
  `AWAITING_DECISION` (the owner's acquisition-approval, build, purpose-refinement
  or engagement-initiation decision — authority present, decision not recorded);
  the engagement route additionally carries
  `COUNTERPART_NOT_ESTABLISHED(COUNTERPART_CONSENT)`.
- **1 route — the closest actionable:** `POS-D4-BUILD_UNDEMONSTRATED_CAPABILITY`
  holds with `ESTABLISHED_BASIS` on exactly one gate:
  `AWAITING_DECISION(BUILD_DECISION)` by the owner.
- **Context preserved:** the D2a no-change finding stays context, never a proceed
  candidate.
- **9 information requests** derived from the undetermined claims of the
  information-resolution routes (never authored).

Completion conditions measured: selection reproducible from the governed state
(deterministic, independently recomputed); alternatives and trade-offs visible
(every route lists its consequences and surprise count); removal of required
evidence or authority changes the result to HOLD (tested: a synthetic proceeding
route flips on either removal). Audit checkpoint 9 corrected: authority is
load-bearing (fault F1 — ignoring it — turns the named authority-sensitivity
tests red), and the HOLD cannot be typed in because no free input exists.

## 2. Failed / 3. Unknown

Nothing failed mechanically. Unknown and preserved: everything behind the nine
undetermined-dependent routes; whether any route, once decided, would succeed —
a direction is not an action and nothing became true.

## 4. Promotable to the integration rehearsals and final gate

`experiments/stage16/direction/v1.0/run-v1.0/DIRECTION-STATE-v1.0.json`
(SHA-256 `C3F02DC055A035A984F9FD9825D12FF6C93FC3F2041AF1A215DD25A804730303`).

## 5. Not promotable

Any execution, decision, external contact, or conversion of the HOLD into an
instruction. The gates name choices; they do not make them.

## 6. Advance decision

Per standing rule v2, auto-advance to the integration rehearsals (IR-A/B/C —
mechanical whole-chain replays), after which the programme reaches its **explicit
terminal gate**: the final-gate owner decision, a genuinely irreducible authority
decision where the machine stops.
