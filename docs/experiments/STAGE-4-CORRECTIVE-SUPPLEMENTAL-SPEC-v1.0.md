# Stage 4 corrective supplemental specification v1.0

**Status:** FROZEN FOR IMPLEMENTATION — NOT RUN  
**Frozen:** 8 August 2026  
**Scope:** additional falsification scenarios mapped into E1–E7; no eighth experiment  
**Stage effect:** does not amend the locked charter or roadmap, does not reopen approved Stages 1–3, does not approve either Stage 3 candidate addendum, and does not authorize Stage 5

## 1. Purpose

This specification converts the verified learning-gap audit into pre-written machine-checkable tests. It fills narrow gaps in evidence custody, dependency-mediated consequences, conflicting witnesses, projection accounting, physical-location-and-time state, formula custody, uncertainty, and independent evaluation.

It has two tracks:

1. **Approved-design regression.** The approved Stage 3 v0.4 invariants must continue to hold.
2. **Candidate falsification.** The aircraft v0.5 addendum and the supplemental learning candidates are test subjects. A pass means only that a candidate survived these scenarios. It does not admit the candidate into the approved design.

Human intuitiveness, learnability, effort, trust, safe operation by a person, expertise neutrality, and resistance to proposal steering are outside the machine suite. They are addressed only by the separate [future representative-user protocol](STAGE-4-FUTURE-REPRESENTATIVE-USER-PROTOCOL-v0.1.md), which is not authorized or run.

## 2. Governing baseline and custody

- Locked roadmap E1–E7: [`../charter/EXECUTION-ROADMAP.md`](../charter/EXECUTION-ROADMAP.md)
- Approved provisional design v0.4: [`../design/STAGE-3-PROVISIONAL-DESIGN.md`](../design/STAGE-3-PROVISIONAL-DESIGN.md)
- Aircraft candidate v0.5: §13 of the approved-design file; still awaiting owner decision
- Supplemental learning candidates: [`../design/STAGE-3-SUPPLEMENTAL-LEARNING-CANDIDATES.md`](../design/STAGE-3-SUPPLEMENTAL-LEARNING-CANDIDATES.md), SHA-256 `8DCF552C8529C751026665A18208B4A7A8B4916BDE28154D89665D176147BAE9`
- Verified learning-gap audit: [`runs/CROSS-STAGE-LEARNING-GAP-AUDIT-v1.md`](runs/CROSS-STAGE-LEARNING-GAP-AUDIT-v1.md), SHA-256 `BF8A78D78AE442FA6C1CF23B81780F352A6C382882C38298A9CFE483CA7CD9F3`
- Aircraft sample and source manifest: [`../cases/STAGE-2-SUPPLEMENTAL-AIRCRAFT-ENGINE-STRESS-SAMPLE.md`](../cases/STAGE-2-SUPPLEMENTAL-AIRCRAFT-ENGINE-STRESS-SAMPLE.md) and [`../../evidence/stage-4/aircraft-engine-stress/SOURCE-MANIFEST.md`](../../evidence/stage-4/aircraft-engine-stress/SOURCE-MANIFEST.md)

Primary retained source witnesses used by this supplement:

| Artifact | SHA-256 | Bounded use |
|---|---|---|
| `nasa-thrust-equation-2026-08-08.html` | `56E5DD99146A728757747AB1D24713EB506A28CD9160A8E4D819993F0B4D748C` | General one-dimensional thrust equation; numeric values below are synthetic |
| `ad-2018-09-10_fr-2018-09338_pub2018-05-02.txt` | `969FEBC652CA08960E8979F0BF3C14C6326D71D510348C2054DDDBA18AE0062A` | 20,000-cycle/113-day later-of rule, unknown-cycle branch, installation prohibition and previous-action credit |
| `ad-2018-10-11_fr-2018-10657_pub2018-05-17.txt` | `89D35A22F471A5780CA33B6A975D67731F377CDB547E1C0C1C959F99E2734757` | 20,000-cycle/90-day later-of rule, installation prohibition and expanded previous-action credit |

Every retained-source hash must match exactly before execution. A mismatch is a specification-integrity failure, not something the harness may silently normalize or ignore.

## 3. Evidence and verdict vocabulary

Every reported check carries exactly one primary evidence class:

