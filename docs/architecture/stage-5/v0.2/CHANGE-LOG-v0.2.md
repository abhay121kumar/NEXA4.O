# Stage 5 v0.2 corrective change record

**Historical status:** v0.1 artifacts remain at the parent directory. They are not
deleted or overwritten.

## Corrected defects

1. A producer mismatch is now refused before the handler executes. The old v0.1
   behaviour could create a baseline through an R13 workspace call to C07.2.
2. Grant evaluation resolves an issued, retained grant; fabricated dictionaries,
   blank grants, and boolean waivers cannot authorise a release.
3. Source-entry, interaction-event, and selected-candidate links must resolve to
   retained records.
4. The 51 non-declared “separations” are now labelled heuristic-only observations.
   The architecture has five mandatory separations, not 56.
5. The runner now checks full pinned charter/roadmap SHA-256 values, fingerprints every
   Stage 5 Python file before and after execution, runs relative-link verification,
   and leaves historical v0.1 artifacts untouched.

## Corrective result

The v0.2 run recorded 10 walkthroughs / 71 checks, 14 adversarial cases / 59 checks,
14 integrity conditions, and 23 injected faults detected by named red checks with no
crash. Its aggregate outputs were byte-identical across two runs. Stage 5 remains open
for owner review; this is not a Stage 6 start record.
