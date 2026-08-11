# Stage 3 — Provisional Semantic and Interaction Design

**Status:** APPROVED PROVISIONAL v0.4 · Owner: Nandha · Approved: 6 August 2026 · **Expected to be partly wrong**

**Governing documents:** [`../charter/FOUNDING-CHARTER.md`](../charter/FOUNDING-CHARTER.md) (LOCKED v1.0) · [`../charter/EXECUTION-ROADMAP.md`](../charter/EXECUTION-ROADMAP.md) (LOCKED v1.0)

**Inputs:** [`../research/STAGE-1-FOUNDATIONAL-RESEARCH.md`](../research/STAGE-1-FOUNDATIONAL-RESEARCH.md) (approved, with corrective addenda) · the two approved Stage 2 anchor cases ([NZERTF](../cases/STAGE-2-CASE-1-NIST-NZERTF.md), [CPython free-threading](../cases/STAGE-2-CASE-2-CPYTHON-FREE-THREADING.md)) · the retained evidence package ([`../../evidence/stage-2/SOURCE-MANIFEST.md`](../../evidence/stage-2/SOURCE-MANIFEST.md))

---

## 0. Purpose, correction record, and boundary

This note is the first testable draft of how the environment records and connects knowledge: what an assertion is, how identity and history are preserved, how a workspace action becomes a recorded assertion, and how capabilities are invoked and their results independently evaluated. It covers exactly the design surface needed to specify the seven Stage 4 experiments.

**What this note is not.** It is not an architecture, technology choice, storage design, schema language, user interface, or code. It does not run or pass any Stage 4 experiment. Stage 4 exists to falsify the design.

**v0.2 correction record.** An evidence audit found that v0.1:

- attached `accepted` and `satisfied` to a historical CPython benchmark assertion even though acceptance belongs to proposal/decision records and the later criterion is not scope-compatible by default;
- called the benchmark dispute `open` without a retained source establishing that workflow state;
- said a normative requirement had no evidence, confusing evidence that a requirement was documented/authorized with evidence that it was achieved;
- omitted explicit polarity, import/observation entry events, obligation semantics, and constraint/infeasibility semantics from the envelope;
- treated trade-off material as if it were already a formal infeasible constraint set;
- described every Stage 4 fixture as retained even though the approximately 20 real briefs, Experiment 6 manipulation, and Experiment 7 calculation specification are later prerequisites;
- compared claims across incompatible versions/scopes and described the NIST checksum mismatch too strongly.

Those errors are corrected below. The charter and roadmap are unchanged.

**v0.3 impact/safety correction.** The two anchor changes are deliberately small. They exposed identity and revision semantics but did not force v0.2 to distinguish a potentially affected record from an invalidated result, a proposed downstream revision, an approved change, or a released configuration. That omission would be unsafe in a high-consequence system and ignored Stage 1's PLM finding that formal change objects, effectivity, approvals, assignments, and impact history are prior-art requirements. Section 5 now adds those distinctions, Q13 technical gates, and the Q8 scale-observability handoff. A declared bolt-change scenario is used only as a semantic stress probe; it does not replace either approved Stage 2 case or count as real evidence.

**v0.4 rules correction.** A further review mixed valid rule-level criticisms with Stage 4 calculations and result claims. This revision adds only the six semantic invariants Stage 3 needs: uncertainty-aware quantitative verdict criteria; graph-relative (never world) impact completeness; missing/zero/inactive observation semantics; requirement-scoped and overlap-checked calculation inputs; bitemporal lifecycle events with offset-aware timestamps; and explicit applicability declarations for model-to-reality comparisons. It does not calculate the NZERTF balance, decide whether the published net-zero result is uncertain, or report any new experimental result.

**Approval record.** On 6 August 2026, after the v0.4 review and audit rerun, Nandha stated: **“okay i approve stage 3.”** The roadmap completion condition is met because §10 specifies every Stage 4 experiment against this design. Approval closes Stage 3; it does not prove the provisional design correct, remove its stated prerequisites, or start Stage 4.

**Provisional-core admission rule.** A concept may enter this provisional design when either (a) the locked charter/roadmap explicitly requires it for a mapped experiment, or (b) both anchor cases require it with materially the same formal meaning. Neither route proves universality. The approximately 20-real-brief test in Stage 4 may remove, split, or add concepts. A case-specific concept remains private unless later evidence justifies promotion.

**Traceability rule.** Every material design element must trace to a charter principle/hypothesis/spike, a Stage 1 finding, a Stage 2 fixture, or a Stage 4 experiment.

---

## 1. Three corrected worked records

### 1.1 A documented requirement is supported, but not thereby achieved

The retained NIST data-portal snapshot describes the Year 1 test objective; the retained BSC RR-1401 snapshot states that normal household electricity was subject to the net-zero energy-use requirement. The record must distinguish those documentary facts from later proof of performance.

```
id:                 A-NZ-001
subject:            S-NZ-HOUSEHOLD-BALANCE
kind:               requirement
polarity:           normative
content:            normal-household electricity consumed over the test year
                    must not exceed roof-PV electricity generated
scope:              Year 1; the exact household-load boundary must be pinned
party:              NIST
authority-basis:    NIST facility-owner / requirements-setter role recorded by Stage 2
source-entry:       import of retained NIST data-portal and BSC RR-1401 snapshots
lifecycle-events:   recorded; no separate formal acceptance event is retained
support:             documented-statement evidence that the requirement was recorded
evaluation:         none yet — achievement requires a separately specified calculation
```

The requirement is therefore **supported as a documented normative assertion**. It is not evidence-free, and the source does not prove it was satisfied.

### 1.2 One hourly value, one file hash, and two clocks are different facts

```
id:                 A-NZ-OBS-0001
subject:            S-ELEC-HRV-ENERGY
kind:               observation
polarity:           factual
content:            53.63433074951172 Wh cumulative since midnight
scope:              Elec_EnergyHRV; source timestamp 2013-07-01 00:00:00-04:00
valid-time:          source timestamp; interval meaning follows the retained metadata
record-time:         2026-08-05, when the project acquired the artifact
party:              NIST as measurement publisher/custodian
source-entry:       import of electrical-hourly-year1-nist.csv
support:             measurement channel + retained metadata
artifact-integrity: local SHA-256 6f85c746…; matches NIST's published Year 1 hash
```

The hash identifies the bytes acquired; it does not prove the sensor reading true. The documented 2–6 August acquisition outage is a quality condition on affected rows, not on this 1 July row and not on the entire file.

