# Stage 9 recorded-reality evidence boundary v0.2 repair addendum

**Status:** OWNER-DIRECTED REPAIR BOUNDARY - FREEZE BEFORE RERUN  
**Owner words:** "Stage 9 stays open. Rerun after these fixes, then I will send the brief."  
**Received:** 19 August 2026  
**Supersedes for rerun:** v0.1 grading and grounding controls  
**Unchanged:** v0.1 source scope, two-lane separation, exclusions, vision gate and Stage 10 prohibition

## 1. Why v0.2 exists

The v0.1 run is preserved but invalidated. Independent adversarial checks proved that
its top-grade checker did not establish PASS, role separation or locator specificity;
its real runner supplied inventory completeness as a literal; and its Lane-A verifier
checked source identities without checking exact page grounding.

This addendum changes only those failed controls. It does not broaden NEXA, add a new
research block or introduce an engineering-centric dependency.

## 2. Binding v0.2 Lane-B controls

`IMPLEMENTED_AND_REPLAY_VERIFIED` requires, for every required capability token:

- three distinct project-relative artifacts: participating code, named test and
  retained run;
- verified bytes and SHA-256 for each artifact;
- a locator of at least 16 characters occurring exactly once in its artifact;
- a named-test locator that includes the test identity and its machine-observed PASS
  assertion; and
- a retained-run locator that includes a machine-observed PASS outcome and no failing
  outcome.

An all-FAIL run, reused role path, short locator or non-unique locator is a named red
integrity result. It cannot produce a semantic grade.

`NOT_BUILT_IN_DECLARED_SCOPE` requires a fresh enumeration of the complete v0.1 Lane-B
scope to match the frozen inventory by exact path set, byte count and SHA-256. The
runner and verifier compute this result. They may not supply `inventory_complete` as a
literal. An incomplete or mismatched inventory makes an empty claim `UNDETERMINED`.

The binding rule file is:

`experiments/stage9/recorded-reality/pre-live-v0.2/P5-GRADE-RULES-v0.2.json`

## 3. Binding v0.2 Lane-A controls

Every text-grounded evidence item stores separately:

- source identity and SHA-256;
- PDF page number;
- evidence class `PDF_TEXT_EXTRACT`;
- an exact verbatim quote of at least 16 characters occurring exactly once in the
  freshly extracted page text; and
- a separate concise paraphrase explaining why the quote supports the assertion.

The verifier recomputes source identity and exact quote occurrence against the frozen
page index. `support` is never treated as a quotation.

An image-only page uses evidence class `VISUAL_RENDER_OBSERVATION_UNVERIFIED`, binds
the original source and render bytes, stores no text quote and cannot support a
promotable status. In this rerun, the revision-C portion of A-009 is therefore
`UNDETERMINED(IMAGE_ONLY_REVISION_C_NOT_TEXT_GROUNDED)` unless separately grounded by
an admitted text source. No OCR or visual interpretation is silently called source
text.

Dispute or missing-evidence assertions that depend on corpus coverage also bind a
declared regex and the complete recomputed hit list over the frozen eight-source page
index. The mechanical scan proves coverage; an independent reviewer still checks the
bounded semantic classification.

## 4. Mandatory v0.2 detection cases

Before the real rerun:

- the original four generic faults must remain 4/4 red;
- all-FAIL retained run must become `RED_RUN_NOT_PASS`;
- code=test=run must become `RED_NON_DISTINCT_EVIDENCE_ROLES`;
- a one-character locator must become `RED_LOCATOR_TOO_SHORT`;
- a repeated locator must become `RED_LOCATOR_NOT_UNIQUE`;
- a wrong Lane-A quote must fail grounding;
- visual-only evidence with a supported status must fail grounding; and
- an inventory mismatch must compute `inventory_complete=false` and prevent a
  not-built conclusion.

The repaired positive controls must still pass.

## 5. Vision alignment remains unchanged

Stage 9 establishes an accountable, bounded statement of what the retained record and
existing NEXA artifacts can support. It removes source discovery, identity,
provenance, contradiction and absence-classification burden from the human.

The Herschel/SPIRE records remain historical evidence only. They are not NEXA's
ontology, architecture or required middle. Stage 9 moves from an approved purpose and
sample to an honest recorded starting state for later reality-gap research. It does
not solve the full purpose, operate an engineering ecosystem, or authorize Stage 10.

## 6. Rerun stop

The rerun stops after v0.2 controls, assertions, inventories, grades and manifests are
recomputed and a corrected brief is prepared but not sent. Stage 9 remains open until
the owner reviews the repaired result and releases that brief.
