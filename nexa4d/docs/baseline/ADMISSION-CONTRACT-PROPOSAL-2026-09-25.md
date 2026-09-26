# Admission contract — proposal (NOT implemented)

Requested 2026-09-25: the exact conditions under which a world may be admitted as evidence-backed, as a provisional
design, or not at all — and which provider assumptions and decisions may enter a provisional world. Nothing here is
built; today `admitConstruction` reads the evidence gate only and refuses the real 7B answer, which is correct.

The principle it serves: **NEXA may design what was not specified; it may never pretend its design was part of the
understanding.** So the contract has two halves — what may be admitted, and how it must be shown — and the second is
not optional. A provisional world without its banner and its list is a semantic lie.

## 1. The inputs admission already has

| input | source | truth it carries |
|---|---|---|
| `understanding` | validator | facts: stated, retrieved, derived, with provenance |
| `anchor` | request | typed constraints: counts, level total, named parts, conflicts |
| `outcome.gate` | provider, plan only | **evidence** verdict |
| `outcome.feasibility` | provider, plan ∪ design | **design** verdict, attributed item by item; `depends_on_decisions`, `depends_on_assumptions` |
| `outcome.design` | provider | the decisions and the edges they imply, `provider_assumption` every one |
| `outcome.construction` | registry | capability coverage |
| `plan.solver_report` | provider's solver | geometric consistency, hard/soft |
| revalidation | validator over the current graph | integrity as the graph now stands |

## 2. Invariants no decision may lower (the floor under every world)

| id | invariant | why it is not negotiable |
|---|---|---|
| I1 | cancellation not requested | nobody is waiting |
| I2 | construction selection **Supported** — every hard capability covered | a decision chooses *how*; it cannot supply a capability |
| I3 | **request requirements met from the understanding**: stated counts, level total (a level derived from a stated count counts; a level a provider assumed does not), named components present; no `level_conflict`, no `REQUESTED_COUNT_MISMATCH`, no `LEVEL_COUNT_EXCEEDED` | the request is the one thing a design may never redefine |
| I4 | understanding not degraded (no required information removed) | a design over a damaged understanding designs the wrong thing |
| I5 | revalidation passes schema, reference, hierarchy and relationship consistency | design edges never enter the graph, so this is unaffected by decisions and must still hold |
| I6 | every solver **hard** constraint holds | geometry that does not close is not a world |
| I7 | **no decision overrides a stated fact, and every decision answers a declared open question**: a design edge may join any two parts — stated or not — *provided* (a) the capability declares that relation kind as an open design question (`open_relations`), and (b) no stated edge of the same predicate exists on its subject. `StructuralFrame supports Roof`, unstated by the model, is a legitimate decision *if* "what carries the roof" is a declared open question; it is forbidden only where the answer already states what carries the roof. For every assumed part, no stated part of the same role satisfies its slot | by construction today (`openRelationQuestions` skips realised levels; `propose` skips connected circulation; a circulation slot is answered by any stated circulation part) — admission re-checks it rather than trusting the construction. *Corrected 2026-09-25: an earlier draft forbade any new relation between stated parts, which was too rigid; the rule is "stated fact cannot be overridden", not "stated entities cannot be connected".* |

## 3. The four outcomes

### A — Evidence-backed world

```
I1–I7  AND  evidence gate = PASS
```

Every requirement **within the evidence gate's declared scope** is met by stated, retrieved or derived facts. That is
the whole claim: evidence PASS does **not** mean the world has no assumptions. Because the evidence gate excludes
provider defaults, PASS entails that no assumed part was needed for any *gated* item; assumed parts may still exist for
things outside the gate's scope, and are listed. Decisions may exist only for things the gate does not judge (e.g.
which storey a room is on) and are listed. *(Corrected 2026-09-25: the earlier wording read as "no assumptions".)*

Reported as **"built"**. `PlanOutcome::built()` stays exactly what it is: `ok && gate.passed`.

### B — Provisional design world

```
I1–I7  AND  evidence gate = FAIL  AND  design holds  AND  every evidence-missing item is in satisfied_under_decisions
       AND  every decision and assumption entering is of an ALLOWED class (§4)
```

Reported as **"provisional design"** — never "built", never "understood" for the items under decisions. New predicate
`PlanOutcome::provisional()`; `built()` remains false. The world is real, editable, saveable — it is the same entities
through the same transactions — but it carries its status (§5).

### C — Incomplete / unresolved design

```
design does NOT hold  (something open even under the provider's choices)
OR  construction selection Partial / Unsupported
OR  a request contradiction or an unresolved unit that blocks planning
```

No world. The current world is kept. The reasons name what is open, and which of them a person could settle by
saying it. This is today's refusal path, unchanged.

### D — Rejected design

```
design holds  BUT  an invariant I1–I7 fails
```

