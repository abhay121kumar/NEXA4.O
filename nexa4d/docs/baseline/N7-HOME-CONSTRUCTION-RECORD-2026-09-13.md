# N7 — Home construction capability v1: checkpoint record

Date 2026-09-13. Objective (owner's programme, verbatim): create one complete, coarse but structurally coherent home.
Status: **exit gate NOT met (FAIL).** The engineering parts of N7 are built and tested; the acceptance evidence (three
clean 7B runs) fails the frozen home criteria the same way each time. Under the anti-loop rule the model-only
experiment stops being repeated - and the programme continues as N7A, which builds the capability the failures name
(§8, corrected 2026-09-13 evening).

## 1. Frozen input

- Prompt: `Create a small two-storey family home with a ground floor and a first floor.` (CATEGORY-LADDER-FROZEN-v2, sha256 `117c5d68…`).
- Model: the shippable 7B, `qwen2.5-7b-instruct-q4_k_m.gguf`, Apache-2.0, fingerprint `fnv1a64:a3392d785f213867`.
- Product configuration: no knowledge pack (none is configured for the product; see N4 §8).
- No prompt, schema or evaluator change between the three runs, nor since N2 (schemas v2) and N3 (world evaluator v2).

## 2. What N7 built (engineering, all tested)

- **The construction gate** (`IConstructionProvider::gate`, implemented by the storey envelope): completeness for the
  storeyed-dwelling scope is judged on what was UNDERSTOOD - foundation, storeys, exterior walls, door, windows, a
  staircase joining the storeys, roof, every opening hosted by a wall, a support path from the top storey to the
  foundation. An assumed door, window or roof never counts (G2). A capability without a gate never passes one (G4).
- `physical_system_completeness` is now settled by the gate for the chosen scope (PASS/FAIL), and `generation_status`
  is `GEOMETRY_BUILT` only when the gate passed and a plan was built; otherwise `CONCEPT_ONLY` (G1, G2).
- **The product wording follows the gate** (the one UI change the programme allows): "Done - your home is built" only
  when the gate passed; otherwise "Done - a coarse home concept is ready; structure and geometry remain incomplete",
  the acknowledgement names what is missing, the honesty badge says "the construction gate is not passed: missing …",
  the summary line says "coarse concept". The in-engine test `P10_9` now asserts the honest wording on the 3B fixture.
- Save and reload keep the semantic graph, the gate and the generation status, and build an equivalent generated world (G5).
- Stable lineage and regeneration from the plan exist since N3; provider assumptions are visible as origins and as
  plan assumptions; the solver (N6) keeps the arrangement consistent.
- Tests: `unit_construction_gate` 14 checks + 1 control; native 33 of 33 enabled; in-engine 22 of 22 (16:51);
  dependency checker 115 files, 0 violations.

## 3. The acceptance evidence (three clean 7B runs, 17:40 to 18:07)

`builds/bench/n7-20260913/` (`SHA256SUMS.txt`, 81 files: each run's understanding, all 14 raw request/response
transcripts per run, bench result, evaluator v2 report, world, selection, system plan, world-evaluator report).

| Run | Outline s | Total s | Frozen v2 | Construction gate | World evaluator |
|---|---|---|---|---|---|
| 1 | 75 | 450 | **8 of 14** | NOT PASSED | 8 of 8 applicable |
| 2 | 90 | 547 | **8 of 14** | NOT PASSED | 8 of 8 applicable |
| 3 | 73 | 457 | **8 of 14** | NOT PASSED | 8 of 8 applicable |

The same six criteria failed in every run: `essential_parts_present` (wall, door, window, staircase missing),
`relation_door_opens_through_wall`, `relation_window_opens_through_wall`, `load_path_first_reaches_foundation`,
`connects_staircase_ground_first`, `outline_within_target`. The gate's missing list was identical each time: door,
windows, staircase, hosted openings, support path.

What the 7B answered, three times: a framed house described by its construction materials - `foundation_2`,
`floor_joists`, `siding`, roof structure and covering (`roof_trusses`/`roof_sheathing`/`roof_deck`, `roofing_material`
/`shingles`), `flooring`, and in run 2 `studs`, `purlins`, `rafters` - plus the two storeys the sentence named. Never a
wall as a part, never a door, a window or a staircase; `first_floor connects ground_floor` instead of a stair;
`floor_joists supports first_floor` with nothing joining the joists to the foundation.

Everything NEXA does with those answers now holds: derivations, typed requirements, Supported selection by the storey
envelope, solver with every hard constraint satisfied, origins on every entity, world evaluator 8 of 8, and the
product says "a coarse concept is ready" - not "built".

## 4. Frozen expected outcome (the owner's exit gate)

| Gate | Result |
|---|---|
| Frozen home criteria 14/14 | **not met**: 8/14 on all three runs |
| Capability coverage PASS | met (Supported by storey-envelope on all three) |
| Physical completeness checked for the frozen scope | met: checked, and FAIL on all three |
| Zero unexplained generated entities | met (origin audit clean, world evaluator origin criteria pass) |
| No irrelevant capabilities | met (no operation authored by the model; typed requirements only) |
| Save/reload same semantic graph and equivalent generated world | met (G5) |
| The application says "coarse concept ready" unless the gate passes | met (P10_9 asserts it; statusLine) |
| Three clean 7B runs, at least two passing all semantic criteria | **not met**: 0 of 3 |

## 5. Causes, established (three, not one)

| Failing criterion | Primary cause | Stage that should have caught or supplied it |
|---|---|---|
| `essential_parts_present` (wall, door, window, staircase) | no operational structural knowledge; model-only decomposition | retrieval (no pack configured) and a grounded completeness analysis that does not exist |
| `relation_door_opens_through_wall`, `relation_window_opens_through_wall` | no structural/functional claim source; nothing requires an opening to be hosted | grounded completion, then graph-level structural validation |
| `connects_staircase_ground_first` | no knowledge that a multi-storey dwelling needs vertical circulation | grounded completion; the model was never asked the question |
| `load_path_first_reaches_foundation` | no knowledge that an upper storey's load must reach the foundation | graph-level support-path validation (N7A.5) |
| `outline_within_target` (73 to 90 s against 30 s) | **performance**, not knowledge: six sequential model passes on a CPU-only machine | the fast path (N7A.6 / N10) |

Detail on the measured runs: the only probed licensed source (Wikidata, CC0) knows "house" not "home", lists no
staircase and no relation, and is declared fit for part-whole knowledge only (N4). The 3B named a door and windows in
one run (N2, 10 of 14) and the 7B never did; neither ever named a staircase or a hosted opening. This is not a
protocol, parsing or repair defect: every answer parsed, validated and built. The claim-by-claim provenance of each
failure is `N7A1-FAILURE-PROVENANCE-2026-09-13.md`.

## 6. What the anti-loop rule forbids, and what it does not

Forbidden: another model-only trial of the same prompt, prompt tuning, a schema change to coax parts out of the model,
copying the frozen expectations into a runtime pack, changing the evaluator after seeing the result, UI polish, and any
other category. Running three identical trials after N4 had established that the product has no configured knowledge
pack could only reconfirm a known limitation; that is exactly the loop the rule exists to stop.

Not forbidden, and now the work: building the capability the failures name. The rule says stop repeating the
experiment, not stop the programme.

## 7. Retained raw evidence

`builds/bench/n7-20260913/` with `SHA256SUMS.txt` (81 files), `unit-construction-gate.json`, studio-check log and
automation index of 16:51. Earlier runs for comparison: N0 baseline (8 of 14 live), N2 (3B, 10 of 14), N4 (3B house
with the test-only pack: 8 parts kept from the source).

## 8. CORRECTED 2026-09-13 evening: this is not an owner decision, it is unfinished engineering

The first version of this section asked the owner to choose among four options. The owner's review rejected that
framing, and it was wrong:

- **N7 is not blocked by a decision.** It is blocked by an unfinished engineering capability: operational physical
  knowledge and a grounded completion stage. The anti-loop rule means stop repeating the same model-only experiment;
  it does not mean stop the programme.
- **The six failures do not share one cause.** Missing parts (wall, door, window, staircase) and missing relations
  (hosting, circulation, load path) are two different gaps in the same missing capability - no operational structural
  knowledge and no completion stage that asks for what knowledge says must exist. The 73 to 90 s outline is a third,
  separate cause: performance, which is N10's subject, not a knowledge failure.
- **Three of the four options were badly framed.** Wikidata cannot close N7 (it has no structural relations and no
  staircase; it stays a candidate part/taxonomy source only). Changing the frozen prompt would push physical
  decomposition back onto the person and is refused. Switching models at random does not establish a reliable backend.
  Approving "a structural source" is directionally right but must follow an engineering study, not precede it.
- **One more thing this record should have said:** running three identical model-only trials after N4 had already
  established that the product runs with no configured knowledge pack could only reconfirm a known limitation. The
  runs are kept as the frozen failure specimen; they were not a way to learn something new.

The work continues as **N7A - Operational Physical Knowledge and Grounded Completion**, on the existing 7B, with the
frozen prompt and the evaluators unchanged:

| Step | What it produces |
|---|---|
| N7A.1 | a claim-by-claim failure provenance report for all six N7 failures: for each required fact, whether the model, retrieval, the provider, the validator or a repair should have supplied it, and which stage is missing |
| N7A.2 | `SOURCE-QUALIFICATION-MATRIX-v1`: a read-only study of candidate sources (licence, redistribution, offline use, versioning, coverage by kind, applicability, known errors). No download or ingestion until it names legally usable sources |
| N7A.3 | a small runtime knowledge pack of general dwelling claims, built from qualified sources only, never from the frozen evaluator or its reference truth |
| N7A.4 | the grounded completion planner: applicable claims -> completeness analysis -> a bounded question to the model -> validation; unresolved requirements fail the gate rather than being silently assumed |
| N7A.5 | structural relation validation on the graph, before the envelope solver: hosted openings, circulation between storeys, a support path terminating at the foundation or ground, no inverted or cyclic support |
| N7A.6 | the fast path: retrieval and a minimal grounded outline before the six model passes, so the first honest concept does not wait on them |
| N7A.7 | the N7 acceptance rerun, only after the fixture-based tests pass: one 3B diagnostic, then three clean 7B trials, at least two at 14 of 14 |

No owner decision is needed until N7A.2 names concrete legal and technical alternatives.
