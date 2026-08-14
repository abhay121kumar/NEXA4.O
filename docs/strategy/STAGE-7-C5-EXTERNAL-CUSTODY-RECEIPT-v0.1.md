# Stage 7 C5 external custody receipt v0.1

**Status:** FROZEN PASS - C5 SPECIFICATION ONLY  
**Date:** 12 August 2026  
**Custodian:** EC-01 (`/root/eval_custodian_ec01`)

## External packages

- C5 specification: `D:\nexa4-heldout\stage7\c5-evaluation-spec-v0.1`
- specification manifest SHA-256: `6C675792DD88492B95194A0EAE9224DD41AC1B70F1343CB24848BC7D120C9D17`
- specification canonical tree SHA-256: `E9BF1756314FA3855B957F5BD5D09E81A9EB5FD0A8E259327E18E9EE68A563A2`
- OCR parity: `D:\nexa4-heldout\stage7\c5-ocr-parity-v0.1`
- OCR manifest SHA-256: `D155D32FD2DC67BE86FF7018A338D5A7CA529B016E080007722F5ABC933E9398`
- OCR canonical tree SHA-256: `ACCBBEF81EC570D2F0B58C856922B0E45FBB65A8E11E98D9EFF54A120FAA14CF`

Both canonical digests reproduced identically in two independent invocations.

## Aggregate gates

- exact task specifications: 4
- answer-field contracts: 4
- scripted clarifications: 12
- distinct adversarial cases: 20; mandatory public cases: 4
- automatic-failure mappings: 16; exclusion/disposition rules: 10
- C5 aggregate validator: PASS, zero errors
- public scorer files bound by path/byte/SHA-256: 12
- normalized custodian-only adapter units: 250 truth and 250 synthetic predictions
- criticality/tag contract violations: 0
- scorer adapter tests: 1/1 positive and 8/8 injected failures PASS
- OCR parity: 17/17 pages across 4 sources, 0 mapping/hash errors
- frozen anchors: 30/30 exact; normalized character accuracy 100.0%
- critical identifier/revision/date anchors: 24/24 (100.0%)
- TA-01 independent check: 24/24 critical and deterministic 3/3 noncritical PASS
- baseline/NEXA verified delivery manifests: byte-identical

The failed raw-OCR result, all raw OCR/TSV bytes, full transcript correction ledger,
pre-repair transcript/QA/delivery state, first independent HOLD, and repaired-anchor
history remain retained externally.

## Custody boundary

- expected answers and source-specific material remain external;
- no held-out row or transcript content was supplied to implementation;
- evaluated NEXA output usage: zero;
- no evaluated run was performed or scored;
- C3 remains `A74F99FF2B067AB54EFF2DB59D70856D3FB989A5E707DF9FB6B10F1C15D4CA72`;
- C4 remains `97AFA5C0E81FA80FBCD0E286C9DF1A135768B64B7728A7A970B46CE66B8FE930`.

This receipt freezes only the C5 evaluation specification and parity aids. It does
not authorize C9, an evaluated NEXA run, scoring of evaluated output, or release of
held-out contents.
