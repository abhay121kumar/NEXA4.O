# realized_by on a real answer — the semantic/planning-side contract, kept out of the provider

Owner questions 1–6 of 2026-09-24, answered with evidence and then built as one slice.
Status: **implemented, unit-tested, integrated (CLI, real 7B answer). Not product-accepted** — no live model run, no
Studio run, no constructed home. Admission is unchanged and still refuses the real answer.

## 1. The boundaries, as ruled and as built

| question | answer | where it is enforced |
|---|---|---|
| **Who is authoritative for `realized_by`?** | Whoever states it, by provenance: person (`UserStated`) > model (`ModelHypothesis`) > licensed source (`RetrievedClaim`) > NEXA derivation (`Derived`, only when entailed) > provider (`ProviderAssumption`, design only). The provider is authoritative for the last alone, and only among candidates it is **given**. | `creation` may not include `knowledge` (`check-dependencies.ps1:19`) — the provider physically cannot compute semantic candidates |
| **Is it derivable from Level + Floors?** | **No.** `floors_2 supports rooms` is load; constitution is a different claim — a deep beam under a room carries it and is not its floor. So no rule makes it `Derived`. What IS deterministic is the **question and its ranking** | `openRelationQuestions` — `Kind::Realisation`, knowledge layer |
| **What is `propose()` allowed to do?** | Choose the first usable candidate from the ranked list the plan carries; record a `DesignDecision` with provider, version, revision, reason, and every alternative passed over; mark each implied edge `provider_assumption`. Write nothing into the plan or the understanding. Apply one construction fact it alone owns: a part already serving as walls, foundation or roof cannot also be a slab | `storey_envelope.hpp::propose`, returns by value |
| **Is `realized_by` generic?** | The **role rule** is generic and enforced by the validator: subject is a region (`Level` or `Space`), object is a structural element, one-way. **Cardinality is not constrained** — a wall realises two rooms' boundaries; a floor assembly realises several storeys. Yesterday's one-part-one-level rule was a provider restriction sitting in the planner, and it was wrong for the real answer; removed | `validator.hpp` `REALIZED_BY_ROLE`; planner honours many levels per part |
| **Exact semantics** | *"the part's matter CONSTITUTES the region's physical extent: the region exists as a place because the part exists as a thing. Not association, not adjacency, not containment (the region holding the part inside), not support (load)."* | `relations.hpp` spec text; `S3` asserts the words |
| **`ProviderAssumption` under "make the floors steel"** | With a realiser: the phrase resolves to `floors_2`, whose material changes, and every slab piece attributed to it follows. Without one: the assumed slab carries `assumption_id`, `semantic_entity_id = <level>` and the alternatives; a modification naming a candidate promotes it to a `UserStated` edge on the next revision. Promotion is N8 work; the data it needs exists now | origins + `DesignDecision.alternatives` |
| **Are the staircase / support-path failures independent?** | **Yes.** Identical before and after Option A. The **support path** closes through the model's own chain (`foundation → frame → floors`) the moment a realiser is chosen — it was blocked on realisation authority. The **staircase** is a provider default (`"this provider's default, not a fact"`), so its `connects` can only ever be a design decision. Neither is geometry. Both are what the two-verdict split is for | `V1`/`V2`; CLI output §4 |

**One hazard found and closed on the way:** the live bounded round (`completeRelations`) composes only Hosting and LoadPath; a Realisation question would have been sent to the model **as a load-path question** and its answer recorded as the model's understanding. It is now skipped there, with the reason in the code.

## 2. The sequence, as it runs now

```
understanding  ─►  SemanticPlanner   fills plan.open_relations from openRelationQuestions   (knowledge ranks, answers nothing)
               ─►  registry           selects the provider
               ─►  provider.propose   CHOOSES among the given candidates → ProvisionalDesign (by value)
               ─►  provider.gate      EVIDENCE verdict — never sees the design
               ─►  provider.feasibility   DESIGN verdict — gate over (plan ∪ design), provider defaults counted as decisions
               ─►  provider.build(plan, design)   the realiser owns the slab(s); the level owns no solid
               ─►  admitConstruction  still reads the EVIDENCE gate
```

`feasibility()` is a default every provider inherits: the same gate, over a copy with the design's edges appended and the provider's own default parts relabelled as its assumptions — because in the design verdict a default *is* the provider's decision, and in the evidence verdict it is not understood. Each such part is listed as `default:<id>` among the decisions leaned on.

## 3. The real answer — `7b-two-storey-no-levels-20260920.json` through the final CLI

