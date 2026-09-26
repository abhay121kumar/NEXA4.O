# The seven boundaries of a provisional design — confirmed, and two gaps corrected

Owner questions 1–7 of 2026-09-25 on the realisation slice. Two of them found real gaps, not wording: the candidate
ranking was sitting in the knowledge layer, and the design verdict reported a satisfied support path without saying
which link the provider supplied. Both corrected; every boundary now has a test that fails when it is crossed.

Status: **implemented, unit-tested, integrated (CLI, real 7B answer). Not product-accepted** — no live model run, no
Studio run, no constructed home. Admission is unchanged and still refuses the real answer.

## 1. Ranking is a provider POLICY, and knowledge ranks nothing (Q1)

Before: `openRelationQuestions` ordered candidates "carries a space first". That is a load fact, and ordering by it in
the knowledge layer was a back door to deriving constitution from support — exactly what had been ruled out.

Now:

| layer | does |
|---|---|
| knowledge (`Kind::Realisation`) | enumerates **every structural element, in the answer's order** — the role rule alone; ranks nothing |
| provider (`propose`) | applies **`storey-envelope realiser policy v1`**: prefer the element that carries the region's occupants, then one that carries the region, then answer order; never a part already serving as walls, foundation or roof. The policy is named **in the decision's reason**, with the alternatives it passed over and the candidates it would not consider |

On the real answer: 5 candidates − 3 excluded (Foundation, Roof, Walls) − 1 chosen (Floors) = **1 alternative
(Structural Frame)**, and the reason says so.

**Pinned 2026-09-25 (owner Q1).** The policy string itself now reads *"a preference of this provider for choosing
among valid candidates, asserting no physical fact"*, and the only thing it ever produces is a `provider_assumption`
edge in the provisional design — never a fact of any provenance. And what makes a part a **structural element** is
not NEXA's: the classification comes from the model's B3a `roles` answer (a generic enum whose description names a
chassis rail, a hull plate, a mast), from a person, or from a completion slot's declared role for a part the provider
supplied. NEXA's own derivations assign only `Level` (a part *named* as a storey, in the application layer, with
provenance `Derived` and a note). The relation layer and the validator contain no building vocabulary in code; the
`realized_by` spec's illustrative examples were made to span two domains (a storey's slab; a cabin's deck plate and
bulkhead) so they cannot read as a rule.

**Mutation** — policy removed, answer order decides: **9/59 fail** (both policy checks, and every geometry check that
depends on Floors owning the slabs). Knowledge checks and the design-holds verdict stay green, as they must: knowledge
is policy-independent, and any viable realiser makes the design hold.

## 2. A provider choice can never surface as a fact (Q2)

| where a downstream reader looks | what it finds |
|---|---|
| the understanding (`u.graph`, and its saved form via `toJson`) | **no** `realized_by`, **no** `connects` from the provider — `P4`, `G8` |
| the universal plan | `toJson` equal to a freshly computed plan — `P5` |
| the built relations | no provider edge — `P6` |
| the provisional design | every edge `provenance = provider_assumption`; every decision carries provider, version, revision, reason, alternatives — `P3`, `P2` |
| the slab a decision produced | its own state carries `design_decision = structure.realises-level/<level>` — `G7`; a slab from a **stated** realiser carries none — `Q6c` |
| the CLI | "Design decision: … (provisional)" and "true only under the provider's choices: …" |

No kind of fact — `UserStated`, `ModelHypothesis`, `RetrievedClaim`, `Derived` — is ever written from a decision. The
distinction is enforced by where the data lives, not by a label a reader could miss.

## 3. Protocol v5 is not necessary for creation (Q3)

What NEXA loses when `realized_by` stays design-stage: **nothing about the geometry, and nothing about honesty** — a
provisional decision with recorded alternatives is the correct representation of "nobody said". What is lost is only
provenance *precision* in one case: when the model would have known (it named the slabs) but has no word to say so, the
fact is born as a provider decision instead of a model hypothesis.

The path for a **stated** realisation already exists and is proven: the reader accepts `realized_by`, the writer emits
it, the validator types it, the planner honours a stated edge before any proposal, and `Q6d` shows a `UserStated` edge
surviving save and load with its provenance. The model itself cannot say it today (`realized_by` is not in the B2
enum), so v5 is what it would take for the **model** to be the author — a decision about provenance precision, not a
prerequisite for building.

## 4. Assumption ≠ decision (Q4)

| | adds matter? | what it is | recorded as |
|---|---|---|---|
| **ProviderAssumption** | yes | a part or piece that exists only because the provider supplied it — the default staircase, an assumed slab, an assumed door | entity origin `ProviderAssumption` + `assumption_id`; `depends_on_assumptions` |
| **DesignDecision** | no | a choice among parts that already exist — which part realises a level, what a circulation part joins | `ProvisionalDesign.decisions`; `depends_on_decisions`; the decision id on the geometry it produced |

