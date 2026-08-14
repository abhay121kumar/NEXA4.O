# Stage 7 IR-01 custody, relocation and survival decision

**Status:** C3 PROVENANCE SURVIVES; EXTERNAL QUARANTINE ACTIVE
**Date:** 12 August 2026
**Custodian:** EC-01 (`/root/eval_custodian_ec01`), OpenAI GPT-5 family

## Incident classification

IR-01 is a confirmed held-out-authoring exposure. A Windows path-separator mismatch
caused an implementation-side recursive search to print held-out discovery,
authoring and generation-tool snippets. The breach classification and remediation
are based on that authoring exposure. The state of evaluated output is not a
mitigating factor and is not used as reassurance.

The exposed `/root` context remains disqualified from implementing, tuning, debugging,
scoring or evaluating the Stage 7 NEXA slice. A clean replacement implementation
actor with no inherited held-out context is mandatory.

## Relocation

The authoritative old-to-new path mapping, move inventories, canonical digest results
and project-clearance evidence are in
`docs/strategy/STAGE-7-HELD-OUT-RELOCATION-MAP-v0.1.md`.

The project-held C3 and C4 directories were moved with literal-path native PowerShell
operations into external custody. Per-file relative paths, byte counts and SHA-256
values matched before and after with zero differences. Quarantined artifacts were not
edited.

## Quantified exposure audit

The eleven visibly printed draft candidate IDs were all located in the sealed
discovery candidate bank. They span source IDs `S02`, `S03`, `S04`, `S05`, `S08` and
`S10`.

- exact frozen-final-row overlaps: 0
- critical frozen-final-row overlaps: 0
- mandatory-adversarial overlaps: 0
- expected-answer overlaps: 0
- literal candidate-ID references in the frozen 250-row file: 0

Additional raw discovery lines from `S03`, `S07` and `S08` were printed. Because the
terminal result was truncated, its complete line scope cannot be reconstructed
without repeating the prohibited search. The old implementation context therefore
retains conservative whole-tree context contamination even though the eleven known
draft candidates have zero exact final-row overlap.

## Chronology

The custody timestamps and frozen hashes establish this order:

1. C2 corpus manifest: 11 August 2026 15:50:09 UTC,
   SHA-256 `B4EE68A0BA3413D21680205E359BE7CD521B99E8A60EECCA953A137DB86728A6`.
2. Schema v0.2 and D4 control: 11 August 2026 17:49:50-17:50:39 UTC.
3. C3 authoring protocol: 11 August 2026 17:54:47 UTC.
4. OCR/sidecar boundary: 11 August 2026 18:02:36 UTC.
5. All 250 candidate rows carry authoring timestamp 11 August 2026 18:29:26 UTC;
   the candidate file was last written at 18:30:06 UTC and has SHA-256
   `0769BCC44F9F6CF88B38BD845FCAC7771E7DF4D5E8F333EA2066F76755450E50`.
6. IR-01 occurred afterward during the 12 August local session. The terminal tool did
   not emit an exact wall-clock timestamp; the public IR-01 record followed at
   11 August 2026 19:01:05 UTC.

The public C2/schema/protocol/D4/OCR controls and the frozen candidate therefore
predate IR-01. TA-01 authored the candidate in its assigned clean context, and EC-01
held custody before the implementation-side exposure.

## Survival decision

**Decision: the frozen candidate survives independently; partial or full re-authoring
is not required by IR-01.**

The basis is chronology, unchanged bytes and hashes, separation of TA-01/EC-01 from
the exposed implementation context, and zero exact overlap between the eleven known
printed draft candidates and the frozen 250 rows. IR-01 contaminated the former
implementation actor; it did not retroactively alter candidate bytes or the clean
authoring history.

This survival decision does not release C3 from external quarantine and does not make
the exposed `/root` context eligible. The candidate may be used only with a declared
clean replacement implementation actor and the remaining Stage 7 gates.

## C4 calibration custody

The separately sealed four-panel calibration package remains PASS in the logical
location `C4-CALIBRATION-v0.1-TA01` defined by the relocation map.

- package manifest SHA-256:
  `400FA48D505408E2A2A72F2C56B78338EB970600EEE61FE052AAC3CF61F484E6`
- reviewer-packet manifest SHA-256:
  `652BB5A699A3AFFFEDF869E908BEFA1995C55E24BEAFA8829DF9CDBDF75087B7`
- sealed-key SHA-256:
  `F74154E5FB7F78F655D7EC359F20959184B966A7A2D724175726C078D477F63E`
- integrity-QA SHA-256:
  `34F7DCF6A64BF59BDA33C4CF450FAB9958EC9436EF47A4FF92584DFEC8ABF462`

The reviewer packet and sealed key remain separate. No panel or key content is copied
into this public record.

## Digest correction

The historical EAC7 tree value is NON-REPRODUCIBLE / RETIRED and must not be used as
integrity proof. The canonical, twice-reproduced external custody digests are:

- `C3-QUARANTINED-v0.1`:
  `A74F99FF2B067AB54EFF2DB59D70856D3FB989A5E707DF9FB6B10F1C15D4CA72`
- `C4-CALIBRATION-v0.1-TA01`:
  `97AFA5C0E81FA80FBCD0E286C9DF1A135768B64B7728A7A970B46CE66B8FE930`

The public canonical script and its tests are identified in the relocation map.
