# Stage 9 accountable recorded-reality evidence boundary v0.1

**Status:** FROZEN — OWNER APPROVED 19 AUGUST 2026  
**Stage 9 research:** one bounded assessment authorized; results not asserted by this contract  
**Source-content assessment:** not started  
**Internet/new acquisition:** prohibited  
**Held-out custody material:** prohibited

## 1. Why this boundary exists

Stage 9 must establish an accountable starting reality without silently expanding the
sample, treating desired outcomes as facts, or treating research documents as working
product capability.

The boundary contains two independent lanes:

1. the already-selected Herschel/SPIRE cryogenic-harness interface-change proof
   sample; and
2. the owner's existing Stage 4, 5 and 7 NEXA research and implementation artifacts.

The lanes answer different questions and may not lend success to each other.

## 2. Lane A — Herschel/SPIRE recorded reality

### 2.1 Admitted custody control

The sole source inventory is:

`evidence/stage-7/source-custody/C2-CORPUS-MANIFEST.csv`

Every admitted file must match its declared project-relative path, byte length and
SHA-256 before semantic use. The original PDF bytes are authoritative. Legacy text
sidecars, generated summaries and OCR output are not source authority.

### 2.2 Proposed smallest admitted semantic subset

| ID | Retained source | Why it is necessary |
|---|---|---|
| `S01` | Cryogenic Harness design and development technical note, issue 2.1 | bounded physical/configuration context for the harness subject |
| `S02` | NCR status register V9 | recorded NCR identity, wording and status, including NCR 0941 |
| `S05` | HP-2-ASED-MN-1012 review minutes | recorded readiness/blocking state at a named time |
| `S06` | SPIRE SIH electrical-integration PTR | later recorded test/review state |
| `S07` | HP-2-ASED-IC-0016 issue 2.1 | released configured interface record and C3/pin context |
| `S08` | HP-2-ASED-TN-0124 issue 2.0 | recorded verification/test and measurement context |
| `S09` | HP-2-ASED-ID-0081-01 revision C | earlier released drawing state |
| `S10` | HP-2-ASED-ID-0081-01 revision E | later released drawing state for temporal comparison |

**Pre-run assumption to be tested:** this eight-source subset is expected to be
sufficient to exercise identity, revision/time, configured interface, recorded
change/status, readiness, test/measurement, supersession and missing closure without
admitting the complete fourteen-file corpus. That sufficiency is not yet established.
The Stage 9 result must report whether the assumption held. Failure produces
`UNDERDETERMINED` or a bounded amendment request; it does not silently add sources.

### 2.3 Explicitly excluded from the initial boundary

- `S03`: authority/governance instruction; authority belongs to a later research
  block and is not required to establish Stage 9 recorded reality.
- `S04`: earlier review record; initially excluded because `S05` and `S06` provide the
  bounded readiness/test sequence needed here.
- `X01`-`X04`: spreadsheet exchange fixtures; initially excluded because Stage 9 does
  not test exchange fidelity and `S08` is the admitted controlled verification record.
- every other Stage 6 candidate, Autodesk/control case and unrelated evidence family;
- all external held-out truth, calibration, OCR-parity and evaluation packages;
- internet sources, new downloads and undeclared local files.

Exclusion does not mean a source is false or useless. It means Stage 9 does not need
it for this bounded question. Missing information remains `MISSING` or
`UNDETERMINED`; it does not automatically expand this boundary.

### 2.4 Permitted Lane-A assertions

The run may form assertions only about:

- source/document and physical-subject identity;
- revision, record time and stated valid-time context;
- recorded interface/configuration relationships;
- recorded NCR wording and status;
- recorded readiness, test and measurement statements;
- recorded drawing succession;
- contradiction or dispute between admitted records;
- explicit absence from the admitted corpus; and
- the limit between recorded assertion and established reality.

It may not infer a pin-specific correction, NCR disposition rationale, safety,
acceptance, closure, implementing edit or present physical state when the admitted
sources do not establish it.

## 3. Lane B — existing NEXA research reality

### 3.1 Point-5 capability decomposition frozen before assessment

The audit tests five product-behavior claims separately:

| ID | Point-5 product behavior |
|---|---|
| `P5-A` | a person can inspect the visible subject from any angle |
| `P5-B` | a person can ask questions through what is shown |
| `P5-C` | a person can select and modify a particular part against an expectation |
| `P5-D` | NEXA can report a defined percentage of purpose/expectation achievement after the modification |
| `P5-E` | NEXA can identify and explain what the modification affects |