```
construction gate (storeyed dwelling envelope): NOT PASSED
  missing: staircase joining the storeys (the circulation part is not said to connect two storeys)
  missing: support path from the top storey to the foundation
Design decision: 'level 1' is realised by 'Floors' (provisional) - storey-envelope/3, revision 1; alternatives: Foundation, Structural Frame, Roof, Walls
Design decision: 'level 2' is realised by 'Floors' (provisional) - storey-envelope/3, revision 1; alternatives: Foundation, Structural Frame, Roof, Walls
Design decision: 'staircase' joins 'level 1' and 'level 2' (provisional) - storey-envelope/3, revision 1
Design feasibility: feasible (the gate evaluated with the provider's choices taken as true; evidence gate NOT passed - the two are different questions)
Construction is incomplete. ...   [no world written]
```

`selection.json` records `design` and `feasibility` beside the gate; `feasibility.satisfied` includes
*"support path from the top storey to the foundation"* — closed through `foundation_2 → structural_frame_2 → floors_2`,
the model's own words, with no edge invented.

## 4. Proof — `unit_realisation`, 39 checks on the real answer, and it fails when the provider chooses nothing

| group | establishes |
|---|---|
| `S1–S3` semantics | level→structural and space→structural are well typed; structural→level and level→space are one role fault each; the spec says "constitutes", "not association" |
| `K1–K3` knowledge | two Realisation questions, `floors_2` ranked first (it carries the rooms), all five structural parts candidates, no edge added, the question travels on the plan |
| `P1–P6` provider | two realisation decisions + one staircase decision; provider/version/revision on each; alternatives recorded; every edge `provider_assumption`; **understanding untouched**; **universal plan untouched** (`toJson` equals a fresh plan); **built relations carry no provider edge** |
| `V1–V3` verdicts | evidence gate fails and still names both items; design feasible; leans on the three decisions and `default:staircase`; the support path closes through the model's chain; **admission still refuses** |
| `G0–G6` geometry, built world | `Floors` is no longer a 0.3 m cube; it owns **one slab per storey** (tops at 0.000 and 2.700), each covering the storey's interior; no slab was assumed; the levels own no solid; no entity left coarse; the slabs are `GeneratedPiece` for `floors_2` |

**Mutation** — `propose()` made to return an empty design, rebuilt (12 compile steps, results newer than launch):

| | result |
|---|---|
| provider chooses | **39/39** |
| provider chooses nothing | **15/39 fail** — every `P`, `V2` ×3, `G1–G4`, `G6` |
| still passing under mutation, as they must | `K1–K3`, `P4–P6` (nothing written), `V1`, `V3`, `G5` |

Other suites unaffected by the mutation: 45/46 (only `unit_realisation` failed).

## 5. Verification

| check | result |
|---|---|
| Native suites | **46/46 enabled**, `models_smoke` disabled |
| `unit_realisation` | **39/39**; mutation 15/39 |
| Dependency checker | **127 files, 0 violations** |
| Studio editor build | **exit 0, 0 compile errors** |
| Footprint | 14 files, +363 / −18 |

Three existing tests were narrowed to what their names claim, none weakened: `R9b` ("no load-path question" had been
written as "only a hosting question"), `A16` (counts Hosting questions, not all questions), and `S2` here after the
validator was corrected to emit one diagnostic per bad edge.

Two build-process facts worth keeping: the first full rebuild died with **no diagnostic** — 15 parallel header-heavy
compiles on 16 GB — and now runs at `CMAKE_BUILD_PARALLEL_LEVEL=6`; and a Git Bash probe produced
`bad register name %rcx` because `D:/…` in `$PATH` splits on the drive colon — the toolchain must be prefixed in
`/d/…` form. Neither was a source defect.

## 6. What this does NOT establish

- No live model run, no Studio run, no screenshot, no constructed home. Admission refuses the real answer, correctly:
  nothing *stated* connects the staircase or realises the storeys.
- The model is **not** asked about realisation. For a live run the levels are created at planning time, after the
  bounded round, so the only answerer today is the provider. Asking the model would mean creating the levels from the
  request constraint *before* the bounded round and adding `realized_by` to the model vocabulary — a protocol change
  (v5) for you to rule on.
- Whether a provisional-but-feasible design may be **admitted** as a provisional world is the next contract decision.
  This slice makes the two verdicts visible and keeps admission on the evidence side; it does not move it.
- `restsOn` remains bounding-box adjacency; axis-aligned boxes only.
