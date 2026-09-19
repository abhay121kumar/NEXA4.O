# Bridge architecture: verified repairs and remaining work

Owner priority: correctness and the purpose-to-world bridge. Latency optimisation is deferred, not passed.
This record does not replace the N0-N13 programme or claim a percentage of the product is complete.

## 1. Findings from current source and the owner's interrupted run

Evidence: `builds/ue/logs/run-nexa-app-20260919-135941.log`.

- The live output included basement, attic, majlis and selamlik. Candidate reduction from 67 to 24 did not prove contextual relevance.
- The complete original request was not carried into every model pass. Retrieval also received a truncated subject rather than the complete requirements.
- Storey counting could take a number belonging to a room instead of the number adjacent to storeys; digit counts were not supported.
- CLI and Studio did not share a final admission decision. A low-level candidate plan being returned successfully was confused with permission to build it.
- Studio cleared the existing world before deciding whether the new proposal was buildable. Early systems could become primitive proxies before completeness was established.
- Spaces could reach an envelope path without a genuine room-layout capability. Drawing a small primitive does not satisfy a bedroom requirement.
- The owner's close event preceded the logged 12030 failure. That occurrence is not evidence of a 15-minute latency timeout. Subsequent model stages after cancellation remain a lifecycle issue to address.
- A literal prompt-phrase scanner is not proof of evaluation independence. Generic domain knowledge is legitimate; hidden frozen answers or acceptance-specific hints are not. Both data flow and prompts require review.
- The historical N7A1 system-slot diagnosis was contradicted by its own Foundation part. The tool's S2 label and the contradictory document body have now been corrected. Historical evidence is retained.

## 2. Implemented boundary and file responsibilities

```text
Original request
  -> request anchor: named requirements and explicit counts
  -> local model + qualified knowledge: proposed physical graph
  -> validator: references, counts, consistency, uncertainty
  -> planning service + capability registry: candidate construction plan
  -> shared construction admission: may this proposal replace a world?
  -> synthesis + world kernel: entities and transactions
  -> Studio projection / CLI serialization
```

| File or area | Responsibility in this repair |
|---|---|
| `libs/application/.../request_anchor.hpp` | Bind storey count to its noun; preserve explicit component counts |
| `libs/application/.../nexa_application.hpp` | Preserve the full request in retrieval and every main model pass |
| `libs/knowledge/.../validator.hpp` | Reject explicit count mismatch and missing requested levels |
| `libs/application/.../planning_service.hpp` | Require `spatial.space-layout/v1` for spaces; preserve caller generation revision |
| `libs/application/.../construction_admission.hpp` | One final admission decision for CLI and Studio; revalidate graph, construction completeness, capability coverage and solver result |
| `apps/cli/nexa_cli.cpp` | Refuse before writing a replacement world; retain structured admission evidence |
| `adapters/rendering/unreal/.../NexaProjectionSubsystem.cpp` | Admit before clearing the world; no cube preview for an inadmissible proposal |
| `tests/unit/request_bridge_tests.cpp` | Six request-preservation regressions |
| `tests/unit/construction_gate_tests.cpp` | Admission, stale validation, missing layout, incomplete solver, persistence and revision tests |
| `apps/studio/.../Tests/NexaExperienceTests.cpp` | Existing world retained on refusal; authored complete plan builds and reloads |

The model request protocol is now `v3-request-context`. Earlier v1/v2 scores are not current measurements of this protocol.
The frozen evaluator and prompts were not relaxed to make this work pass.

## 3. Verification and limits

| Verification | Result | Evidence |
|---|---|---|
| New request regressions before repair | 0/6 | `builds/bridge-review-20260919/baseline/unit-request-bridge.json` |
| New request regressions after repair | 6/6 | `builds/windows-x64/release/results/unit-request-bridge.json` |
| Native suites | 40/40 enabled; local-model smoke disabled | `builds/bridge-review-20260919/20260919-142139/ctest.log` |
| Studio editor compile and automation | 23 passed, 0 failed, 0 not run | `builds/bridge-review-20260919/studio-20260919-142224/automation/index.json` |
| CLI actual executable | Complete authored fixture builds; incomplete real answer refuses; previous world SHA256 unchanged | `builds/bridge-review-20260919/cli-20260919-143558/` |
| Dependency checker | 122 files, 0 violations | Rerun on 2026-09-19 |

The positive fixture is authored integration input, not model output and not runtime knowledge. Studio verification used
NullRHI automation; no new visual-quality or recognisability claim is made. No new live model score, packaged build,
installation, download, paid API or commit was produced. Existing unrelated working-tree changes were preserved.

