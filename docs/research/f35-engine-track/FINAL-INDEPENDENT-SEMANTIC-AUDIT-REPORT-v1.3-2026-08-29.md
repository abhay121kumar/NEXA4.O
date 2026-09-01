# Complete corrected-chain independent semantic audit report v1.3

**Status:** `PASS` — terminal state remains `HOLD`  
**Recorded:** 29 August 2026  
**Scope:** source/typed boundary, Stage 11 through Stage 16, IR-A/B/C, custody and cross-stage promotion

## Outcome

The first independent probe broke v1.1 with 15 successful semantic mutations even
though its 60 tests were green. A later consistency check then found one common-mode
identifier defect in v1.2 that both its producer and verifier reproduced. Both routes
remain preserved as invalidated history. The complete chain was versioned and rerun as
v1.3.

The official v1.3 audit ran 74 semantic attacks and detected all 74. No attack was
accepted. This result does not establish that a solution exists. The terminal state is:

`HOLD(NO_EVIDENCE_DERIVED_SOLUTION_METHOD)`

## Every chain defect found

| # | Owning block | Defect |
|---:|---|---|
| 1 | Stage 11 v1.1 | `coverage.evidence_derived_existing_solution` could be changed to true without detection. |
| 2 | Stage 11 v1.1 | The residual could claim that a solution exists without detection. |
| 3 | Stage 11 v1.1 | `record_count` was not independently checked. |
| 4 | Stage 12 v1.1 | The promoted-reality provenance summary hash could be substituted. |
| 5 | Stage 12 v1.1 | Residuals could falsely claim a physics model existed. |
| 6 | Stage 12 v1.1 | `constraint_count` was not independently checked. |
| 7 | Stage 13 v1.1 | A graph relation could be changed from `BOUNDED_BY` to `CAUSES`. |
| 8 | Stage 13 v1.1 | An arbitrary graph edge could be added. |
| 9 | Stage 13 v1.1 | The residual could falsely claim a responsible surprise. |
| 10 | Stage 14 v1.1 | `claim_count` was not independently checked. |
| 11 | Stage 14 v1.1 | Grade-count summaries could contradict the actual grades. |
| 12 | Stage 15 v1.1 | `record_count` was not independently checked. |
| 13 | Stage 15 v1.1 | The verifier reproduced an unsupported hard-coded validity interval instead of deriving the authority time boundary from the cited words. |
| 14 | Stage 16 v1.1 | The terminal residual could be changed to `SOLUTION_ESTABLISHED`. |
| 15 | Stage 16 v1.1 | An arbitrary top-level advice field such as `BUILD NOW` was accepted. |
| 16 | Stage 16 v1.1 | An information request could be changed into `SOLUTION_APPROVED`. |
| 17 | Stage 11 v1.2 | Possibility IDs incorrectly began `P12-`; producer and verifier shared the same mistake, so v1.2's audit did not detect it. |

## Corrections

- Every v1.3 verifier compares the complete semantic state, excluding only named
  runtime custody fields. Summary fields, counts, residuals, non-claims, graph edges,
  information requests and terminal state are all recomputed.
- Stage 11 now emits `P11-...` identities and forbids authored methods or contradictory
  coverage.
- Stage 12 recomputes every constraint, residual, quantitative relation and source-state
  digest. No formula is admitted without promoted typed operands.
- Stage 13 recomputes the complete graph, relation types, graph hash, consequences,
  surprise count and residual.
- Stage 14 recomputes all grades, claim-to-source hashes, counts and non-claims.
- Stage 15 now derives terminal-gate role, scope and time boundary from the complete
  exact span in the owner-approved sequential research map. The separate P2R-10
  authorization requirement is also exact-span derived. Identity remains non-authority.
- Stage 16 recomputes routes, gates, de-duplicated effects, information requests,
  terminal residual and all non-claims; arbitrary semantic fields are rejected.
- IR-A/B/C mutates the semantic fields actually consumed at each downstream boundary.
- Frozen contracts bind every next-stage input to the exact promoted hash.

## Historical failure classes re-tested

