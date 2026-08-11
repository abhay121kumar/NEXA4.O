# P3 corrective specification — E2 run 3

**Status:** FROZEN BEFORE E2 RUN 3 · 6 August 2026

## Why v2 exists

The original counterfactual treated an unshaded glazing fraction as though it were the
same fraction of winter heat gain. The source does not support that calculation. This
version tests only the geometry the source establishes.

## Fixed counterfactual

- variable: fraction of the four porch-affected windows left unshaded in winter;
- domain: `0.00` through `1.00` in increments of `0.01`;
- retained fixed context: the porch geometry leaves about `0.50` unshaded;
- declared synthetic hard constraint: require `1.00` unshaded while retaining that porch
  geometry;
- satisfiable control: require at least `0.40` unshaded; and
- the synthetic constraint is attributed only to the test apparatus, never to NIST or
  Building Science Corporation and never counted as a real brief.

The real source record remains a trade-off, not a proof of infeasibility.

## Pre-written verdict conditions

The hard counterfactual is `infeasible` only if no domain value satisfies both fixed
geometry and the synthetic requirement. The reported conflict set must contain those two
constraints, and removing either must make the remainder satisfiable.

The separate human explanation passes only if it names:

1. the retained porch-geometry constraint and its source party;
2. the synthetic all-unshaded constraint and its test-only party;
3. the conflicting values, about `0.50` and `1.00`; and
4. the fact that no exact thermal-gain ratio is inferred.

The satisfiable control prevents a checker that labels every set infeasible from passing.

## Frozen breadth input

`P1-V2-FIXTURES.json` SHA-256:
`281cb42176515bba57bd16d11ac1f3e540483f6e6dd14e5962efee52f670af2f`.

- 20 retained records: 8 physical facilities and 12 software/governance;
- 80 principal assertions;
- 30 hard constraints: 13 physical, 17 software/governance;
- 6 soft constraints: 5 physical, 1 software/governance; and
- 44 non-constraint assertions.

Every record must appear in the report. Scope-separated requirements from different
briefs are not declared conflicting merely because their wording differs. A zero-conflict
breadth result means no contradiction was formalised at this depth; it does not prove the
source documents contain no deeper tension.

