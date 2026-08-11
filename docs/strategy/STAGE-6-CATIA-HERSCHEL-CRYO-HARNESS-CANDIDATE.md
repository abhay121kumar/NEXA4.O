# Stage 6 CATIA candidate — Herschel PFM cryo-harness

**Status:** FIVE-LAYER PUBLIC CATIA-WORLD CHAIN VERIFIED; CANDIDATE, NOT DOMAIN SELECTION  
**Date:** 10 August 2026  
**Scope:** Herschel Proto-Flight Model cryogenic harness, including the SPIRE Scientific Instrument Harness  
**Decision effect:** retain as the leading CATIA-only proof candidate. This finding does not close Stage 6 or make CATIA NEXA's centre.

## Question

Can one real public project in the CATIA world show:

`rules -> design -> change -> approval/release -> test evidence`?

## Answer

**Yes, at controlled subsystem resolution.**

The public ESA Herschel archive now supplies every layer from one real harness programme. It also supplies one exact named change, NCR `0941`, that enters a signed released interface-control baseline. The evidence following release verifies the harness configuration at subsystem level, but no retained test row explicitly says that it closes NCR `0941`. That distinction is preserved.

This is stronger than the earlier finding, which relied mainly on a later technical note's references. It is still not a native-file or pin-specific closed-loop proof.

## Five-layer chain

### 1. Rules

The controlled Herschel documents define:

- the instrument-interface baseline and its change/approval route;
- harness routing, connector/pin allocation, electrical limits, continuity, insulation, resistance, capacitance, and configuration obligations; and
- verification methods, models, evidence records, and responsible parties.

The signed `SCI-PT/09884` instruction states that an instrument change request is evaluated by the prime contractor and approved or rejected by ESA. It defines approval as acceptance of the implications and consequences of the requested change. This is process authority, not evidence that a particular NCR was approved.

### 2. CATIA-based design

Technical note `HP-2-ASED-TN-0113` states that branch lengths came from the 3D CATIA cryo-harness models and that these lengths fed electrical predictions. Public released drawings `HP-2-ASED-ID-0081-*` show the configured PFM cryostat harness and carry issue-to-issue drawing change lists.

The later verification package preserves the same engineering chain in tabular form:

`harness identity -> connector/pin -> CATIA length -> predicted resistance -> as-built length -> manufacturer measurement -> ASED/IDAS measurement`

CATIA is therefore evidenced as a design producer connected to the physical configuration and calculations, not merely named as a corporate tool.

### 3. Change

The signed V9 NCR register records:

- `HP-121432-ASED-NC-896`: SPIRE SIH CVV external-harness C4-to-C9 pin-47 connection, dated 6 April 2005; and
- `HP-121432-ASED-NC-941`: Major SPIRE SIH double-pin allocation at pin 7, bundle C3, dated 11 April 2005.

The released EICD `HP-2-ASED-IC-0016`, issue 2.1, explicitly says it implements `HP-121432-CASA-NC-0941` for PFM and EQM and updates the SPIRE pin-allocation list. The ASED/CASA prefix difference is preserved as printed; the number, title, bundle, pin, and programme context match.

This supplies the missing exact relation:

`NCR 0941 -> controlled EICD issue 2.1`

### 4. Approval and release authority

Issue 2.1 of the EICD is not an unsigned engineering draft. Its cover is signed for:

- preparation — E. Steininger;
- checking — A. Knoblauch;
- product assurance — R. Stritter;
- configuration control — W. Wietbrock; and
- project management — Dr. W. Fricke.

The signatures are dated 3 and 8 August 2006. This proves multi-role authorization and release of the baseline containing the NCR-0941 correction. It does not reproduce the earlier internal deliberation or the NCR disposition form itself.

The signed project ECR register independently shows that approval was not automatic: its `Approved?` field contains both Yes and No decisions. That is supporting process evidence, not the authority record for NCR `0941`.

### 5. Test and measurement evidence

The public record supplies several later checks:

