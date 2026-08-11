# Stage 6 source-semantic audit v0.2 result

**Verdict:** PASS FOR SIX NARROW RETAINED-CONTENT CLAIMS, 10 August 2026.

The v0.1 audit failed because its PDF extractor preserved a line break inside the
retained phrase “no longer valid.” The failure is retained. v0.2 normalizes whitespace
in a separate runner and leaves v0.1 unchanged.

Two v0.2 runs exited 0 with byte-identical output. Six source hashes matched before
each run. SSA-01 through SSA-06 passed, and all six absent-term negative controls held.

Confirmed only in the retained content:

- the named CATIA manual pages discuss rules/checks and a check becoming invalid/red;
- the named Assembly pages discuss replacement and broken constraints;
- the named Product Structure pages contain reference/instance/BOM material;
- the SOVELIA guide contains ECO, affected-item and release material;
- the SimJEB sample README lists STEP/FEM artefacts and declared units; and
- the NASA handbook pages contain the specified modelling and verification concepts.

This does **not** authenticate publisher provenance, establish current vendor product
status, exhaust source meaning, prove the corpus is one real programme, or prove the
NEXA workflow. It only removes the previous gap where our source interpretations had
not been checked against retained content.

Raw successful output:

```json
{"checks":{"SSA-01":true,"SSA-02":true,"SSA-03":true,"SSA-04":true,"SSA-05":true,"SSA-06":true},"negative_controls":{"SSA-01":true,"SSA-02":true,"SSA-03":true,"SSA-04":true,"SSA-05":true,"SSA-06":true},"result":"PASS","source_hashes_verified":6}
```
