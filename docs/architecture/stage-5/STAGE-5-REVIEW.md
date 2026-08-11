# Stage 5 review — for owner decision

**Prepared:** 9 August 2026

> **Historical v0.1 record — superseded for approval.** Use the
> [v0.2 owner review](v0.2/STAGE-5-REVIEW-v0.2.md) with the current architecture
> baseline. This file is retained below for provenance, not current approval.
**Status:** STAGE 5 OPEN — awaiting Nandha's explicit approval of the versioned baseline
**Run verdict:** `pass` · machine result SHA-256 `6CD6E3A855E6D83F6EBF09E65C575E649858B791946024443878905BAD7BF627`

---

## 1. What was executed

All seventeen steps of the Stage 5 sequence were executed as machine-checkable artifacts before any document was written. Documents were generated from the run, not transcribed by hand.

| Step | Result | Evidence |
|---|---|---|
| 1–2 opening record and frozen plan | recorded as data, materialised at freeze | [`STAGE-5-PLAN.md`](STAGE-5-PLAN.md) |
| 3–4 evidence ledger and failed-assumptions register | **26 findings, 31 citations verified verbatim**, 0 invalid | [`FINDINGS-AND-FAILED-ASSUMPTIONS.md`](FINDINGS-AND-FAILED-ASSUMPTIONS.md) |
| 5 candidate decisions | 7 candidates decided, each with evidence and reason | [`STAGE-5-PLAN.md` §3](STAGE-5-PLAN.md) |
| 6–7 responsibilities and architecture | 15 responsibilities; **56 mandatory boundaries, 0 mandatory co-locations** | [`ARCHITECTURE-BASELINE-v0.1.md`](ARCHITECTURE-BASELINE-v0.1.md) |
| 8–10 contracts, template, invariants | **16 contracts, 32 clauses, 16 invariants, 5 declared separations** | [`CONTRACT-CATALOG-v0.1.md`](CONTRACT-CATALOG-v0.1.md) |
| 11 walkthroughs | **10 cases, 71 checks, 0 failures, 0 boundary bypasses** | machine result `step_11` |
| 12 adversarial review | **13 cases, 49 checks, 13/13 held** | machine result `step_12` |
| 13 benchmark questions | **20 questions, 9 mandatory Q8**, every one with a numeric failure threshold | [`BENCHMARK-QUESTION-LIST.md`](BENCHMARK-QUESTION-LIST.md) |
| 14 traceability | **32/32 clauses traced**, 0 untraced | [`TRACEABILITY-MATRIX.md`](TRACEABILITY-MATRIX.md) |
| 15 integrity audit | **13/13 conditions pass** | machine result `step_15` |
| 16 freeze | 8 documents + 3 machine artifacts | this directory |
| 17 owner review | **this document** | — |

Process gate: two runs, **byte-identical** over the original stdout streams, both exit codes 0, both stderr streams empty.

## 2. Detection power — the checks were shown able to fail

Every count above is worthless until the checks can go red. **19 faults injected across 7 families; 19 detected by a named check turning red; 0 crashes.** A crash is explicitly *not* counted as detection.

| Family | Example fault | Checks turned red |
|---|---|---:|
| audit | record append overwrites earlier records | 1 |
| audit / walkthrough | release ignores the authority grant | 2 / 2 |
| audit / adversarial | partial or empty checklist reports ready | 1 / 5 |
| audit / walkthrough | projection answers by latest valid time | 1 / 6 |
| audit / walkthrough | workspace writes governed state | 1 / 3 |
| audit / walkthrough | a capability evaluates its own output | 1 / 1 |
| adversarial | NaN, infinity, unit-less quantities admitted | 3 |
| adversarial | duplicate delivery creates a second record | 2 |
| audit | a domain noun written into a core clause | 1 |
| audit | a technology named in a clause | 1 |
| traceability | a clause cites an unresolvable token | 1 |
| benchmarks | a benchmark loses its numeric threshold | 1 |
| derivation | the producer/evaluator constraint is dropped | 3 |
| bypass-detector | a workspace calls a release clause | 1 |

## 3. Two defects this work found in itself

