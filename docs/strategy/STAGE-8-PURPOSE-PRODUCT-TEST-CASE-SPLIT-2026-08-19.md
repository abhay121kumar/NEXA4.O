# Stage 8 purpose: NEXA product and test-case split

**Status:** OWNER CORRECTION RECORDED  
**Recorded:** 19 August 2026  
**Stage 8:** closed; original records preserved  
**Stage 9:** question defined; research not started

## Binding correction

The earlier clarification incorrectly grouped all five points as dimensions of the
F-35 engine model. The owner corrected that classification:

```text
NEXA PRODUCT
  -> inspect from any angle
  -> ask questions through what is shown
  -> modify a particular part against the human's expectation
  -> reassess achievement percentage and affected consequences

BOUNDED TEST CASE
  -> virtual F-35 aircraft-engine model
       1. looks complete on screen
       2. parts move correctly
       3. simulates airflow, heat, thrust and relevant physics
       4. could actually be manufactured
```

Point 5 is NEXA. Points 1-4 describe the bounded test-case target through which NEXA
is exercised.

## Architectural boundary

The engine model is not the product, NEXA's ontology, NEXA's architecture, or a
required middle between purpose and reality. It is one chosen test environment. The
same NEXA product behavior must remain meaningful when the test case is replaced by a
different object or domain.

The test case can demonstrate bounded behavior. It cannot by itself establish NEXA's
generality, complete correctness, technical feasibility, or product readiness.

## Preserved correction history

The incorrect classification remains preserved in owner clarification 001. The
machine-readable correction is owner clarification 002. Neither record mutates the
closed Stage 8 event chain or its original purpose-state artifact.
