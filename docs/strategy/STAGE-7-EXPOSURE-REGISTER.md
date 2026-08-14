# Stage 7 role and exposure register

**Status:** IR-01 ACTIVE - HELD-OUT AUTHORING EXPOSED; FORMER IMPLEMENTATION CONTEXT DISQUALIFIED
**Date opened:** 11 August 2026

## Current declarations

| Role/actor | Identity | Current participation | Evaluated-output exposure | Held-out truth/prompt exposure | Notes |
|---|---|---|---|---|---|
| Owner | Nandha | approved Stage 6; authorized Stage 7 planning | none declared | none declared at planning | final authority; no reviewer workload silently assigned |
| Former planning/implementation-side assistant | Codex, current context | selected the 14-file C2 set; authored public controls; on 12 August ran a search whose Windows-path exclusion failed | not used to mitigate IR-01 | **CONTAMINATED:** candidate-discovery snippets and authoring-tool fragments; conservatively treat entire held-out tree as exposed | removed from implementation, tuning, debugging, scoring and evaluated execution; may coordinate public governance only |
| Truth-set author | TA-01 (`/root/truth_author_ta01`), OpenAI GPT-5 family | 250-row candidate authored; aggregate validation passed; package now preserved on incident hold | none declared or available | authored held-out package under assigned role | no conflicts declared; did not implement/tune evaluated NEXA |
| Evaluation custodian | EC-01 (`/root/eval_custodian_ec01`), OpenAI GPT-5 family | clean-context custody; classified IR-01 and quarantined the candidate package pending audit/reseal | none declared or available | authorized custody | reports no truth content to contaminated/public context; cannot implement/tune evaluated NEXA |
| Acceptance-independent reviewer | Abhay | Route H; calibration scored 4/4; fresh consent to 105 judgments/75 panels/5-9 hours received; four conditions reconfirmed; review not started | none declared | calibration-only packet received; no evaluation rows | pre-review qualification accepted with calibration timing exception retained; all actual review must use timing interface; backup unstaffed and C4 not open |
| Backup acceptance-independent reviewer | **Pooja — QUALIFIED BACKUP** | declared/consented; first fresh chat calibration substantive 4/4; second non-reused timed calibration qualification PASS 3/4 | explicitly declared none | CAL/PJCAL/PJTCAL reviewer panels exposed as assigned; sealed keys withheld; no evaluation rows/output | second run: 4/4 source-open/locked, 22 increasing events, subtle authority caught, zero unsafe critical PASS, zero rapid/uniform flags; qualified 13 August 2026 |
| Human evidence custodian | unassigned | none | none | none | Route H reviewer will sign critical-row review; custody role remains separately assignable |
| Replacement implementation team | `/root/implementation_clean_v2`, Codex, OpenAI GPT-5 family | public reviewer timing/blind-sequence interface and synthetic preflight fixtures completed; designated clean successor for later in-scope implementation/evaluated work | none declared or available | none; clean context with no inherited held-out/tool output; external held-out path access prohibited and not performed | no conflicts declared; may never inspect truth/panels/keys/answers; evaluated execution remains forbidden until C9 and other gates authorize it; Pooja's calibration remains pending and C4 remains closed |
| Scorer maintainer | unassigned | none | none | none | frozen before evaluated output |
| Facilitator | unassigned | none | none | none | unsealed protocol draft exists; run not authorized |
| Data/privacy custodian | unassigned | none | none | none | required before private data or recruitment records |

## Exposure rule

Any access to development output, pilot output, held-out rows, expected answers,
forbidden-answer keys or evaluated output must be appended before that actor performs
another Stage 7 role. Absence of an entry is not evidence of independence; the C4
review must verify declarations and actual supplied context.

## Incident record IR-01 — 12 August 2026

- Trigger: `rg` audit over `experiments/stage7/evaluation` with exclusion
  `-g '!held-out/**'`; Windows backslash paths were not excluded.
- Known path scope: held-out generation tools, draft-selection JSONL, discovery ledger,
  and multiple discovery page-text files. The output was truncated, so a complete line
  inventory cannot be recovered without repeating the prohibited search.
- Conservative exposure scope: the entire held-out tree is treated as exposed to this
  context.
- The breach is material because held-out authoring content entered the implementation
  context; evaluated-output state does not reduce or reclassify that exposure.
- Quantified known draft exposure: 11/11 candidate IDs located across `S02`, `S03`,
  `S04`, `S05`, `S08` and `S10`; exact final-row overlap 0; critical overlap 0;
  mandatory-adversarial overlap 0; expected-answer overlap 0.
- Candidate survival: the frozen 250-row candidate predates IR-01 and survives without
  partial or full re-authoring, but remains externally quarantined and unavailable to
  this context.
- Relocation and custody receipts:
  `docs/strategy/STAGE-7-HELD-OUT-RELOCATION-MAP-v0.1.md`.
- Detailed chronology and survival decision:
  `docs/strategy/STAGE-7-IR-01-C3-QUARANTINE-C4-CALIBRATION-RESEAL.md`.
