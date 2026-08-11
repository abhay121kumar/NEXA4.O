# E4 run 1 — retrospective custody report

**Date executed:** 6 August 2026  
**Historical verdict:** **FALSE PASS**  
**Retained output:** `E4-RUN-1-output.txt`, SHA-256 `703b9bd83ffcb78a5bb6f2e447a7339c8922ef48bd458e75390571ee19078532`

The output says all scenarios passed even though the calculation had zero complete days
and imputed PV was far above the documented annual witness. The acceptance rule checked
only that values were emitted, so empty-data behavior passed. This is a real failed test
design and remains retained.

The exact run-1 implementation was overwritten before the corrective audit and is not
available as a separately pinned artifact. Consequently this run is not fully replayable;
this report is based only on the retained raw output. No code hash is invented.

