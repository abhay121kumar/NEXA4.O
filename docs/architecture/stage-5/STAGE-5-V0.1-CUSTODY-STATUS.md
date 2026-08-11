# Stage 5 v0.1 apparatus custody status

**Status:** historical-custody finding, 9 August 2026. Not a closure record.

## Finding

The original Stage 5 v0.1 Python source set is absent from this D-drive project.
The current `experiments/stage5/` files are corrected v0.2 files edited in place.
There is no immutable v0.1 source directory or source snapshot.

`STAGE-5-RUN-PACKAGE.json` holds twelve v0.1 module digests, but not the matching
source, not every later Stage 5 module, and not a runnable v0.1 apparatus.

## Consequence

The reported v0.1 defects remain historical findings, but their original execution
cannot be replayed. No current file is labelled or copied as v0.1 because that would
manufacture false historical evidence.

## Corrective control

The current v0.2 apparatus will be copied under `experiments/stage5/v0.2-source/`
and pinned by `SOURCE-MANIFEST-v0.2.json`. A completion audit will compare that
snapshot with the active source before a current result is reported.
