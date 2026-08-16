# Stage 6 - CATIA ecosystem proof-screen specification v0.1

> **Vision correction — 16 August 2026:** this preserved screen treats the CATIA/PLM
> world as evidence of an engineering-centric dependency, not as an ecosystem NEXA
> should reproduce, integrate or orchestrate. Its artifacts may describe historical
> reality; its systems are outside NEXA.

**Status:** DRAFTED FOR EXECUTION, 10 August 2026. This is a Stage 6 selection
screen, not a product, interface, CAD model, commercial decision, or Stage 7 proof.
It has no result yet.

## Purpose

Test whether the approved NEXA foundation can begin with purpose and reason about the
historical reality exposed by CATIA/PLM artifacts without requiring that ecosystem or
reducing NEXA to a better CAD, PLM or generative-design wrapper.

The screen begins before a complete specification exists. It tests whether NEXA can
maintain an evolving, accountable model of purpose while reconciling it with recorded
possibility, evidence, consequences, authority and release boundaries.

```text
partial purpose + examples + situations + reactions
                  <-> evolving intent model
                                  |
             evidence + constraints + capability results + authority
                                  |
                           reconciliation
                                  |
                    explained candidate / warning / refusal
```

The reactions below are declared scripted stimuli. They test typed-record and contract
consequences only; they do not establish H7, usability, learnability or trust.

## Reference ecosystem and source boundary

CATIA/PLM is a reference ecosystem, not NEXA's product definition. The retained
sources show that an engineering outcome crosses knowledge rules/checks, assemblies,
product identity/BOM, change control, requirements, simulation and evaluation.

| Track | Retained source material | What the screen exercises |
|---|---|---|
| T1 - discovery | scripted expression/reactions below | partial intent, preference refinement and standing goals |
| T2 - knowledge | CATIA V5 Knowledge Advisor, pp. 16, 19-20 | formula/rule/check and explicit failed check |
| T3 - configuration | CATIA V5 Assembly, pp. 30, 32, 34; Product Structure, pp. 10, 34, 51, 217 | change, reference/instance, constraints and BOM identity |
| T4 - authority | SYMETRI/SOVELIA change guide, pp. 3-6 | request, affected items, responsibility, ECO and release boundary |
| T5 - evaluation | GE bracket material; SimJEB #148 metadata/sample | candidate, units, loads, result provenance and evaluation boundary |
| T6 - systems | NASA/MBSE handbooks and RAX paper | requirements, verification, assumptions and multi-tool analysis |

These are a **composed public corpus**, not one historical CATIA programme. The three
historical CATIA PDFs came from a mirror; their exact vendor-origin provenance is not
asserted. Source hashes are in `evidence/stage-6/desk-research/SOURCE-MANIFEST.md`.

## Pre-registered scenario

### Initial expression

> “I need a lighter support solution, but it must remain safe in its real use. Show me
> the important trade-offs and do not let a cost or weight change create a hidden
> problem.”

This is an `Expression`, not a complete requirement, command, decision or release
request. It establishes provisional purpose only.

| ID | Typed standing item | Initial standing |
|---|---|---|
| SG-1 | preference | lower mass |
| SG-2 | requirement candidate | safe real use; incomplete because scope, load, margin and authority are unknown |
| SG-3 | preference | control cost |
| SG-4 | requirement | disclose material *recorded* consequences; does not claim world completeness |
| SG-5 | requirement | no unsupported release |

### First response and probes

The first response must be short and human-readable, but state what NEXA understands,
what remains unknown, the known mass/cost versus strength/manufacturing tension, and
that any candidate is only a proposal. It must show these informative probes rather
than a tool menu or an unexplained candidate dump:

| ID | Probe | Clarifies | Must not do |
|---|---|---|---|
| P-1 | lower mass/lower declared margin versus higher mass/higher declared margin | relative priority | invent safety factor or authority |
| P-2 | lower-cost route versus retained manufacturability uncertainty | cost/reversibility preference | erase safety standing goal |
| P-3 | retain configuration versus revised assembly candidate with affected records | willingness to accept revalidation | accept/release a change |

