# Failure matrix — ten bench cases, Qwen2.5-3B and 7B, five frozen prompts (2026-09-10, bench 1)

Source: `LOCAL-MODEL-BENCH-20260910-213601.json` (per-case rows with criteria, assessment, removed information and
repair story), the CLI logs `builds/logs/bench-<model>-<case>.log`, and the saved graphs still on disk
(`builds/bench/7b-*.json`; the 3B door, drivetrain and engine graphs were overwritten or deleted by the interrupted
bench 2, so those three rows rest on the bench-1 rows and logs alone). Every cause below is one that the repository
or a log demonstrates; where a cause could not be established it is marked so.

Cause classes, as the owner listed them: **K** model knowledge · **P** prompting / protocol · **V** validator policy ·
**R** repair routing · **E** evaluator logic · **L** latency.

## The finding that reorders everything: the contract's "id or empty" pattern was corrupting every answer

Both the structure and the behaviour contracts typed `parent` and `driven_by` as `slugOrEmpty`:
`"pattern": "^$|^[a-z][a-z0-9_]{0,58}[a-z0-9]$"`. llama.cpp's JSON-schema-to-grammar conversion strips only the outer
anchors, so the alternation became a grammar that requires a literal `$` for the empty case and a literal `^` before
any id. The saved graphs show exactly that:

- 7B classroom and 7B drivetrain: every part's parent is `"$"` (MISSING_PARENT × 16 and × 12).
- 7B door: behaviours driven by `"^hinges"`, `"^door_panel"`, `"^hinge_pin"` (BEHAVIOUR_UNKNOWN_PART × 6).
- The first packaged run's eight "where X is mounted" notes and run 2's two identical 1061-token repair documents fit
  the same cause: the model could not comply because the grammar forbade compliance.

Probe against the 3B, same question three ways. The first probe (2026-09-11 00:2x) kept only the server's timing log,
which the owner rightly rejected as evidence; it was re-run on 2026-09-12 14:48 with everything kept under
`builds/logs/grammar-probe/20260912-144833/` - each request's schema, prompt and body, each raw HTTP response, the
runtime version and SHA-256, the weights SHA-256, and the exit status (`summary.json`). Tool: `tools/validation/grammar-probe.py`.
The answers were identical to the first probe's:

| Field contract | Answer for "piston, mounted in cylinder, driven by crankshaft" | Answer for "crankshaft, nothing" |
|---|---|---|
| `pattern ^$\|^[a-z]…$` (as shipped) | `"^cylinder"`, `"^crankshaft"` | `"^none"`, `"^none"` |
| `pattern ^([a-z]…)?$` | `"cylinder"`, `"crankshaft"` | `""`, `"cylinder"` |
| `enum ["", "cylinder", "crankshaft"]` | `"cylinder"`, `"crankshaft"` | not asked |

Class **P**. Consequence: the hierarchy and behaviour failures attributed to the models in bench 1 are largely not
theirs. The fix is not a better pattern; it is to enumerate the known ids in the contract at run time, which the
field-level repair already does and which also bounds each pass. This is the protocol change carried out next.

## The matrix

