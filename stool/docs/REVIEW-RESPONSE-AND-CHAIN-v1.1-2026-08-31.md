# Review response — corrected chain v1.1

**Date:** 31 August 2026 · **Trigger:** independent review delivered by the
owner, verified claim-by-claim before any action (nothing accepted blindly).

## Verification of the review itself

I re-established every material claim against the frozen files before acting:

| Review claim | My verification | Verdict |
|---|---|---|
| PS2 has 9 DERIVED values without formula/operand custody, violating the contract typed_value_rule | Confirmed by direct read: 3× `base_z`, `seat_top_z`, `support_boundary.radius`, 4× scenario heights; contract line requires custody | **ACCEPTED — defect** |
| Proposal 2's density 12,100.93 kg/m³ labelled `formula_id: F-MASS` is dimensionally impossible; no physical means exists | Confirmed: F-MASS outputs kg, not kg/m³; the variant carries the forged label. Note: `column_mass_scale` IS contract-admitted as a search direction — the defect is the custody forgery and the promotion to a realizable proposal | **ACCEPTED — defect** |
| Sensitivity is 1085.916935 N·m/m, not ~1088 | Recomputed: (35.7327+75)·9.80665 = 1085.9169; my closure doc said ~1,088 | **ACCEPTED — numeric error** |
| PS6 ran 125 solves, not "hundreds" | 62 (base) + 62 (column) + 1 (seat probe) = 125 | **ACCEPTED** |
| PS10 = explanation/responsibility/HOLD; PS11 = vertical-slice proof + hard stop | Confirmed in the frozen roadmap headings | **ACCEPTED — my summary had them swapped** |
| "Physics gives real ground truth", "the stool genuinely tips", "downsides impossible to omit", "least change", "sealed expression", "no authored answer anywhere", "35 attacks per checkpoint", PS1–PS3 "independent recomputation" | All are overclaims against the contract's own boundaries | **ACCEPTED — wording corrected** (see below) |
| Environment record still says HOLD | Stale: the record was updated to PROVISIONED (with machine-verified evidence) before this review arrived | **REJECTED as stale** |
| "A Launch button is not sufficient verification" | Agreed in principle — and surpassed: the C++ module was compiled and linked through the full toolchain (7/7 build actions) | **MOOT — stronger verification already done** |

## Corrections implemented (versioned; v1.0 artifacts untouched as history)

**PS2 v1.1** — `PS2-ARTICLE-DEFINITION-v1.1.json` retypes the nine structural
values as DECLARED_BENCHMARK_ASSUMPTION (they are benchmark declarations, not
formula outputs; numeric values unchanged); `article_engine_v11.py` now
enforces fail-closed: DERIVED requires formula_id + operand_ids, formula_id
must be in the contract's closed vocabulary, **and the value's unit must equal
the formula's output unit** (the exact Proposal-2 forgery shape is now a
refusal), plus load-plane consistency checks. 16/16 tests.

**PS6 v1.1** — `possibility_engine_v11.py` splits output: realizable geometry
changes (base radius, seat height) may become candidates; `column_mass_scale`
is emitted under `abstract_directions` with HOLD(PHYSICAL_MEANS_UNSPECIFIED),
non-promotable, its probe density honestly typed as a computational
assumption with no formula claim. Verifier re-checks all of it independently.
19/19 tests.

**PS7 v1.1** — proposals only from realizable candidates; the abstract
direction surfaces as a non-promotable HOLD row that the verifier requires;
adverse enumeration explicitly bounded to the three declared metrics with an
unmodelled-consequences note. 15/15 tests.

**Detection power:** 7/7 injected faults caught by named red tests; honesty
note — fault F5's first mutation was a syntax-error crash (not detection),
redone validly and properly detected. Clean-copy control green.

## Corrected chain v1.1 run (freeze aggregate `1C1FA6506127660EA7EDB55372F14090B72092CE8E2DAF0D9B69E14E3BE58771`)

All independent verifications PASS. Values (identical numerics, honest
custody):

- PS2 state `961465893A…` → PS4 `B4032310…`: total 35.7327 kg, COM z 0.174216 m
- PS5 `7D4D85C4…`: S1 +102.833512 SATISFIED; S2 −9.851400 NOT SATISFIED;
  d(margin)/dR = **1085.916935 N·m/m**; µ INFORMATION_REQUEST on both
- PS6 `7059DA67…`: one realizable candidate (base radius **0.209887 m**,
  margin 5.000001 = threshold + 1e-6 numerical guard);
  column ×1.541520 as ABSTRACT_DIRECTION, HOLD(PHYSICAL_MEANS_UNSPECIFIED);
  seat lowering insufficient within the declared 0.55–0.85 m range;
  HOLD(ONLY_ONE_REALIZABLE_CANDIDATE_WITHIN_DECLARED_BOUNDS)
- PS7 `B9550490…`: **one** proposal (PS001-PROPOSAL-1, base radius), S2
  −9.851 → +5.000, adverse: +2.0 kg and +9.9 mm footprint; the column
  direction recorded as non-promotable

## Corrected standing language (binding for all future records)

- The benchmark is an **authored model**: physics is a deterministic,
  independently recomputable **oracle inside the frozen benchmark
  assumptions** — never real-world ground truth, never a real-stool safety
  claim.
- S2: "the simplified benchmark predicts a tipping tendency, conditional on
  the declared no-sliding assumption" — not "the stool genuinely tips".
- "No authored answers" means no authored **material results**; the
  assumptions, formulas, bounds, threshold and purpose class are intentionally
  human-authored.
- Least-change is **per admitted one-variable direction**; no cross-variable
  measure exists.
- Adverse enumeration is complete **only over the three declared metrics**.
- The literal purpose expression is **not yet supplied**; the owner provides a
  previously unseen expression at PS11 (the purpose class is already known).
- PS1–PS3 are validator/test-proven; independent numeric recomputation exists
  for PS4–PS7.
- The 35 attacks are allocated across checkpoints, not all executed at each.
- PS8 shows a time-indexed quasi-static sequence; load interpolation is a
  visualization convention, not dynamics. Display agreement is "numeric
  agreement within the frozen tolerance", never "byte-match".
- PS10 = explanation, responsibility and HOLD; PS11 = independent
  vertical-slice proof and hard stop.

## Gate satisfied

Per the review's conclusion: artifacts preserved as history ✔; PS2 custody
corrected ✔; Proposal 2 demoted to HOLD(PHYSICAL_MEANS_UNSPECIFIED) ✔;
PS2→PS7 re-run with attack suites and independent recomputation ✔; Unreal +
C++ toolchain machine-verified by an actual module build ✔. PS8
implementation may now consume ONLY the v1.1 artifacts.
