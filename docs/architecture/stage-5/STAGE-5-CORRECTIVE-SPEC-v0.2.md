# Stage 5 corrective specification v0.2

**Status:** ACTIVE CORRECTION — Stage 5 remains open. This specification does not
approve Stage 5, start Stage 6, amend the charter, select a technology, or create a
product implementation.

## Why v0.1 is not the current baseline

The v0.1 runner passed, but independent adversarial execution reproduced six defects
that contradict its reported conclusions:

1. Calling a release-baseline clause as workspace responsibility `R13` recorded a
   bypass **and still created the baseline**.
2. A fabricated grant dictionary that was never issued was accepted for release.
3. A waiver containing only `authorized: true` made an incomplete criterion ready.
4. An assertion accepted an invented source-entry dictionary with no retained source;
   an interpretation also accepted an event that was never retained and a selection
   outside its candidate set.
5. The formal runner wrote current hash prefixes but never compared them to the full
   expected charter and roadmap digests; it also did not run document-link verification.
6. The component sweep proved only behaviour of one greedy clustering heuristic. It
   did **not** prove 51 additional mandatory separations. A two-package map satisfies
   all five declared constraints while co-locating pairs the heuristic called forced
   apart.

The historical v0.1 documents and result artifacts remain retained. They are not an
approval basis.

## Corrective scope

The v0.2 apparatus must establish only the properties it claims to test:

- A producer mismatch is refused before a handler runs and creates no governed record.
- Grant, waiver, execution authorization, and release decision checks use retained,
  structured, scoped, time-bounded records rather than caller-provided truthy fields.
- An assertion's source entry resolves to a retained source event. An interpretation
  resolves to a retained event and may select only one of its retained candidates.
- The catalogue states exactly five logical component-separation constraints. Sweep
  results are labelled heuristic sensitivity observations, never mandatory boundaries.
- The formal runner compares full locked-file SHA-256 values, fingerprints every
  Stage-5 source file before and after execution, qualifies fault detection by red
  rows without crashes, and runs document-link verification.

## Required negative controls

Each correction must have a named test that turns red for the old behaviour:

- wrong-responsibility release attempt;
- fabricated grant and boolean waiver;
- unretained source/event and invalid candidate selection;
- forged execution authorization and unauthorised assumption resolution;
- a legal two-package map co-locating a pair the old heuristic called forced apart;
- changed locked hash, source fingerprint, and broken relative link controls.

## Completion boundary

A successful v0.2 run would show that this **checkable specification apparatus** is
honest about the listed contract paths. It would not prove the architecture correct,
general design adequacy, human usability or H7, scale, concurrency, storage,
certification, exchange, or any product-runtime security property. Owner review and
approval remain the only way to close Stage 5.
