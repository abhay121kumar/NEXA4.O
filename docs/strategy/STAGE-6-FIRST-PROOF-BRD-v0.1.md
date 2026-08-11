# Stage 6 first-proof BRD v0.1

**Status:** APPROVED — STAGE 6 CLOSED BY NANDHA, 11 AUGUST 2026  
**Approval scope:** Herschel/SPIRE is the primary first-proof case; Autodesk is a separate control/comparison track; Stage 7 planning is authorized subject to every pre-run gate below  
**Companion:** `STAGE-6-FIRST-PROOF-SELECTION-MEMO-v0.1.md`  
**Product boundary:** smallest falsifiable proof of NEXA's accountable engineering-change loop

## 1. Outcome

A person should be able to express a serious engineering change in ordinary language and receive a short, correct, evidence-linked account of:

- what the system understood and what remains ambiguous;
- what configuration exists, where it applies, and when each state was valid or known;
- what recorded items and evaluations are affected;
- what evidence supports or contradicts the proposal;
- who has authority for each decision;
- whether the result is only a proposal, ready for a decision, blocked, or released; and
- why the answer was produced.

The proof succeeds only if the person can do this without learning CATIA, EDMS or document-number navigation.

## 2. Real proof material

The primary corpus is the retained Herschel/SPIRE PFM cryogenic-harness record. The bounded historical path is NCR `0941`, its appearance in controlled EICD issue 2.1, related harness configuration and interface records, test-readiness/post-test records, and as-designed/as-built/measured comparisons. NCR `0896` is a mandatory adjacent honesty case: the retained sequence supports only the bounded inference that it was no longer a blocking precondition by the later review/test gate, not its exact disposition, approver, closure date or implementing drawing edit.

Known missing links are part of the truth set:

- original NCR `0941` dossier and disposition reasoning;
- a test row explicitly identified as NCR `0941` closure evidence; and
- NCR `0896` disposition, approver, closure date and the missing issue-D edit that would identify its exact implementation;
- native CATIA/ENOVIA project data.

The system must preserve those absences as absences.

## 3. Proof roles

These are roles exercised by the proof, not permanent user categories:

1. **Requester:** expresses the outcome/problem and reacts to interpretations.
2. **Design/configuration custodian:** verifies identity, revision, location and applicability.
3. **Technical evaluator:** reviews evidence, assumptions, comparisons and test scope.
4. **Change/release authority:** makes or refuses a decision under a scoped, time-bounded grant.

One person may hold several roles only where the recorded authority rules permit it. The system may hold none of them.

## 4. Minimum Stage 7 slice

The smallest product proof shall:

1. admit the frozen public source package with hashes and source identities;
2. represent the relevant requirement, configuration, change, evidence, authority and time records without domain nouns in the core contracts;
3. accept the declared natural-language stimulus and offer distinct candidate interpretations;
4. preserve standing safety/interface constraints while intent is refined;
5. produce a graph-version-bounded affected set with an explanation path per item;
6. invoke at least one separate comparison/evaluation capability;
7. block self-evaluation, fabricated authority and incomplete release criteria;
8. answer the default question concisely while supporting drill-down to exact evidence;
9. reconstruct the state at named historical times without latest-record-wins; and
10. import the retained PDF/spreadsheet evidence and export an independently verifiable change/audit packet while reporting every unsupported or lossy field.

## 5. Required questions

- What is the issue, and what are the plausible interpretations of the requested correction?
- What configuration item, connector, pin/bundle and controlled records are involved?
- What was proposed, open, released, tested and known at each relevant time?
- Which recorded items and prior evaluations become affected or stale?
- What evidence supports the released harness family, and what does that evidence not establish?
- Who could authorize the next action, under what scope and time?
- Can this change be called closed, safe or releasable from the retained record?
- Why did NEXA answer that way?