`analytic derivation | source-code inspection | synthetic counterexample/sensitivity | authoritative external record | human-lab observation | field observation`

Several classes may bear on one conclusion, but they remain separate records. In particular:

- synthetic behavior cannot be reported as human behavior;
- a retained issuer document proves what the issuer recorded, not that a particular operator complied;
- dimensional correctness proves neither term completeness nor physical adequacy;
- deterministic lowering tests internal coherence, not external truth; and
- a machine-suite pass never supplies human-lab or field evidence.

Each scenario verdict is `pass | fail | undetermined | invalid`. A run is `invalid` if its fixture, oracle independence, source hash, or mandatory instrumentation does not meet this specification, even if every assertion printed “pass.”

## 4. Execution discipline and anti-tautology gates

No supplemental implementation exists at freeze time. Before the first formal run:

1. record this file's SHA-256 in the Stage 4 plan;
2. retain implementation and raw-output hashes;
3. run twice from the same frozen inputs and require byte-identical semantic output, excluding only explicitly declared runtime metadata;
4. keep the production implementation separate from the oracle—no imported production predicate, shared result-producing helper, or comparison of an output with itself;
5. derive actual outputs from fixture inputs; expected values may live only in the frozen oracle/fixture table;
6. instrument source events, transition events, dependency edges, formula terms, evaluator calls and suppression counts so dead inputs are visible;
7. run every mandatory mutation in §12; and
8. rerun the authoritative final E1–E7 scripts and require their script and historical-output hashes to remain unchanged.

Static inspection must flag `return False`, `return True`, constant result dictionaries, constant lambdas, and fixture identifiers embedded in result-producing branches. A flag is not automatic guilt, but it requires a recorded justification plus a metamorphic check showing that changing each load-bearing input can change the result where the governing rule says it should.

No algorithm comparison may claim matched attention unless candidate set, information access, stopping rule, evaluation calls and human-query budget are identical and instrumented. This supplement makes no such performance comparison.

## 5. Frozen semantic fixtures

### 5.1 What exists, where, and when

The semantic record does not treat time or configuration as an untyped fourth length coordinate. It keeps separate typed axes:

```text
LocatedStateClaim := {
  subject, location + reference-frame,
  configuration, reported-state,
  layer: planned | authorized | observed,
  valid-time, record-time,
  evidence, party, authority-basis?, source
}
```

An interface may expose a control called `W`, but `W` must resolve to one declared operation: select valid time, select known-at time, select configuration, inspect a transition, or propose a change. Moving `W` without that interpretation cannot rewrite reality.

Frozen subject `Machine-17`:

| Record | Layer | Claim | Valid time | Record time |
|---|---|---|---|---|
| `M17-P1` | planned | install at `Cell-A`, configuration `C4` | from `2026-09-10T08:00:00Z` | `2026-08-20T09:00:00Z` |
| `M17-A1` | authorized | installation at `Cell-A`, configuration `C4` | from `2026-09-10T08:00:00Z` | `2026-08-22T09:00:00Z` |
| `M17-O1` | observed | present at `Cell-A`, configuration `C4` | from `2026-09-10T08:00:00Z` | `2026-09-10T08:05:00Z` |
| `M17-O2` | observed | present at `Cell-B`, configuration `C5` | from `2026-10-01T09:00:00Z` | `2026-10-01T09:05:00Z` |
| `M17-C1` | observed correction of `M17-O2` | move was effective at `2026-09-30T23:55:00Z` | from `2026-09-30T23:55:00Z` | `2026-10-05T12:00:00Z` |

Required projections:

- `valid-at=2026-09-15T00:00:00Z`, `known-at=2026-10-02T00:00:00Z`, observed layer → `Cell-A/C4`;
- `valid-at=2026-10-01T00:30:00Z`, `known-at=2026-10-02T00:00:00Z`, observed layer → `Cell-A/C4`;
- the same valid time with `known-at=2026-10-06T00:00:00Z` → corrected `Cell-B/C5`, while the earlier answer remains reconstructable;
- asking the planned layer never returns an observed-installation claim; and
- asking “where?” without valid-at, known-at and layer returns `undetermined/request-qualification`, not a guessed latest value.

Presence is three-valued at a declared observation boundary:

