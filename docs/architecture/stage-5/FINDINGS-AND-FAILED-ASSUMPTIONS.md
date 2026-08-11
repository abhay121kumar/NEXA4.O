# Stage 5 findings and failed-assumptions register

> **Historical v0.1 record — superseded for approval.** Use the
> [v0.2 findings register](v0.2/FINDINGS-AND-FAILED-ASSUMPTIONS-v0.2.md).
> This file is retained below for provenance, not current approval.

**Status:** FROZEN BASELINE v0.1 - Stage 5 open pending owner review
**Generated from:** [`STAGE-5-MACHINE-RESULT.json`](STAGE-5-MACHINE-RESULT.json) (SHA-256 `6CD6E3A855E6D83F6EBF09E65C575E64`)
**Run package:** [`STAGE-5-RUN-PACKAGE.json`](STAGE-5-RUN-PACKAGE.json)

> Every figure in this document is read out of the machine result. It is not transcribed by hand.


## 1. Ledger summary

| Classification | Count |
|---|---:|
| confirmed | 9 |
| refuted | 12 |
| underdetermined | 5 |
| **total findings** | **26** |
| citations verified verbatim | 31 |

Every finding declares a source file and a verbatim quote. The ledger locates each quote in the retained file at run time; a finding whose quote cannot be found fails the run. Invalid findings this run: **none**.

## 2. Confirmed findings

| ID | Finding | Scenario boundary | Architectural consequence | Contracts |
|---|---|---|---|---|
| CF-01 | Status must be several separate dimensions, not one field | one CPython record that is simultaneously measured and disputed | The record store keeps lifecycle, evidence, evaluation verdict, dispute and reconciliation as independent dimensions; no component may collapse them. | C03, C05 |
| CF-02 | Conflicting witnesses are preserved, never silently resolved | two equal-authority observed claims about one subject | Projection returns a conflict set when no relation authorizes selection. | C04, C05 |
| CF-03 | Identity and history survive revision; past belief is reconstructable | Machine-17 planned/authorized/observed with a late correction | Every current-state answer declares valid time, known-at time and layer. | C04 |
| CF-04 | Impact accounting is relative to a recorded graph version | bolt dependency fixture over a declared edge-kind set | Impact results carry graph version, boundary and suppression counts. | C06 |
| CF-05 | Authority gates must be qualified, not merely present | release gate requiring both impact assessment and an authority grant | Authority is a structured, scoped, time-bounded record. | C08, C09 |
| CF-06 | Formula execution admits only a complete term set and finite quantities | general thrust equation with a versioned term registry | Capability execution gates on the source/version term registry before running. | C11 |
| CF-07 | The producer of a result may not evaluate it | capability execution with an independent evaluator applying a versioned rule | Execution and evaluation are separate identities with separate authority. | C11, C12 |
| CF-08 | Correction appends; it never deletes historical knowledge | record revision and late correction fixtures | All stores are append-only; correction creates a new record plus a relation. | C03, C05 |
| CF-09 | A failed execution emits no result and no verdict | dimensional-input failure and missing-required-term refusals | Refusal is an explicit typed outcome; partial truth is never emitted. | C11, C12 |

## 3. Failed-assumptions register (locked roadmap requirement)

This register is kept separate from general findings, as the roadmap requires. Every entry records the original assumption, the falsifying evidence, the failure mechanism, the replacing architecture rule, and the limitation that remains.

### FA-01 - Charter H4's single status field is sufficient

- **Original assumption:** One enumerated status field can carry a record's standing.
- **Falsifying evidence:** `docs/experiments/STAGE-4-FINAL-OWNER-REVIEW.md`; `docs/experiments/runs/E3-RUN-3.md`
- **Scenario:** one real CPython record simultaneously measured and disputed
- **Failure mechanism:** Projecting a simultaneously measured and disputed record onto one enum forces one true fact to be discarded.
- **Replacement rule:** INV-02 separate dimensions; no component collapses them.
- **Remaining limitation:** The replacement dimensions are not proven universally complete; only that one field is insufficient.
- **Contracts affected:** C03, C05
- **Owner judgment required:** True

### FA-02 - The latest record automatically wins

