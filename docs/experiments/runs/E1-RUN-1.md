# E1 Run 1 — One core model over both anchors + 20 real briefs

> **Corrective notice:** this historical pass is narrowed by
> [`E1-RUN-2.md`](E1-RUN-2.md). It proves only that 20 hand-entered summaries fit a
> reduced shape. The missing obligations were later satisfied by the separate verified
> fixture and [`E1-RUN-3.md`](E1-RUN-3.md); they are not credited to this run.

**Date:** 6 Aug 2026 · **Verdict: ALL SCENARIOS PASS** (scenario-bounded, see limits) · exit 0
**Spec:** plan §E1 + [P1-BRIEF-REGISTRY.md](../P1-BRIEF-REGISTRY.md) (frozen first) · **Code:** [`e1_representation.py`](../../../experiments/e1_representation.py) · **Raw output:** [`E1-RUN-1-output.txt`](E1-RUN-1-output.txt)

## Scenarios and results

| Scenario | What was tested | Result |
|---|---|---|
| S1a | Both anchors' bounded sets (17 assertions) through one envelope | PASS |
| S1b | All 20 real briefs (9 physical, 11 software/governance) at principal-assertion depth — 96 assertions total, zero envelope violations | PASS, 20/20 briefs |
| S1c | Kind-coverage: every one of the 8 kinds exercised by **both** families | PASS (8/8 both) |
| S1d | Mechanical firewall: adding a domain field (`seat_count`) must fail | PASS (TypeError by construction) |
| S1e | Honest absence: Sydney's "no budget cap, no time frame" stored as a documented absence, not an invented default | PASS |

Domain nouns (seats, m², kWh/m²/yr, astronauts, UID mappings, RTTs) all lived in **content and typed quantities**, never as schema. No brief required a new kind or field.

## What this run does NOT establish

- Depth: principal assertions only (4–6 per brief), not full-text encoding — a brief's fine print could still break the envelope.
- Brief sourcing depth varies (pinned / verified / canonical per the registry).
- **Observed thinness:** `proposal` and `assumption` are exercised mostly by the anchors; the briefs contribute mainly outcomes/requirements/preferences/responsibilities. A future breadth pass should include at least one brief that is itself a rejected/competing proposal.
- Not a universality proof. Tested with these 22 items under these scenarios; that is the whole claim.