**The component derivation was an artifact, and I nearly shipped it.** My first pass produced a clean four-component cut at one threshold band. Sweeping 36 weighting schemes × every threshold showed 4 components occurs in **8.7 %** of 357 combinations, against 19.1 % for 7 and 16.3 % for 2. There is no dominant grouping. Reporting "the architecture has four components" would have been a manufactured finding of exactly the kind this project has been caught on before. The corrected result is that the catalogue determines **separations, not groupings**.

**The run was not deterministic, and every gate still said pass.** `cluster()` iterated a Python `set` of forbidden pairs, so which violating pair got recorded in `blocked_by` varied between processes. All nine content gates passed on both runs; only the byte-identity gate caught it. Fixed by sorting. This is the second time a process gate has caught something no content check could see.

## 4. What Stage 5 concluded, in the three verdicts

**Confirmed** — within executed scenarios only: the nine Stage 4 confirmations survive contact with a contract specification, and each is now enforced by a named clause: separate status dimensions, conflict preservation, bitemporal projection with named relations, graph-relative impact, qualified authority, complete-term-set execution, producer/evaluator separation, append-only correction, and failure without false output.

**Refuted** — twelve failed assumptions are recorded with original assumption, falsifying evidence, failure mechanism, replacement rule and remaining limitation. All twelve remain visible in the frozen register rather than being quietly designed around.

**Underdetermined** — five findings, plus a new one Stage 5 produced: **the component count**. Charter H1 is neither confirmed nor refuted. Human usability, real-workspace H7, design-blind adequacy, scale/concurrency/storage, and certification/exchange are unchanged and untouched.

## 5. The principal open risk

Every fixture in Stage 4 and Stage 5 was authored by parties who had read the design. Conformance cannot distinguish *the structure is adequate* from *the scenarios were written to fit it*. No Stage 5 activity can close this — a specification cannot test itself against material it selected. The discriminating test is a **design-blind corpus with pre-registered expected misfit criteria**, which would be a new stronger test and is **not** an outstanding obligation from any earlier stage.

## 6. Boundaries held

- The locked charter and roadmap were **not modified**; hashes verified unchanged at run time (`3B6483B467B88D9C`, `A369ADAA0C3B1C0B`).
- No database, language, cloud, graph engine or UI engine selected. Audit A10 scans 32 clauses against 21 technology names: **zero mentions**.
- No product domain selected, no BRD written. Audit A09 scans against 16 domain nouns: **zero leaks**.
- No usability research; no person participated in anything.
- No scale or concurrency claim; those are questions with thresholds and no answers.
- No exchange testing.
- The Charter H4 conflict is **escalated, not silently amended**: the baseline uses the evidence-supported multi-dimensional contract and records the charter wording change as a separate owner governance decision.
- Everything written stayed inside `D:\personal project\NEXA-4`.

## 7. Closure conditions — for your decision

Stage 5 closes only when all of these hold. My assessment of each:

| Condition | Status |
|---|---|
| contracts reviewed | **ready for your review** — 32 clauses, all 21 template fields enforced at construction |
| architecture reviewed | **ready for your review** — with the honest result that packaging is undetermined |
| every clause traced or explicitly open-risk marked | **met** — 32/32 |
| failed assumptions remain visible | **met** — 12 in a separate register, as the roadmap requires |
| benchmark questions concrete and capable of failing | **met** — 20 questions, all with numeric thresholds |
| Stage 6/7 work not pulled forward | **met** — audit A10 and A09 both clean |
| **owner approves the versioned baseline** | **outstanding — yours** |

Approval would make Stage 6 eligible. **It would not prove the architecture correct.** It would record that the baseline is internally consistent, fully traced, checkable, and honest about what it does not know.

## 8. What I would ask you to decide

Four items carry `owner_judgment_required`:

1. **Charter H4 wording.** The evidence says one status field loses a real fact. Do you want the charter amended, or the contract kept as the operative rule with the charter left as history?
2. **Aircraft v0.5 and later Stage 3 candidates.** I kept them domain-private and deferred, on the ground that surviving authored fixtures is not admission. Confirm or overrule.
3. **Component packaging.** I am not proposing a cut. Do you want one chosen now on judgment, or held until the benchmark questions have answers?
4. **The design-blind corpus.** It is the only test that addresses the principal open risk. It is not owed by any earlier stage — running it is a new decision.

**Stage 5 remains open. Stage 6 has not started and must not start without your explicit approval.**
