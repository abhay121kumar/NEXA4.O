# DR-001: every phase has a framework gate and a product gate

Date: 2026-09-07. Status: in force.

## Decision

Each roadmap phase is verified twice. The framework gate runs the phase's mechanics on prepared, structured input and
proves that the machinery is correct: transactions, identity, undo, deltas, staging, timelines. The product gate runs
the application end to end from an ordinary prompt and judges the outcome a person would see: is the thing
recognizable, are its parts real and editable, does it move through time, can it be changed in words.

Only the product gate may be reported as "Phase N PASS". A framework gate is reported as exactly that.

## Why

On 2026-09-07 the owner withdrew a programme-completion claim built on framework gates. A frozen provider ignored the
prompt and returned prepared intent; a generic provider copied prepared part names into identical boxes; a test
searched for the same names. The renders showed rows of white boxes for every category. Machinery passing is not the
product working, and reporting it as such hid the missing product.

## Consequences

- Evaluations are never fed their expected answers. Expectations score the outcome after the run and are held out of
  the pipeline.
- Rendered evidence is judged for what it shows, by a person or by outcome-based scoring, not only by luminance,
  size or hash difference.
- Test counts are never offered as evidence of product capability.