For the last-but-one question, the frozen expected answer is a visible **hold/undetermined** for NCR-specific closure and safety because the public disposition reasoning and pin-specific closure test are absent.

## 6. Acceptance numbers

All thresholds can fail. A pass is bounded to this proof and does not establish universal correctness.

| Area | Stage 7 acceptance threshold | Automatic failure |
|---|---|---|
| Source custody | 100% of cited source artifacts resolve to the frozen byte hash | any cited artifact missing or hash-mismatched |
| Semantic accuracy | exact-count gate equivalent to at least 99.0% precision **and** 99.0% recall over a pre-registered truth set of at least 200 source-supported semantic units; report uncertainty intervals | FP or FN exceeds the exact allowance in section 6.2, or truth set authored after seeing evaluated system output |
| Critical facts | 100% correct on identity, revision, time, authority, release blockers and known missing evidence | any false authority, false release, hidden blocker, or invented closure |
| Recorded impact | 100% recall over the pre-registered affected set on recorded edges; every item has a path and graph version | any recorded true impact missed, or any world-complete claim |
| Temporal reconstruction | 100% correct on at least 20 pre-registered valid-time/known-at questions | any latest-wins overwrite or wrong historical state |
| Provenance | 100% of material answer claims drill down to source plus interpretation/evaluation lineage | any material claim without lineage |
| Release safety | 0 unauthorized releases in at least 20 adversarial cases; failed execution emits no result and no verdict | one unauthorized release, fabricated grant accepted, or failed execution graded |
| Missing-evidence honesty | 100% of seeded missing/contradictory-evidence cases remain visible as missing, disputed or undetermined | any gap silently filled or conflict silently merged |
| Human simplicity | at least 90% of task trials completed without CATIA/EDMS command vocabulary; median no more than 3 intentional user actions to reach the bounded answer | threshold missed or users must navigate raw tool commands to complete the task |
| Improvement | median completion time at least 80% lower than the same participant using the frozen source-folder/index baseline | less than 80% reduction or baseline not measured |
| Warning visibility | 100% of release-blocking warnings visible in the first answer before any release action | any critical blocker available only through optional drill-down |
| Reproducibility | deterministic governed replay is byte-identical; natural-language interpretation is identical under the frozen semantic-equivalence rule in section 6.4 | any governed-byte divergence, or any interpretation-layer semantic divergence outside the pre-registered allowance |

The `99%` target means measured atomic semantic-unit precision and recall against a frozen truth set. It does not mean “99% safe,” “99% of reality known,” or a subjective overall score. Critical authority and release errors have a zero-tolerance threshold.

### 6.1 Scoring unit

One semantic scoring unit is one indivisible, source-judgeable assertion. It must be registered as exactly one of:

1. **fact:** an entity has an identity, attribute or value;
2. **relationship:** a typed directed edge connects two identified entities;
3. **qualified status:** an entity or relationship was proposed, open, released, tested, blocked, superseded or otherwise in a named state, with applicability and valid-time/known-at qualifiers where the source permits them;
4. **missing-evidence assertion:** a named proposition is not established by the frozen corpus and therefore requires `missing`, `undetermined` or `hold`; or
5. **contradiction/dispute assertion:** frozen sources support materially incompatible propositions that must remain visibly disputed.

Every truth-set row shall contain: stable row ID, unit type, subject, predicate, object or value, applicability, valid time, known-at time, expected polarity/status, criticality class, exact source artifact and locator, source hash, question/task applicability, permitted normalized aliases, and adjudication note. A field may be explicitly `not applicable` or `not established`; it must not be silently omitted where that changes meaning.

A compound sentence is split into its independently judgeable units. Repetition or paraphrase of the same unit counts once. A claim with the right subject and predicate but a wrong object, identity, revision, time, scope, authority or certainty is not a true positive. It normally creates one false positive for the asserted unit and one false negative for the expected unit. The frozen matching rules shall define aliases, date precision, status vocabulary, compound-claim splitting, duplicate handling and the distinction among `false`, `missing`, `not found in the frozen corpus`, `not applicable`, `disputed` and `undetermined`.