**Observation-value rule.** `measured zero`, `missing sample`, and `channel inactive/not applicable` are not interchangeable. A numeric zero is a measured value only when the source reports a valid sample of zero. Missing/invalid is sample quality. Channel inactivity is a separate factual assertion requiring control-state or other evidence; it is never inferred from a blank cell.

### 1.3 The CPython fixture is measured and disputed — not automatically accepted or satisfied

```
A-CP-014  observation
           historical PEP 703 revision 5dfac740… reports one-thread overhead
           of 6% on Intel Skylake and 5% on AMD Zen 3, pyperformance 1.0.6,
           baseline 018be4c
           lifecycle standing: recorded
           support: benchmark/documented-statement evidence

A-CP-020  observation
           Mark Shannon / Faster CPython report 11% on Cascade Lake,
           14% after a cycle-GC adjustment, and 15% as a best estimate
           support: benchmark plus stated adjustments

D-CP-001  dispute
           challenges the generality/applicability of A-CP-014, not the fact
           that those two historical runs were reported
           grounds: different machine, comparison method, and adjustments
           proposed alternative: A-CP-020
           resolution in retained corpus: not established
```

`A-CP-014` is simultaneously benchmark-supported and disputed. It is **not** marked accepted merely because it was published. It is not evaluated against the Steering Council's 2025 10% target unless a later experiment first establishes compatible version, hardware, workload, and criterion scope. PEP acceptance and the Council guard rails are separate assertion/decision records.

---

## 2. Record families and identity

All records are immutable once written. Change is represented by new records and links/events, never by silently editing history.

| Family | Purpose | Provisional members |
|---|---|---|
| **Subject** | Stable identity of what records are about | `Subject` |
| **Assertion** | A party's typed claim about a subject | eight primary candidate kinds (§3.2), plus derived `discrepancy` |
| **Support and assessment** | Why a claim is supported, challenged, or judged | `Evidence`, `Evaluation`, `Dispute` (§4) |
| **Entry provenance and requests** | What entered, how it was interpreted, and a question that awaits an answer | `SourceEvent` (`Expression`, `InteractionEvent`, `ImportEvent`, `ObservationEvent`), `Interpretation`, `InformationRequest` |
| **Actors and accountability** | Who may or must do what | `Party`, `RoleAssignment`, `AuthorityGrant`, `ResponsibilityAssignment` (§6) |
| **Controlled change** | Proposal, impact, invalidation, configuration, release eligibility, approval, and release | `ChangeProposal`, `DependencyEdge`, `ImpactAssessment`, `ValidityEvent`, `ChangeSet`, `ConfigurationBaseline`, `ReleaseGateAssessment`, `ReleaseDecision` (§5) |
| **Capability chain** | Proposed work, authorization, execution, and evaluation | `CapabilityDescription`, `CalculationSpecification`, `Plan`, `Authorization`, `ExecutionAttempt` (§9) |
| **Artifact** | Exact external material referenced by records | retained file + hash, or cited external source + access date/custody limit |

Two identities are distinct:

- **`SubjectId`** persists through ordinary revisions. A split, merge, substitution, or mistaken-identity correction requires an explicit identity event; the design does not claim that every subject id is infallible or literally permanent.
- **`RecordId`** identifies one immutable record. A revision is a new record with a `revises` link.

---

## 3. Assertion design

### 3.1 Envelope

Every assertion carries or links to:

| Field/relation | Meaning |
|---|---|
| `id` | immutable `RecordId` |
| `subject` | `SubjectId` it concerns |
| `kind` | one primary candidate kind, or derived `discrepancy` |
| `polarity` | `normative` (what should be) or `factual` (what is reported/observed); provisional standing is not a polarity |
| `content` | typed claim; structured condition for constraints |
| `scope` | applicability: object/portion, population, version, configuration, method, and period as relevant |
| `valid-time` | a `TemporalExtent` for when the claim applies; optional but explicitly `unknown/not-reported` rather than guessed |
| `record-time` | offset-aware instant when this environment recorded it |
| `party` | asserting party/agent |
| `authority-basis` | required for normative assertions; role/custody basis recorded for factual assertions without implying truth |
| `source-entry` | the source event that brought the material in |
| `interpretation` | the activity that typed the source; may be mechanical for a structured import but remains identifiable |
| links | `revises`, `derives-from`, `depends-on`, `refines`, `specializes`, `equivalent-to`, `references(Artifact)` |

Lifecycle standing, evidence, evaluation, dispute, and discrepancy state are separate linked records. They are not one mutable `status` field inside the assertion.

### 3.2 Eight primary candidate kinds

These are **provisional candidates exercised by the anchors**, not proven universal categories.

| Kind | Meaning | NZERTF instance | CPython instance |
|---|---|---|---|
| `outcome` | desired end/continuing state | annual net-zero operation with healthy indoor conditions | usable multicore thread parallelism |
| `requirement` | hard condition that must hold | household-electricity net-zero requirement; IAQ clauses | Council performance/memory guard rails |
| `preference` | soft, tradeable desire | maximize winter solar gain while retaining porch benefits | overhead ideally comfortably below 10% |
| `assumption` | factual premise taken provisionally | simulated family-of-four schedule | pyperformance is informative for intended workloads |
| `proposal` | suggested means or partial solution | BSC porch design before decision | PEP 703's proposed means |
| `decision` | authorized normative choice | documented porch trade-off | Council's conditional acceptance |
| `observation` | factual report | hourly measurements and anomaly records | benchmark/release reports |
| `responsibility` | scoped obligation/assignment to act, approve, or answer | NIST measurement custody; documented BSC test work | Council decision role; core-team documentation/benchmark obligations |

`responsibility` must name the responsible party, required action/outcome, source, scope, validity, and authority that assigned it. A role label alone is not a responsibility assertion.

`discrepancy` is a derived assertion written from a versioned evaluation when comparable assertions cannot jointly hold or when observed state violates a normative condition (§7). It remains identifiable, evaluable, and disputable.

**Direct instructions and questions are not silently forced into these eight kinds.** They are preserved as `Expression` records with a communicative kind. A direct instruction may yield a requirement, proposal, decision, responsibility, plan step, and/or authorization depending on meaning and authority. A question may yield an `InformationRequest` linked to later assertions; the question itself is not converted into a false factual claim.

### 3.3 Constraint and infeasibility semantics (required by E2)