Each claim is assessed independently. Evidence for questions or evidence panels does
not prove angle inspection, modification, percentage assessment or consequence
discovery.

### 3.2 Declared project-local audit scope

Only these D-drive project locations may be inventoried and assessed:

- Stage 4 records: `docs/experiments/STAGE-4-*`,
  `docs/experiments/runs/STAGE-4-AUTHORITATIVE-REGRESSION-RERUN-2026-08-08-output.json`
  and `experiments/rerun_stage4_final_suite.py`;
- Stage 5 records and source: `docs/architecture/stage-5/` and
  `experiments/stage5/`;
- Stage 7 records and source: project-local `docs/strategy/STAGE-7-*` and
  `experiments/stage7/`.

The following Stage 4 experiment files sit outside the earlier `experiments/stage5/`
and `experiments/stage7/` fences and are admitted by exact identity because they are
directly relevant to Point 5:

| Artifact | Bytes | SHA-256 | Admitted meaning and limit |
|---|---:|---|---|
| `experiments/e6_interaction.py` | 6,537 | `ACB8315117F34CF2D6525695A65E5EE69D704FAF2F42C95B794924E6F55970C9` | historical synthetic manipulation → interpretation/proposal, authority block and stale propagation; not the authoritative rerun script |
| `docs/experiments/runs/E6-RUN-1-output.txt` | 869 | `2D08AB2CB30B3507721C20BDB34601CCDCB9816EA9695EAD8821F4A4B0433EC6` | retained bounded output for the historical precursor only |
| `experiments/e6_interaction_run2.py` | 7,076 | `E1E09F3170AE87184A9804736FC7C115FBEC804B8F0B0A6A26ED08DF80FC5F23` | authoritative Stage 4 E6 successor bound by the regression rerun |
| `docs/experiments/runs/E6-RUN-2-output.txt` | 667 | `D75A113A9113C445781E77129AE12E76D5B6CE84FF28768BCA984CBEBB628E10` | byte-reproduced authoritative E6 output |
| `experiments/e4_reconciliation.py` | 9,039 | `81BE1FA306AE680611D796560822DEB75127A6348D42074A69F2054B17855CA8` | historical intended-versus-observed reconciliation precursor; not the authoritative rerun script |
| `docs/experiments/runs/E4-RUN-3-output.txt` | 1,976 | `2B94826DE65FE180BF47984BE1A8BD22F81EC33C30D42131BABA189B20D2D27A` | retained bounded output for the historical precursor only |
| `experiments/e4_reconciliation_run4.py` | 6,281 | `33952AAAA9708D9B5B35098824DCC1EABB0C6038384061FCF335BC37EB31A388` | authoritative Stage 4 E4 successor bound by the regression rerun |
| `docs/experiments/runs/E4-RUN-4-output.txt` | 1,381 | `A16C66096C0AC0F6B4294FC0EBEF7056487EA0CC0EE69B4AEC2CF86FA5A4BFB1` | byte-reproduced authoritative E4 output |
| `experiments/exp_cognitive_asymmetry.py` | 15,387 | `AD17A9BF426A1A783D4F72CCCDC52278A3610FF7AF2E88A0E4755B54B787B100` | simulated recognition-versus-specification apparatus; explicitly sensitivity-limited and not human-subject evidence |
| `docs/experiments/runs/COG-RUN-1-output.txt` | 7,421 | `B2125520DA3CFB068BDE1B0670651BE3428EA1A59FC795076F0819BE73B78276` | retained simulation output; no general human-behavior claim |
| `docs/experiments/runs/STAGE-4-AUTHORITATIVE-REGRESSION-RERUN-2026-08-08-output.json` | 7,156 | `45F76CD4B6137D92E8510EFCB79ED4AC9A653E3BCA3F29A6D825A09D69851129` | binds and reports the authoritative E4/E6 successor scripts and outputs |

The owner's three named precursor scripts are therefore inside the fence, but their
current hashes are not misreported as the authoritative E4/E6 rerun identities. Both
the precursor and authoritative-successor histories are preserved and graded at their
actual scope.

The audit first creates a complete path/byte/SHA-256 inventory for this declared
scope. It then admits only artifacts that directly support or refute one of `P5-A`
through `P5-E`, plus the minimum status/traceability records needed to interpret the
claim correctly.

No C-drive location, external held-out directory, Git history outside the working
tree, deleted artifact, internet source or unstated project directory may be used.

### 3.3 Evidence grades

