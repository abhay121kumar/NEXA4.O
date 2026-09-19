# N7A diagnostic run — the frozen home, with the pack on

Date 2026-09-13, 22:02 to 22:17. **One** run of the **frozen** home prompt, on the **same** 7B, scored by the
**same** frozen evaluator. The prompt, the pass contracts, the schemas, the evaluator and the model are unchanged from
the three N7 runs of the afternoon. The only differences are the N7A work: NEXA ships and uses a candidate knowledge
pack, a system may be a physical aggregate, and the chosen capability's needs are completed with provenance.

Evidence: `builds/bench/n7a-diag-20260913/` with `SHA256SUMS.txt`, every raw request and response kept.

## 1. The result

| | N7, three runs, afternoon | This run |
|---|---|---|
| Frozen evaluator | **8 / 14** each time | **10 / 14** |
| Construction gate requirements unmet | 6 | **1** |
| Outline latency | 75 s | **165 s** |

### What started passing

| Criterion | Before | Now |
|---|---|---|
| `essential_parts_present` | missing wall, door, window, staircase | **all 8 present** |
| `connects_staircase_ground_first` | missing | **stairs between ground_floor and first_floor** |

### What still fails

| Criterion | Why |
|---|---|
| `relation_door_opens_through_wall` | the model hangs the door under the wall but never says it opens through it |
| `relation_window_opens_through_wall` | the same |
| `load_path_first_reaches_foundation` | the supports chain from the first floor visits only itself |
| `outline_within_target` | 165 s against a 30 s target — **worse than before**, see §3 |

The construction gate now reports exactly one thing missing: *every opening hosted by a wall (not said to open through
a wall: Windows, Doors)*. It is the same fact the evaluator is failing on, from the other side.

## 2. Why it improved, traced through the transcripts

Pass A1 returned **the identical five systems as every earlier run** — Foundation, Structural Frame, Roof, Walls,
Floors. Nothing about the model changed.

Pass A2 is where it diverged. With the pack on, the model was shown the candidate components and answered with
**Walls, Windows, Doors and Stairs as parts** — the four things every previous run lacked. It had them available all
along; nothing had put them in front of it.

That is the honest account of the gain: **this is retrieval helping the model answer, not NEXA answering for it.**
Every one of those parts was selected by the model, and the completion stage had nothing left to fill in this run.

## 3. The cost, stated plainly

**Latency got worse, and this work caused it.** The outline went from 75 s to 165 s, against a 30 s target. The chain
is direct: more candidates in front of the model produced more parts (8 → 20), and more parts make every later pass
longer, because the token budgets scale per part. The whole run took about fifteen minutes against about eight.

This belongs to the separate **N7P** track, by the owner's instruction, and none of the improvement above may be
credited to it. It is recorded here because this work is its cause.

Two contributing defects were found in the candidate list the model was shown, both in the transcript:

- **Duplicates.** Sixty-seven lines in which `window`, `door` and `roof` each appeared three times and `wall` twice.
  Fixed: `candidatesText` now lists a thing once.
- **Noise with a consequence.** The list carried `basement` and `attic`, and the model made them levels, so the gate
  now reports **4 storeys** for a two-storey house. It also picked up `majlis`. The list is Wikidata's inheritance
  chain and also contains `quark or lepton`, `intellectual property` and `title`. Not fixed here: ranking or capping
  the list changes what the model is shown, and that deserves its own measured step rather than being folded in.

## 4. What this run does and does not establish

- It **does** establish that the knowledge path changes the model's own answer on the frozen prompt, measured by an
  evaluator nobody touched.
- It is **one run**. The three N7 runs were identical to each other, so the path is stable, but one sample is not three.
- It does **not** mean the home is built. The gate did not pass, the status is `SEMANTIC_OUTLINE`, and nothing has been
  looked at in the engine.
- The remaining failures are all **relations**, not parts: the model names the pieces and does not say how two of them
  meet. That is the next thing to work on, and it is a different problem from the one this stretch solved.