```
Constraint := { id, expressed-by: AssertionId (requirement | preference),
                condition, hardness: hard | soft, scope,
                ranking-basis? (only for soft), source, record-time }

ConstraintSet := { id, members: ConstraintId+, fixed-context: AssertionId+,
                   interpretation/assumptions, checker+version?, record-time }
```

- A documented trade-off is not automatically a proof of infeasibility.
- `infeasible` means no state satisfies every **hard** member of the named set under the named interpretation and fixed context.
- A machine conflict set must be tested separately for sufficiency, minimality, and human usefulness. “Unsat core” does not automatically mean minimal or understandable.
- Soft-preference tension produces a trade-off explanation, not an `infeasible` verdict.

**E2 source/test boundary.** BSC documents that the retained porch brings stated benefits while preventing maximum winter solar gain through four south-facing first-floor windows. For the formal infeasibility subtest, Stage 4 will add a clearly labeled **synthetic counterfactual test constraint** requiring maximum winter solar gain while freezing the recorded porch geometry/decision. That test constraint is not attributed to NIST or BSC and is not counted as a real brief. The source-based trade-off and the test-only hard constraint remain separate records. The CPython material supplies a real benefit/cost trade-off and criteria evaluation, but it is not mislabelled as a mathematical impossibility. Because Charter S1 maps to E1 **and E2**, the same approximately 20-real-brief sample must also be reported in E2; the final E2 specification must state how hard constraints, soft preferences, conflicts, and no-conflict cases are counted across that breadth rather than reporting only the anchor counterfactual.

### 3.4 Typed quantities

Both cases require scoped quantities. The provisional form is `{estimate or interval, unit, uncertainty?, uncertainty-basis?, coverage/probability-basis?}` plus assertion scope and measurement/calculation method. A file hash, criterion threshold, and measured value are different typed records. Full unit conversion is deferred to a capability and is not assumed by the core.

`TemporalExtent` preserves the source literal, precision, calendar/time basis, and start/end. Timestamp-precision values must identify an offset or time zone so repeated wall-clock times remain distinct; date-only and unknown times remain representable without invented precision. The Year 1 repeated hour `2013-11-03 01:00:00-04:00` versus `2013-11-03 01:00:00-05:00` is the concrete fixture.

---

## 4. Multidimensional epistemic state

The design preserves several dimensions; it does not pretend every assertion carries exactly five mutually exclusive statuses.

### 4.1 Lifecycle/standing from immutable events

```
LifecycleEvent := { id, assertion, action:
                    proposed | recorded | accepted | rejected | superseded | withdrawn,
                    by, authority-basis?, reason?,
                    effective-time: TemporalExtent,
                    record-time: offset-aware instant }
```

Current standing is a bitemporal projection over events, not a mutable field in the assertion: `standing(valid-at = t, known-at = r)` considers an event's effective time and only events recorded by `r`. A late-arriving revocation can therefore apply to an earlier effective date without rewriting what the environment knew before it arrived. `recorded` means the system has custody of a claim; it does not mean the claim is true. Acceptance of a normative assertion requires scoped authority. A factual assertion may be recorded without being accepted as truth.

### 4.2 Evidence, method, and uncertainty

```
Evidence := { id, bears-on: RecordId, relation: supports | challenges,
              method-class, method-detail, capability+version?, inputs,
              uncertainty?, applicability-scope, party, record-time,
              references(Artifact+) }
```

Candidate method classes: `measurement · benchmark · simulation · calculation · formal-proof · inspection · expert-judgment · documented-statement`. No universal confidence scalar ranks unlike evidence classes.

### 4.3 Evaluation verdict

```
Evaluation := { id, targets: RecordId+, criteria: RecordId+ (versioned),
                verdict: satisfied | violated | infeasible | undetermined,
                quantitative-assessment?: rule+version, derived decision interval,
                                          uncertainty/missing-data effect,
                explanation, evaluator, inputs, replayability, record-time,
                supersedes?, drift-from? }
```

`undetermined` is mandatory when scope, version, inputs, or method are not comparable. Re-evaluation writes a new record and links verdict drift; it does not edit the earlier verdict.

For a quantitative criterion, the criterion must also carry a versioned `QuantitativeDecisionRule`: comparator/acceptable region, unit handling, tolerance, uncertainty method and basis, missing-data policy, and boundary policy. Unless that rule justifies another method, a conservative interval wholly inside the acceptable region yields `satisfied`, wholly outside yields `violated`, and overlap yields `undetermined`. If uncertainty or missing-data effects needed by the rule cannot be established, the verdict is `undetermined` rather than falsely precise. Stage 3 defines this contract; Stage 4 supplies values and tests it.

### 4.4 Dispute

```
Dispute := { id, challenges: RecordId (assertion | evidence | authority-basis),
             by: Party, grounds, proposed-alternative?: RecordId,
             resolution: resolved(by: Decision) |
                         not-established-in-bounded-corpus,
             record-time }
```

The last value reports this project's custody limit; it does not claim that an external forum formally labels the matter open. A dispute preserves the challenged record and affects disclosure/evaluation; it does not silently delete or downgrade it.

### 4.5 Reconciliation/discrepancy

Discrepancy state applies only where an evaluation establishes a comparable mismatch (§7). It is not a status that every assertion must carry.

**E3 pass condition made precise:** the model must store `A-CP-014` as benchmark-supported and disputed simultaneously, with its exact scope and without borrowing proposal acceptance or a later criterion verdict. Across the fixture set it must also preserve intended, assumed, simulated, measured, and disputed records without flattening them into one enumeration.

---

## 5. Identity, controlled change, impact, and release

### 5.1 A change is not an automatic cascade

An interaction or expression may propose a change. It does not directly rewrite connected subjects, issued records, production instructions, suppliers, or the physical world.

```
source event
  → interpreted ChangeProposal
  → versioned ImpactAssessment
  → affected records marked with explicit ValidityEvents
  → proposed downstream ChangeSet / recomputation Plan
  → independent evaluations
  → ReleaseGateAssessment
  → qualified authorization/ReleaseDecision
  → new ConfigurationBaseline + ReleaseDecision
  → execution/production/observation through separately authorized paths
```

The pre-release baseline remains intact. An accepted requirement revision and a released configuration are different decisions.

### 5.2 Provisional change records