| Required attack class | v1.3 result |
|---|---|
| authored/teleported possibility | rejected |
| unsupported constraint with false provenance | rejected |
| arbitrary consequence with valid-looking structure | rejected |
| identity/role/scope confused with permission | rejected |
| subject substitution | rejected |
| relation substitution | rejected |
| unsupported quantity/value | rejected |
| unit change | rejected |
| negation | rejected |
| quantifier change | rejected |
| time-boundary removal | rejected |
| family/variant collapse | rejected |
| modality strengthening | rejected |
| attribution substitution | rejected |
| provenance substitution | rejected |
| unsupported inference | rejected |
| zero-hit absence promoted to semantic absence | rejected |
| arbitrary route/consequence injection | rejected |
| cross-stage claim promotion | rejected at the owning and consuming stages |

## Final stage status and hashes

| Block | Status | SHA-256 |
|---|---|---|
| Stage 11 | `UNDERDETERMINED` | `1E7D078A51FECA9DB6183E3A4C755EFE76A26FEF093F6EA2A18A786197FA3055` |
| Stage 12 | `UNDERDETERMINED` | `274B9E4D33B5F356F4867A0D64EF25AEED3E84386D791DACA1219DB0219F9F68` |
| Stage 13 | `UNDERDETERMINED` | `8EAFA4ACF1193ECC37C026B22A3BBE28EEC614BF697FCF7EBCF591803048A2B5` |
| Stage 14 | `DEMONSTRATED` — bounded evidence evaluation only | `B8EE8B462B735F940286D3C8845A72F0CF3DEDB44623ED0AAB6EAD4CF8702D24` |
| Stage 15 | `DEMONSTRATED` — bounded authority derivation only | `403FA8413BC15136E35B730A6FB9B9CEA1B277FDA0273AA4C8B28E62490ECCE1` |
| Stage 16 | `DEMONSTRATED` derivation / `HOLD` result | `8B4E46C728660C441E76810EDDE65B6A0FB46ED19A8DA4F9F476E1F48F2C531C` |
| IR-A/B/C | `PASS` / `HOLD` | `D07549D17820A889246CBB9AACC3A3A3F230C48534E07D62E3D75FE5B2D24EBC` |
| independent semantic audit | `PASS`, 74/74 detected | `492ADEE5B2797E5E93C8AA80DBC96D3CF48340952DC4965D20DED0ABC9DEA004` |

## Verification measurements

- complete stage/IR/typed unit tests: `70/70`, zero failures;
- official semantic attacks: `74/74` detected, zero successful attacks;
- semantic attack distribution: 4 possibility, 4 constraint, 4 consequence,
  4 evidence, 6 authority, 4 direction, 12 source-to-atom, 5 cross-stage,
  26 custody and 5 IR attacks;
- freeze manifests: `9`;
- frozen entries re-hashed and size-checked: `100/100`;
- freeze failures: `0`;
- `git diff --check`: no whitespace error; only existing line-ending warnings.

## Audit-process defects preserved

The audit process itself also exposed and corrected: an invalid downstream test that
mutated an unconsumed field; exception handling that initially treated a fail-closed
verifier exception as a harness crash; UTF-8 BOMs introduced by mechanical v1.3
copying before any run; and one syntax error in the v1.3 IR executor before execution.
None was counted as a successful semantic run. Each stopped before promotion and was
corrected before the official frozen audit.

## Remaining uncertainties

- no evidence-derived real-world solution method has been discovered;
- no purpose-bound physics or compatibility model is admitted;
- no cross-dimension recorded relation supports a responsible surprise;
- detailed design-data presence and lawful-access status remain undetermined;
- no route-specific action, permission or decision is established;
- no Stage 17 safety/execution authorization exists;
- the audit demonstrates detection against the named mutation set, not universal
  semantic correctness or complete world knowledge.

## Exact terminal condition

The finite foundation programme has reached its post-IR-C owner decision gate with a
computed `HOLD`. No Abhay/manual stage gate is required. The remaining choice is a
genuinely irreducible programme-authority decision because evidence cannot determine
what the owner chooses to fund, revise, defer or stop.