- **Original assumption:** A later valid time or record time means the later claim is current.
- **Falsifying evidence:** `docs/experiments/STAGE-4-FINAL-OWNER-REVIEW.md`
- **Scenario:** two incompatible claims at different valid times with no relation between them
- **Failure mechanism:** Ordering by time silently converts disagreement into a decision; 'the machine moved' becomes indistinguishable from 'two witnesses disagree'.
- **Replacement rule:** INV-13 selection must cite a transition/revision/correction/supersession relation, else the answer is a conflict set.
- **Remaining limitation:** Relations must be asserted by a party; the architecture cannot infer that a physical move happened.
- **Contracts affected:** C04
- **Owner judgment required:** False

### FA-03 - Missing data or a generic measured zero establishes absence

- **Original assumption:** A zero reading, or the absence of a sample, means the subject is not there.
- **Falsifying evidence:** `docs/experiments/STAGE-4-FINAL-OWNER-REVIEW.md`
- **Scenario:** a temperature reading of 0 C used to conclude the subject was absent
- **Failure mechanism:** Zero of an arbitrary property is not absence of the subject, and an unobserved interval carries no information at all.
- **Replacement rule:** INV-07 missing is not zero; absence requires a declared property-to-presence bearing rule.
- **Remaining limitation:** Real sensors may not declare a bearing rule; that is an ingestion obligation, not a solved problem.
- **Contracts affected:** C03, C15
- **Owner judgment required:** False

### FA-04 - Dimensional consistency detects every missing formula term

- **Original assumption:** If the result has the right dimensions, no term is missing.
- **Falsifying evidence:** `docs/experiments/STAGE-4-FINAL-OWNER-REVIEW.md`
- **Scenario:** full thrust equation versus the pressure-omitted equation
- **Failure mechanism:** Both the complete and the truncated equation evaluate to force (M L T^-2), so a dimension check cannot discriminate them.
- **Replacement rule:** INV-16 execution gates on the term registry before calculating.
- **Remaining limitation:** The registry is only as complete as the recorded source equation; it cannot know physics the source omitted.
- **Contracts affected:** C11
- **Owner judgment required:** False

### FA-05 - A declared simplifying assumption may replace contradictory inputs

- **Original assumption:** Declaring an assumption entitles the capability to apply it.
- **Falsifying evidence:** `docs/experiments/STAGE-4-FINAL-OWNER-REVIEW.md`
- **Scenario:** equal-mass-flow assumption against supplied unequal mass flows
- **Failure mechanism:** Overwriting a supplied input silently produced a 1,512 N error while every declared field still looked consistent.
- **Replacement rule:** INV-14 assumption/evidence conflict must be surfaced and resolved by a recorded authorized decision.
- **Remaining limitation:** The architecture records who resolved the conflict; it cannot judge whether the resolution was technically right.
- **Contracts affected:** C11
- **Owner judgment required:** False

### FA-06 - A partially completed checklist may release

- **Original assumption:** If the conditions that were checked pass, the item may be released.
- **Falsifying evidence:** `docs/experiments/STAGE-4-FINAL-OWNER-REVIEW.md`
- **Scenario:** a washer-clearance pass reported as whole-assembly release
- **Failure mechanism:** One satisfied condition was reported as the whole gate while six required criteria were never evaluated.
- **Replacement rule:** INV-11 accepted change is not a released configuration; release enumerates its required criteria.
- **Remaining limitation:** The criteria registry is declared; the architecture cannot prove it lists every real-world release requirement.
- **Contracts affected:** C08
- **Owner judgment required:** False

### FA-07 - A non-empty authority field means qualified authority

- **Original assumption:** Presence of a value in the authority field is sufficient.
- **Falsifying evidence:** `docs/experiments/STAGE-4-FINAL-OWNER-REVIEW.md`
- **Scenario:** blank proposals and empty checklists reaching release
- **Failure mechanism:** A blank or merely-present field satisfied a truthiness test and released governed state.
- **Replacement rule:** INV-04 authority is scoped and time-bounded; INV-15 no truthiness.
- **Remaining limitation:** Validity of the grant itself is an organizational fact the architecture records but cannot verify.
- **Contracts affected:** C09, C08
- **Owner judgment required:** False

### FA-08 - A capability may grade its own output