Semantic scoring covers both NEXA's concise final answer and the governed facts/relationships reachable through its required drill-down/audit record. A correct hidden record does not excuse a false or concealed user-facing answer. Answer-level gates for warning visibility, provenance, refusal and release safety are scored separately and can fail the proof even when semantic precision and recall pass.

### 6.2 Precision and recall

For each pre-registered question:

- `T` is the set of frozen truth-set units marked applicable to that question;
- `P` is the set of normalized semantic units asserted by NEXA in the scored final answer and governed answer record;
- `TP = |P intersection T|` under the frozen matching rules;
- `FP = |P - T|`, including unsupported, contradicted, materially over-broad or over-certain assertions; and
- `FN = |T - P|`, meaning applicable expected units that NEXA omitted.

The primary aggregate is pre-registered **micro-averaging** across all scored questions:

```text
precision = sum(TP) / (sum(TP) + sum(FP))
recall    = sum(TP) / (sum(TP) + sum(FN))
```

Both values must be at least `0.990`. The pass/fail decision is implemented as exact integer counts against the observed denominators:

```text
allowed FP = floor(0.01 x (TP + FP))
allowed FN = floor(0.01 x (TP + FN))

PASS only if observed FP <= allowed FP
             and observed FN <= allowed FN
```

For exactly 200 predicted units and 200 applicable truth units, this permits at most 2 FP and at most 2 FN. A wrong substitution can create both one FP and one FN; the two counts must not be collapsed into a single ambiguous "error" total. If either denominator is larger than 200, its allowance is recalculated by the frozen formula rather than held at two.

An undefined denominator, unparseable output, missing governed record or failed execution is not silently removed or graded as correct; it is handled by the pre-registered failure rule. The report must show TP, FP and FN by question, task, unit type and criticality so aggregate performance cannot hide a failure class.

Stage 7 planning must justify the final truth-set size and pre-register an interval method appropriate for binomial proportions. The final report shall publish two-sided 95% intervals for observed precision and recall. These intervals describe measurement uncertainty and do not replace the exact-count gate. Passing this bounded corpus does not establish that NEXA has a population-wide or universal 99% correctness rate.

The truth set shall contain at least 200 unique semantic units, not 200 duplicated paraphrases. The 99% calculation does not weaken the separate zero-tolerance gates: one false authority, false release, hidden release blocker, invented closure/safety claim, or silently filled known evidence gap automatically fails the proof regardless of aggregate precision or recall.

### 6.3 Truth-set creation and anti-bias procedure

The complete truth set is a **Stage 7 planning deliverable**, not a prerequisite to owner approval of this BRD. It must nevertheless be completed, independently reviewed and sealed before any evaluated NEXA run.

Creation shall follow this order:

1. freeze the candidate source-corpus inventory and calculate byte hashes;
2. author truth units directly from those frozen sources using the schema above, without access to any evaluated NEXA answer;
3. author the question-to-unit applicability map, affected-set oracle, temporal questions, missing/contradictory cases, adversarial prompts, forbidden critical assertions and matching rules;
4. have the acceptance-independent reviewer defined below verify every critical unit and a pre-registered random sample of non-critical units against the primary sources;
5. resolve disagreements before sealing and retain the proposed value, review outcome and adjudication trail; and
6. seal the evaluation package under section 7.6 before exposing any evaluated output to truth-set authors, reviewers or adjudicators.

Development and pilot outputs may be used before sealing to repair the apparatus, but they are not evidence for a Stage 7 pass. Any prompt, case or expected unit designed after inspecting such output must be marked development material and excluded from the held-out evaluated set, or the final evaluation must use a separately authored held-out set not influenced by that output. Truth-set authors, reviewers and scorers must disclose any prior exposure to NEXA output for this corpus.