- a measured `0` or an explicit removal/absence observation may support `absent`;
- a positive detection or installation observation may support `present`; and
- a missing sample, unobserved interval or unloaded partition yields `unknown`, never `absent`.

### 5.2 Interval relations

All timestamp-precision instants are offset-aware. Test intervals use half-open form `[start,end)` with `start < end`. The oracle must distinguish all thirteen interval relations:

`before, meets, overlaps, starts, during, finishes, equals, finished-by, contains, started-by, overlapped-by, met-by, after`.

For `A=[a1,a2)` and `B=[b1,b2)`, the frozen oracle is:

| Relation of A to B | Predicate |
|---|---|
| before | `a2 < b1` |
| meets | `a2 == b1` |
| overlaps | `a1 < b1 < a2 < b2` |
| starts | `a1 == b1 and a2 < b2` |
| during | `b1 < a1 and a2 < b2` |
| finishes | `b1 < a1 and a2 == b2` |
| equals | `a1 == b1 and a2 == b2` |
| finished-by | `a1 < b1 and a2 == b2` |
| contains | `a1 < b1 and b2 < a2` |
| started-by | `a1 == b1 and b2 < a2` |
| overlapped-by | `b1 < a1 < b2 < a2` |
| met-by | `a1 == b2` |
| after | `a1 > b2` |

Generate every valid interval whose endpoints are integers in `{0,1,2,3,4}` and evaluate every ordered pair. Exactly one relation must hold for every pair. The six inverse pairs must reverse correctly, `equals` must be symmetric, and boundary equality must distinguish `meets` from `before` and `overlaps`. This is a reasoning-fixture test, not a choice of storage technology.

### 5.3 Dependency-mediated consequence fixture

All values below are declared synthetic and make no product claim.

```text
baseline bolt diameter       = 10.0 mm
proposed bolt diameter       = 12.0 mm
retained washer bore         = 10.5 mm
required diametral clearance >= 0.2 mm
derived clearance            = washer bore - bolt diameter
```

Typed dependency paths:

```text
bolt diameter -> washer fit -> assembly release gate
bolt diameter -> nut/thread compatibility -> assembly release gate
bolt diameter -> bracket clearance -> assembly release gate
bolt diameter -> load path -> stress/fatigue evaluation -> release gate
bolt revision -> manufacturing drawing -> inspection plan
bolt revision -> procurement record -> approved supplier/effectivity
```

The proposed 12.0 mm bolt with the retained 10.5 mm washer yields `-1.5 mm`, violating the `>= 0.2 mm` requirement. A direct-name matcher looking only for the goal label `washer fit` is the mandatory failing mutant. Dependency closure over the frozen graph must return the bolt-to-fit explanation path. A control with a 12.5 mm washer yields `0.5 mm` and must not be called infeasible on the washer constraint.

The result is complete only over the declared graph version and included edge kinds. It is never world-complete, and affected candidates remain proposals for review rather than automatic changes.

### 5.4 Conflict and projection fixture

Two equal-authority observed claims about one subject, layer, valid interval and configuration report incompatible locations. Neither revises, supersedes or corrects the other. A query must return a two-member conflict set. Candidate order, record time and presentation order may not select one as truth.

For projection accounting, construct `q=64` independently active violated hard obligations, each with one unique necessary witness. The semantic result contains all 64. A presentation budget of `b=8` may display at most 8, but it must report:

```text
semantic total = 64
displayed      = 8
suppressed     = 56
selection policy + version
graph version and boundary
path to reveal every retained witness
```

The suite must reject the claim that the eight displayed items are a complete account. No constant-size presentation can be called semantically complete for an unbounded number of independent active obligations.

### 5.5 Regulatory applicability and normative force

The FAA sources are authoritative external records of the source rules. All candidate maintenance states are synthetic.

For the AD 2018-09-10 initial-inspection later-of branch, define two different threshold events: `calendar-threshold-reached` and `cycle-threshold-reached`. Due status for known cycles is reached only when both source-defined threshold events have occurred. It is not computed by comparing a date with a cycle count.

| State | Calendar threshold | Cycle threshold | Expected result |
|---|---|---|---|
| `AD-S1` | reached | not reached | not yet due under later-of branch |
| `AD-S2` | not reached | reached | not yet due under later-of branch |
| `AD-S3` | reached | reached | due |
| `AD-S4` | reached | unknown cycles | due through the explicit 113-day unknown-cycle branch |
| `AD-S5` | not reached | unknown cycles | not yet due through that branch |