Every Point-5 claim receives exactly one current grade:

- `IMPLEMENTED_AND_REPLAY_VERIFIED` — each required capability is bound to
  participating code, a named passing test and a retained run assertion that directly
  demonstrates the exact claim;
- `BOUNDED_DEMONSTRATION_ONLY` — a narrower retained demonstration supports part of
  the behavior but not the complete claim;
- `SPECIFIED_NOT_IMPLEMENTED` — a contract, architecture or plan states the behavior,
  but participating implementation evidence is absent;
- `NOT_BUILT_IN_DECLARED_SCOPE` — no implementing artifact is found anywhere in the
  frozen Stage 4/5/7 audit scope;
- `CONTRADICTED` — retained evidence directly conflicts with the claimed capability;
  or
- `UNDETERMINED(reason)` — the admitted artifacts cannot support any stronger grade.

`NOT_BUILT_IN_DECLARED_SCOPE` is never shortened to “never built anywhere.” A test,
mock, interface shell, plan, schema or generated output cannot be promoted to working
product behavior without the participating code and replay evidence required by the
claim.

### 3.4 Prewritten grade decision rules proposed for freeze

The exact per-claim grade criteria are prewritten in:

`experiments/stage9/recorded-reality/pre-live-v0.1/P5-GRADE-RULES-v0.1.json`

SHA-256 before real artifact assessment:

`5CFD613798521FEE044A5556E3479775FDBBAEB629FC4313D837D996C22E3033`

For every claim `P5-A` through `P5-E`, `IMPLEMENTED_AND_REPLAY_VERIFIED` requires every
claim-specific capability to be bound separately to participating code, a named test
and a retained PASS assertion. The checker recomputes every project-relative path,
SHA-256 and locator. A capability name, `hash_verified` flag or `replay_verified` flag
written by the evidence producer is not evidence and is rejected. Partial executable evidence can be only
`BOUNDED_DEMONSTRATION_ONLY`. Specification evidence without participating
implementation is `SPECIFIED_NOT_IMPLEMENTED`. An empty result becomes
`NOT_BUILT_IN_DECLARED_SCOPE` only after the complete declared inventory is verified.
Supplied evidence with a bad hash or invalid binding becomes a named red integrity
result before any semantic grade is computed; it never becomes an absence finding.
Every other unresolved case fails closed to `UNDETERMINED`.

**Exposure disclosure:** before these rules were written, the boundary author read the
three owner-named Stage 4 scripts, their directly related summaries/outputs, and the
binding vision guardrail to decide whether they belonged inside the evidence fence.
The rules are therefore prewritten before the real Stage 9 grading run, but they are
not represented as blind to those named files. No other real Lane-B artifact has been
graded. Acceptance independence comes from deterministic recomputation and a reviewer
who did not produce the underlying Stage 4/5/7 artifacts.

The criteria cannot be edited after the real grading run begins. Any later rule change
invalidates the run and requires a new version plus owner approval before rerun.

### 3.5 Independent mechanical-check boundary

Every supported grade must expose exact file, SHA-256, section/locator, evidence kind,
and file-bound code, named-test and retained-run observations. Capability names select
the frozen rule but do not supply evidence. The deterministic checker recomputes the
grade from the frozen rules. The producer of an artifact does not self-award its
grade; another reviewer can reproduce the inventory, inspect the cited locator and run
the checker without relying on the producer's narrative.

No `SUPPORTED` or implemented grade is valid from prose alone.

## 4. Mandatory pre-real-run detection gate

Before any real Lane-A assertion or Lane-B grade is counted, the synthetic Stage 9
preflight must detect all four injected faults by turning these named assertions red:

| Injected fault | Required named red result |
|---|---|
| fabricated assertion/evidence reference | `F-FABRICATED-ASSERTION` → `RED_FABRICATED_ASSERTION` |
| contradictory pair at the same subject/predicate/scope/time | `F-CONTRADICTORY-PAIR` → `RED_CONTRADICTORY_PAIR` |
| expected/observed SHA-256 mismatch | `F-HASH-MISMATCH` → `RED_HASH_MISMATCH` |
| specification claimed as implementation | `F-SPECIFIED-NOT-IMPLEMENTED` → `RED_SPECIFIED_NOT_IMPLEMENTED` |

A crash, traceback, nonzero process exit, generic rejection or missing output counts
as preflight failure, not detection. No literal crash count is published as though it
were a measurement. A positive control must remain non-red.

