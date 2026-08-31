# PS10 closure — explanation, responsibility and HOLD

**Status:** CLOSED — `DEMONSTRATED`  
**Date:** 31 August 2026 · Freeze `PS10-CONTROLS-FREEZE-v1.0.json`, aggregate
`E50C808553D49A8ADE2572F43CB810752C4471700E4B7D27012725DD8C13175F`

## What the machine built

**EXPLANATION-STATE** (`ps10-explanation/run-v1.0/EXPLANATION-STATE-v1.0.json`,
SHA-256 `DAE20AB7B0BB26DF4B8293AD8AA724B59B2C99996122613BCF6CBA3A0DC32B13`):

- **Verdict trails**: for each scenario, the full derivation from the
  verdict down to declared leaves — 19 nodes each: verdict ←
  F-STABILITY-VERDICT(margin, threshold) ← margin ← F-TIP-MARGIN ←
  component masses ← F-MASS ← radii/heights/densities — every node carrying
  its value, unit, formula identity, source artifact, source SHA-256 and a
  responsibility class. Both trails state their conditionality on the
  declared no-sliding assumption. A node without a live source cannot exist
  in the structure (verified: an invented node citing even the CORRECT
  artifact hash is flagged, because its value resolves to nothing in the
  artifact).
- **Responsibility record**: MACHINE_COMPUTED (masses, moments, margins,
  verdict application, candidate search, proposals, custody, ledger
  verification) / OWNER_DECLARED (benchmark values, threshold, formulas,
  bounds, the 4D/Unreal decision) / **OWNER_PENDING (4 items)**: µ, the PS8
  observation, the acceptance judgment, the PS11 purpose expression.
- **HOLD report, nothing hidden**: the µ INFORMATION_REQUEST, the
  column-mass HOLD(PHYSICAL_MEANS_UNSPECIFIED), the computed seat-height
  insufficiency, and the open acceptance act.

## Evidence

10/10 tests (forged node value, authored node with a correct hash, forged
verdict, stale source sha, omitted holds, omitted pending responsibility,
missing conditionality — all named refusals) · chain fault campaign v1.6
**20/20 detected** across PS2/PS6/PS7/PS9/PS3-core/PS10 guards ·
independent verifier (own hashing, own artifact resolution, own arithmetic)
returned 0 findings on the promoted state · provenance chain re-checked
before composing anything.

## Exit

PS10 closed. PS11 (independent vertical-slice proof and hard stop) is the
only remaining checkpoint, and it opens with an owner-only input: one
previously unseen expression of the purpose, supplied only now that the
chain is frozen — so no implementation could key on wording.