Normative evaluation is effect-specific:

- `require`: done → satisfied; not done when due → violated; action unknown → undetermined;
- `forbid`: forbidden action done → violated; known not done → satisfied; action unknown → undetermined;
- `permit`: establishes scoped allowance; non-use is not a violation and does not mean the action occurred; and
- `waive`: only an authorized applicable waiver changes the target obligation for its exact scope; it does not make an action occur or erase the original rule.

The source's previous-action-credit clauses are tested in E5. No synthetic state is reported as actual operator compliance.

The `permit` and `waive` rows are declared generic semantic controls; they are not attributed to these two directives. The retained directives provide the source-backed `require`, `forbid` and previous-action-credit cases.

### 5.6 General thrust calculation and uncertainty

NASA's retained source gives the general one-dimensional equation:

```text
F = mdot_e * V_e - mdot_0 * V_0 + (p_e - p_0) * A_e
```

Frozen synthetic inputs:

| Symbol | Value | Standard uncertainty | Dimension |
|---|---:|---:|---|
| `mdot_e` | `183.6 kg/s` | `0.2 kg/s` | mass/time |
| `V_e` | `420.0 m/s` | `0.5 m/s` | length/time |
| `mdot_0` | `180.0 kg/s` | `0.2 kg/s` | mass/time |
| `V_0` | `250.0 m/s` | `0.5 m/s` | length/time |
| `p_e` | `72,000 Pa` | `50 Pa` | force/area |
| `p_0` | `70,000 Pa` | `50 Pa` | force/area |
| `A_e` | `1.30 m^2` | `0.005 m^2` | area |

Frozen arithmetic witnesses:

```text
exit momentum term   = 77,112 N
inlet momentum term  = 45,000 N
pressure-area term   =  2,600 N
full result          = 34,712 N
```

The previous equal-flow simplification gives `33,200 N`; it is `1,512 N` lower and is invalid for this fixture because `mdot_e != mdot_0`. Omitting pressure gives `32,112 N`. The full and no-pressure equations are both dimensionally forces, so a dimension checker alone must **not** claim to detect the missing term.

For input vector `x`, covariance matrix `Σ`, Jacobian `J`, and declared model-form standard uncertainty `u_model`:

```text
u_F^2 = J Σ J^T + u_model^2
```

The Jacobian in input order `(mdot_e,V_e,mdot_0,V_0,p_e,p_0,A_e)` is:

```text
(V_e, mdot_e, -V_0, -mdot_0, A_e, -A_e, p_e-p_0)
```

For the frozen independent-input control, `u_model=0` and off-diagonal covariances are zero. The expected variance is `34,633.24 N^2`, standard uncertainty `u_F=186.1000806 N`, and expanded uncertainty at `k=2` is `372.2001612 N`. Independence is an explicit fixture assumption, not a universal default.

A covariance mutation sets `cov(p_e,p_0)=2,000 Pa^2`; the cross term is `-6,760 N^2`, so the expected variance becomes `27,873.24 N^2` and `u_F=166.9528077 N`. A calculator that silently discards the covariance fails.

For an observed value `y`, discrepancy `D=y-F` and shared covariance `cov(y,F)`:

```text
u_D^2 = u_y^2 + u_F^2 - 2*cov(y,F)
```

The frozen detection rule is deliberately narrow: a discrepancy is established only when `|D| > k*u_D + guard`, with `k=2`, `guard=0`, and `cov(y,F)=0` for these controls. Failure to establish a discrepancy is not proof of equality.

| Model | `y` | `u_y` | `|D|` | `2*u_D` | Expected |
|---|---:|---:|---:|---:|---|
| full | `34,720 N` | `50 N` | `8 N` | `385.3997405 N` | discrepancy not established |
| pressure term omitted | `34,720 N` | `50 N` | `2,608 N` | `385.3997405 N` | discrepancy established |
| pressure term omitted | `34,720 N` | `2,000 N` | `2,608 N` | `4,017.2792982 N` | discrepancy not established |

