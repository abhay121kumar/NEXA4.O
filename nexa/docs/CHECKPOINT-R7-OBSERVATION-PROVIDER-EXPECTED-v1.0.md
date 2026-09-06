# CHECKPOINT R7 - REPLACEABLE OBSERVATION PROVIDER - EXPECTED BEHAVIOUR

**Frozen 2026-09-05 before R7 code.** This checkpoint generalises the input
edge without making perception the NEXA product.

An observation provider receives a bounded, custody-verified source span and
returns zero or more **candidates**. Every candidate must carry its proposed
type, source identity and digest, exact source span or time range, provider and
method identity, uncertainty, and a failure reason when it cannot answer.

The response has no field for `accepted`, `verified`, `promoted`, `authority`
or `release`. Conflicting candidates are retained; the provider cannot choose
which becomes reality. Admission validates the envelope only. Independent
checking and a human-controlled promotion boundary remain later operations.

LiDAR segmentation, video features and deterministic measurements are possible
replaceable implementations. None is a dependency of this checkpoint.

## Machine pass conditions

1. The interface is domain-free and contains no stool, LiDAR, video or vendor
   type.
2. A complete candidate is admitted as a candidate, never as established fact.
3. Missing provenance, source digest/span, method identity, or a non-finite or
   out-of-range uncertainty is refused with a named reason.
4. Two conflicting candidates survive as two candidates.
5. Provider refusal is distinct from an empty successful observation.

## Closure boundary

Source and tests may be completed without a human. R7 cannot be called runtime
verified while the literal no-C-drive rule prevents an Unreal build/test run.
It also does not authorize connecting ScanPlan, an LLM, or any network service.