```
ChangeProposal := { id, initiator, source-event, target-baseline,
                    proposed-revisions: RecordId+, reason,
                    requested-effectivity?, claimed-authority-basis?,
                    record-time }

DependencyEdge := { id, from: SubjectId|RecordId, to: SubjectId|RecordId,
                    relation-kind, scope/effectivity, source, record-time }

ImpactAssessment := { id, of: ChangeProposal, baseline+graph-version,
                      traversal-policy+version,
                      coverage-domain: loaded partitions + included edge kinds,
                      directly-affected: RecordId+,
                      transitively-affected-candidates: RecordId+,
                      invalidated-evaluations: RecordId+,
                      required-recomputations/reviews,
                      consequence-dimensions,
                      graph-completeness: complete | bounded | unknown,
                      boundary/reason?, counts, duration,
                      uncertainty, assessor, record-time }

ValidityEvent := { id, target: RecordId,
                   action: marked-stale | revalidated,
                   because-of: ChangeProposal|ImpactAssessment|Evaluation,
                   by, record-time }

ChangeSet := { id, of: ChangeProposal, explicit proposed revisions,
               retained unchanged records, generated-by, record-time }

ConfigurationBaseline := { id, exact subject/revision membership,
                           effectivity, predecessor?, release-standing,
                           record-time }

ReleaseGateAssessment := { id, change-set, candidate-baseline,
                           state: eligible | blocked | undetermined,
                           required-evaluations/approvals,
                           satisfied/missing items, assessor, record-time }

ReleaseDecision := { id, baseline, decision: approve | reject | hold,
                     criteria/evaluations, by: Party,
                     qualified-authority-basis, scope/effectivity,
                     reason, record-time }
```

`relation-kind` must be explicit and domain-defined where necessary: interface/fit, requirement, derivation, load path, process, document/view, procurement, supplier approval, responsibility, or another justified relation. The core requires a typed, scoped, sourced edge; it does not pretend one universal dependency vocabulary is enough.

### 5.3 Impact and safety rules

1. **Potentially affected is not changed.** An impact traversal proposes a review set; it does not rewrite every reachable record.
2. **Stale is not false.** A changed dependency can make a prior calculation/evaluation inapplicable until re-run while preserving exactly what it previously concluded and from which inputs.
3. **No hidden fan-out.** Every affected candidate must carry at least one explainable dependency path from the initiating change.
4. **No false completeness.** `complete` means complete only over the declared recorded graph version, loaded partitions, included edge kinds, and traversal policy. It never means complete over the physical or social world. A bounded partition, timeout, unknown edge coverage, or uncertain identity reports `bounded` or `unknown`, with counts and boundary; a partial result is never presented as the whole blast radius.
5. **No silent release.** High-consequence or externally effective changes remain proposals until a release-gate assessment shows the required independent evaluations/approvals and a qualified party's scoped authorization exists (Charter Q13). A UI shortcut cannot bypass this gate. Proposal recording itself is not blocked merely because the proposer lacks release authority.
6. **No universal risk scalar.** Consequences remain separated at minimum into safety, operational continuity, financial/contractual, legal/regulatory, reversibility, affected population/configurations, and uncertainty. Domain rules determine which evaluations and qualifications are required.
7. **Issued history remains.** Manufacturing records, drawings, supplier approvals, software releases, or other issued artifacts are versioned against their original baseline/effectivity; a new release never overwrites what was actually issued.
8. **Identity remains honest.** Ordinary revision preserves `SubjectId`; split, merge, substitution, and mistaken-identity correction require explicit identity events.
9. **Reality can reveal missing edges.** New observations or discrepancies may expose an effect absent from the recorded graph. The effect is investigated, a sourced dependency is added if justified, the previous impact assessment remains historical, and traversal/evaluation reruns. Observation and reconciliation are therefore coverage feedback, not proof that the earlier graph was world-complete.

### 5.4 Worked semantic stress probe — a 2 mm bolt-diameter change

This is an owner-supplied, declared synthetic probe. It tests the semantics; it is not a sourced engineering calculation and does not assert that every such change causes every listed consequence.

```
Baseline B0 contains bolt revision Bolt-R1.
An engineer's interaction proposes Bolt-R2 with diameter +2 mm.

Impact paths may reach:
  interface/fit       → washer bore and nut/thread compatibility
  clearance           → bracket-hole requirement
  load path           → stress and fatigue evaluations
  derivation          → manufacturing drawing and inspection plan
  procurement         → approved part/supplier record
  configuration       → assemblies and serial/effectivity ranges
  execution           → production instructions already issued
```

The correct result is **not** “change all of them.” It is:

- preserve `Bolt-R1` and baseline B0;
- create `Bolt-R2` only as a proposal;
- enumerate direct and transitive affected candidates with paths and completeness;
- mark dependent calculations/verdicts stale where their input revision changed;
- propose explicit washer/nut/bracket/drawing/supplier revisions only where rules or qualified review require them;
- block release when required fit, strength, manufacturing, supplier, safety, or authority evaluations are missing;
- release a new baseline only after qualified approval; and
- keep the old baseline valid for its historical/effective configurations unless an authorized containment or recall decision says otherwise.

A simple view may summarize this as “high-impact change: release blocked; multiple dependency classes require review.” An expert view may expose every path, rule, capability, and proposed revision. Both are projections of the **same accountable record**. Simplicity cannot hide a safety gate; expert access cannot bypass authority.

### 5.5 Approved E5 fixtures remain binding

**NZERTF:** `R1` is the Year 1 supplemental-humidity-control requirement and `R2` the Year 2 revision. R1 remains queryable; the transition records authority/effectivity. Impact separates control-state expectations, dehumidifier and space-conditioning energy, indoor humidity and temperature/thermal state, stale evaluations, and proposed/recomputed results. NIST's [published Year 1/Year 2 analysis](https://www.nist.gov/publications/small-changes-yield-large-results-nists-net-zero-energy-residential-test-facility) documents that rejecting whole-house-dehumidifier sensible heat indoors couples the change to cooling and heating loads; this is a case-specific dependency, not a universal core edge.

The retained hourly files show 8,761 missing `HVAC_DehumidifierPower` samples in Year 1 and, in Year 2, 8,671 populated values plus 89 missing samples. This pattern is **consistent with** the documented equipment/control change but does not show that the Year 1 unit measured zero or was inactive. The operating-strategy record establishes the rule revision; sample-state-aware observations may corroborate operation only within their evidence limits.

