# N7P step 1 — Latency measured, before anything is changed

Date 2026-09-17. Evidence: `builds/bench/n7p-20260917/` — one report per run, produced by
`tools/validation/measure-passes.py` from the preserved transcripts. Nothing here is estimated: every token count is
the one the runtime itself reported, and every time is the one the bench recorded.

## 1. Tokens per pass, four runs

Completion tokens (what the model produced; this is what a person waits for):

| Pass | N7 run 1 | N7 run 2 | N7 run 3 | Diagnostic |
|---|---|---|---|---|
| A1 subject + systems | 35 | 35 | 35 | 35 |
| A2 parts | 130 | 188 | 127 | 402 |
| B1 hierarchy | 82 | 103 | 74 | 246 |
| B2 relationships | 223 | 355 | 132 | 604 |
| **B3 dimensions** | **964** | **948** | **1072** | **1955** |
| repairs and re-asks | 126 | 179 | 134 | 46 |
| **total** | **1560** | **1808** | **1574** | **3288** |
| parts in the answer | 8 | 11 | 8 | 20 |

**B3 is 59% to 68% of everything the model produces, in every run.** It is the single dominant cost, and it is not
close.

## 2. Wall time, and the rate that explains all of it

| | N7 run 1 | Diagnostic |
|---|---|---|
| model load | 12.2 s | 43.0 s |
| first response (A1) | 11.4 s | 11.5 s |
| outline (A1 + A2 + repair) | 74.8 s | 164.7 s |
| whole run | 450.2 s | 883.7 s |
| completion tokens | 1560 | 3288 |

Dividing the last two rows: **0.289 and 0.269 seconds per completion token**, so this machine produces about **3.5
tokens a second** and holds that rate across every run. Model load is separate and is not counted in either figure.

That single number explains every latency figure on record, and it is the thing to design against:

> **wall time ≈ completion tokens ÷ 3.5**, plus model load once.

- A1 is 35 tokens, so the first response is 11.5 s in both runs, four days and two configurations apart.
- The outline gate is 30 s, so **the outline must produce about 105 completion tokens or fewer**. At 8 parts it
  produces 211; at 20 parts, 483.
- The diagnostic was slower than the baseline for exactly one reason: it had 20 parts instead of 8, and every pass
  scales with the part count.

## 3. What this rules in and out

| Idea | What the measurement says |
|---|---|
| Ask dimensions only for geometry-driving parts, and no materials for spaces | **the one that matters.** B3 is two thirds of the wait |
| Stop sending all parts to every pass | helps the prompt, not the answer. Prompt tokens are read far faster than answer tokens are written, and the answer is the wait |
| Keep the model server warm | saves the 12 to 43 s load, once per session. Real, and separate from the per-pass cost |
| Show the outline immediately and refine in the background | A1 already lands at 11.5 s; what is missing is that nothing downstream can proceed on it |
| Run bounded requests concurrently | one local server, one CPU: concurrency moves the queue, not the rate. Not pursued until a deterministic merge is proven, per the owner's rule |
| A smaller model | **forbidden**, and it would not be an answer to this |

## 4. What is NOT yet done

This is step 1 of N7P only: measurement. **No latency change has been made.** The ten implementation items remain, and
the exit gates (first meaningful outline at or below 30 s, progressive proposal, no part-count explosion, no reduction
in semantic score, responsive during refinement) are **not met**.

The honest position on the outline gate: at 3.5 tokens a second, A1 + A2 cannot reach 30 s in their present shape. It
needs the answer itself to be smaller, which means the B3 split and a tighter A2 answer form, not a faster machine and
not a weaker threshold. That is engineering, and it is next.
