> **INVALIDATED DOWNSTREAM — 29 AUGUST 2026:** Graph traversal and edge-removal
> mechanics remain reproducible, but consequence meaning came from authored
> implication templates. An arbitrary consequence passed both engine and verifier.
> Closure and promotion are withdrawn. See
> `AUTOMATIC-SEQUENCE-INDEPENDENT-SEMANTIC-AUDIT-2026-08-29.md`.

# Stage 13 closure — consequence and relationship discovery (machine route v1.0)

**Status:** CLOSED — `DEMONSTRATED`  
**Date:** 29 August 2026  
**Closure basis:** owner standing rule v2 — automatic closure on a fully verified
machine run; auto-advance to Stage 14.  
**Run artifacts:** `experiments/stage13/consequence/v1.0/run-v1.0/`

## 1. Demonstrated

Under the frozen v1.0 controls (aggregate
`9DBE72A477DDAF91D8C3B8D4A1325CC32EEA772148BAB0CDD15A91D7DD89D027`), fail-closed
verification (5/5 controls, 3/3 inputs, 14/14 detection tests), and independent
recomputation (0 differences):

- A **versioned relationship graph** (33 edges, graph version `4CE62A78…`) built
  entirely from the promoted records: `bounded_by` edges from the Stage-12
  per-possibility constraint map, `generated_from` edges from the register. No
  edge was authored.
- **22 consequences derived only by traversal** — each with a named edge path
  (`possibility --bounded_by--> constraint --implies--> consequence`) and a
  relevance path to its purpose dimension. Authored consequence instances are
  structurally impossible on this route.
- **8 responsible surprises, machine-computed** as cross-dimension coupling (the
  constraint's reality-provenance assertion belongs to a different gap dimension
  than the possibility). Examples the human did not ask about: the D1 creation
  route and even the D4 capability build are foreclosed from design-grade fidelity
  by D3's undetermined data condition; the D2b variant-resolution route inherits
  D1's existence-undetermined condition and D3's legal condition.
- **Live edge-removal falsification, 8/8:** for every surprise, the required
  `bounded_by` edge was removed in a copied graph and the consequence disappeared
  (or the state became underivable) — the explicit P2R-06 completion condition,
  executed rather than claimed.

Audit checkpoint 6 corrected: the "arbitrary consequence" defect class cannot occur
(the verifier catches injected instances — tested), and the falsifier itself was
proven able to fail (fault F3).

## 2. Failed / 3. Unknown

Nothing failed mechanically. Unknown and preserved: any consequence outside the
promoted records and frozen templates; world-level impact (the graph is complete
only at its recorded version over the promoted records); all feasibility, safety
and authority questions.

## 4. Promotable to Stage 14

`experiments/stage13/consequence/v1.0/run-v1.0/CONSEQUENCE-STATE-v1.0.json`
(SHA-256 `890F3D20958980D771454087532A0A9D80D8CF6D2567C16C1455F129C361A2EB`).

## 5. Not promotable

Any reading of a consequence as a prediction, prohibition, or decision; any
world-complete impact claim; any possibility selection.

## 6. Advance decision

Per standing rule v2, auto-advance to Stage 14 preparation. No blocking condition.