The design is complete and **wrong for the request**: a count the layout could not meet, a degraded understanding, a
solver hard constraint, a decision that would override a stated fact. No world; the current world is kept; the reason
names **which invariant**, so a person can tell "you left something open" (C) from "what NEXA designed contradicts what
you asked" (D).

Order of evaluation: I1 → I2 → I3 → I4 → I5 → I6 → evidence gate → design verdict → I7 → kind. Each failing invariant
is reported; the first decides the kind.

## 4. What may enter a provisional world

| class | allowed? | examples | recorded as |
|---|---|---|---|
| **decision among existing parts**, for a question the capability declares open | yes | which structural part realises a level; what a stated circulation part joins; which storey a room is on | `DesignDecision` + `design_decision` on the geometry it produced |
| **assumed part for a declared slot with a provider default** | yes | door, window, roof, staircase, slab under an unrealised level | entity origin `ProviderAssumption` + `assumption_id` + `depends_on_assumptions` |
| adding request-level content | **no** | a room nobody asked for; a fourth storey; a second staircase "for symmetry" | — refused as D |
| changing a stated count or a named part | **no** | — | — refused as D |
| a relation between two **stated** parts, for a question the capability declares open, where neither has a stated edge of that predicate | yes (I7 as corrected) | `structural_frame supports roof` when "what carries the roof" is an open question and the answer said nothing about it | `DesignDecision`, `provider_assumption` edge |
| a relation that **overrides** a stated edge of the same predicate on the same subject | **no** | `floors_2 supports roof_2` when the answer states `frame supports roof` | — refused as D (I7) |
| choosing a capability the request does not support | **no** | — | I2 |
| a default the request forbade ("no windows") | **no** | needs request negations (N8) | until then: not expressible, so not a case |

The test for "allowed" is mechanical: a decision's subject must be a part with **no stated relation of that predicate**,
and the relation kind must be one the capability lists as an open question; an assumption's part must fill a slot the
selected provider **declares**, and no stated part of that slot's role may exist. Both are already how `propose` and
`complete` behave; admission asserts them independently.

**The trace an allowed assumption must have** (corrected 2026-09-25): every assumed part traces
`Capability contract → declared slot → allowed role → provider default`. Structurally, `complete()` fills only ids that
are both in `provider->slots()` and in `gate.missing_ids`; `propose()` returns decisions over existing parts and cannot
add a slot, a part or a requirement. A provider therefore cannot manufacture a requirement and then satisfy it. An
assumption without that trace is not an assumption; it is a bug, and admission refuses it as D.

**Existence versus placement** (corrected 2026-09-25): the real answer's "3 decisions + 3 assumptions" (no pack) mixes two
different things and the contract keeps them apart.

| item | what it is | class | trace |
|---|---|---|---|
| "there is a door" | matter that exists only because the provider supplied it | assumption | slot `openings.door` → role Opening → default door |
| "this door is hosted by this wall" | the placement of that assumed door | not a separate decision — a **slot-declared** relation the default carries (`hosted_by` to the exterior wall), reported under the assumption it belongs to | the same slot's contract declares the host role |
| "this stated opening is hosted by this wall", when the answer named the opening but not its host | a choice among existing parts | decision | `Hosting` open question |
| "Floors realises level 2" | a choice among existing parts | decision | `Realisation` open question |
| "the staircase joins level 1 and 2" | placement of an assumed part | reported under the assumption `vertical_circulation` when the staircase is a default; a decision (`Circulation`) when the staircase is stated but unconnected | slot / open question |

So an assumed part's own hosting is not counted as a decision; a stated part's missing hosting is. *Today's
implementation still emits `circulation.connects/staircase` as a decision for the default staircase (its reason says it
is a default); this table is the specification, and the reclassification is deferred until an implementation or test
needs it — per the ruling not to refine further here.*

## 5. How it must be shown — the half that is not optional

| surface | evidence-backed | provisional |
|---|---|---|
| status line / reply | "Built …" | **"Provisional design — NEXA chose N things you did not specify and assumed M parts."** followed by the list, each with its alternatives |
| concept card banner | "Construction gate passed" | **"Provisional design"** in a distinct colour, never the built colour |
| parts tree | roles and materials | a glyph on every decided or assumed item; hover shows the decision id or assumption id and the alternatives |
| entity origin (saved with the world) | as today | `ProviderAssumption` on assumed parts; `design_decision` in the state of decided geometry — **survives save and reload** |
| world record | — | a world-level tag `kind = provisional` persisted with the world, with the decision and assumption ids, so a reloaded world knows what it is |
| the words "understood", "built", "as you asked" | allowed | **forbidden** for any item under decisions or assumptions |