The staircase is both, and is reported as both: it exists by assumption `vertical_circulation`; it joins level 1 and
level 2 by decision `circulation.connects/staircase`. A design-honoured realisation is **no longer written as an
assumption line** — it is a decision, and it adds no matter.

## 5. The verdict says what it is (Q5)

`DesignFeasibility` fields: `holds_under_decisions`, `satisfied_by_evidence`, `satisfied_under_decisions`, `unresolved`,
`depends_on_decisions`, `depends_on_assumptions`. The CLI line:

> Provisional design: **holds under 3 provider decision(s) and 1 provider assumption(s)**. This is not evidence-backed
> constructability: the evidence gate is NOT passed.
> true only under the provider's choices: staircase joining the storeys
> true only under the provider's choices: support path from the top storey to the foundation

## 6. A stated fact beats a provider default — automatically (Q6)

A precedence gap was found and closed: completion filled the circulation slot by **name** (`"staircase"`), so a
person's *lift* without a stated connection would have had a default staircase added beside it. A circulation slot is
now answered by **any** circulation part the answer has.

| case | result |
|---|---|
| `Q6a` lift stated, its connections stated | no default staircase; no decision; the storeys are joined **by evidence** |
| `Q6b` lift stated, connection not stated | no default staircase beside it; what the lift joins is **one decision about the lift**; evidence still says "not said to connect"; the design leans on no circulation assumption |
| `Q6c` realiser stated (the frame) where the policy prefers Floors | honoured as stated, no decision for that level, recorded `(user_stated)`; in the built world the frame owns the upper slab and it names **no** decision |
| `Q6d` stated realisation saved and loaded | edge and `UserStated` provenance intact |

Removing a default part on a later contradiction ("no staircase") is modification work (N8); the precedence rule it
will rely on is what these four cases pin now.

## 7. The support path is attributed, not absorbed (Q7)

Feasibility runs the gate **twice** — over the plan as it stands, and over a copy with the design's edges appended and
the provider's defaults counted — and the difference is the attribution:

| | on the real 7B answer |
|---|---|
| by evidence | foundation, 2 storeys, exterior walls, door, windows, roof, every opening hosted by a wall |
| **only under the provider's choices** | staircase joining the storeys; **support path from the top storey to the foundation** |
| unresolved | — |

The support path closes through `foundation_2 → structural_frame_2 → floors_2` — the model's chain — plus the one link
the provider supplied, `level_2 realized_by floors_2`. It is reported under the provider's choices, never as understood.
The test asserts the invariant rather than a fixed set: *by evidence* is exactly what the evidence gate itself reports
present, *under decisions* is exactly what it does not, and the assumptions leaned on are exactly the parts whose
provenance is `provider_default` — counted from the graph, not assumed.

## 8. Verification

| check | result |
|---|---|
| Native suites | **46/46 enabled**, `models_smoke` disabled |
| `unit_realisation` | **59/59**; policy-removed mutation **9/59 fail** (restored on a 12-compile-step rebuild) |
| Dependency checker | **127 files, 0 violations** |
| Studio editor build | **exit 0, 0 compile errors** |
| Footprint | 7 source files, +316 / −9, plus the test |

Preserved before the change: `builds/preserve/boundaries-102456/`.

**Corrected 2026-09-25, after verification.** I had predicted that without the knowledge pack the door and window would
become provider assumptions, then "observed" them by evidence with `NEXA_KNOWLEDGE_PACK=none` and reported the
contradiction as unresolved. The observation was the error: **the CLI did not read that variable at all** — it has its
own shipped-pack lookup and printed *"pack bot-0.3.2…, 24 candidates"* with the variable set. The CLI now honours the
variable exactly as the Studio composition does (`none` → no knowledge; a directory → that pack), and the genuine
no-pack run gives what the arithmetic said:

```
Knowledge: no pack was found beside the executable; completion will have no retrieved candidates.
Provisional design: holds under 3 provider decision(s) and 3 provider assumption(s).
  by evidence     : foundation, 2 storeys, exterior walls, roof
  under decisions : door, windows, staircase joining the storeys, every opening hosted by a wall, support path ...
  assumptions     : door, window, staircase
```

So with the pack, the openings are **retrieved** facts and sit under evidence; without it they are **assumed** parts and
the verdict says so. The tests compute the assumption set from the graph rather than asserting a number, which is
why they held either way — but the record must not carry an "unresolved" that a two-line check would have settled.

## 9. What this does NOT establish

- No live run, no Studio run, no screenshot, no home. Admission refuses the real answer, correctly.
- Whether a design that **holds under decisions** may be admitted as a provisional world remains your decision; this
  slice makes the two verdicts and their attribution visible and leaves admission on the evidence side.
- Protocol v5 (the model authoring `realized_by`) is a provenance-precision decision, argued in §3, not made here.
