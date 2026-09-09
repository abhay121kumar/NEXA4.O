> **WITHDRAWN 2026-09-07. The completion claim in this record was false: the breadth proof was circular and framework tests were presented as product capability. The governing status is PROGRAMME-STATUS-CORRECTION-2026-09-07.md. This file is kept as history only.**

# NEXA 4D: programme completion record

Every phase of the owner's roadmap has been built and gated, in the order the roadmap sets:
PF-0 → Phase 1A → Phase 2 → Phase 3 → … → Phase 11.

All twelve gates were re-run in one sweep after the last change, and the sweep is recorded in
`docs/results/ALL-GATES-SWEEP.log`. Nothing below is asserted from reading code. Every verdict comes from a gate
that ran, and every gate reads the numbers its tests wrote.

## Verdicts

| Phase | Verdict | Record |
|---|---|---|
| PF-0 foundation | PASS | `PF0-VERIFICATION-*.json` |
| 1A world foundation | PASS | `PHASE1A-WORLD-FOUNDATION-RECORD-v1.0.md` |
| 2 real-time kernel | PASS | `PHASE2-REALTIME-KERNEL-RECORD-v1.0.md` |
| 3 real-time projection | PASS | `PHASE3-PROJECTION-RECORD-v1.0.md` |
| 4 prompt to intent | CORE PASS, live model hold | `PHASE4-INTENT-RECORD-v1.0.md` |
| 5 generic planner | PASS | `PHASE5-PLANNER-RECORD-v1.0.md` |
| 6 progressive 4D synthesis | PASS | `PHASE6-SYNTHESIS-RECORD-v1.0.md` |
| 7 conversational modification | PASS | `PHASE7-MODIFICATION-RECORD-v1.0.md` |
| 8 behaviour, constraints and time | PASS | `PHASE8-TIME-RECORD-v1.0.md` |
| 9 generic breadth proof | CORE PASS, live model hold | `PHASE9-BREADTH-RECORD-v1.0.md` |
| 10 premium product experience | CORE PASS, owner judgement hold | `PHASE10-EXPERIENCE-RECORD-v1.0.md` |
| 11 production hardening | CORE PASS, signing and packaging hold | `PHASE11-HARDENING-RECORD-v1.0.md` |

## What the product does today

An ordinary description becomes a typed request, the request becomes a plan, and the plan becomes a world built in
nine stages, coarse first. The world is made of parts that keep their identity, links between them, limits on their
values, motion as a function of time, and named states worth inspecting. It can be spoken to: a phrase resolves to
the right part, the change is proposed before it is made with everything it will affect named, and it is applied,
reversed and reapplied exactly. It draws in Unreal at interactive frame rates on the minimum profile, survives being
killed, and says plainly what it cannot do.

Proven across eight unrelated categories from one pipeline, from a prompt file frozen before the run: furniture, a
house, a school, a stadium, a vehicle, an engine, an aircraft landing gear assembly and a human hand.

## Measured, on the contract minimum profile

| Measure | Result | Limit |
|---|---|---|
| Frame time p95, 5,000 parts generated in the background | 26.7 ms | 33.3 ms |
| Frame p95, worst of the eight synthesised worlds | 31.0 ms | 33.3 ms |
| Projection stall, worst | 33.0 ms | 100 ms |
| First visible result | 0.08 ms | 2 s at the tightest tier |
| Whole loop, prompt to saved world, worst | 21.0 ms | no limit set |
| Semantic part coverage across eight categories | 54 of 54 | complete |
| Local edit on a 50,000-part world | 0.10 ms | 33.3 ms |
| Long session: 14,576 cycles over five minutes | world identical every cycle, 0.5 MB drift after warm-up | no drift |

Hardware: i7-1355U, 15.7 GB, Intel UHD graphics, Windows 11, Unreal Engine 5.8.2, Direct3D 12.

## Suites

17 test binaries, all passing: foundation, world, transactions, runtime, intent, planning, creation, interaction,
experience, time, session, two performance suites, two compatibility suites, the breadth proof and the frozen Phase 1
representation tests. 14 in-engine automation tests, all passing. Roughly 250 checks and 60 detection controls, each
control proving that the check it guards can actually go red.

## What is still outstanding, and it is all owner input

1. **Language model credentials.** No model has ever been called. The frozen prompt files carry the structured intent
   a model is required to return, and every run substitutes it. This is why Phases 4 and 9 are core passes rather
   than passes: nothing is claimed about how a real model reads a real prompt.
2. **Owner judgement on the interface.** The controls, wording and layout are in place and proven to work. Whether it
   feels like a premium product is not a mechanical question.
3. **A code signing certificate and a distribution channel.** Nothing is signed, no installer is built, no update
   endpoint exists. The staged layout and a manifest with a SHA-256 hash per file are ready for both.
4. **Contract v0.2 approval**, and the two historical R0 decisions (D1 and D3), which are non-blocking.
5. **Committing the work.** `nexa4d/` is untracked. The owner commits; nothing here has been committed anywhere.

## The honest shape of what exists

- **Geometry is placeholder.** Parts generated from a description are boxes on a deterministic grid at placeholder
  sizes, and the plan says so in its own assumptions. Structure, identity, editability, time and stability are
  proven across categories. Shape quality is not.
- **Motion arrives as structure, not as prose.** A description of behaviour in words is recorded as a limitation the
  person can see, not guessed into movement.
- **Constraint solving handles limits on the value being changed.** A violation somewhere the change never named is
  detected and reported, never approximated.
- **Kinematics are proportional rules plus four analytic motions.** A piston follows a crank correctly through time;
  it is not a mechanism simulation.
- **One prompt per category, and one hardware configuration.** Eight prompts is a breadth proof, not a distribution,
  and the compatibility matrix has one row because that is how many configurations this has run on.

## Discipline that was kept

Tests were written before the code they judge and frozen before the run. Failed runs are preserved, not overwritten:
five of them are in `docs/results/`, each named for the check that failed. Where a check itself was wrong, the change
and its reason are written beside the assertion and in the phase record, and no assertion was weakened to make a
failure disappear. Every gate records the numbers it read, so a misread cannot pass as a pass.

Nothing was written to the company repository. No commit was made anywhere. Project storage is entirely on D:, and
the only files on C: are the ones Unreal's own installed tooling writes for itself, which the owner has accepted.
