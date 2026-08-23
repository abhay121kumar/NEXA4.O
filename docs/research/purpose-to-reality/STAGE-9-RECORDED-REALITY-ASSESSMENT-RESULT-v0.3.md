# Stage 9 recorded-reality assessment result v0.3

> **HELD / SUPERSEDED:** an owner review reproduced four residual defects in these
> controls: a JSON run whose located item failed still graded, a bounded `HOLD`
> satisfied tokens that never mentioned a hold, the domain-erasure gate was a status
> field that nothing executed, and three Lane-A predicates exceeded their cited
> quotes. Preserve this file for audit only; it must not support Stage 9 acceptance.
> See v0.4.

**Status:** REPAIR RERUN COMPLETE — INDEPENDENT REPRODUCTION PENDING — STAGE 9 OPEN  
**Run date:** 19 August 2026  
**Boundary:** `STAGE-9-RECORDED-REALITY-EVIDENCE-BOUNDARY-v0.3.md`  
**Stage 10:** NOT AUTHORIZED  
**Reproduction brief:** HELD — NOT RELEASED

## Outcome

R1-R3 were independently reproduced before repair. The v0.3 controls corrected those
defects and completed one frozen rerun. The grades did not become stronger.

```text
HUMAN -> PURPOSE / INTENT -> NEXA -> REALITY
```

The Herschel/SPIRE records remain bounded evidence about reality, not NEXA's
architecture, ontology or required intermediary.

## Repairs

1. Every capability observation, including the bounded-grade path, requires distinct
   code and run bindings plus a successful whole-run outcome.
2. Overall result and exit code are read from the retained run; passing locator text
   cannot override an overall failure.
3. Every cited Lane-A text page is freshly extracted from the source PDF, compared
   with the pinned index page, and only then used for exact-quote grounding.
4. A separately timestamped run receipt proves the verified freeze preceded the run.
   The freeze manifest contains the exact aggregate recipe.
5. All Python commands used `-B`; the final Stage 9 `.pyc` count is zero.

## Results

- fault/grader preflight: 4/4 generic faults and 12/12 grader cases matched;
- focused tests: 27/27 passed (18 grader, 6 grounding, 3 inventory);
- freeze: 33/33 files, zero mismatches;
- Lane A: 8 admitted source identities, 10 assertions, 15 exact quotes, 2 corpus
  scans, 8 fresh source-PDF page extractions, zero grounding failures;
- one Lane-A item remains visual/unverified and undetermined;
- Lane B inventory: 243 declared = 243 observed, zero mismatches;
- final manifest: 18/18 files, zero failures; and
- Stage 9 remains open; the brief remains unreleased.

Attacks now rejected:

- bounded failing run -> `RED_RUN_OVERALL_FAILURE`;
- bounded code/run path reuse -> `RED_NON_DISTINCT_EVIDENCE_ROLES`;
- PASS assertion lines plus failed overall result/exit code ->
  `RED_RUN_OVERALL_FAILURE`; and
- fabricated derived-index text -> `DERIVED_INDEX_PAGE_MISMATCH` after fresh PDF
  extraction.

| Claim | Grade |
|---|---|
| P5-A | `BOUNDED_DEMONSTRATION_ONLY` |
| P5-B | `BOUNDED_DEMONSTRATION_ONLY` |
| P5-C | `BOUNDED_DEMONSTRATION_ONLY` |
| P5-D | `NOT_BUILT_IN_DECLARED_SCOPE` |
| P5-E | `BOUNDED_DEMONSTRATION_ONLY` |

No claim reached `IMPLEMENTED_AND_REPLAY_VERIFIED`.

## Canonical artifacts

- freeze: `3C317C290D975FDAF1CA403794CD4978630DBA4626E75561000CCD59EC6F4FA5`
- run receipt: `5D3E5CCD092FBCA28E3BD19A3D7D86D7556FAA73BA5BB66BB24E14EF992864F0`
- preflight: `4C6429D1E84F3C18B7B9EBE61E445CB19E1E60F82DFF4CC5BD46F60FE6600C5F`
- Lane A: `D2642F789F0EB068CAB2D70F70DD1835B3BE68664D3180EA160D16381BF88975`
- Lane-B evidence: `02C85A65E1BC273F54576A48ED344A4356152FAEA3E60197AA1046286BA8A1FB`
- Lane-B grades: `BDE69766B0389073BA0FE9E1F5BE1FB85838B82CE16D12146F97C237D182AA36`
- state: `3D9847CF38544ABA807A13A515EA67ABAE072CAD1EC8C1A57ED3F6B13EA4C3A9`
- run manifest: `0DCF5ECC35C3BCFA5DAA380CB5DE54233E3C171AFCA89EF4EF20486A075B8DA7`

Read-only verification:

```powershell
python -B experiments\stage9\recorded-reality\verify_stage9_result_v03.py --project-root . --manifest experiments\stage9\recorded-reality\run-v0.3\STAGE-9-RUN-MANIFEST-v0.3.json
```

## Boundary

This rerun does not establish independent semantic acceptance, NCR-0941 closure,
revision-C supersession, full Point-5 implementation, Stage 9 closure or Stage 10
authorization. The next permitted step is one bounded read-only reproduction only
after the owner explicitly releases the brief.
