# Stage 10 gap run — corrected v1.1 route — result record

**Status:** RUN COMPLETE — AWAITING OWNER CLOSURE DECISION  
**Date:** 29 August 2026  
**Authorization:** owner instruction of 29 August 2026: "AUTHORIZE STAGE 10
EXECUTION. Run Stage 10 using only the frozen v1.1 route and controls." with the
explicit boundaries: reverify all frozen hashes fail-closed; use only the promoted
Run-2 artifact; execute only Stage 10; no new sources; preserve R2A-009/010/011 as
undetermined; stop at the closure/decision package.  
**Supersedes for Stage-10 purposes:** the invalidated v1.0 run
(`experiments/stage10/gap/run-v1.0/`, banner preserved) — see
`STAGE-10-GAP-CLOSURE-2026-08-23.md` (INVALIDATED) and
`AUTONOMOUS-SWEEP-INDEPENDENT-AUDIT-2026-08-23.md`.

```text
HUMAN -> PURPOSE / INTENT -> NEXA -> REALITY
```

## 1. Exact inputs and controls

| Item | Path | SHA-256 |
|---|---|---|
| Promoted Run-2 typed reality (sole reality input) | `experiments/stage9/recorded-reality-run-2/typed-semantic-v1.0/run-v1.0/RUN2-TYPED-SEMANTIC-RESULT-v1.0.json` (28,017 B) | `2A469586D7398D7D8641C24DD4B02815BD5F4491638BB07A9598AFBA02CABD69` |
| Frozen controls manifest | `experiments/stage10/gap/v1.1/STAGE10-CONTROLS-FREEZE-v1.1.json` | file `78A2D8C047C21CCD59B8E43FAB287261E0A443FC09FEF89F48E3D0D0DABA9941`; aggregate recorded inside it `D9C9D355F1360D18AD75078FD78AF891ACE24E72CB099FA95ADA389B17B709CA` |
| Frozen contract | `experiments/stage10/gap/v1.1/GAP-CONTRACT-v1.1.json` | bound in the freeze |
| Frozen engine | `experiments/stage10/gap/v1.1/gap_engine_v11.py` | bound in the freeze |
| Capability record (D4 only) | `experiments/stage9/recorded-reality/run-v0.6/LANE-B-TOKEN-PRESENTATION-v0.6.json` | `C7DF6080…312439` (hash-bound in contract) |
| Purpose state + clarifications 001/002 + Stage-9 promotion manifest | per contract `inputs` | hash-bound in contract |

## 2. Run-start verification (fail-closed, all passed before the engine ran)

- 3/3 frozen control files reverified byte-for-byte against the freeze manifest,
  and the aggregate recipe recomputed and matched.
- 6/6 contract input files reverified (bytes + SHA-256). Verification failures: 0.
- Frozen detection suite executed pre-run: **20/20 PASS**.
- Run-start receipt written before the engine call, binding freeze file hash,
  aggregate hash, runner hash and all verified inputs:
  `run-v1.1/RUN-START-RECEIPT-v1.1.json`.
- Fail-closed behaviour was separately demonstrated on scratch copies (never on the
  frozen route): a one-byte tamper of a frozen control → refused (exit 2); a
  one-byte tamper of the promoted input → refused (exit 2); an intact copy runs and
  reproduces **identical semantic results**; a rerun over an existing run directory
  is refused (no overwrite).

## 3. Dimension results (`run-v1.1/GAP-STATE-v1.1.json`, SHA-256 `C4C82FEB9D43A59DDDC6247225930145AEBA8C4B44098941EDFD73464EC6AA14`)

| Dim | Title | Outcome | Reason / basis |
|---|---|---|---|
| D1 | desired deliverable exists and can be viewed | `GAP_UNDETERMINED` | `DESIRED_DELIVERABLE_EXISTENCE_UNDETERMINED` — R2A-010 is `UNDETERMINED_SEMANTIC_PRESENCE`; a phrase scan and MIME inventory cannot establish existence or non-existence of a virtual working model |
| D2a | engine-family identity resolvable from public record | `PURPOSE_ALREADY_SATISFIED` | R2A-001, R2A-004, R2A-005, R2A-006 all `SUPPORTED_AS_SOURCE_LITERAL` — the F135 family identity closes across USAF, GAO and the manufacturer; nothing needs changing on this dimension |
| D2b | variant/version/configuration identity | `GAP_UNDETERMINED` | `PURPOSE_VARIANT_VERSION_CONFIGURATION_UNRESOLVED` — no admitted assertion resolves a specific variant/version/configuration and the purpose itself leaves it open; family-level support is not variant-level resolution |
| D3 | design-grade data available for a full working model | `GAP_UNDETERMINED` | `DESIGN_GRADE_DATA_AVAILABILITY_UNDETERMINED` — R2A-009 `UNDETERMINED_SEMANTIC_PRESENCE`, R2A-011 `LEGAL_ACCESS_STATUS_UNDETERMINED` |
| D4 | NEXA Point-5 distinctive behaviours | `GAP_ESTABLISHED` | the independently accepted v0.6 capability record itself states the deficiency: P5-A 1/3, P5-B 1/3, P5-C 1/5, P5-E 2/5 tokens evidenced, each `DISTINCTIVE_BEHAVIOR_UNDEMONSTRATED`; scope is "against the independently accepted capability record" — this is a positive-record gap, not an absence inference |

Outcome counts: `GAP_UNDETERMINED` 3 · `PURPOSE_ALREADY_SATISFIED` 1 ·
`GAP_ESTABLISHED` 1. Points 1–4 of the owner's expectations inherit D1 per the
frozen contract note (a property expectation cannot be evaluated against an
artifact whose existence is undetermined). P5-D remains a standing accepted
capability gap, not recomputed.

## 4. Treatment of the three Run-2 undetermined states

R2A-009, R2A-010 and R2A-011 entered and left the run as **undetermined**. None
was converted into an established gap or an absence claim; each produced
`GAP_UNDETERMINED` on the dimension it feeds. The engine's structural guard makes a
reality-dimension `GAP_ESTABLISHED` a run-aborting error, and the pre-run suite
proves that guard fires (fault-injection F1).

## 5. Adversarial/control status

Detection suite 20/20 in the frozen state, rerun as a run-start gate. Three
injected faults into scratch copies (absence-to-established reintroduction,
resolution-kind collapse, legacy-status acceptance) were each caught by named red
tests with zero suite import crashes, recorded in the freeze manifest. The
`nothing needs changing` answer was reached on real data (D2a), so the run cannot
be accused of manufacturing gaps to justify itself.

## 6. What this run did NOT do

No Stage 11–16 work, no integration rehearsal, no final gate, no Stage 17, no new
source or acquisition, no modification of any frozen or historical artifact, no
world-level claim. All outputs are new files under
`experiments/stage10/gap/v1.1/run-v1.1/`.

## 7. State and next gate

Stage 10 is **RUN COMPLETE — NOT CLOSED**. Closure requires the owner's decision on
the Stage-10 closure package (presented 29 August 2026). If closed `DEMONSTRATED`,
the promotable artifact to Stage 11 is `GAP-STATE-v1.1.json`
(`C4C82FEB…6AA14`) — the five traced dimension results only; no feasibility,
ranking, world-absence or legal conclusion is promotable. Stage 11 would then be
the next single sequential stage and requires its own owner authorization.