Boundary breach: UnrealBuildTool wrote its `Trace.uba` under C:\Users\Lenovo\AppData\Local\UnrealBuildTool despite
the D-drive environment and trace option. Its source creates a global trace before the executor trace setting. Do not
claim all generated files stayed on D:. Qualify tool-owned path redirection before another engine build; do not delete
unrelated user traces. Verification scripts and result directories are on D:.

## 4. Next work, in dependency order

### A. Finish the bridge correctness checks, without a slow model loop

1. Add cancellation as an application request state. Closing/cancelling must prevent subsequent passes, repairs and
   world publication. Test with a controllable fake runtime; do not infer success merely from a killed process.
2. Keep semantic proposals separate from committed worlds. Stage synthesis into a candidate world and commit only
   after success. Admission-before-clear is fixed; rollback after an unexpected synthesis failure is still unproven.
3. Qualify retrieval by applicability and requested programme, with provenance. Optional basement/attic should not
   become additional requested storeys. Do not ban those concepts globally. Test both wanted and unwanted cases.
4. Preserve measurement units, counts and requested spaces as typed requirements. For `45 by 60` without units,
   retain the unknown and ask for the necessary unit before claiming a metric layout. Do not silently choose metres.

Exit: deterministic positive and negative fixtures prove request custody, cancellation, no unauthorized publication,
and retained world state. This is engineering evidence, not N7 model acceptance.

### B. Implement the missing reusable space-layout capability

Scope the first implementation to bounded rectilinear multi-level layouts, declaring that limitation explicitly.

- `planning`: a typed space programme and layout plan with stable space IDs, quantities, level assignment, area/bounds,
  adjacency, access and unresolved requirements. Separate a room/space from a slab or material member.
- `creation` provider: implement `spatial.space-layout/v1` behind the registry, not a branch for a particular prompt.
- Solver: enforce containment, non-overlap, exact requested quantities, reachable entrances and vertical circulation;
  report contradictions rather than silently dropping rooms. Defaults must carry provider provenance.
- Geometry: construct partitions and hosted openings from the accepted layout. Every piece refers to its semantic
  space/part and generation revision. A cube with a bedroom label cannot satisfy the capability.
- Tests: feasible programme, impossible footprint, missing units, extra/missing rooms, disconnected circulation,
  two versus three levels, deterministic repeatability and save/reload. Use held-out variations, not one memorised home.

Exit: the fixture-driven CLI and Studio render a inspectable layout satisfying those checks. Then, and only then,
run the existing local model through the same path. Keep shell-only N7 acceptance distinct from this extended
room-programme requirement; do not silently redefine either frozen case.

### C. N7V and N7F: measure functional acceptance

Re-evaluate saved responses with the final binary, inspect the generated world, save/reload it, and capture the engine
view. Once deterministic bridge checks pass, run the fixed protocol/model on three clean trials with raw transcripts.
Report semantic/construction results separately from deferred latency. The old combined gate remains historically
unpassed; record the owner's deferral explicitly rather than changing old scores. No additional benchmark without a
specific question and expected diagnostic outcome.

### D. Continue the existing programme, not a replacement roadmap

| Checkpoint | Required next proof |
|---|---|
| N8 | First-floor +50 cm changes only dependency closure; semantic IDs survive; undo/redo restores graph and generation revision |
| N9 | Foundation-to-roof construction states have prerequisites and deterministic scrubbing, not an empty timeline |
| N10 | Performance work deferred by the owner; do not treat it as a blocker for architecture tests |
| N11 | Packaged create/save/restart/edit/undo/time loop, malformed-response handling and owned-runtime shutdown |
| N12 | Engine uses the same application boundaries with a different reusable mechanism provider; no home-specific core path |
| N13 | Broader categories only after the home and engine vertical slices pass |

## 5. Anti-loop rules

- One demonstrated failure, one minimal change, a regression, then the smallest integration check.
- A repeated failure without new evidence triggers diagnosis, not another identical long model run.
- Report four separate states: implemented, unit-tested, integrated, product-accepted.
- Do not mistake an entity count, a green schema check, a source-file count or a screenshot for functional correctness.
- The ambition remains a generic editable physical-world application. These repairs do not establish CAD/CATIA parity
  or justify a claim that the product is halfway complete. Advanced geometric, assembly and engineering capabilities
  require their own providers and acceptance evidence later; they are not supplied by an LLM naming parts.