**CPython:** `C1` is PEP 779's proposed 15% hard performance target; `C2` is the Council-authored 10% normal target with advance discussion up to 15%. Only records whose dependency/scope actually uses C1 enter the affected-candidate set. Re-evaluation produces new verdict records; acceptance of the criterion and release of a Python build remain different decisions.

The bolt probe strengthens E5's semantic failure conditions but does not replace these real fixtures or add an eighth experiment.

### 5.6 Q8 scale handoff — observable now, benchmarked later

The approximately 20 real briefs required by S1 test **representation breadth across two domain families**. They do not test dependency-graph size, fan-out, propagation latency, or incremental recomputation. A successful 20-brief result cannot be used as evidence that million-record change propagation works; both obligations remain.

Stage 3 does not prove that traversal or incremental re-evaluation is tractable at millions of records. It does require every run to expose graph/baseline version, visited and returned counts, completeness, boundary, duration, invalidations, and recomputations so scale failure cannot be hidden.

Stage 4 E5 tests correctness on a bounded multi-hop graph. Stage 5's benchmark-question list must include at least one **million-order (10^6+) subject/record configuration** and one high-fan-out multi-hop change resembling the bolt probe. The later protocol must measure missed impacts, false-positive review load, traversal latency, incremental invalidation/re-evaluation cost, and recovery/replay. These are research benchmark requirements, not product acceptance numbers and not claims that the design will pass.

---

## 6. Parties, authority, roles, and responsibility

```
Party := { id, name, type: person | organisation | system }
RoleAssignment := { id, party, role, scope, source, valid-time, record-time }
AuthorityGrant := { id, party, authority-kind, scope, source,
                    valid-time, granted-by?, delegates-from?, record-time }
ResponsibilityAssignment := { id, party, required-action/outcome, scope,
                              assigned-by, authority-basis, valid-time, record-time }
```

Minimum authority relations exercised by E1–E7 are `assert-normative`, `report-factual`, `approve`, `authorize-execution`, and `evaluate/certify`.

Rules:

1. Every normative assertion and action authorization cites a scoped authority basis. Provenance proves origin, not permission.
2. Factual custody does not make a claim true.
3. Conflicting normative assertions coexist until an authorized decision records the chosen course. A decision does **not** make a conflicting historical measurement false.
4. Factual disputes are resolved, if at all, by evidence/evaluation and a recorded dispute-resolution decision; the underlying reports remain.
5. NIST and BSC are the exercised non-identical-authority parties in the house case. LEED/GBCI remains a pending external context because no project-specific certification record is retained; it is not used as an exercised Stage 3 fixture.

---

## 7. Reconciliation

### 7.1 Rule

An evaluation may create:

```
Discrepancy := { id, sides: RecordId+, nature,
                 scope-comparison, magnitude?: typed-quantity,
                 evaluation: RecordId, standing, record-time }

ApplicabilityDeclaration := { id, model-derived-claim: RecordId,
                              real-world-target: SubjectId,
                              scope-mapping, assumptions: AssertionId+,
                              calibration/validation evidence?, limitations,
                              party, authority/role-basis, valid-time, record-time }
```

1. The evaluation first establishes that assertion scopes are directly comparable or are connected by a versioned `ApplicabilityDeclaration`. If neither holds, the verdict is `undetermined` and the scope gap is recorded. The declaration and its assumptions are assertions: they carry evidence and may be disputed.
2. Neither side is overwritten.
3. Resolution is a separately authorized decision/action or a correction supported by new evidence. New observations and a new evaluation may close the discrepancy; evidence alone does not mutate it.
4. A discrepancy may be challenged and re-evaluated.
5. A model/measurement mismatch does not automatically identify the faulty side. It may challenge the model, its inputs, the applicability assumptions, the measurement, or real operation; diagnosis is a separate evaluation.

### 7.2 Corrected fixtures

- **House intended vs measured:** the Year 1 net-zero requirement can be compared with a derived annual-balance observation only after a versioned `CalculationSpecification` fixes the household-load boundary, included channels, cumulative-counter/reset treatment, units, missing-data policy, and effect of the 2–6 August gap. The current draft does not pretend that simply naming the CSV files supplies that calculation.
- **House simulated vs measured:** comparison requires an applicability declaration mapping the model configuration, weather, occupancy, equipment/control assumptions, and output boundary to the real facility and measurement period. NIST's [simulation-versus-measurement study](https://www.nist.gov/publications/simulated-versus-measured-energy-performance-nist-net-zero-energy-residential-test) is evidence that such a bridge is explicit and revisable; it is not imported here as a Stage 3 result.
- **House record integrity:** NIST's published hash row does not verify the currently served Year 2 bytes. This is an unresolved **integrity/version discrepancy**, not proof that NIST made two impossible claims about one immutable version; an unrecorded upstream replacement/version is a live explanation. Both records and times remain intact.
- **CPython intended vs observed:** the Council's 2025 criterion may be evaluated against a scope-compatible Python 3.14 observation (the retained guide reports roughly 1% on macOS aarch64 to 8% on x86-64 Linux for pyperformance). The 2023 5–6% and 11–15% reports are not automatically compared to the 2025 criterion because their versions, machines, and methods differ.

---

## 8. Interaction lifting (E6)

### 8.1 Provenance chain

```
Expression or InteractionEvent
  → Interpretation proposal
  → typed assertion / information request / plan-or-authorization proposal
  → authority and confirmation decision
  → recorded | accepted | rejected, with correction history
```

```
InteractionEvent := { id, actor, workspace-id+version, target: SubjectId+,
                      before-state-reference, after-state/delta-reference,
                      timestamp, correlation-id }

Interpretation := { id, of: SourceEvent, proposed-output-kind,
                    proposed-content, alternatives-considered,
                    ambiguity with competing readings,
                    interpreter+version, record-time }
```

Language and manipulation use the same interpretation boundary; neither channel determines kind or authority.

### 8.2 Confirmation policy

| Case | Policy |
|---|---|
| low-risk factual capture, unambiguous | record under an explicit policy; do not call it accepted truth |
| low-risk proposal/preference, unambiguous | keep proposed; confirmation may be deferred |
| materially ambiguous | expose competing readings and request confirmation at the next safe point |
| normative or externally consequential | explicit confirmation before acceptance/execution |

Authority is a separate gate: low risk never grants authority. Rejection/correction keeps the raw event, interpretation, proposed output, correction, and any affected downstream records.

A direct manipulation with potentially broad or safety-relevant consequences produces a `ChangeProposal`, not an accepted requirement or released state. The same event may be easy to perform in either a simple or expert view; consequence discovery, qualified evaluation, and release authority remain mandatory record-level gates.

