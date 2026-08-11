# Stage 6 source-semantic audit specification v0.1

**Status:** DRAFTED, NOT RUN, 10 August 2026. This is a custody-and-interpretation
audit for the retained corpus. It does not select a product domain or prove a workflow.

## Question

Do the narrow source claims used by the CATIA ecosystem proof screen actually appear
in the retained source artefacts at the named pages/files?

## Pre-registered checks

| ID | Retained evidence | Required semantic indicators | Bounded interpretation |
|---|---|---|---|
| SSA-01 | CATIA Knowledge Advisor pp. 16, 19-20 | rule, check, failed/invalid condition | the retained manual describes rules/checks and a failure indication |
| SSA-02 | CATIA Assembly pp. 32, 34 | replace component, broken constraint | the retained manual describes replacement and constraint analysis |
| SSA-03 | CATIA Product Structure pp. 10, 34, 217 | reference, instance, bill of material | the retained manual distinguishes component identity/instance and BOM material |
| SSA-04 | SOVELIA guide pp. 3, 6 | Engineering Change Order, affected items, released | the retained guide describes ECO information and release workflow |
| SSA-05 | SimJEB sample archive README | STEP, FEM, units | the retained sample has a CAD/analysis artefact set and declared units |
| SSA-06 | NASA-HDBK-1009 pp. 12, 30 | structure, behavior, requirements, parametrics, verification | the retained handbook distinguishes these modelling/verification concepts |

Each check fails if its specified indicators do not occur in the actual named retained
content. A pass establishes only text/content correspondence for that narrow claim.
It does not establish current vendor status, full source meaning, external truth,
publisher provenance, completeness or the NEXA vision.

## Run protocol

Freeze this specification and the six source digests before code. The audit reads PDFs
with a D-drive-local dependency, and reads the SimJEB README directly from the retained
zip without extracting it into the evidence directory. Each positive check gets one
negative control using an absent indicator; a negative control returning true fails the
audit. A crash is not a pass.