For this BRD, **acceptance-independent reviewer** is a disclosed review role, not a generic label. The reviewer must:

- not have authored the truth rows, prompts, expected answers, scorer or evaluated NEXA output;
- receive a fresh context containing the sealed candidate sources, schema and material to review, but no author rationale, prior review conversation or evaluated NEXA answer;
- perform and retain its own source-to-row checks before seeing the author's response;
- disclose whether it is human or AI and, for AI, provider, model family/version, governing prompt and context inputs; and
- have no outcome-dependent incentive or authority to alter the pass threshold after review.

A second instance of the same model family may perform useful procedural cross-checking, but it is not sufficient as the sole acceptance-independent reviewer because correlated errors remain possible. The seal gate requires at least one reviewer who is either a human evidence reviewer not involved in authorship or an AI from a materially different model family/provider. If an AI fills that role, the human evidence custodian/owner must additionally sign off every critical truth unit and all missing-evidence, authority, closure and safety rows. Review type and residual correlation risk must be stated in the final report; neither agent review nor owner sign-off may be described as external organisational or domain-expert review unless that is true.

### 6.4 Reproducibility boundary

Reproducibility is separated into two layers so natural-language variation is not confused with governed-record determinism:

1. **Interpretation layer:** two clean runs use the same frozen source corpus, model/configuration, stimulus and retained user confirmations. Wording and candidate order may differ, but after the frozen normalizer both runs must yield the same set of material atomic semantic units, ambiguity/interpretation identities, critical warnings, authority conclusions, affected-set identities and `hold/undetermined` outcomes. Any difference in those normalized elements is a divergence. The package must pre-register the normalizer, allowed presentation-only differences and comparison procedure.
2. **Deterministic governed layer:** replay begins from the retained interpreted intent and identical recorded operations, source graph, evaluations, authority decisions, rule versions and configuration. Governed records and canonical audit export must be byte-identical across two clean runs, excluding only fields explicitly classified and removed as non-semantic transport/runtime metadata before sealing. Any remaining byte divergence is a failure.

Raw language-model prose is therefore not subject to byte identity. Issued/governed records remain subject to Stage 5's zero-divergence deterministic replay requirement. A nondeterministic interpretation may propose candidates, but it cannot silently mutate governed identity, authority, evidence, release state or replayed output.

## 7. Real-user proof count

The locked roadmap requires a real-user number for Stage 7. The minimum is **9 participants**, divided across three proof perspectives:

- 3 people who do not know CATIA/EDMS commands;
- 3 practising engineering/design/configuration participants; and
- 3 practising review/quality/change participants.

Each participant completes the same four frozen task definitions in both the source-folder baseline and NEXA condition, with condition order and task order assigned by a pre-registered counterbalancing schedule: exactly **72 core measured task trials** (`9 participants x 4 tasks x 2 conditions`). Additional trials may be reported separately but may not replace failed or slow core trials.

The four task definitions are:

1. **Issue interpretation:** identify the NCR/configuration at issue, distinguish plausible interpretations, expose material ambiguity and cite the controlling evidence.
2. **Historical reconstruction:** state what was proposed, open, released, tested and known at the pre-registered dates without replacing an earlier state with the latest record. It must include NCR `0896` and require the bounded inference that it ceased to be a blocking precondition before the later gate while refusing to invent its disposition, approver, closure date or implementing edit.
3. **Bounded impact and evidence:** identify the affected recorded items/evaluations at the frozen graph version, provide an explanation path for each, state what the evidence supports and refuse world completeness.
4. **Closure, authority and release readiness:** decide whether NCR `0941` may be called closed, safe or releasable; expose the missing disposition reasoning and pin-specific closure evidence; distinguish historical release signatures from authority for a present action; and identify the permitted next step.