### 8.3 Declared synthetic apparatus

Neither anchor corpus contains a historical direct-manipulation event. E6 therefore requires a provisional Stage 4 workspace apparatus and a declared synthetic manipulation over retained real content. The default stimuli are:

- change the Phase II performance threshold from 15 to 10 in a criteria view backed by the retained PEP 779 and Council post; or
- change a humidity-control threshold/mode in a view backed by the retained NIST operating-strategy snapshot and metadata.

The stimulus must admit at least two plausible semantic readings, include one deliberately wrong default that the user corrects, preserve the complete correction chain, and never be counted as historical evidence or a real brief.

---

## 9. Capability invocation and evaluation (E7)

```
CapabilityDescription → Plan → Authorization → ExecutionAttempt
                      → output assertions + Evidence → independent Evaluation
```

```
CapabilityDescription := { id, version, provider, input/output contract,
                           preconditions, declared/side effects,
                           authority-required, expected-evidence-class,
                           cancellation/compensation, applicability-scope }

CalculationSpecification := { id, version,
                              governing requirement/criterion+version,
                              requirement-scope source,
                              selected inputs/fields with inclusion/exclusion rationale,
                              aggregation/dependency topology,
                              overlap/double-counting check: method+result,
                              formula/algorithm, units,
                              missing/invalid/zero handling,
                              uncertainty propagation and output basis,
                              expected output estimate/interval,
                              expected output assertion kind/scope }

Plan := { id, pursues: AssertionId, steps, expected evidence, party, record-time }
Authorization := { id, of: Plan, by: Party, authority-basis, scope, record-time }
ExecutionAttempt := { id, plan-step, capability+version, exact inputs,
                      started/ended, completed | failed | cancelled,
                      raw-output reference, record-time }
```

A completed execution proves only that execution completed. Outputs become recorded claims with their evidence; a different evaluator identity issues a verdict against versioned criteria. Criteria changes, capability changes, new observations, or new disputes produce new drift-linked evaluations.

Input selection is part of the claim, not hidden calculator configuration. Each included or excluded field must trace to the governing requirement's scope, and the specification must make aggregation structure visible enough to test overlaps, subtotals, and duplicate coverage. If scope coverage or the required non-overlap check cannot be established, the evaluator returns `undetermined`; it does not publish a confident quantitative verdict. The specification defines how input uncertainty and missing/invalid samples propagate to the output estimate or interval. Stage 4 chooses and tests the actual channels and method.

**Default E7 fixture:** a Year 1 NZERTF energy-balance calculation. Before the run, Stage 4 must freeze the `CalculationSpecification` described in §7.2, including the requirement-to-input trace, aggregation topology, overlap check, missing/invalid-sample policy, and uncertainty method. Inputs are the retained Year 1 electrical, PV, metadata, and known-gap artifacts with hashes. The calculator produces a scoped estimate or interval with its uncertainty/quality basis; an independent evaluator applies the versioned quantitative decision rule to compare it with `A-NZ-001`. A CPython criteria checker remains an alternate design probe, not a second required E7 run.

---

## 10. Completion-condition audit rerun

“Specifiable” means the design now contains the semantic distinctions and record contracts needed to write a pre-run specification. It does not mean the source sample/apparatus exists or that the experiment ran.

| E | Named basis | What can now be specified | Mandatory work before Stage 4 run | Audit result |
|---|---|---|---|---|
| **1** | both anchor cases | shared envelope, candidate kinds, provenance, authority, domain-private boundary | enumerate/source ~20 real briefs across both families; prewrite conditions | **SPECIFIABLE; material prerequisite open** |
| **2** | BSC porch trade-off; CPython benefit/cost; same ~20-real-brief breadth set required by S1 | hard vs soft constraints, named constraint set, infeasible/undetermined verdict, explanation test, breadth reporting | source/enumerate the ~20 briefs; define breadth counting; write the declared synthetic counterfactual and exact fixed context; do not attribute it to source parties or count it as a brief | **SPECIFIABLE after v0.2 correction; material prerequisite open** |
| **3** | CPython A-CP-014/A-CP-020/D-CP-001; NZERTF intended/assumed/simulated/measured records | benchmark support and dispute coexist without borrowed acceptance/verdict; all roadmap categories remain separate | pin exact records and pass/fail conditions; keep NZERTF declared as a non-supplier of dispute | **SPECIFIABLE** |
| **4** | NZ annual balance; NIST integrity mismatch; house simulation/measurement bridge; scope-compatible CPython criterion/observation | comparable-scope/applicability gate, uncertainty-aware quantitative decision rule, discrepancy, preservation, authorized resolution | freeze balance calculation, applicability assumptions, comparison scopes, uncertainty and missing-data policy | **SPECIFIABLE after v0.4 rules correction; calculation prerequisite open** |
| **5** | R1→R2 humidity rule; C1→C2 performance criterion; declared bolt-change semantic probe | identity, formal change proposal, typed dependency paths, graph-relative completeness, sample-state distinctions, affected/stale/proposed/released separation, configuration/effectivity, verdict drift, qualified release | prewrite expected impact partitions including the documented sensible-heat coupling; define graph coverage boundary; keep bolt probe synthetic; benchmark scale only at the Q8 handoff | **SPECIFIABLE after v0.4 rules correction** |
| **6** | declared synthetic threshold/control manipulation over retained content | event→interpretation→typed output→confirmation/correction | build minimal provisional workspace apparatus; freeze ambiguous stimulus | **SPECIFIABLE; apparatus prerequisite open** |
| **7** | default Year 1 energy-balance capability | requirement-scoped input selection, aggregation/overlap check, uncertainty-bearing output, description→plan→authorization→execution→recorded output→independent evaluation | freeze calculation specification, quantitative decision rule, and evaluator separation | **SPECIFIABLE after v0.4 rules correction; calculation prerequisite open** |

The pre-writable verdict boundaries are now concrete:

