# Stage 9 recorded-reality assessment result v0.4

> **HELD / SUPERSEDED:** independent attack reproduced four residual control gaps:
> mutable HOLD eligibility, overstated predicate coverage, incomplete erasure-population
> enforcement, and non-exact run-recipe validation. Preserve this body as history.

**Status:** REPAIR RERUN COMPLETE — INDEPENDENT REPRODUCTION PENDING — STAGE 9 OPEN  
**Run date:** 20 August 2026  
**Boundary:** `STAGE-9-RECORDED-REALITY-EVIDENCE-BOUNDARY-v0.4.md`  
**Stage 10:** NOT AUTHORIZED  
**Reproduction brief:** PREPARED — HELD — NOT RELEASED

## Outcome

Four residual defects were reproduced against the frozen v0.3 controls before any code
was written, then repaired and retested. The grades did not become stronger.

```text
HUMAN -> PURPOSE / INTENT -> NEXA -> REALITY
```

The retained sample remains bounded evidence about recorded reality. It is not NEXA's
architecture, ontology or required middle, and that is now enforced by a scanner rather
than stated in a field.

## What was reproduced before repair

| Defect | Reproduced behaviour |
|---|---|
| Located run outcome unchecked | a JSON run whose located check recorded `ok: false` still graded `BOUNDED_DEMONSTRATION_ONLY` while the whole-run summary passed |
| Bounded hold unscoped | a run whose only judgment was `HOLD` satisfied `stable_visible_subject_identity`, a token that never mentions a hold |
| Domain-erasure gate not executed | the state carried `domain_erasure_check: PASS` with a prose basis; the v0.2 and v0.3 verifiers referenced it zero times and no code scanned for sample terms |
| Predicate exceeded its quote | A-001 claimed *major* and *information-only* from a title-only quote, A-002's pin-allocation clause and A-007's item count sat outside their quotes |

## Repairs

1. **Located run outcome.** A JSON run now resolves the locator to its innermost
   enclosing object, which must record its own positive outcome and no failure; a JSONL
   run resolves it to exactly one outcome row. A passing whole-run summary is necessary
   but not sufficient.
2. **Bounded-hold scoping.** Each claim declares which of its own required tokens may
   rest on a bounded `HOLD`; the rule validator rejects a declared hold token that is not
   one of that claim's required tokens. Only `traceable_answer_or_hold` qualifies.
3. **Executed domain-erasure gate.** Ten universal-contract files are scanned for
   eighteen sample and tool terms with word-boundary matching. Two files are declared
   sample population, and each must actually contain sample vocabulary so the exemption
   cannot hide a domain-laden contract file. The gate runs inside both the run and the
   read-only verifier.
4. **Predicate coverage.** Every Lane-A assertion with text evidence declares the
   predicate terms its quotes carry, and each term must appear inside a verbatim quote.
   A-001's quote was widened to the full register row and its table reading is declared;
   A-002 now carries three exact quotes; A-007's quote now contains the enumeration the
   count is read from.

## Measured results

- frozen controls: 41/41 files, identity and aggregate recipe `PASS`;
- freeze-before-run: freeze `18:44:03.840431Z`, run start `18:44:14.602813Z`, receipt
  binds the freeze hash, ordering `PASS`;
- adversarial preflight: 4/4 generic faults red, 18/18 grader cases matched, ten distinct
  red reasons, and both `BOUNDED_DEMONSTRATION_ONLY` and
  `IMPLEMENTED_AND_REPLAY_VERIFIED` still awarded in positive controls;
- tests: 47/47 passed (23 grader, 8 domain-erasure, 10 grounding, 3 inventory, 3
  synthetic positive), every count parsed from its own command output;
- Lane A: 8 source identities matched, 10 assertions, **17** exact quotes, 8 fresh source
  PDF page re-extractions, 2 corpus scans, **29** predicate terms found inside quotes,
  zero grounding failures;
- one Lane-A item remains visual, unverified and non-promotable;
- Lane B: 243 declared files equal 243 freshly enumerated files, completeness computed;
- domain erasure: `PASS`, 10 contract files clean, 2 sample files correctly populated;
- read-only verifier: `PASS`, 19 manifested files, zero failures.