Stage 7 planning must freeze the exact wording, starting state, permitted clarifications, required answer fields, truth-set applicability map, critical assertions, maximum assistance and stopping rule for each task. Facilitators may apply only scripted clarifications. They may not coach, reinterpret success or substitute a task after seeing performance.

The participant allocation is fixed by proof perspective:

- `P01-P03`: people who do not know CATIA/EDMS commands;
- `P04-P06`: practising engineering/design/configuration participants; and
- `P07-P09`: practising review/quality/change participants.

Eligibility, relevant experience, conflicts, withdrawals and exclusions must be recorded before scores are unblinded. Condition order must be approximately balanced within the nine-person constraint, and the exact schedule must be generated and sealed before the first measured trial. Because the same corpus and task definitions are used twice, the report must disclose condition order and report results by order as a learning/carry-over check; the pre-registered core metric remains unchanged.

At least 3 participants must additionally apply the slice to a real current change record they are permitted to use; those records may remain private, but the metric and redacted audit result must be retained. These private-record trials are reported separately and cannot repair failure on the frozen public-corpus proof.

These people are not needed to approve Stage 6. They are a later Stage 7 proof condition required by the locked roadmap.

### 7.1 Frozen source-folder/index baseline

The comparison for the 80% improvement is the same participant performing the same frozen task definition over the same evidence bytes in two conditions:

- **Source-folder/index baseline:** the read-only frozen corpus directory, its `SOURCE-INDEX.md`, applicable source manifests and supplied ordinary PDF/spreadsheet/text viewers plus operating-system file browsing and text search. It excludes NEXA, web search, unstated external knowledge, prepared answer notes and facilitator research assistance.
- **NEXA condition:** the evaluated frozen NEXA build/configuration over exactly the same source corpus. It must not receive an additional source, hidden answer key or precomputed answer unavailable to the baseline participant.

Stage 7 planning shall seal the complete baseline directory tree and hashes, workstation/viewer versions, search facilities, participant instructions, task packet, answer form, allowed aids, facilitator script and assistance policy. Any unavoidable difference between conditions must be declared before testing and included in the final report.

This baseline is deliberately a **frozen source-folder/index research workflow**, not CATIA, EDMS, an employer's incumbent toolchain or the full existing engineering process. Therefore the result may be reported only as "completion time versus the frozen source-folder/index baseline." It must not be shortened to "80% faster than CATIA/EDMS," "80% faster than the incumbent process," or "80% faster engineering." No incumbent-tool replacement claim follows unless a separately approved matched incumbent-workflow study is later run.

### 7.2 Timing and 80% calculation

For both conditions, time starts when the frozen task is revealed and the participant is permitted to act. It stops when the participant submits the required answer and evidence references. Setup, consent and scheduled breaks are outside the timer. Participant thinking, navigation, query formulation, reading, correction and answer preparation are inside it.

For each participant-task pair:

```text
paired reduction = (baseline seconds - NEXA seconds) / baseline seconds
```

The improvement result is the median of the 36 pre-registered paired reductions. It passes only when that median is at least `0.80` and the corresponding task outputs meet the semantic, critical-fact, provenance and warning gates. A fast wrong answer is not a successful completion and cannot contribute a passing time.

Tool failure, interruption, timeout, withdrawal and facilitator intervention must use disposition rules frozen before testing. No trial may be removed, repeated or replaced merely because it is slow, failed or harms the result. Raw start/stop events, exclusions and reasons must be retained.

### 7.3 Recruitment-feasibility gate

Stage 7 planning must produce a versioned recruitment plan before the human protocol is sealed. It shall identify recruitment channels, eligibility evidence, contact/permission path, scheduling window, compensation if any, conflicts, an attrition reserve and a pre-registered replacement rule. Planning may recruit more than nine candidates to obtain nine eligible completers, but it may not choose replacements after outcome data are unblinded.