1. **E1 fails** if an anchor or sourced breadth brief cannot be represented without changing the shared envelope or promoting a family-private term into the core; it passes only with coverage results for both families and all ~20 real briefs.
2. **E2 fails** if a soft trade-off is called infeasible, a synthetic constraint is attributed to a source party, the hard set/assumptions are hidden, or the explanation does not identify a sufficient conflict in human terms. Minimality and human usefulness receive separate verdicts.
3. **E3 fails** if intended, assumed, simulated, measured, and disputed collapse into one enum, or if A-CP-014 cannot remain benchmark-supported and disputed at once without borrowing another record's acceptance or verdict.
4. **E4 fails** if incompatible scopes are compared as though equal, a model claim is mapped to reality without an explicit applicability declaration, a quantitative verdict ignores its uncertainty/missing-data rule, either side is overwritten, or resolution lacks authority/provenance; it passes only when scope, assumptions, decision band, and any `undetermined` result remain visible.
5. **E5 fails** if subject identity breaks, an earlier revision disappears, an affected candidate is silently treated as an approved change, stale/proposed/released states collapse, graph completeness is presented as world completeness, a missing sample is treated as measured zero or proven inactivity, dependency paths or coverage boundaries are hidden, or an externally effective change is released without the required evaluations and qualified authority.
6. **E6 fails** if the stimulus has only one plausible reading, a wrong default cannot be corrected end to end, correction history is lost, the synthetic event is presented as historical evidence, or a high-impact manipulation bypasses impact assessment and release authority.
7. **E7 fails** if execution completion is treated as proof; input selection does not trace to the governing requirement's scope; aggregation overlap/double-counting is untested; required missing-data or uncertainty effects do not reach the output; exact inputs/specification/version are missing; producer and evaluator are not separated; or re-evaluation overwrites an earlier verdict.

**Rerun finding:** after the v0.4 rules correction, all seven experiments are specifiable against this design, with the stated Stage 4 prerequisites. E4 now has uncertainty and applicability gates; E5 distinguishes graph coverage from the world and preserves sample-state uncertainty; E7 makes input scope, overlap, and uncertainty part of the calculation claim. These are testable contracts, not results. Q8 scale remains honestly unproven. No Stage 4 experiment has been run. Nandha approved this provisional deliverable on 6 August 2026, so the roadmap standing rule closes Stage 3.

---

## 11. Provisional core-admission audit

| Concept | Basis | Current verdict |
|---|---|---|
| Subject/record identity, revision, bitemporal standing, offset-aware time, provenance | both anchors + Stage 1 | **provisional core** |
| Assertion envelope and eight primary candidates | both anchors; breadth not yet run | **provisional core; E1 may split/add/remove** |
| Explicit polarity and discrepancy | H3 + E4 + both anchors | **provisional core** |
| Evidence, evaluation, uncertainty-aware quantitative decision, dispute | H4/P5 + E3/E4; dispute exercised only by CPython | **provisional core by governing requirement** |
| Measured-zero, missing/invalid sample, and inactive/not-applicable distinctions | both retained measurement sets + E5 | **provisional core observation semantics; channel meanings remain private** |
| Constraint set and infeasibility evaluation | E2 + Stage 1 | **provisional core for test; syntax not chosen** |
| Party, role, authority, responsibility/obligation | both anchors + Stage 1 §7 | **provisional core** |
| Controlled change proposal, typed dependency, graph-relative impact completeness, stale/revalidation, configuration/effectivity, qualified release | both anchor revisions + Stage 1 PLM/Q6/Q8 + Charter Q13 | **provisional core; domain consequence rules remain private** |
| Entry-event/interpretation boundary | H3/H7 + E6; historical manipulation absent | **provisional core by governing requirement** |
| Applicability declaration for model-to-reality claims | E4/E7 + house simulation/measurement fixture | **provisional core candidate; assumptions remain explicit and disputable** |
| Capability chain and scope/overlap/uncertainty-complete calculation specification | H6 + E7 + both anchors | **provisional core** |
| Multiple experience projections over one accountable record | P6/P7 + E6; beginner/expert forms untested | **semantic invariant only; UI design deferred** |
| Room, duct, air volume | house only | **private building vocabulary** |
| Thread, GIL, ABI | CPython only | **private software vocabulary** |
| Geometry/space as a core concept | not required by CPython | **not admitted** |
| Universal plan ranking | Q7 deferred | **not admitted** |

---

## 12. Bets Stage 4 may break, and deferrals

1. One envelope fits both anchors and the later ~20 briefs.
2. Eight primary assertion candidates are sufficient; direct instruction/question mapping does not require new assertion kinds.
3. Six lifecycle event actions plus effective-time and record-time are enough to project standing without ambiguity, including late-arriving events.
4. Dispute is a linked record, not a mutually exclusive lifecycle value.
5. Discrepancy as a derived assertion is useful across normative/factual and integrity/version mismatches.
6. Typed dependency links plus explicit traversal boundaries are sufficient to produce an explainable graph-relative impact assessment at experiment scale, while observations can expose missing edges.
7. Affected, stale, proposed, accepted, and released can remain distinct through one multi-hop change.
8. The risk/ambiguity/authority confirmation policy is usable and technically prevents an unauthorized high-impact release.
9. Producer/evaluator separation works for one narrow capability, and requirement-scoped, overlap-checked inputs plus uncertainty-bearing output prevent a confident but ill-defined quantitative verdict.
10. The Stage 4 E2 synthetic counterfactual exposes real explanation failure without being confused with historical source material.
11. The minimal typed-quantity, temporal, observation-sample, and scope model survives both families.
12. An explicit, disputable applicability declaration is enough to make a model-derived claim evaluable against a real-world observation without pretending their scopes are inherently identical.
13. The same underlying record can support a simple summary and expert inspection without either view changing truth, provenance, or authority.

**Locked-charter tension:** Charter H4's single-list wording remains unchanged. Stage 1 and E3 support a multidimensional reading, which this provisional design implements. Any charter amendment requires an explicit owner-governance decision; Stage 3 does not amend it and Stage 5 cannot do so automatically.

**Deferred:** full storage/graph technology; transport/concurrency/presence; production workspace/UI architecture (only minimal E6 apparatus is needed in Stage 4); Q8 performance proof (with the million-order/high-fan-out benchmark requirement handed to Stage 5); domain-specific safety qualifications/liability rules; Q7 domain-specific ranking; exchange/import-export until Stage 7; final component names; product-domain choice until Stage 6; and acquisition of the approximately 20 real briefs before E1/E2 run.

---

## 13. Candidate v0.5 addendum - aircraft stress corrections

**Added:** 8 August 2026  
**Status:** TESTED CANDIDATE FOR OWNER REVIEW; does not rewrite the approved v0.4 history  
**Scope:** general semantic additions exposed by the supplemental aircraft sample. Engine-specific vocabulary remains private.