## Attacks now rejected

- JSON run whose located check failed while the suite passed -> `RED_RUN_LOCATED_OUTCOME_FAILED`
- JSON run whose located object records no outcome of its own -> `RED_RUN_LOCATED_OUTCOME_MISSING`
- `HOLD` outcome offered to a token that does not declare one -> `RED_HOLD_NOT_ACCEPTABLE_FOR_TOKEN`
- a declared hold token that is not one of the claim's required tokens -> rule validation error
- a sample term inside a universal-contract file -> `UNIVERSAL_CONTRACT_CONTAINS_SAMPLE_TERM`
- a file exempted as sample population that carries no sample vocabulary -> `DECLARED_SAMPLE_FILE_HAS_NO_SAMPLE_TERM`
- a predicate term that appears only in a paraphrase -> `PREDICATE_TERM_NOT_IN_ANY_VERBATIM_QUOTE`
- a missing predicate-term declaration -> `PREDICATE_TERMS_MISSING_OR_MALFORMED`

The repair was necessary rather than cosmetic: under the v0.4 rule the v0.3 P5-C run
binding, a `state_before` data fragment, returns `RED_RUN_LOCATED_OUTCOME_UNRESOLVED`. It
was rebound to a uniquely located retained check that records `ok: true` in the same
walkthrough.

## Lane A statuses

| Status | Count |
|---|---:|
| `SUPPORTED` | 7 |
| `DISPUTED` | 1 |
| `MISSING` | 1 |
| `UNDETERMINED(IMAGE_ONLY_REVISION_C_NOT_TEXT_GROUNDED)` | 1 |

## Lane B grades

| Claim | Grade |
|---|---|
| P5-A | `BOUNDED_DEMONSTRATION_ONLY` |
| P5-B | `BOUNDED_DEMONSTRATION_ONLY` |
| P5-C | `BOUNDED_DEMONSTRATION_ONLY` |
| P5-D | `NOT_BUILT_IN_DECLARED_SCOPE` |
| P5-E | `BOUNDED_DEMONSTRATION_ONLY` |

No claim reached `IMPLEMENTED_AND_REPLAY_VERIFIED`.

## Canonical artifacts

- freeze manifest: `E31BA94FA594ACD30A03E27648CDCFA4269031C36CD90FF15A491CC77CA640A0`
- run-start receipt: `A9C0503DC36A7E126CBCF50229F3CAB5B22E43CDC04E2D2A91E12AA17EBAAAAB`
- preflight result: `6B731F06CCC796072AE9210538F0B9657FE684749682BCCFB9B8A88ABE429586`
- domain-erasure policy: `FEBABD19220518B36EEC62A0E6FE600B351682A91468A6DF43160F26E2C2BC18`
- Lane-A assertions: `210344A5649C8C39A39ABB152E4BD91B120F91B957EA6C5157B7CFBAF078DF74`
- Lane-B evidence package: `1F5CA3421C58612116EFB6375C749FF97404D71AB42DC959953C883E718CDE29`
- Lane-B grades: `3C96210A56F292DDDF1B7E4B698DF7F9F1EB11AE732AFBA344466D19F33E1D60`
- recorded-reality state: `8DB64B083B3A9F30D3AA95DFE119FA0B743CAAE6737004C0D1D1ECADA7750F3D`
- run manifest: `9C39C680DD83BDD74613847DED856784003E172A32ABFA795320299A40EB8175`

Read-only verification:

```powershell
python -B experiments\stage9\recorded-reality\verify_stage9_result_v04.py --project-root . --manifest experiments\stage9\recorded-reality\run-v0.4\STAGE-9-RUN-MANIFEST-v0.4.json
```

## Boundary

This rerun does not establish independent semantic acceptance, NCR-0941 closure,
revision-C supersession, complete Point-5 implementation, generality, Stage 9 closure or
Stage 10 authorization. The owner's own v0.3 review is not the independent reproduction,
because the reviewer is not acceptance-independent of the producer. The next permitted
step is one bounded read-only reproduction, only after the owner explicitly releases the
held v0.4 brief.
