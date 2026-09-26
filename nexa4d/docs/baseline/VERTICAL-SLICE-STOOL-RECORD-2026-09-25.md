# The second-category vertical slice: a stool through the home's path

Owner ruling 2026-09-25: move toward the target vision; finish the smallest end-to-end slice - request → understanding
→ grounded physical graph → generic planning → provider design where necessary → world → modification → re-plan - and
prove the architecture generalises beyond the storey envelope.

Status: **implemented, unit-tested (37 checks, mutation-proved), integrated in the CLI. Not product-accepted**: no
live model run, no Studio run, no picture. The fixture is authored, not a model's; the stool prompt is not frozen.

## 1. What the inventory exposed before any code

| stage | for the home | for anything else, on 2026-09-25 morning |
|---|---|---|
| planning | generic requirements from roles and relations | same - nothing to do |
| selection | storey-envelope | `primitive-concept` (in the standard registry) |
| evidence gate | the envelope's | **none declared** → the default gate says "declares no completeness gate" and never passes → admission refuses every non-storey thing **by construction** (pinned as G4 in the gate tests) |
| modification | — | only `Conversation` on the **world** (resize an entity); nothing changed the **understanding**, so "modification → re-plan" did not exist as a path |
| a person's size | — | the validator rejected **every** `user_stated` dimension as "which a model cannot know" - it assumed all sizes are the model's |

So the slice is not a stool feature. It is three generic gaps: a gate for the lowest capability, an amendment path on
the understanding, and a way for a person's number to be told apart from a model's.

## 2. What was built (no stool word anywhere on the path)

| piece | file | what it does |
|---|---|---|
| gate for the primitive concept | `creation/primitive_concept.hpp` `gate()` | scope *"coarse arrangement of sized, connected parts"*: at least one part; a size for every part (a `provider_default` is not one); when there is more than one part, how each joins the rest (a parent or a relation). No slots: a size has no default *part*, so it is an open item a person settles by saying it |
| support placement | same, `build()` | `A supports B` → B sits on A's top, centred (fixed point, so chains stack in any order); a **counted** part becomes a container with one `understood.piece` per instance, origin `GeneratedPiece`, spread under the footprint of what it supports |
| round bounds | `world/geometry_query.hpp` `ownBounds` | cylinder / sphere / torus enclosed by their box (conservative AABB; a cylinder stands along its own z) |
| a sourced size | `knowledge/graph.hpp` `PhysicalDimension::source` | who stated the number when it was not the model; saved and loaded |
| the validator's rule, sharpened | `knowledge/validator.hpp` | `ESTIMATE_PRESENTED_AS_FACT` fires for `user_stated`/`retrieved` sizes **without a source**. The model's reader never sets one, so the model still cannot dress an estimate as fact; a person's amendment can be a fact |
| amendment of the understanding | `application/understanding_amendment.hpp` | a sentence → one dimension on one part, replacing the same measure family. **A person states a size (`user_stated`, source = the sentence); NEXA derives a size from a relation to a previous one (`derived`, with a note)**. Refuses a part it does not have, a change to the picture (colour), and a relative change with nothing to change from |
| CLI | `nexa amend <graph> "<sentence>" <graph-out> [world]` | amends, revalidates, saves a new understanding file, and plans/builds from it through the same `buildLoaded` as `nexa build` |

Measure binding is geometric, not object knowledge: "across" on a round part is its diameter; on a box it is width.

## 3. The path, on the fixture, as the CLI prints it

```
nexa build  stool-four-legs-fixture.json  world.json          (NEXA_KNOWLEDGE_PACK=none)
construction: Supported - primitive-concept ...
construction gate (coarse arrangement of sized, connected parts): NOT PASSED
  present: a size for 'seat' (diameter 0.320 m, estimated)
  present: how 'seat' joins the rest / how 'legs' joins the rest
  missing: no size is known for 'legs'; say how big it is, for example: make the legs 40 cm long
Construction is incomplete. ... The current world has been kept.                       exit 1

nexa amend  stool-four-legs-fixture.json  "make the legs 42 cm long"  amended.json  world.json
The length of the legs is now 0.420 m (stated). The thing will be planned again from this.
  legs.length = 0.420000 m, provenance user_stated
construction gate (...): PASSED
  present: a size for 'legs' (length 0.420 m, user_stated)
Your wooden stool reached GEOMETRY_GENERATED: ... not simulated, not checked against a reference and not engineering-verified.
wooden stool / Structure / seat / legs / legs 1 of 4 .. legs 4 of 4
Built 8 entities ...                                                                        exit 0
```