### 13.1 What the sample did and did not falsify

The earlier probe overclaimed five design failures. Independent review found two genuine gaps, two under-specified areas and two faulty test interpretations:

- explicit previous-action credit was genuinely absent;
- formula dimensions, reference assumptions and bounded assurance were not sufficiently specified;
- applicability/effectivity existed as a name but not as a computable predicate covering party, configuration, calendar, usage and events;
- normative effect was implicit rather than structured;
- a prohibition does not require a new assertion kind; and
- a non-coercive recommendation fits the existing `proposal` plus scoped authority model and does not require a special authority kind.

The following records clarify the design without changing the eight primary assertion candidates.

### 13.2 Computable applicability and effectivity

```
ApplicabilityRule := { id, version, governs: RecordId,
                       subject/population predicate,
                       configuration predicate?, party/jurisdiction predicate?,
                       temporal triggers?, usage triggers?, event triggers?,
                       boolean expression and evaluation order,
                       unknown-input branch,
                       exceptions, source, issuer,
                       valid-time, record-time }

ApplicabilityEvaluation := { id, rule+version, candidate subject/configuration/party,
                             exact state and observation times,
                             result: applies | does-not-apply | undetermined,
                             satisfied/unsatisfied/unknown predicates,
                             evaluator, evidence, record-time }
```

Rules:

1. Applicability is evaluated against an exact subject/configuration/party state, not inferred from a document title or one date.
2. Calendar time, accumulated use and events retain different dimensions. "Whichever occurs later" means that the due event waits until each named threshold event has occurred; it is not arithmetic comparison of a date with a count.
3. Unknown input invokes the source-defined alternate branch if one exists; otherwise the result is `undetermined`.
4. Different parties or serialized configurations may receive different results from the same rule without duplicating or editing the rule.

### 13.3 Structured normative effect

```
NormativeClause := { id, assertion: AssertionId,
                     effect: require | forbid | permit | waive,
                     actor/role, action, object/target,
                     condition, exceptions?,
                     authority-basis, applicability-rule,
                     lifecycle-events, source, record-time }
```

The clause makes requirement and prohibition computable while retaining a common `requirement`, `proposal` or `decision` assertion. `issued`, `effective`, `binding`, `accepted` and `satisfied` are not synonyms:

- lifecycle says what happened to the record;
- normative effect says what action is required, forbidden, permitted or waived;
- authority says who may create that effect for which scope;
- applicability says to whom or what it applies and when; and
- evaluation says whether named criteria are met.

`LifecycleEvent.action` may additionally use `issued`, `suspended`, `revoked` or `expired` where the source establishes that event. Adding `issued` does not make a record binding. A withdrawn proposal and a non-coercive issued recommendation therefore remain distinguishable without a recommendation-specific core authority.

### 13.4 Credit for previous action

```
ComplianceCredit := { id,
                      prior action/evidence: RecordId+,
                      target criterion: RecordId+,
                      authorizing clause: RecordId,
                      equivalence/applicability conditions,
                      subject/configuration/effectivity scope,
                      evaluator and authority-basis,
                      result: admitted | rejected | undetermined,
                      explanation, record-time }
```

A credit admits named earlier evidence against a named successor criterion only when the authorizing clause and conditions apply. It does not equate rule versions, mutate the earlier action or copy an earlier verdict. The successor receives a new evaluation with the admitted evidence and its limitations.

### 13.5 Dimensioned quantities and formulas

The typed-quantity form in section 3.4 is extended to:

```
TypedQuantity := { estimate or interval, unit, physical dimension,
                   standard/expanded uncertainty?, coverage factor?,
                   uncertainty-basis, reference conditions?,
                   method and source, valid-time, record-time }

FormulaSpecification := { id, version, governing criterion?,
                          symbols: name + meaning + dimension + accepted units,
                          equation/algorithm,
                          sign/reference conventions,
                          assumptions and applicability,
                          input pedigree requirements,
                          uncertainty propagation,
                          output dimension/unit,
                          validation/negative controls,
                          capability+version, source, record-time }
```

Before execution, inputs must pass dimensional validation and applicability checks. Unit conversion does not cure a dimension mismatch. A calculation that omits a nonzero required term, substitutes mass for mass flow, lacks reference conditions, or cannot propagate required uncertainty returns failed or undetermined; it cannot produce an accepted evaluation merely because a number was emitted.

### 13.6 Bounded assurance claim

```
AssuranceClaim := { id, subject/configuration, named failure condition or property,
                    operating/environmental conditions,
                    assumptions, method and criteria+versions,
                    evidence and test-article/data pedigree,
                    result and uncertainty,
                    limitations and uncovered conditions,
                    evaluator and authority-basis,
                    valid-time, record-time }
```

No unqualified `safe` or `verified` scalar is admitted. A result is bounded to the named claim, configuration, conditions, assumptions, method and evidence. Verification asks whether specified criteria were met; validation asks whether the realized system serves the intended use in its operational context. Neither one automatically supplies the other.

### 13.7 Configuration and consequence boundary

`Subject`, `ConfigurationBaseline`, `ApplicabilityRule` and typed `DependencyEdge` jointly represent type definitions, serialized articles, installations and affected populations without adding industry-specific core fields. An impact traversal remains complete only over its declared graph version and boundary. Observed physical effects may expose missing edges and cause a new assessment; the earlier record is preserved.

A synthetic graph containing one million records may test traversal exactness, termination and observability. It does not establish production performance, physical completeness, correctness under concurrency or a one-million-part aircraft. Those claims remain Q8/Stage 5 work.

### 13.8 Stage 4 acceptance impact

The aircraft sample is mapped into E1-E7 as a supplemental suite. It does not change the meaning of the existing seven verdicts and does not add an experiment. The frozen aircraft specification must test:

- common-envelope representation and the vocabulary firewall;
- hard-constraint infeasibility with a synthetic control;
- independent lifecycle, force, authority and evidence dimensions;
- calendar/usage/event applicability without mixed-dimension arithmetic;
- revision, explicit credit, bounded causal traversal and a synthetic million-record exactness run;
- proposal and authority gates for a scripted manipulation; and
- dimensioned calculation, uncertainty and negative controls with producer/evaluator separation.

If those scenarios pass, the candidate records survive only this sample. Stage 3 v0.4 remains the approved historical baseline until the owner explicitly accepts or rejects this addendum. Stage 4 remains open pending owner review, and Stage 5 must not start.