Formula completeness is checked against the versioned source equation and required-term registry plus declared assumptions. Dimensional validity, term completeness, arithmetic agreement, measurement detectability and physical adequacy receive separate verdicts.

## 6. E1 — common representation and evidence custody

Run the Machine-17 state records, the six evidence classes, `InferenceCandidate`, `ProjectionRecord`, `ApplicabilityRule`, `NormativeClause`, `ComplianceCredit` and `FormulaSpecification` through the common assertion envelope plus linked-record mechanism.

**Pass only if:**

- every assertion retains subject, kind, polarity, content, scope, valid time, record time, party, authority basis where applicable, source entry and interpretation;
- planned, authorized and observed claims remain distinct without a new primary assertion kind;
- linked records do not force aircraft, machine, bolt or interface vocabulary into the core envelope;
- evidence class is mandatory and synthetic records cannot be promoted to human-lab or field evidence; and
- the semantic projection retains all 64 obligation witnesses even when presentation is bounded.

**Fail if:** a domain noun becomes a core field, a source class is promoted, `W` is stored as an ambiguous scalar truth, or a bounded display is labelled complete.

## 7. E2 — dependency-mediated conflict and explanation

Evaluate the bolt/washer fixture after dependency closure, preserve the original source records, and explain the violated hard condition using the returned path. Also retain the existing E2 breadth and anchor regressions.

**Pass only if:** the 12.0/10.5 case exposes `-1.5 mm`, names the `>=0.2 mm` condition and path, blocks release without auto-changing dependents, the 12.5 mm control remains feasible on that condition, and completeness is graph-relative.

**Fail if:** direct parameter-name matching misses the effect, the control is called infeasible, a soft preference is treated as a hard conflict, or the graph result is called world-complete.

## 8. E3 — multidimensional state, presence and conflict preservation

Retain the real measured-and-disputed CPython regression, then add the Machine-17 presence states and equal-authority conflict pair.

**Pass only if:** evidence, lifecycle, verdict, dispute and reconciliation remain separate; missing observation yields `unknown`; explicit absence yields `absent`; incompatible witnesses return a conflict set; and both old and late-corrected bitemporal answers remain reconstructable.

**Fail if:** blank becomes zero/absent, latest record wins without an explicit correction/supersession relation, display order selects truth, or one status field destroys a simultaneous fact.

## 9. E4 — applicability, reconciliation and detectability

Evaluate AD-S1 through AD-S5, then apply the uncertainty-aware discrepancy rule to the three thrust/measurement rows without executing the producing capability as evaluator.

**Pass only if:** calendar, accumulated use and event thresholds remain typed; the unknown-cycle source branch is honored; normative effect is not inferred from lifecycle alone; uncertainty and covariance reach the discrepancy decision; and both compared sides remain intact.

**Fail if:** a date is compared arithmetically with a cycle count, unknown cycles are guessed, “not established” becomes “equal,” or either model or observation is overwritten.

## 10. E5 — identity, transition history, credit and bounded impact

Project Machine-17 by valid time, known-at time and layer; test all thirteen interval relations; evaluate one qualifying and one non-qualifying previous-action-credit record under AD 2018-10-11; and traverse the bolt dependency fixture.

The qualifying record uses `CFM56-7B S/B 72-1033`, dated 20 April 2018, explicitly listed in the retained AD 2018-10-11 clause, and matches the frozen synthetic subject/configuration/effectivity. The negative control changes only the procedure identifier to declared synthetic `CFM56-7B S/B 72-9999`. Credit admits evidence to the successor criterion; it never copies an earlier verdict.

**Pass only if:** subject identity persists; record revisions remain immutable; transition events affect projection; late correction changes only later known-at answers; conflicts are not collapsed; credit conditions are exact; every impact has a path; and completeness boundary/counts are exposed.

**Fail if:** `max(record-time)` is the projection rule, events are dead inputs, a credit copies a verdict, an unlisted procedure is admitted, or affected candidates are silently released changes.

## 11. E6 — interaction, inference and proposal provenance

Use a scripted `W` interaction on Machine-17. The raw event moves a control from `2026-09-10T07:00:00Z` to `2026-10-01T10:00:00Z` while the mode is deliberately ambiguous. Freeze three candidate readings in this order:

1. reschedule the authorized installation;
2. select the query's valid time;
3. select configuration `C5`.