- signed July 2005 test-readiness and post-test reviews identify the as-built/as-designed configuration, open NCRs, approved procedures, responsible test personnel, and permission to proceed;
- the SIH electrical-integration post-test review reports successful mating and functional testing within its stated warm-test scope; and
- technical note `HP-2-ASED-TN-0124`, issue 2.0, dated 17 July 2006, and its source spreadsheets compare CATIA-derived lengths, as-built lengths, predicted electrical values, manufacturer measurements, and ASED/IDAS measurements for the SPIRE harness.

This proves measured verification of the released harness family and preserves model-versus-built-versus-measured witnesses. It does **not** prove that one named measurement row was the formal closure test for NCR `0941`.

## Two NCR findings must not be collapsed

### NCR 0941

**Verified:** register identity, severity and date; exact appearance in the released EICD change log; multi-role signatures on that release; later subsystem verification evidence.

**Still missing:** original NCR dossier, recorded disposition reasoning, and a test row explicitly linked as the closure evidence for NCR `0941`.

### NCR 0896

The signed 11 May 2005 TRR says NCR `0896` was open, did not affect the warm-unit integration test, and had to be resolved before the later system functional test. The signed 15 July 2005 TRR lists the then-open NCRs, excludes `0896`, and concludes that no identified open NCR blocks SIH mating or the functional test. The later post-test review reports successful testing.

That supports only this bounded inference: `0896` was no longer a blocking precondition by the later review/test gate. It does not establish its exact disposition, approver, closure date, or drawing edit. Public drawing issue C predates NCR `0896`; public issue E only lists D-to-E changes; issue D was not found.

## Corrections to the earlier assessment

- The scanned `SCI-PT/09884` document has **three pages**, not four.
- It is a signed IID release/change/approval instruction, not the 2005 approval minutes for the target NCRs.
- The V9 NCR register itself carries digital signatures; however, those signatures authenticate the register, not each missing NCR dossier.
- The statement “the original forms are confirmed non-public” was too strong. The defensible statement is “not found in the public archive search.”
- The exact NCR-0941-to-released-EICD link is now closed. The exact NCR-to-pin-specific-closure-test link remains open.

## What this candidate proves for NEXA

- A CATIA-derived configuration participates in a wider chain of requirements, changes, release authority, physical build, tests, and later measurements.
- Geometry cannot be the whole truth: the same configuration needs identity, valid time, record time, authority, evidence, discrepancy, and change provenance.
- A change may be safe for one test and blocking for another. “Approved,” “open,” “non-blocking,” “implemented,” and “verified” are separate facts, not one status field.
- The public project record is distributed across CATIA-derived drawings, EICDs, NCR registers, meeting decisions, test reports, and spreadsheets. NEXA's problem is the relationship among them, not reproduction of a CATIA command sequence.

## What it does not prove

- no native `.CATPart` or `.CATProduct` is retained;
- no full CATIA/ENOVIA execution was reproduced;
- no exact NCR dossier or pin-specific closure certificate is public in the retained set;
- no user-facing NEXA workflow, 99% accuracy claim, usability result, scale result, or safety certification follows from this research; and
- this evidence does not select the first product domain.

## Current verdict and next search

The original Stage 6 search target — **one real public CATIA-world project showing rules, design, change, approval/release, and test evidence** — is met by the Herschel/SPIRE cryo-harness at controlled subsystem resolution.

Further archive searching should now be justified only by a stricter question. The remaining high-value target is one of:

1. the NCR `0941` disposition/RFD that records why the correction was accepted and what evidence closed it; or
2. drawing issue D or another controlled record that identifies the exact edit implementing NCR `0896`.

Repeatedly collecting adjacent harness documents without either relation would add volume, not proof.

## Retained evidence

See the [candidate manifest](../../evidence/stage-6/catia-candidate-work/herschel-spire/SOURCE-MANIFEST.md) and the [focused NCR/release manifest](../../evidence/stage-6/catia-candidate-work/herschel-spire/ncr-hunt/SOURCE-MANIFEST.md).
