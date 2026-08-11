---
name: experiment-process-order
description: PROCESS RULE — define the full test suite first, write the implementation, submit ONCE, then write documentation. Never interleave .md writing with experiment runs
metadata:
  type: feedback
---

Nandha, 8 August 2026: *"You are doing the process in the wrong way. First you perform ALL
experiments and tests, then finally you write everything in the .md. But you are writing
code and then updating the .md, which is totally incorrect… in LeetCode or Codeforces, we
are given the theory and 1k test cases, then we write the code and submit it, and see
whether it passes all the test cases. If it passes all of them, then we write something as
a learning."*

## The correct order

1. **Theory + complete test suite defined FIRST** — hundreds or thousands of cases,
   deterministic seeds, each with its pass criterion written before any implementation.
2. **Write the implementation.**
3. **Submit once** — run the entire suite in a single execution.
4. **Read the single verdict** (per-case pass/fail plus measurements).
5. **Only now write the `.md`.**

## Why interleaving is wrong, not merely untidy

- The write-up gets shaped around whatever happened to come out.
- Later test design is contaminated by earlier results (garden of forking paths).
- It becomes easy to stop as soon as results look good.
- Partial findings get recorded as if they were conclusions, then need retraction.

## Rules

- **No `.md` result file is written until every planned run has finished.**
- Assertions are written before the implementation and are not edited after seeing output.
- If a case fails, fix the code or record the failed assumption — do **not** rewrite the
  assertion to match the output.
- One run produces one verdict table; the report is written from that table alone.
- Frozen specs and memory of process rules are not results documentation and may be
  written before running; **results narrative may not.**

Related: [[test-before-you-assert]] · [[communication-rules]]