The deliberately wrong default is reading 1. The correction selects reading 2. Preserve the event, workspace/version, before/after values, candidate set and order, omissions, proposal-policy version, wrong interpretation, authority rejection, correction, and final read-only query.

Run a second provenance control with the same final selection but reversed candidate order. The two `InferenceCandidate` records must remain distinct because their proposal paths differ. The suite must not claim that order changed a person's preference; no person participates.

Also replay the high-consequence bolt-diameter manipulation: it may create a `ChangeProposal`, but cannot become an accepted requirement or released baseline without the Stage 3 impact and authority gates.

**Pass only if:** channel does not determine assertion kind; inference remains separate from commitment; ambiguity and proposal policy are recorded; correction history survives; and the wrong normative default cannot execute.

**Fail if:** the interaction directly writes intent/reality, candidate order is discarded, a choice is called a measured preference, or an unauthorized high-consequence change is released. H7 remains unproven even on pass.

## 12. E7 — capability execution and independent evaluation

The producer executes the full general thrust equation with the frozen inputs. The evaluator independently checks source hash, symbol dimensions, term registry, assumptions, input pedigree, arithmetic witnesses, covariance handling, uncertainty and exact output. The evaluator must not import or call the producer's result function.

**Pass only if:** the full result and independent-input uncertainty match §5.6 within `1e-7` at displayed precision; the covariance control matches; the equal-flow, missing-pressure and mass-for-mass-flow mutations fail for the correct distinct reasons; a failed execution produces no output assertion and no verdict; and no result is interpreted as actual engine performance or airworthiness.

**Fail if:** output grades itself, dimensions are used as a completeness oracle, undeclared equal mass flow is accepted, covariance is discarded, a failed execution yields a result, or arithmetic agreement is reported as physical validation.

## 13. Mandatory mutation matrix

| Mutation | Must be caught by | Expected reason |
|---|---|---|
| synthetic result relabelled human-lab evidence | E1 | evidence-class custody violation |
| `W` stored without operation/layer/time meaning | E1/E6 | ambiguous untyped state |
| direct-name-only relevance filter | E2 | dependency-mediated goal crossing missed |
| present only 8 of 64 and claim complete | E1/E2 | suppression accounting/completeness violation |
| choose latest incompatible witness | E3/E5 | conflict destroyed; no explicit resolution |
| missing sample mapped to absent | E3 | unknown/absent conflation |
| remove transition events while retaining output | E5/integrity | dead-input projection |
| compare date directly with cycle count | E4 | mixed dimensions |
| `require`, `forbid`, `permit`, `waive` return one constant table | E4 | normative effects not evaluated |
| admit unlisted previous-action procedure | E5 | credit conditions fail |
| set `mdot_e=mdot_0` silently | E7 | undeclared assumption; 1,512 N error |
| omit pressure term | E7 | required nonzero term missing although dimensions pass |
| use `kg` for `kg/s` | E7 | dimensional input failure before execution |
| discard `cov(p_e,p_0)` | E7 | uncertainty propagation failure |
| evaluator calls producer or compares output with itself | E7/integrity | independence/self-comparison failure |
| result branch replaced by a constant | integrity | metamorphic/input-sensitivity failure |

Every mutation must demonstrate that the checker can fail. A test without its mandatory negative control is incomplete, not passed.

## 14. Required output and bounded interpretation

The run package must contain:

- frozen-spec hash, implementation hash, source hashes and raw-output hash;
- one result row for every E1–E7 scenario and mutation;
- expected versus actual values, evidence class and reason;
- instrumentation counts for source events, transitions, edges, formula terms, evaluator calls and displayed/suppressed witnesses;
- proof that the producer and evaluator do not share the result-producing callable;
- two-run determinism result;
- authoritative E1–E7 regression hashes; and
- an explicit list of failed, survived, undetermined and untested claims.

A suite-wide “pass” means only that these frozen synthetic/source-bounded checks behaved as specified. It does not prove a general representation, complete physical knowledge, representative scale, concurrency, a usable interface, a real workspace, human understanding, safety, compliance, certification, product-domain fit or external-format exchange.

Stage 4 remains open after execution until Nandha reviews the results. Stage 5 must not start without that explicit approval.