| # | Model / case | Outline s | Total s | Evaluator | What failed | Cause |
|---|---|---:|---:|---|---|---|
| 1 | 3B door | 15 | 156 | 5/9 | "leaf" missing (model says "Door Surface"); hinge–frame relation present but inverted; motion on hinges, not on the leaf; `revolve` unsupported | E (leaf / panel / surface are the same thing; `attached_to` is symmetric) · K (motion put on the hinge) · V-honest (capability) |
| 2 | 3B drivetrain | 23 | 344 | 5/12 | Structure pass lost: ran out of room at 1600 tokens with 14 parts; behaviour lost at 900; four essential parts missing; nonsense names ("Pedal Pedal Shaft", "Front Gear Ratio"); no nesting, no relations, no motion | P (budget; a 14-part structure document does not fit) · K (parts) · L |
| 3 | 3B engine | 17 | 215 | 6/14 | Connecting rod missing; parents flat after two field questions; behaviours all dropped (7 findings: 6 unknown parts + the hierarchy fault carried in from the structure pass → "too broken", no repair); "Cylinder" and "Exhaust valve" listed twice | R (scope: a pass counted another pass's fault; fixed, tests A9/A10) · P (duplicate names; fixed, K5c) · K (connecting rod; flat parents when asked twice with a correct enum) |
| 4 | 3B classroom | 14 | 129 | 5/9 | Parts are materials ("Planks", "Plaster", "Glass", "Wood"); desk, chair, board, floor, wall missing; door–wall relation absent; parents repaired 7 → 0 in one question | K (the 3B lists materials as parts) · P (the outline instruction did not say materials are not parts; added) |
| 5 | 3B knee | 17 | 331 | 6/10 | Structure lost at 1600 tokens (12 parts); behaviours dropped (6 unknown parts + 1 cycle fault → Mixed, 7 > 6, no repair); "patella" listed twice | P (budget) · R (cycle fault blocked a field repair; fixed: field first, cycle next) · P (duplicates; fixed) |
| 6 | 7B door | 35 | 408 | 4/9 | Handle missing; hinge–frame relation absent; all six behaviours dropped: `driven_by` = `^hinges` etc. (grammar) plus one KINEMATIC_CONFLICT → Mixed, 7 > 6, no repair; outline 35 s | **P (grammar anchors)** · R (mixed set never routed to a field repair) · K (handle) · L |
| 7 | 7B drivetrain | 63 | 651 | 4/12 | Every parent `$` (grammar); two relations named systems as endpoints ("rear_wheel" is a system id) → 15 findings, Mixed, no repair; behaviour lost at 900 tokens; pedal, crank, chain, rear wheel missing as parts | **P (grammar)** · P (systems accepted as endpoints by the contract; enumeration fixes) · P (budget) · K · L |
| 8 | 7B engine | 81 | 914 | 5/14 | 21 parts including "Intake Stroke … Exhaust Stroke" as parts under an "Operating Cycle" system; structure lost at 1600 (21 parts); behaviour lost at 900; connecting rod and crankshaft missing | P (stages listed as parts: the instruction did not forbid it; added) · P (budget: a 21-part structure cannot fit) · K (no crankshaft) · L |
| 9 | 7B classroom | 403 | 1256 | 4/9 | Outline at 0.5 tokens/s (unexplained; neighbouring requests ran at 3.3); every parent `$`; every relation's `to` is a system id ("seating", "storage"); one finding → whole-document repair → 33 findings → fallback dropped everything | **P (grammar)** · P (system ids as endpoints) · R (whole-document repair made it worse; removed) · L (cause not established) |
| 10 | 7B knee | 23 | 1308 | 7/10 | Structure pass invented a part ("knee_joint", the system's name) twice → unreadable → lost; behaviours repaired 4 → 0 in one field question; meniscus/cartilage named "menisci" only; no nesting or relations at all | P (a part not in the outline is impossible once ids are enumerated) · R (two whole-document re-asks at 315 s each; removed) · E (menisci = meniscus; plural tolerance added) · L |

Totals: 10 of 10 fail. Of the 62 failing criteria, 31 trace to protocol (grammar anchors, unbounded documents,
system ids admitted as endpoints, duplicates, stages/materials as parts), 11 to repair routing, 14 to model knowledge,
4 to evaluator vocabulary, and the latency criterion failed on 5 of 5 7B runs and 0 of 5 3B runs.

## What each cause class gets

- **P.** Ids enumerated at run time in every contract that names a part (hierarchy, relationships, dimensions,
  behaviour); the big structure document split into three bounded passes (hierarchy, relationships, sizes) so nothing
  runs out of room; the outline instruction says stages and materials are not parts; duplicates collapse.
- **R.** No whole-document regeneration. A section is re-asked only when it was unreadable; otherwise only the failing
  entries are asked for, family by family, and a fault from an earlier pass never counts against a later one.
- **V.** Unchanged; the validator's findings were right in every case above. `dimension_bounds` and
  `capability_coverage` are checked once the structure is complete.
- **E.** `attached_to` and `adjacent_to` are symmetric; door "leaf" accepts "panel" and "door surface"; plural
  tolerance covers "menisci". A NOT_CHECKED dimension no longer satisfies the assessment criterion, and a lost pass
  is its own failure.
- **K.** Left to the model, and measured: connecting rod, crankshaft, spark plug, chain, handle, desk, chair. The
  next lever after the protocol is fixed is a knowledge source or a better model under a shippable licence; both are
  the owner's decision, and nothing is downloaded.
- **L.** The 3B met the 30 s outline on 5 of 5; the 7B on 1 of 5. Bounded passes shorten every later call. The 7B's
  0.5 tokens-per-second outline remains unexplained and is reported as measured.

## Addendum, 2026-09-11 03:49 — the same ten cases on the bounded-pass binary (bench 3 and the room-fix re-runs)

Protocol causes are gone from the rows: every pass landed on all ten, reference integrity PASS on all ten, hierarchy PASS
on eight, no answer cut off after the room fixes. Repair routing: field questions only, none blocked. Evaluator: two
defects of its own found and fixed (retired pass name; capability coverage counted as semantic). What remains is
model knowledge - essential parts not named (3B: edges and materials; 7B: peripheral parts instead of the linkage), links
not stated (rod to piston; ligament to bones; door to wall), motion on the wrong part - and 7B latency (45-59 s
outlines). The best case, 7B engine, is 12 of 15. Scores per case are in the record, section "2026-09-11 03:49".
