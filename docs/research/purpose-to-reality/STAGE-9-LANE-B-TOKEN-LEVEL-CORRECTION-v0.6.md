# Stage 9 Lane-B token-level correction v0.6

**Status:** CORRECTION PASS — ABHAY FOUR-ENTRY RECHECK PENDING — STAGE 9 OPEN  
**Date:** 20 August 2026  
**Selected route:** one bounded revision  
**Stage 10:** NOT AUTHORIZED

## Decision

Option 1 was selected because it follows the acceptance-independent review and NEXA's
standing rule to say exactly what happened. The prior evidence was not factually wrong,
but the claim-level `BOUNDED_DEMONSTRATION_ONLY` headline allowed a reader to infer that
the distinctive behavior of P5-A, P5-B, P5-C or P5-E had been demonstrated. Abhay found
that it had not.

This correction therefore withdraws those four claim-level grade presentations from
promotion and preserves their evidence only at token level.

## Corrected presentation

| Claim | Evidence | Missing | Exact claim-level result |
|---|---:|---:|---|
| P5-A | 1/3 | user-controlled viewpoint; multiple-orientation replay | distinctive behavior undemonstrated; not promotable |
| P5-B | 1/3 | live user question; binding to current visible subject | distinctive behavior undemonstrated; not promotable |
| P5-C | 1/5 | stable part identity; user selection; expectation-bound modification; persistence without silent overwrite | distinctive behavior undemonstrated; not promotable |
| P5-E | 2/5 | change-trigger identity; affected-subject identity; explanation path | distinctive behavior undemonstrated; not promotable |

For every entry, the retained evidence is foundation evidence for named tokens only. It
is not presented as a demonstration of the complete claim.

Lane A remains 10/10 independently accepted. P5-D remains independently accepted as
`NOT_BUILT_IN_DECLARED_SCOPE`. Neither is reopened.

## Verification

- pre-freeze adversarial tests: 7/7 `PASS`;
- freeze manifest: 10/10 files, exact recipe and aggregate `PASS`;
- generated correction: 4/4 entries;
- recomputed token counts: P5-A 1/3, P5-B 1/3, P5-C 1/5, P5-E 2/5;
- claim-level promotable: `false` for all four;
- evidence change: `NONE`;
- grade-strength change: `NONE`;
- Stage 9 closed: `false`; and
- Stage 10 authorized: `false`.

## Canonical artifacts

- freeze manifest SHA-256:
  `69411EDD51F42CFA3899D40DDFE378E26E9E2BC1A9562037152804B0D906B71E`
- token presentation SHA-256:
  `C7DF6080CEE67198E01A56E21C5DE55F4EA22A551135A4C2AE2DF4F660312439`
- run manifest SHA-256:
  `4DB196DB567588976E5B3996056E9B488DC763943C6F22B0AFEF9047846FB459`

Read-only verification:

```powershell
python -B experiments\stage9\recorded-reality\verify_lane_b_token_presentation_v06.py --project-root . --manifest experiments\stage9\recorded-reality\run-v0.6\STAGE-9-RUN-MANIFEST-v0.6.json
```

## Exact next boundary

Abhay re-checks only the four corrected presentations. He does not repeat Lane A,
P5-D, PDF reading, inventory review or the full mechanical reproduction. His response
is `PASS` or `HOLD` for whether each token-level statement now says exactly what the
retained evidence demonstrates without suggesting the complete claim works.

Only after that response does the owner decide Stage 9 closure. This correction does
not start Stage 10.
