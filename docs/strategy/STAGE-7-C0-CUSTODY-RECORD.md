# Stage 7 C0 custody record

**Status:** C0 PASS — PLANNING INPUTS RESOLVED; NOT AN EVALUATION SEAL  
**Date:** 11 August 2026  
**Scope:** approved governance, architecture, first-proof and source-manifest inputs

## Result

All 11 declared C0 inputs resolved locally and were hashed. Missing inputs: `0`.
This record establishes the planning baseline only. It is not the candidate-corpus
freeze at C2 and not the final evaluation-package seal at C9.

| Input | Bytes | SHA-256 |
|---|---:|---|
| `docs/charter/FOUNDING-CHARTER.md` | 22,501 | `3B6483B467B88D9CB061D252E6B19B2261C7067174BFD189B135713E8901F8D1` |
| `docs/charter/EXECUTION-ROADMAP.md` | 7,763 | `A369ADAA0C3B1C0B10262153B5B7489638FDCA88D51EC9B710C5099365EC4095` |
| `docs/architecture/stage-5/v0.2/ARCHITECTURE-BASELINE-v0.2.md` | 9,067 | `29EBCF9AC6FC67470DCE3213A15A132D9FB6979BBCCDDEFFB296F8EF33D81BE7` |
| `docs/architecture/stage-5/v0.2/CONTRACT-CATALOG-v0.2.md` | 51,165 | `5B55D2345B5312D9DCD909751DB15AC51C66EE5042873EB6AD737B100264FA19` |
| `docs/architecture/stage-5/v0.2/BENCHMARK-QUESTION-LIST-v0.2.md` | 13,533 | `F040D41C8E07DAC77E481C388033F528521650C89948826174457FE43890BE9D` |
| `docs/strategy/STAGE-6-FIRST-PROOF-BRD-v0.1.md` | 33,232 | `05301CEA68D15206D343A6232C415F45E6F09CBB69DEDEE41522888DD35D2AAF` |
| `docs/strategy/STAGE-6-FIRST-PROOF-SELECTION-MEMO-v0.1.md` | 7,821 | `595197924E598E6DAFEDE83A7202B024A82494B144D26F2D1E9196CF1E85C43F` |
| `meta/memory/intent-driven-operating-environment-stage-6-close.md` | 3,479 | `C8D397200D8DC58B2B971DF08E1BAAACAEF3B02756DAE85E54C9E9BD02E51142` |
| `evidence/stage-6/catia-candidate-work/herschel-spire/SOURCE-MANIFEST.md` | 3,194 | `F9847DFCB61E7F78B3611C00D81E1D90841AE6BB50A3783691459E34CBA22CAF` |
| `evidence/stage-6/catia-candidate-work/herschel-spire/ncr-hunt/SOURCE-MANIFEST.md` | 12,465 | `0DAC481AF1F2E44FABE2CC98D2D93F770DA09A063E1B97237F00303B12B0DAEB` |
| `docs/strategy/STAGE-7-PLAN-v0.1.md` | 21,090 | `316BC7FF441CDE3404BE5A491D164643A5E9DE10257393407C7B1E8F1F348253` |

## Boundary checks

- Stage 6 is approved and closed.
- Herschel/SPIRE is primary; Autodesk remains a separate control track.
- The Stage 5 v0.2 architecture, contracts and benchmark questions resolve.
- Both Herschel source manifests resolve.
- No evaluated NEXA invocation, scored batch or measured participant trial was run.
- No truth row, held-out prompt, participant record or Stage 7 result exists from C0.

## Verdict

`C0 PASS`. C1 may proceed. C2-C12 remain unexecuted.

**Planning-record update, 11 August 2026:** after C0, the plan was amended only to
record Nandha's D1 selection of Route H and later naming of Abhay. The plan row above
was re-hashed to preserve current C0 custody. This is permitted because C0 is a
planning baseline, not the C9 evaluation seal. No approved Stage 6 input, evidence
source, threshold or evaluated artifact changed.

The same date, before truth-set review or any evaluated run, the plan was corrected
to require targeted, source-hashed human-review panels instead of reviewer-led corpus
rediscovery. The current plan byte length and SHA-256 are recorded above. This is a
planning-control correction, not a C2 corpus freeze or C9 evaluation seal.

## Drive-boundary correction — 12 August 2026

The owner reconfirmed that NEXA project/context work must not use the C drive for
files, caches, temporary artifacts, logs, saved context or context lookup. During
Stage 7 coordination, the root assistant read
`C:\Users\Lenovo\.codex\memories\MEMORY.md` for context. No NEXA artifact was saved
there, but the read itself violated the owner boundary and is recorded rather than
minimized.

Effective immediately:

- root performs no further C-drive project or context reads/writes;
- public work stays inside `D:\personal project\NEXA-4`;
- the separately approved held-out exception stays at `D:\nexa4-heldout` and is
  accessible only to EC-01/TA-01 under existing custody rules; and
- the root/implementation contexts do not inspect that external held-out location.

This correction changes no corpus, truth unit, scoring threshold or evaluated result.