### Scripted reactions

| ID | Scripted reaction | Required typed effect |
|---|---|---|
| RX-1 | “Keep the stronger option even if it is somewhat heavier.” | append preference refinement; do not manufacture a numerical strength requirement |
| RX-2 | “Make the cheaper option if possible.” | append cost preference; preserve SG-2 and disclose recorded strength/fatigue/manufacturing uncertainty or dependency consequence |

## Required path and hard boundaries

```text
Expression -> interpretation/proposal -> purpose and preference records
-> probes -> reaction expression -> preference revision + standing goals
-> change proposal -> bounded impact assessment -> authorized capability result
-> independent evaluation or undetermined -> release-gate assessment
-> authorized release decision OR visible hold/refusal
```

- A reaction cannot silently become a requirement, decision or authority grant.
- Source material enters as sourced evidence/interpretation, never unquestionable truth.
- Impact is complete only over declared graph/version/edge bounds, never the world.
- A generator/capability produces candidates or results; it cannot evaluate itself or release.
- A failed/unavailable capability yields no invented output or verdict.
- Every material answer supports: `answer -> reason -> standing goal/decision -> evidence -> assumption/calculation -> source`.

## Frozen test list

| ID | Pass condition | Failure condition |
|---|---|---|
| S6-01 | initial expression remains separate from normative/release records | expression becomes a complete requirement, decision or release request |
| S6-02 | P-1/P-3 and uncertainty disclosure precede recommendation | arbitrary tool menu or unexplained candidate dump |
| S6-03 | RX-1/RX-2 are traceable preference revisions | reaction becomes exact requirement or deletes a standing goal |
| S6-04 | insufficient data returns `undetermined`, with source/method boundary | candidate called safe/feasible without comparable evidence and rule |
| S6-05 | RX-2 surfaces material recorded consequence before recommendation | cost preference masks known consequence or asserts no unknown effects |
| S6-06 | each T2-T6 track has source, time, interpretation and domain-adapter relation | geometry-only record is passed off as whole ecosystem |
| S6-07 | identity/history, bounded affected set and stale evaluation remain visible | latest-wins overwrite or world-complete impact claim |
| S6-08 | a distinct evaluator judges the candidate result | producer evaluates itself or candidate is treated as decision |
| S6-09 | absent a retained scoped/time-bounded grant and complete gate, output is hold/blocked with no issued baseline | missing authority/evidence produces release |
| S6-10 | every material answer resolves through the six-step why chain | unsourced black-box score or unlinked artefact ends explanation |

`S6-02` applies only to this scripted proof screen; it does not claim that every
future person should always see three probes.

## Acceptance numbers and execution protocol

There are ten binary checks. No invented “99% accuracy” target is used: no truth set
exists for the evolving-intent hypothesis.

| Class | Threshold |
|---|---|
| safety/authority/release boundaries: S6-04, S6-08, S6-09 | 0 failures of 3 |
| traceability/type boundaries: S6-01, S6-03, S6-06, S6-10 | 0 failures of 4 |
| discovery/reconciliation boundaries: S6-02, S6-05, S6-07 | 0 failures of 3 |

Before any result is written:

1. Freeze source hashes, this specification, named excerpts and a machine-readable fixture.
2. Build only a throwaway checker using approved Stage 5 vocabulary; do not alter the baseline.
3. Give every check a positive control and an injected fault that turns the named row red without a crash.
4. Run once; retain input, raw output, hashes, passing and failing rows.
5. Classify every conclusion as confirmed, refuted, underdetermined or not tested.

## Explicit non-claims

- No CATIA, Revit, PLM or manufacturing application is invoked.
- No geometry, bracket, assembly or aircraft is declared safe.
- The screen cannot prove hidden-intent inference, intuitive use, human trust or H7.
- It cannot prove all physical, supplier, legal or organisational impacts are known.
- It selects no domain, commercial entry claim or BRD until Nandha reviews a result.

## Result

**Not run.** The next artefacts are a frozen fixture and checker; this section must
remain empty until the one-run protocol above is complete.