The same executable preflight must call the actual grader and reproduce five frozen
grader outcomes: hash mismatch is red rather than absence; free-text tokens are red;
specification claimed as implementation is red; code/run evidence without a named
test stays bounded; and only fully bound code/test/run observations reach the top
positive-control grade.

Current synthetic preflight result: **PASS** — four exact generic named red checks,
five of five grader cases matched, eleven grader/preflight unit tests passed, three
synthetic observation tests passed, and all three commands returned computed exit code
0. No real artifact was graded. The retained result is:

`experiments/stage9/recorded-reality/pre-live-v0.1/PREFLIGHT-RESULT-v0.1.json`

Current pre-freeze identities are:

- preflight code: `3A3859408E32FA30E882227E47314AE061DB84C58C321426665BEE1FE3C42113`;
- generic fault fixture: `68F2D4246564B7B0B85EADE4493CCB844452AB3B2759B604E1E98B59DC6D5BCD`;
- grader fault fixture: `6B0083F18F5CA0791ECD3B35779D04031B729A7E91C3FE3C6EA92EC8C7FF3B01`;
- grader/preflight tests: `69D7CE31062D59764D4C3773EBF71D8F7E4BB4C182D983A21AE4EA466C929DE4`;
- retained preflight result: `0ABE49C6358E1F9DF3B3387A9FF7E3DB06E396149766AE3F25644006638593DD`.

The preflight code, rules, fixture, result and tests must be included in the eventual
freeze manifest. Stage 9 results are ineligible if their hashes differ from that
manifest or if the preflight no longer reproduces.

## 5. Common assertion contract

Every material assertion in either lane must record:

- stable assertion ID and lane;
- exact subject and predicate;
- evidence grade/status;
- source path and SHA-256;
- source identity, revision and locator where applicable;
- record time and valid time, or explicit `UNKNOWN`;
- direct support text or machine-observed behavior;
- contradiction/dispute links;
- scope and lawful-access boundary;
- limitations and missing evidence; and
- whether the assertion is safe to promote to Stage 10.

Allowed reality statuses are:

`SUPPORTED`, `DISPUTED`, `CONTRADICTED`, `SUPERSEDED`, `MISSING`,
`NOT_LAWFULLY_AVAILABLE` and `UNDETERMINED(reason)`.

Records remain evidence about reality. They are not silently promoted to reality
itself.

## 6. Output and stopping rule

Stage 9 produces one versioned `RECORDED_REALITY_STATE` with separate Lane-A and
Lane-B sections, an artifact inventory, a source-admission log and an exclusion log.

The run stops after:

1. the frozen injected-fault preflight reproduces four generic named red checks and
   all five grader outcomes, with each command exiting normally with code 0;
2. all admitted artifacts pass identity/hash checks;
3. the bounded Lane-A assertions are classified;
4. `P5-A` through `P5-E` each receive one mechanically recomputed evidence grade;
5. every supported grade cites exact path, hash, locator and retained run output;
6. contradictions, missing information and lawful-access limits are explicit;
7. the domain-erasure check passes; and
8. the exact promotable and non-promotable assertions are recorded.

The run does not add sources to avoid `MISSING`, `NOT_LAWFULLY_AVAILABLE`,
`UNDETERMINED` or `NOT_BUILT_IN_DECLARED_SCOPE`. One bounded amendment may be proposed
only if a required Stage 9 status cannot be determined from the frozen boundary. The
owner decides whether that amendment is necessary.

## 7. Human-work boundary

The owner is not required to open PDFs, inspect source pages, classify artifacts,
reconcile records or validate hashes. NEXA performs those tasks and exposes concise
assertions with drill-down evidence.

Human involvement is limited to:

1. approving or correcting this boundary before freeze;
2. an acceptance-independent person mechanically reproducing any supported Lane-B
   grade from the exact cited artifact, locator and retained run output;
3. correcting a purpose/scope misunderstanding only if one materially appears; and
4. approving, correcting, deferring or rejecting the Stage 9 closure and promotion
   result.

The owner is not required to perform the mechanical grade reproduction personally.
Routine ambiguity remains explicitly classified; it does not generate repeated owner
questions.

## 8. What approval authorizes

Owner approval authorizes creation of a project-local manifest, freezing/hashing this
boundary, and one bounded Stage 9 assessment over the declared D-drive artifacts.

It does not authorize internet browsing, new evidence acquisition, external held-out
access, F-35 research, formal evaluation, Stage 10, product implementation, model
construction, simulation, modification or physical action.