- **Original assumption:** A component that produces a result can confirm the result.
- **Falsifying evidence:** `docs/experiments/STAGE-4-FINAL-OWNER-REVIEW.md`; `docs/experiments/runs/E7-RUN-2.md`
- **Scenario:** self-comparison approving a result an independent oracle rejected
- **Failure mechanism:** Comparing an output with itself always agrees, so a wrong result passed its own check.
- **Replacement rule:** INV-12 no capability evaluates itself.
- **Remaining limitation:** Independence is structural; it does not make the evaluator's criteria correct.
- **Contracts affected:** C11, C12
- **Owner judgment required:** False

### FA-09 - Passing authored fixtures proves general design adequacy

- **Original assumption:** If the suite passes, the design is adequate.
- **Falsifying evidence:** `docs/experiments/STAGE-4-FINAL-OWNER-REVIEW.md`
- **Scenario:** every Stage 4 fixture was written by parties who had read the design
- **Failure mechanism:** Fixtures drawn from the design's own vocabulary cannot distinguish adequacy from having been written to fit.
- **Replacement rule:** Adequacy is recorded as an open risk with a design-blind corpus as the discriminating future test.
- **Remaining limitation:** Unresolved. No Stage 5 activity can close it.
- **Contracts affected:** ALL
- **Owner judgment required:** True

### FA-10 - A large synthetic identity list demonstrates representative scale

- **Original assumption:** Handling many records demonstrates the system scales.
- **Falsifying evidence:** `docs/experiments/runs/MATH-PHYSICS-VERIFICATION-REPORT.md`
- **Scenario:** a 100,000-record in-memory list with no dependency graph or propagation
- **Failure mechanism:** The fixture had no dependency graph, no propagation, no concurrency and no storage layer, so it measured list iteration.
- **Replacement rule:** Scale claims are prohibited in the baseline; they become benchmark questions with failure thresholds.
- **Remaining limitation:** No scale evidence exists at all today.
- **Contracts affected:** C16
- **Owner judgment required:** False

### FA-11 - A scripted interaction demonstrates real-workspace behaviour

- **Original assumption:** A scripted interaction exercising the records shows the workspace works.
- **Falsifying evidence:** `docs/experiments/runs/E6-RUN-2.md`
- **Scenario:** scripted W interaction over retained content with no participant
- **Failure mechanism:** No person participated, so nothing about human behaviour was observed at all.
- **Replacement rule:** H7 and all human properties stay classified underdetermined.
- **Remaining limitation:** Requires the representative-user protocol and a prototype; neither exists.
- **Contracts affected:** C13
- **Owner judgment required:** False

### FA-12 - A complete recorded graph is a complete account of the world

- **Original assumption:** If the graph has no more edges, the analysis is complete.
- **Falsifying evidence:** `docs/experiments/STAGE-4-FINAL-OWNER-REVIEW.md`
- **Scenario:** dependency closure over a declared edge-kind set
- **Failure mechanism:** A later observation can reveal a physical effect that was never an edge, so graph closure never bounded reality.
- **Replacement rule:** INV-14 completeness is version- and boundary-relative; a new observation may create a discrepancy and a new dependency.
- **Remaining limitation:** Unknown dependencies remain unknown until observed.
- **Contracts affected:** C06
- **Owner judgment required:** False

## 4. Underdetermined findings

| ID | Finding | Why it cannot be closed here | Architectural consequence |
|---|---|---|---|
| UD-01 | Human usability, intuitiveness, learnability, effort and trust | no person has used any part of this | No usability promise may appear in the architecture baseline. |
| UD-02 | Real-workspace behaviour (H7) | scripted records only; no live workspace | Workspace contracts are specified but carry an explicit unproven marker. |
| UD-03 | Design adequacy on material selected without reference to the design | every fixture to date is authored | Carried as the principal open risk of the baseline. |
| UD-04 | Scale, concurrency and storage behaviour | no benchmark has been run | Becomes the benchmark-question list; no baseline clause may assume a result. |
| UD-05 | Domain certification, airworthiness and exchange | no domain selected; exchange deferred to Stage 7 | Explicitly out of scope for the Stage 5 baseline. |

These are **not** failures. Nothing was tested, so nothing may be claimed. They are carried into the open-risk register.
