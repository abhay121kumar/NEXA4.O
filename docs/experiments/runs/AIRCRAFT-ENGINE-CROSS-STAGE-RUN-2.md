# Aircraft-engine cross-stage run 2 - corrected result

**Date:** 8 August 2026  
**Verdict at execution:** **PASS for all seven supplemental scenarios, bounded as stated**  
**Current verdict:** **PARTIALLY RETRACTED — AE-E7 withdrawn; AE-E1 through AE-E6 retain their bounded results**  
**Frozen spec:** [`../AIRCRAFT-ENGINE-CROSS-STAGE-STRESS-SPEC.md`](../AIRCRAFT-ENGINE-CROSS-STAGE-STRESS-SPEC.md)  
**Base code SHA-256:** `2e8bc8dc66b81acb02b06dbbc8cc9c762dc5eb3f4246b81c8c2b95d20719d39f`  
**Corrective runner SHA-256:** `3e673d1f575616c56f7a925b6474b01134d893bfcaef098a41cddbc525bac5ac`  
**Raw output:** [`AIRCRAFT-ENGINE-CROSS-STAGE-RUN-2-output.json`](AIRCRAFT-ENGINE-CROSS-STAGE-RUN-2-output.json), SHA-256 `33316cce9558cf4fdc0b79603c13e93eeee02209954da714df618d1cd9e01eac`

> **Correction — 8 August 2026:** the historical AE-E7 row below is preserved but no longer supports formula correctness. The fixture silently set exit mass flow equal to inlet mass flow; the general equation with the later frozen unequal-flow inputs is `34,712 N`, not `33,200 N`. The old dimensional check also could not detect omission of a dimensionally valid pressure term, and measurement detects that omission only when the declared uncertainty permits. See the replacement [`../STAGE-4-CORRECTIVE-SUPPLEMENTAL-SPEC-v1.0.md`](../STAGE-4-CORRECTIVE-SUPPLEMENTAL-SPEC-v1.0.md).

## Results

| Mapping | Result | What was actually demonstrated |
|---|---|---|
| AE-E1 / E1 | **PASS** | Eight source-bounded records fit the common envelope plus four generic linked-record schemas; every required common field was present; no fixture-specific word entered shared field names. |
| AE-E2 / E2 | **PASS** | The real before-further-flight replacement rule plus a declared synthetic operate-before-replacement demand was infeasible; dropping either hard constraint restored feasibility; the post-replacement control was feasible. |
| AE-E3 / E3 | **PASS** | Issued/binding directive, withdrawn proposal and issued/non-coercive recommendation retained separate lifecycle, force, authority and evidence dimensions. No new recommendation authority kind was needed. This sample did not test measured-plus-disputed coexistence. |
| AE-E4 / E4 | **PASS** | Five synthetic states produced the frozen later-of results. Due became true only after both calendar and usage events; unknown usage used the source's alternate calendar branch. No date/count arithmetic was used. |
| AE-E5 / E5 | **PASS** | Qualifying previous evidence was admitted only through the successor's credit clause and received a new evaluation; out-of-scope evidence was rejected and no verdict was copied. The six-node NTSB causal path was traversed with a graph-relative completeness label. |
| AE-E6 / E6 | **PASS** | A scripted 3,000-to-1,600 manipulation retained two interpretations and correction history, produced a change proposal, and was blocked from direct issue without qualified authority. H7 remains unproven. |
| AE-E7 / E7 | **PASS** | The dimensioned NASA equation produced `33,200 N` with standard uncertainty `358.226 N` and expanded uncertainty `716.452 N`; a missing 3,000 N pressure term was rejected; a mass-for-mass-flow input was blocked before execution; producer and evaluator were distinct. |
| Integrity | **PASS** | All 18 retained source artifacts plus the locked charter and roadmap matched their frozen hashes (20/20). |

## Million-record correction and limit

Run 2 materialized exactly 1,000,000 unsigned record identities in 4,000,000 bytes. Their SHA-256 was `02e21fa3c89fa7d7b61826918a8bd35d3127827b4ef3f3ee47ade5e64e3c2a80`. Materialization plus affected-subgraph traversal took 29.126 ms on this run. The frozen 12-record affected set was returned with zero misses, zero false positives and zero unaffected controls; the declared cycle was present and traversal terminated.

This is **not a representative million-record benchmark**. Records contain only compact identities; dependencies are sparse; there is no storage engine, concurrency, network, authorization workload, recalculation workload or realistic distribution. It demonstrates only exactness and termination for this constructed shape. Q8 and the Stage 5 benchmark obligation remain open.

## Corrected findings from the earlier probe

- **Real additions:** computable applicability/effectivity, explicit compliance credit, formula/dimension custody and bounded assurance claims.
- **Clarifications rather than new concepts:** structured normative effect and explicit separation of lifecycle, coercive force and authority scope.
- **Retracted as false gaps:** a special recommendation authority and a new assertion kind solely for prohibition.
- **Retracted test logic:** mixed date/count `max()` and the hard-coded per-party failure.

## Regression rerun

After the cross-stage changes, the seven authoritative existing Stage 4 scripts were rerun using [`rerun_stage4_final_suite.py`](../../../experiments/rerun_stage4_final_suite.py). All exited 0; all seven script hashes matched; all seven historical output hashes matched before and after, byte-for-byte. Raw regression output: [`STAGE-4-AUTHORITATIVE-REGRESSION-RERUN-2026-08-08-output.json`](STAGE-4-AUTHORITATIVE-REGRESSION-RERUN-2026-08-08-output.json), SHA-256 `45f76cd4b6137d92e8510efcb79ed4ac9a653e3bca3f29a6d825a09d69851129`.

## Final boundary

The supplemental aircraft scenarios survived this run. They do not prove universality, airworthiness, compliance, production readiness, representative scale, a real workspace, or a product-domain choice. Stage 4 remains open for owner review; Stage 5 has not started.