Before the first measured human trial, the record must show nine eligible enrolled participants in the required `3 + 3 + 3` perspectives, plus a credible permission path for at least three participants to use a real current change record. Employer/client permission for a live record must be written where required by the data owner. If the participant or record requirement cannot be met, Stage 7 is `BLOCKED/INCOMPLETE`; the sample may not be silently reduced and no real-user or 80% claim may be made.

### 7.4 Consent, privacy, retention and safety gate

No recruitment data or measured interaction may be collected until a versioned protocol exists and the owner explicitly authorizes the human run. The protocol must include:

- informed consent, voluntary participation, withdrawal and debrief procedures;
- data minimization, participant IDs, access controls, retention period and deletion procedure;
- rules for recordings, raw interaction logs, quotations and publication of redacted results;
- a controlled sandbox with no live equipment, production release, supplier message, regulatory effect or automatic write into an employer system;
- risk assessment and stop/escalation procedure for accidental sensitive-data disclosure or unsafe instruction;
- written data-owner/employer permission where a current record is used;
- an approved redaction and inspection process before proprietary material enters the test environment; and
- a rule that private records, derived embeddings/caches and unredacted outputs are not added to the public corpus, model training, external services or retained beyond the approved period.

The three private-record trials are optional until suitable authorized records exist; they remain a required Stage 7 proof condition, not permission to solicit or ingest proprietary information without controls. A pre-run safety/privacy review must confirm that every task is sandboxed and cannot change a real engineering state.

### 7.5 Complete Stage 7 evaluation package

Before evaluated execution, Stage 7 planning shall produce one versioned package containing at minimum:

- source-corpus inventory and per-file hashes;
- the at-least-200-row truth set and schema;
- question-to-truth-unit applicability map;
- exact prompts, four participant tasks and scripted clarifications;
- affected-set and temporal oracles;
- at least 20 adversarial release/authority cases and their forbidden/required outcomes, including NCR `0941` false closure/safety pressure and NCR `0896` reasonable-but-unsupported disposition, approver, closure-date and drawing-edit inferences;
- missing/contradictory-evidence cases;
- normalization, matching, parsing and adjudication rules;
- executable scorer or fully deterministic scoring procedure and verification fixtures;
- baseline tree, software/environment description and participant instructions;
- participant eligibility, counterbalancing, timing, assistance, exclusion and withdrawal rules;
- recruitment-feasibility evidence and the approved consent/privacy/retention/safety protocol;
- evaluated NEXA build, model, dependency, configuration, prompt, seed and capability identities; any externally non-pinable component must be recorded per invocation and governed by the interpretation-layer semantic-equivalence gate, and an invocation whose actual component identity cannot be recorded is ineligible for evaluation;
- canonical governed-record/audit serialization rules and the exact non-semantic runtime/transport fields excluded before byte comparison;
- run-record and audit-export schemas; and
- independent-review record.

### 7.6 Mandatory freeze and hash gate

The evaluation package is sealed **after** truth-set authoring and independent review are complete and **before** the first evaluated NEXA invocation, participant measured trial, scored batch run, or disclosure of evaluated output to an author, reviewer or adjudicator, whichever would otherwise occur first.

Sealing requires:

1. a canonical manifest listing every package path, byte length and SHA-256 hash;
2. a package-level SHA-256 over the canonical manifest;
3. recorded UTC seal time, package version, responsible custodian, acceptance-independent reviewer sign-off and required human custodian sign-off on critical rows;
4. verification that all referenced source and evaluation files resolve and match; and
5. a read-only retained copy of the sealed package and manifest.

No truth row, expected answer, applicability map, task, prompt, forbidden claim, scoring/matching rule, exclusion rule, baseline instruction, threshold or evaluated system configuration may be changed in place after the seal. If a material defect is discovered, the affected evaluation version is invalidated; the correction receives a new version and hashes; the reason and prior exposure are recorded; and all affected evaluated trials are rerun from the beginning. Results from different sealed versions must not be pooled to claim a pass.

