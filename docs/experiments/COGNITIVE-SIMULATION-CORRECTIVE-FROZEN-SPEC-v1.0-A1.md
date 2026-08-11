# Cognitive-simulation corrective frozen specification v1.0 — amendment A1

**Frozen:** 8 August 2026, before corrective-harness implementation  
**Reason:** the first frozen C6 control contained a mathematical error discovered during implementation design  
**Effect:** replaces only the final two sentences of C6; every other v1.0 requirement remains unchanged

## Error retained in v1.0

v1.0 required the self/cross gap to disappear when `alpha = 0` in the candidate-writing model:

`preference_i = clip(candidate_i + alpha * tendency_i)`.

That is false. At `alpha = 0`, the rule becomes `preference_i = candidate_i`; it still anchors the blank preference to the first shown candidate and can still generate a self/cross gap. `alpha` controls displacement from the anchor, not whether candidate anchoring occurs.

## Corrected C6 control

Compare:

1. a genuinely stable judge whose preference vector is fixed before either path and is unchanged by candidates;
2. a candidate-writing judge whose blank dimensions are set by `clip(candidate_i + alpha*tendency_i)`.

Required results:

- the stable judge gives the same preference state under both paths and therefore zero self/cross advantage attributable to preference writing;
- the candidate-writing judge produces path-specific preference states and a positive self/cross advantage for at least one frozen non-degenerate pair;
- setting `alpha = 0` does **not** remove the candidate anchor, and the harness must demonstrate this rather than claim otherwise;
- evaluating the same candidate set in a different order changes the written preference whenever the first candidates differ, confirming order dependence.

Disposition remains **NOT EMPIRICALLY TESTED**: the run identifies consequences of two declared models and cannot decide which model describes a person.