Enabling rule: `AdmissionPolicy{ allow_provisional }` is **off by default**. It may be turned on for a surface only once
that surface renders every row above. The CLI can be first (it already prints the two verdicts); Studio when the
banner, the glyphs and the persisted tag exist.

## 6. Transitions

| from | event | to |
|---|---|---|
| B | the person confirms a decision ("yes, the floors are the slabs") | a **new** `realized_by` edge with `UserStated` provenance enters the understanding; the decision is simply no longer proposed on re-plan because a stated edge now exists. **The validator and the evidence gate then judge as they judge any fact** — confirmation is never hard-coded to mean PASS. → A only if the gate passes everything; otherwise still B, with fewer decisions |
| B | the person contradicts a decision ("use a lift, no staircase") | the decision is dropped and the assumed part removed (N8); if the design still holds → **B**, else → **C** |
| B | a later model pass states what was decided | the statement enters as `ModelHypothesis` **through the normal evidence rules** (validator, then gate), exactly as if the decision had never existed; nothing is upgraded, replaced or converted. If the gate then accepts it, the item moves to *by evidence* and the decision is no longer proposed; if the validator rejects it, the decision stands. Requires the model to have the vocabulary (v5 for `realized_by`; not today) |
| C | the person settles an open item | re-plan; → B or A |

*(Both B rows corrected 2026-09-25: the earlier wording made confirmation imply PASS and made a model statement
"replace" a decision. Neither is a transition of the decision; both are new facts with their own provenance that the
existing evidence machinery judges. The decision object itself never changes provenance — it is discarded on the
re-plan that finds the stated fact.)*

### The provenance flow, object by object

Sequence: provider chooses Floors → provisional world → user says "yes, Floors are the slabs" → later model says the
same → reload.

| step | object or edge that changes | provenance it carries | evidence gate |
|---|---|---|---|
| 1 provider chooses Floors | only `ProvisionalDesign.relations` gains `level_2 realized_by floors_2`; `ProvisionalDesign.decisions` gains `structure.realises-level/level_2`. The understanding graph and the plan are untouched (P4, P5) | `provider_assumption` | FAIL (support path missing) |
| 2 provisional world (proposal, not built today) | slab entities under `floors_2` are created, origin `GeneratedPiece`, state `design_decision = structure.realises-level/level_2`; world tag `kind = provisional` | the geometry names the decision; nothing in the world claims a fact | still FAIL — a world never feeds the gate |
| 3 user confirms | a **new** edge `level_2 realized_by floors_2` is added to the understanding graph (N8 path). The decision is not mutated; on re-plan `openRelationQuestions` sees the level realised and asks nothing, so `propose` emits no decision for it | `UserStated` on the new edge | the gate re-runs over the plan; the support path now closes through stated edges → that item is *by evidence*. The staircase item is still under a decision, so the gate as a whole still FAILS |
| 4 model later states it | a candidate edge with the same triple arrives from the reader; the graph keeps the **stronger** existing provenance (`UserStated` ≥ `ModelHypothesis`) and records nothing new. Had no user edge existed, the edge would enter as `ModelHypothesis` and be judged by validator + gate like any model relation | `ModelHypothesis` (or absorbed) | unchanged from step 3 |
| 5 reload | the understanding JSON round-trips the edge with its provenance (Q6d); the design is not in the understanding — it lives in `selection.json` and the world tag; entity origins and `design_decision` states persist | as saved | recomputed from the loaded graph: identical to step 3 |

The one thing that satisfies the evidence gate is a **graph relation with provenance other than
`provider_default`/`provider_assumption`**. A decision, a world entity, a tag or a confirmation UI action never does;
only the fact the confirmation produced.

## 7. Proof plan before any of it is enabled

| kind | fixture | expected |
|---|---|---|
| A | 8 × 6 with stated realisers and a stated stair connection | evidence PASS, `built()`, no assumptions listed |
| B | the real 7B answer, policy on | evidence FAIL, design holds, 3 decisions + 1 assumption enter, every one listed; `provisional()`, not `built()` |
| C | the real 7B answer with `propose` returning nothing (today) | refused, reasons name the open items |
| D | the real 7B answer with a bedroom count the layout cannot meet | design holds, I3 fails, refused **as D** with the invariant named |
| D | a design edge whose subject has a stated edge of that predicate | I7 fails, refused as D |
| persistence | a B world saved and reloaded | tag, origins and `design_decision` states intact; `provisional()` still true |
| the lie test | search every string the UI would show for a B world | "built", "understood", "as you asked" absent for decided items |

Each of these must fail when its condition is broken — the same mutation discipline as the rest of the work.

## 8. What this proposal does not decide

- Protocol v5 — left undecided by ruling; the current design creates honestly without it.
- Request negations ("no windows") — N8; until then a forbidden default is not expressible and is not a case here.
- Whether Studio's provisional rendering ships before or after N8 — a sequencing call, not a contract one.
