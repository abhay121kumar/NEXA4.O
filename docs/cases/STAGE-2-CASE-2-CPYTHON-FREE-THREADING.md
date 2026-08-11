# Stage 2 Case 2 — CPython Free-Threading Transition (PEP 703 and PEP 779)

**Status:** APPROVED — STAGE 2 CLOSED · Decider: Nandha · Approved: 6 August 2026 · Selected: 5 August 2026

**Classification:** **RESEARCH CASE — NOT A PRODUCT OR MARKET DECISION**

## What it is

CPython's free-threading transition is a real, continuing, non-spatial change to the Python language implementation and its ecosystem. PEP 703 proposed making the Global Interpreter Lock optional so Python threads can execute in parallel. The Python Steering Council accepted it with a gradual, reversible rollout. Python 3.13 introduced an experimental optional build; PEP 779 defined measurable conditions for supported status; Python 3.14 moved the feature to officially supported but still optional.

For later experiments, the bounded case is: represent the desired concurrency outcome; compatibility, performance, memory, stability, distribution, and governance constraints; the Steering Council's conditional decision; implementation and tracking records; benchmark observations; and the transition from experimental Phase I to supported Phase II. It does not require representing the whole CPython project or reproducing the complete implementation.

## Real source material available

- A bounded local acquisition package is inventoried in [`evidence/stage-2/SOURCE-MANIFEST.md`](../../evidence/stage-2/SOURCE-MANIFEST.md), with dated HTML/JSON snapshots, commit-pinned PEP source text, byte sizes, SHA-256 values, source URLs, inspection results, and custody limits.
- [PEP 703 — Making the Global Interpreter Lock Optional in CPython](https://peps.python.org/pep-0703/), created 9 January 2023, accepted/final and last modified 15 June 2026; contains motivation, design, alternatives, compatibility risks, performance evidence, reference implementation, open issues, and the Steering Council's conditional acceptance.
- The official [May 2023 PEP 703 discussion](https://discuss.python.org/t/26503) contains the proposal's contemporaneous benchmark claim and the Faster CPython team's competing benchmark measurements; the historical PEP revision and discussion posts are retained locally.
- [CPython integration tracker #108219](https://github.com/python/cpython/issues/108219), opened 21 August 2023; the real top-level implementation issue linking work items and pull requests.
- [PEP 779 — Criteria for supported status for free-threaded Python](https://peps.python.org/pep-0779/), created 13 March 2025 and resolved 16 June 2025; defines Phase II acceptance criteria including performance, memory, API stability, and documentation.
- The Steering Council's [PEP 779 acceptance post](https://discuss.python.org/t/84319/123), 15 June 2025 UTC, adds authority-bearing Phase II requirements and revises the performance guardrail; the exact post is retained locally.
- [What's New in Python 3.14](https://docs.python.org/3/whatsnew/3.14.html), 2025 release documentation; records that free-threading became officially supported and remained optional.
- [Python 3.14 free-threading guide](https://docs.python.org/3.14/howto/free-threading-python.html), current official documentation accessed 5 August 2026; records runtime behavior, extension compatibility, observable limitations, performance overhead, and memory trade-offs.

This corpus contains an original proposal, alternatives and rejected ideas, an authoritative conditional decision, explicit rollout phases, implementation records, quantitative thresholds, benchmark evidence, compatibility problems, current documentation, and unresolved future decisions.

## Why it is a strong stress test

- **Genuinely non-spatial:** the subject is software runtime behavior and ecosystem governance; no geometry, physical product, or 3D workspace is required.
- **Outcome versus implementation:** the desired outcome is usable multicore thread parallelism, while PEP 703 contains one detailed proposed means and multiple alternatives.
- **Conflicting constraints:** parallel scaling, single-thread performance, memory use, ABI/API compatibility, extension safety, maintainability, distribution cost, and ecosystem adoption compete.
- **Multi-party authority:** the proposer, sponsor, Steering Council, core developers, extension maintainers, package authors, and users have different responsibilities and decision rights.
- **Mixed epistemic evidence:** proposal claims, design assumptions, benchmark measurements, implementation status, known limitations, accepted decisions, and unresolved Phase III questions coexist.
- **Stable identity through change:** PEP 703 remains the same proposal lineage while rollout phase, implementation, requirements, benchmark results, and release status change.
- **Continuing outcome:** “supported” does not mean finished; compatibility, ecosystem adoption, regressions, and the possible future default remain under observation.

## Fixed Experiment 2 conflict

Experiment 2 will use the recorded benefit-versus-cost conflict, not select one after the representation exists. The intended benefit is usable multicore thread parallelism. The pinned PEP 779 source records a then-current linear-performance penalty of about 10% versus the with-GIL build (about 3% on macOS) and approximately 15–20% higher memory use. It proposes Phase II limits of 15% for performance and 20% for memory and leaves the later memory/CPU trade-off for community input. These are source-scoped measurements and criteria, not universal performance facts; hardware, build, workload, version, and method provenance remain required.

## Fixed Experiment 3 multi-dimensional assertion

Experiment 3 will use a real measured-and-disputed performance assertion from the May–June 2023 PEP 703 record:

- Historical PEP 703 revision `5dfac740…` reports one-thread execution overhead of 6% on Intel Skylake and 5% on AMD Zen 3 using pyperformance 1.0.6.
- In discussion post 9 on 2 June 2023, Mark Shannon reports that the Faster CPython team measured 11% on a Cascade Lake machine, estimated 14% after adjusting for cycle-GC changes, and characterized 15% as its best estimate after accounting for a prior mimalloc result.

The later measurements dispute the generality of the lower overhead characterization; they do not prove the earlier measurements fabricated or wrong because hardware and adjustment methods differ. The experiment must store the underlying benchmark assertions as measured, their distinct actors/machines/methods/times, and an explicit dispute relation without collapsing measurement evidence, acceptance status, and dispute state into one enum.

## Fixed Experiment 5 requirement revision

Experiment 5 will use the real authority-bearing revision from proposal to acceptance. PEP 779 proposed 15% as the Phase II hard performance target. The Steering Council's acceptance set 10% as the normal performance-degradation target and required advance Council discussion for changes expected to cause degradation up to 15%. The experiment must preserve PEP 779's identity and the proposed requirement record, add the Council-authored revision with its authority and date, and minimally update the affected Phase II compliance verdict and dependency links rather than overwriting history.

## Fit to the seven Stage 4 experiments

1. Represent the bounded CPython case with the same core used for the building case.
2. Represent and explain the documented multicore-parallelism benefit versus linear-performance and memory costs, using the PEP 779 observations and Phase II criteria without universalizing them.
3. Store the fixed PEP 703 overhead assertion as benchmark-measured and disputed, with separate provenance and lifecycle dimensions so a flat status enumeration fails visibly.
4. Compare intended criteria and rollout claims with observed benchmark/release/ecosystem evidence.
5. Apply the documented PEP 779 performance-guardrail revision from the proposed 15% hard target to the Council's 10% normal target/15% discussion boundary while preserving identity, authority, history, and the minimal affected verdict set.
6. Apply a declared synthetic direct manipulation in a provisional non-spatial workspace over real PEP/tracker content, record its before/after delta, and test whether it is lifted into the correct typed assertion without assuming it is intent.
7. Invoke and evaluate one bounded benchmark or compatibility-check capability.

## Experiment 6 material boundary

The real opening of CPython issue [#108219](https://github.com/python/cpython/issues/108219) by `colesbury` on 21 August 2023 records an actor account, timestamp, source text, links, and later tracker state. It is valuable expression, coordination, authority, and provenance material. It is **not** the direct manipulation required by Charter S5: typing and submitting issue text exercises an expression path, while H7 and experiment 6 test whether a workspace manipulation can be interpreted through the same chain. Neither anchor corpus supplies a historical direct-manipulation event. Experiment 6 must therefore wait for a provisional workspace and use a declared synthetic manipulation over real sourced content. The stimulus is test apparatus, not historical evidence, not proof of H7, and not part of the real-source count.

## Relation to Charter S1 breadth

This case and the NZERTF case are two deep anchor corpora. They do not replace Charter S1's approximately 20-real-brief sample. As recorded in the roadmap mapping clarification, those real briefs must be sourced and enumerated across both domain families before Stage 4 experiments 1 and 2 run; reworded prompts or synthetic interactions do not count.

## Scope controls

- Limit the case to PEP 703, the Phase I→II decision, selected criteria, and a small evidence set.
- Do not treat benchmark results as universal; retain hardware, build, workload, version, and method provenance.
- Do not promote Python-specific runtime concepts into the generic core.
- Do not interpret selection of this case as selecting software development, Python tooling, AI infrastructure, or developer platforms as the first product domain.
