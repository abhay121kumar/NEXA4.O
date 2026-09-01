# IR-A/B/C closure v1.1

**Status:** CLOSED — `PASS`  
**Recorded:** 29 August 2026  
**Scope:** corrected Stage 11–16 v1.1 chain only

## What passed

The independent replay recomputed and compared the six saved stage states without
importing their producing engines. Eleven saved-chain checks passed. Twelve additional
tests exercised authored-output rejection, claim-to-source derivation, consequence
derivation, authority identity/role/scope, forged direction, overgrading and
cross-stage semantic smuggling. All passed.

The replay reached:

- Stage 11: `UNDERDETERMINED`;
- Stage 12: `UNDERDETERMINED`;
- Stage 13: `UNDERDETERMINED`;
- Stage 16: `HOLD`;
- exact residual: `NO_EVIDENCE_DERIVED_SOLUTION_METHOD`.

## Evidence

- adversarial and cross-stage tests: `12/12` passed;
- saved-chain independent checks: `11/11` passed;
- IR result SHA-256: `C0649422F545E533F068D53D6560A9CD13B7AC4845C1F6778448126AE150BB3D`;
- failures: `0`.

## Boundary

`PASS` proves custody, independent recomputation and exercised rejection power for the
named failure classes. It does not prove that a solution method exists, that the world
model is complete, or that underdetermined claims are true. The programme therefore
reaches its terminal gate in a valid `HOLD`, not in an accountable direction.