No decision, no assumption: `design` empty, `depends_on_assumptions` empty, completion filled nothing. The gate
passed on the person's fact, not on a default.

## 4. Proof: `unit_vertical_slice`, 37 checks

| group | what is pinned |
|---|---|
| S1 | the product loader reads the fixture; the anchor reads head "stool" and count `legs = 4`; validation passes |
| S2 | requirements are only `concept.part-entity`, `assembly.hierarchy`, `relation-adjustment`; no storey-stack, space-layout, host-opening, wall-run; envelope "not considered"; primitive-concept **Supported** |
| S3–S4 | gate refuses naming `'legs'` and `size:legs`; seat size and both joins present; `design.empty()`, no assumptions, feasibility `unresolved` names legs; admission refuses; completion filled nothing; status line is the concept wording |
| S5 | "make the legs 42 cm long" → `legs.length = 0.42`, `user_stated`, source quotes the sentence; nothing else changed; survives save/load; validator accepts it; **the same size with its source blanked is caught** as `ESTIMATE_PRESENTED_AS_FACT` |
| S6 | re-plan revision 2: gate passes with `length 0.420 m, user_stated`; admission accepts; `built()`; still no decision or assumption; status line says GEOMETRY_GENERATED and "not engineering-verified" |
| S7 | world: seat, legs container, four pieces `legs 1 of 4 .. 4 of 4`; origins: root `UserStated`, seat and legs `ModelHypothesis`, pieces `GeneratedPiece` for `legs` at revision 2, **zero** `ProviderAssumption`/`ProviderDefault` |
| S8 | seat AABB 0.32 × 0.32 × 0.03; every leg 0.42 tall; **the seat rests on every leg** (AABB adjacency, bearing ≥ 1e-4 m²); every leg centre within the seat's footprint; the container owns no solid and `occupancy` finds 4 leaves; same understanding → same world twice |
| S9 | "make the seat 40 cm across" replaces the *estimated* diameter with a *stated* one (still 2 seat sizes); re-plan revision 3; seat 0.40; legs still rest on it and moved outward with it (0.128 → 0.160 m reach); pieces carry revision 3 |
| S10 | "make the backrest 30 cm tall" → refused, understanding unchanged; "paint the seat black" → refused as a change to the picture |
| S11 | "make the legs longer by 5 cm" → 0.47 `derived` with a note quoting the sentence; "make the legs longer" with no length known → refused, says what to say |

Also changed: `construction_gate_tests` G4 now uses a test-local gateless provider for "a capability without a gate
never passes one", and adds "the primitive concept refuses an unsized part **by its own gate**" (missing names the
piston's size, not "completeness gate").

### Mutation run (all three at once, attributed by name)

| mutant | went red | stayed green (must) |
|---|---|---|
| A gate always passes | G4-new; S3 ×2; S4 admission, status line | S1, S2 |
| B support placement off | S8 rests-on, footprint; S9 re-plan, legs-follow (reach 0.85 → 0.88: on the ring, not under the seat) | S8 sizes, S7 count |
| C the person's size recorded as `model_inferred` | S5 ×4; S6 gate wording; S9 replace | S10, S11 |

14 of 37 red, every one by the mutation that owns it; nothing red that should not be. The validator's source rule
needs no separate mutant: S5 holds *both* "a sourced size is accepted" and "the same size unsourced is caught", and no
implementation passes both unless it distinguishes by source.

## 5. Verification

| check | result |
|---|---|
| native suites | 47/47 (46 previous + `unit_vertical_slice`), `models_smoke` disabled |
| dependency checker | 128 files, 0 violations |
| CLI on the fixture | refusal, then amend + build, as in §3; world at `builds/tmp/slice/stool-world.json` |
| Studio | **not built, not run** in this slice (no Studio source touched) |

## 6. What this does NOT establish, and the corrections it forced

- Not a recognisable stool by the owner's standard: no engine picture was taken. The numbers say seat-on-four-legs;
  nobody has looked.
- Not a model's answer: the fixture is authored in a model's shape. One live run of the stool prompt is the next
  proof, after the prompt is frozen in the ladder file.
- Not Studio: `amend` exists in the CLI only. The Studio panel still modifies the world, not the understanding.
- The primitive concept's placement is still coarse: only `supports` (and the older slides_in/contains/rotates_about/
  above/below) place anything; `attached_to` does not. A leg's thickness is a coarse default and is said so.
- Corrections during the work: the first G4 rewrite forgot the mechanism-role requirement (Unsupported, not Partial) -
  fixed by declaring a degraded kind on the test provider; the status-line check compared against lower-case text.
  Both were test errors, found by reading the log, not by rerunning.
