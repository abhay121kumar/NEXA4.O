# Abhay main-review operating brief v0.1

**Current state:** Route 2 selected. This run is closed as an incomplete four-panel
PoC/spot check. Do not resume or relabel it as full C4 validation.

## What Abhay will do

- Review 75 evidence panels containing 105 separate judgments.
- Work personally, without AI assistance.
- Use short reasons. The source—not the proposed claim—controls the decision.
- The work may be split across sessions; the checkpoint resumes after completed panels.

## Decisions

- `PASS reason` — the cited evidence supports the claim within its stated scope and time.
- `FIX reason` — the claim is wrong or stronger than the evidence.
- `HOLD reason` — the evidence cannot establish the answer.

Useful commands:

- `open` — reopen the current evidence panel.
- `pause reason` — pause active review time.
- `resume` — resume active review time.
- `abort` — stop safely; the current unfinished panel will be replayed next time.

After a completed panel, answer `Y` to continue or `N` to stop and resume later.

For the two limit-first cases, first state what the neutral evidence establishes and
does not establish. Lock that judgment before the proposed assertion is revealed.

## Owner-authorized command

Run from `D:\personal project\NEXA-4` only after owner authorization:

```powershell
python -B experiments\stage7\evaluation\human-protocol\main_review_cli.py --config experiments\stage7\evaluation\human-protocol\fixtures\abhay-main-review-v0.1-reference-only.json --checkpoint experiments\stage7\evaluation\human-protocol\runs\abhay-main-review-v0.1-checkpoint.json --output experiments\stage7\evaluation\human-protocol\runs\abhay-main-review-v0.1-complete.json
```

Do not paste panel contents or judgments into chat. When finished, report only that
the `105/105` completeness message appeared and provide the output path.