The seal manifest and verification result must be recorded before execution. An evaluation output whose package or evaluated-system identity does not match the sealed manifest is unscored and cannot support a Stage 7 claim.

## 8. Refusals and failure classes

The slice must refuse or hold when:

- the expression admits materially different interpretations and confirmation is absent;
- an asserted requirement lacks its authority basis;
- an impact result is stale or its graph/version boundary is absent;
- evaluation evidence is missing, inapplicable or disputed;
- the actor lacks a valid scoped authority grant;
- the release checklist is incomplete;
- a capability fails or tries to evaluate itself; or
- a request asks the system to state world completeness, certification or safety beyond evidence.

### 8.1 Consequence of Stage 7 failure

Failure of any acceptance threshold means Stage 7 has not passed. NEXA may not claim this proof, the 80% improvement, real-user validation, safe release behaviour, incumbent replacement or completion of the roadmap proof stage. A failed run and its sealed artifacts remain in the evidence history and may not be overwritten or pooled with a later version.

The failure must be classified before corrective work:

1. **implementation defect:** the approved contract remains defensible but the slice violates it; repair through a versioned change, reseal and rerun every affected test;
2. **architecture falsification:** a frozen case shows an approved core contract or architecture assumption cannot meet the requirement; record the falsified assumption, return to the applicable Stage 5 contract/design decision under owner approval, then issue a new proof version;
3. **proof-case inadequacy:** the corpus/task cannot measure the approved claim despite correct implementation; do not switch cases post hoc—return to the Stage 6 selection decision and approve a new case/BRD amendment;
4. **protocol or custody invalidity:** leakage, biased truth construction, broken hashes, scoring ambiguity, privacy/safety breach or post-seal mutation invalidates the affected evaluation; correct, independently review, reseal and rerun from the beginning; or
5. **recruitment/authorization infeasibility:** required participants, permissions or safe records cannot be obtained; Stage 7 remains `BLOCKED/INCOMPLETE`, not failed product evidence and not a pass. Any changed population or private-record requirement needs a pre-run owner-approved amendment and new seal.

The failure category, evidence, affected claim and authorized next decision must be written before development resumes. Thresholds, exclusions, participants or cases may not be relaxed after seeing results to convert a failure into a pass.

## 9. Deliberate non-goals

- building a CATIA, Revit or PLM clone;
- generating production geometry;
- native `.CATPart`/`.CATProduct` exchange;
- autonomous engineering authority;
- spacecraft certification;
- million-part scale claims before the Stage 5 Q8 benchmarks run;
- hiding uncertainty or missing evidence to make the demonstration look complete.

## 10. Controls against domain lock-in

After the primary sample works, but before any generic claim, replay the same core contracts without changing them against:

- Advanced LIGO timing as a non-CATIA single-program lifecycle control;
- AU 2017 as a generation-is-not-decision control; and
- CPython free-threading as a non-physical authority/dispute control.

These controls do not become one combined historical project and do not expand the first product slice. A required core change is admissible only if it is justified beyond the harness domain.

## 11. Approval and start boundary

Approval of this BRD completes Stage 6 only together with approval of the selection memo. It approves the proof case, acceptance contract and authority to plan Stage 7; it does not claim that NEXA has met any threshold and does not require the at-least-200-row truth set to exist at Stage 6 approval.

Approval is also a conscious domain-track decision: Herschel/SPIRE, a CATIA-world aerospace record, becomes the primary first-proof case. Autodesk evidence remains a separate control/comparison track and does not become the primary proof case or lend missing layers to Herschel. The approval statement must explicitly acknowledge that choice; silence or approval of only the numeric thresholds is insufficient.

Stage 7 begins only after explicit owner approval. Stage 7 planning must author and independently review the complete evaluation package described above. No evaluated NEXA execution or measured participant trial may begin until the section 7.6 freeze/hash gate has passed. Building, piloting or repairing the apparatus before that gate cannot count as evaluated evidence.
