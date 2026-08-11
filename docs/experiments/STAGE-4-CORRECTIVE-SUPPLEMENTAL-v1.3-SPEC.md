# Stage 4 corrective supplemental v1.3 specification

**Frozen:** 9 August 2026, before v1.3 implementation  
**Status:** FROZEN TEST SPECIFICATION - NOT YET EXECUTED  
**Basis:** exploratory boundary probes against immutable v1.2 after `SUPP-RUN-3`

v1, v1.1 and v1.2 remain immutable history. This is a bounded apparatus-hardening supplement, not an eighth roadmap experiment and not a claim of production completeness.

## Verdict boundary

A pass means only that the new guards handle the predeclared boundary cases and that representative injected faults turn named assertions red without crashing. It cannot establish general design adequacy, human usability, scale, concurrency, real-world truth, compliance, certification, airworthiness or exhaustive input validation.

## C18 - admitted change proposal before release

A release gate may evaluate only a minimally admitted `ChangeProposal`:

- ID, subject, parameter, before value, after value and originating event are non-empty strings;
- consequence class is one of `low`, `medium`, `high`, `safety-critical`;
- a malformed proposal is not released even with a qualified grant and completed impact assessment; and
- the exploratory blank-proposal counterexample is a mandatory regression.

This does not pretend the throwaway dataclass implements every Stage 3 proposal field.

## C19 - non-empty, identified release criteria

- an empty criteria registry returns `undetermined`, never `permitted`;
- blank or duplicate criterion IDs return `undetermined` and are reported;
- disposition or waiver keys not present in the registry return `undetermined` and are reported; and
- a valid non-empty registry retains C17 behavior.

## C20 - typed threshold truth

`ThresholdEvent.reached` must be exactly `True`, `False` or `None`. Strings, integers and other truthy/falsy values are invalid before due calculation. The string `"False"` counterexample is mandatory.

## C21 - closed presence vocabulary

- bearing is one of `zero-implies-absent`, `nonzero-implies-present`, `both`, `no-bearing`;
- observation value kind is one of `zero`, `nonzero`, `explicit-absence`, `explicit-presence`;
- observation time and evaluation-window bounds are offset-aware instants; and
- invalid vocabulary or time returns `invalid`, not `unknown`, and never raises.

## C22 - finite typed quantities and admitted formula specification

Before formula execution:

- every magnitude is a real number, is not Boolean, and is finite;
- formula ID, version and source artifact are non-empty;
- source SHA-256 is exactly 64 hexadecimal characters; and
- invalid magnitude or specification returns `executed=false`, no result, no verdict and no output assertion.

The non-numeric, NaN and Infinity counterexamples are mandatory.

## C23 - qualified projection request and relation identity

- `valid_at` and `known_at` must be offset-aware instants and layer must be declared;
- invalid request qualifiers return `invalid` without comparing timestamps;
- relation IDs must be non-empty and unique within one projection; and
- valid v1.2 authority, endpoint and cycle behavior remains unchanged.

The offset-naive, no-relation crash counterexample is mandatory.

## Required suite and detection power

Each C18-C23 rule has positive, negative and boundary rows with `cannot_prove`. The suite must retain the exact v1.2 36-row stdout hash and the exact v1.1 60-row stdout hash. At least one representative fault per rule must turn a named row red; a crash is failed detection.

## Formal runner

The runner must verify frozen source hashes, run the v1.3 suite twice with zero exit/stderr and byte-identical original stdout, reproduce v1.2 and v1.1 exact stdout hashes, run detection power with zero misses/crashes, and rerun authoritative E1-E7 unchanged.

## Stop boundary

After C18-C23, remaining production-grade validation, storage, concurrency, representative users, real workspaces, performance at scale, domain certification and exchange remain assigned to later stages or future authorized protocols. They are not silently converted into more Stage 4 experiments.
