# Stage 9 recorded-reality assessment result v0.1

**INVALIDATED — HISTORICAL ONLY.** The v0.1 result does not survive the adversarial
repair audit. See `STAGE-9-V0.1-RESULT-INVALIDATION-2026-08-19.md` and v0.2.

**Status:** ASSESSMENT COMPLETE — ACCEPTANCE-INDEPENDENT LANE-B REPRODUCTION AND OWNER CLOSURE PENDING  
**Run date:** 19 August 2026  
**Boundary:** `STAGE-9-RECORDED-REALITY-EVIDENCE-BOUNDARY-v0.1.md`  
**Stage 10:** NOT AUTHORIZED

## 1. Outcome first

The frozen Stage 9 assessment completed without widening either evidence lane.

- Lane A admitted and hash-verified the exact eight-source Herschel/SPIRE subset.
- Lane A produced ten bounded recorded-reality assertions: seven `SUPPORTED`, one
  `DISPUTED`, one `MISSING` and one `SUPERSEDED`.
- Lane B inventoried 243 declared project files and mechanically graded all five
  Point-5 claims under the frozen prewritten rules.
- The domain-erasure check passed: the generic assertion/grade shape does not depend
  on Herschel/SPIRE concepts. The sample remains evidence rather than architecture.
- No internet, external held-out package, F-35 source or undeclared local source was
  admitted.

This is not yet a final Stage 9 closure. The frozen human-work boundary still requires
an acceptance-independent person to reproduce any supported Lane-B grade and the
owner to approve, correct, defer or reject closure and promotion.

## 2. Lane A — what the admitted records establish

The strongest bounded result is:

1. the NCR register records `HP-121432-ASED-NC-941` as a major, information-only NCR
   concerning SPIRE SIH double pin allocation at pin 7 bundle C3;
2. the released EICD issue history records implementation of a similarly described
   `HP-121432-CASA-NC-0941` and a pin-allocation update;
3. the technical note records NCR 0941 among four independently found EICD NCRs and
   states collectively that later EICD updates and related hardware modifications
   reflected their dispositions;
4. the admitted records do not explicitly prove that the ASED and CASA identifiers
   are the same governed NCR identity; and
5. the admitted records do not contain NCR-0941-specific closure, authority or
   disposition rationale.

Therefore:

- the identifier-equivalence assertion is `DISPUTED`;
- NCR-0941-specific closure evidence is `MISSING` within the frozen corpus;
- implementation/change wording is not promoted into closure; and
- absence in this corpus is not promoted into a claim that the evidence never existed
  elsewhere.

The eight-source sufficiency assumption held for this bounded Stage 9 purpose. The
subset was sufficient to classify identity, revision/time, recorded NCR status,
implementation wording, readiness/test state, drawing succession, identity dispute
and missing closure. It is not sufficient for complete historical or physical-world
reconstruction.

The complete assertions and evidence bindings are in:

`experiments/stage9/recorded-reality/run-v0.1/LANE-A-ASSERTIONS-v0.1.json`

SHA-256: `9E7F8325D70AD4EB15CD6AAD661F59045F71995E035577884FB1157EC517A796`

## 3. Lane B — what the existing NEXA work actually supports

| Claim | Mechanically computed grade | Exact boundary |
|---|---|---|
| `P5-A` inspect the visible subject from any angle | `BOUNDED_DEMONSTRATION_ONLY` | A stable static evidence-panel case existed; arbitrary-angle inspection and orientation replay did not. |
| `P5-B` ask questions through what is shown | `BOUNDED_DEMONSTRATION_ONLY` | Fixed pre-authored questions produced traceable answer/HOLD panels; live question intake bound to a visible subject did not exist. |
| `P5-C` select and modify a part against an expectation | `BOUNDED_DEMONSTRATION_ONLY` | A synthetic manipulation retained before/after state and immutable proposal history; no actual visible part was modified against a live expectation. |
| `P5-D` report a defined post-modification achievement percentage | `NOT_BUILT_IN_DECLARED_SCOPE` | No bound post-modification numerator, denominator, purpose/expectation link and limited percentage output existed. |
| `P5-E` identify and explain what a modification affects | `BOUNDED_DEMONSTRATION_ONLY` | Synthetic recorded-relationship traversal identified bounded affected records and refused world completeness; the full Point-5 claim was not implemented. |

No claim reached `IMPLEMENTED_AND_REPLAY_VERIFIED`. No hash, locator or schema failure
was relabelled as absence.

The evidence package exposes each exact code path, SHA-256, locator, retained run path
and named test where used:

`experiments/stage9/recorded-reality/run-v0.1/LANE-B-EVIDENCE-PACKAGE-v0.1.json`

SHA-256: `C3BCF1940E7C081285802ED1EC046334A8E5BFA0FDFAD9B40EECC0EDB2E4CD72`

The stored mechanical result is:

`experiments/stage9/recorded-reality/run-v0.1/LANE-B-GRADE-RESULT-v0.1.json`

SHA-256: `4F7E91D6F69D0DE0D399F621FE06450E49BF35AC162270A7719E2BD11601BF48`

## 4. Control verification

Fresh execution produced:

- frozen pre-run package: `PASS`, 12/12 files;
- generic injected faults: 4/4 named assertions correctly turned red;
- injected grader cases: 5/5 matched;
- preflight/grader unit tests: 11/11 passed;
- synthetic positive-control tests: 3/3 passed;
- Lane A source identity: 8/8 path, byte and SHA-256 checks passed;
- Lane B inventory recheck: 243/243 files, byte-identical inventory;
- real Lane-B grades: five mechanically recomputed, zero red results;
- domain-erasure check: `PASS`; and
- read-only Stage 9 result verifier: `PASS`, 13 manifest files, ten Lane-A
  assertions and five Lane-B grades checked.

Read-only reproduction command:

```powershell
python -B experiments\stage9\recorded-reality\verify_stage9_result.py --project-root . --manifest experiments\stage9\recorded-reality\run-v0.1\STAGE-9-RUN-MANIFEST-v0.1.json
```

Expected aggregate result:

```text
status=PASS
manifest_files_checked=13
lane_a_assertions_checked=10
lane_b_grades_recomputed=5
failures=0
```

## 5. Canonical state and limits

Canonical state:

`experiments/stage9/recorded-reality/run-v0.1/RECORDED-REALITY-STATE-v0.1.json`

SHA-256: `BBA7CD1F7AA5758859B34D0F8885F664CA5D21C66DAD18E974605C43D3DF124B`

Run manifest:

`experiments/stage9/recorded-reality/run-v0.1/STAGE-9-RUN-MANIFEST-v0.1.json`

SHA-256: `61098754AC341D0A0A857A3F62AADDC827A4F60B250385D1875A4C87B18682F8`

This result does not claim:

- that retained records equal complete reality;
- that NCR 0941 is closed;
- that ASED-NC-941 and CASA-NC-0941 are proven identical;
- that Point 5 is implemented;
- that Stage 10 may start;
- product readiness, market displacement or formal accuracy; or
- any engineering tool, document hierarchy or sample-specific concept as NEXA's
  architecture.

## 6. Exact next gate

The next action is one bounded read-only reproduction by an acceptance-independent
person using the command above. That person records only `PASS` or the exact mismatch;
they do not alter the evidence, rules or grade package.

After that reproduction, the owner chooses Stage 9 `CLOSE AND PROMOTE`, `CORRECT`,
`DEFER` or `REJECT`. Until both actions occur, the ten Lane-A assertions are only
candidate inputs to Stage 10 and Stage 10 remains closed.
