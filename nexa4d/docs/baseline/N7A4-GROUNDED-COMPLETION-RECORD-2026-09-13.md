# N7A.4 — Grounded semantic completion

Date 2026-09-13, night. Ordered by the owner: *"After that, build the candidate pack and grounded-completion stage."*
This record covers the completion stage, and it also switches the pack on, which the pack record deliberately left
undone.

## 1. What was wrong

A capability needs things of an understanding. The storeyed-envelope provider needs something that encloses, a way in,
light, something over the top, something carrying the load to the ground, and a way up when there is more than one
level. Until now nothing tried to meet those needs. The gate failed, the run ended with a coarse concept, and the
record said what was missing but nothing acted on it.

Worse, the needs were **buried in the gate's code**. Nothing could read them, so nothing could fill them.

## 2. What was built

### Slots: the needs, declared as data

`CompletionSlot` in `libs/planning/.../capability.hpp`, returned by `IConstructionProvider::slots()`. Each slot names
the need, the default the provider will assume, and — this is the part that matters — **its basis**: why NEXA requires
it, stated as NEXA's own rule. The vertical-circulation slot reads, in the shipped code:

> NEXA provider policy: a level a person is meant to use, above the level they enter on, needs a connection to it.
> This is NEXA's rule. No source consulted states it, and the staircase below is this provider's default, not a fact.

That is the N7A.2R correction made operational. The staircase is not a retrieved fact and never claims to be.

### The ladder of provenance

`libs/application/.../completion.hpp`. For each unmet need, in order:

| | Filling | Counts as understood? |
|---|---|---|
| 1 | the person's own sentence named it | yes |
| 2 | a part in the answer already answers to it | yes |
| 3 | **recovered**: the model named it as a system and the representation had nowhere to put it | yes |
| 4 | **retrieved**: a licensed source proposes it, and the claim id is stamped on the part | yes |
| 5 | **provider default**: nothing filled it, so NEXA assumed one | **no** |
| 6 | unresolved: nothing filled it and the capability has no default | no |

Step 3 recovers a thing the answer names as a system but never lists as a part. All three 7B runs named **Walls** as a
system and put only `siding` under it. Completion reads the model's own answer and recovers the wall from it, asserting
nothing new.

**Corrected 2026-09-18:** this paragraph used to say pass A2's rule meant a system "could never become a wall". That is
false - the same answers name *Foundation* as a part under the *Foundation* system. The model simply chose material
words over part words. See the correction on N7A.1.

### Placement

A part NEXA adds has to be somewhere. A slot may declare what must hold it — the envelope's `access` and
`daylight_opening` slots are `hosted_by` its `enclosure` — and completion then places the part it added and records
that as **NEXA's own** `derived` relation, saying so in words: *"NEXA added 'door' and placed it in 'wall'; the answer
did not say where it goes."*

The limit is strict and tested: such a relation always touches a part completion itself added. Completion never puts a
relation between two parts the answer already had. Those are the model's to state, and a floating opening the model
itself stated is still a real failure.

Step 5 is the one that has to be kept honest. A defaulted part is marked `provider_default`, and the gate now refuses
to count any part with that provenance. So NEXA can raise a coarse thing with an assumed staircase in it, and the gate
still reports the staircase as missing. **Completion cannot buy a pass.**

### Switching the pack on

The CLI now finds `assets/knowledge/dwelling-candidates-20260913` beside the executable or above it, so NEXA uses the
knowledge it ships with. `NEXA_KNOWLEDGE_PACK` overrides it, and `NEXA_KNOWLEDGE_PACK=none` turns knowledge off for a
comparison run. Because the pack raises no expectations (N7A.2R), switching it on cannot make a gate pass; it only
stops the model from answering unaided.

### Where it runs

`WorldPlanningService::planWithCompletion()`: plan, ask the chosen capability what it needs and what is unmet, fill,
then plan the completed understanding once more. **One round, never a loop.** The CLI prints every outcome, so a person
reading the terminal sees exactly what was filled, from where, and what NEXA assumed on its own.

## 3. What the three real 7B runs now do

Measured on the saved answers, with no model rerun:

| Need | Before | After, and from where |
|---|---|---|
| enclosure | missing | filled, **recovered** from the model's own "Walls" system |
| access | missing | filled, **retrieved** from Wikidata, claim id on the part |
| daylight opening | missing | filled, **retrieved** |
| vertical circulation | missing | **assumed**: NEXA's default staircase, and the gate still reports it missing |
| every opening hosted by a wall | missing | satisfied, because completion placed the openings it added |
| support path to the foundation | missing | **still missing**, and deliberately so |

Through the product's own `nexa build`, the gate went from six unmet requirements to two. It still does not pass, and
that is the correct result:

- the staircase is NEXA's assumption, and an assumed staircase is not a staircase the understanding had;
- the load path is **not** derived. Knowing that a foundation carries load does not establish that this design's load
  reaches it. The owner's review separated load-path knowledge from structural verification, and completion respects
  that: it will not assert a support chain nobody established.

## 4. Tests

`tests/unit/completion_tests.cpp`, run as `unit_completion`, over the three unaltered 7B fixtures.

| Test | What it holds |
|---|---|
| `C1` | the raw answer misses the enclosure, the way in and the light |
| `C2` | the walls are recovered from the model's own answer, with `derived` provenance |
| `C3` | the way in is added as `retrieved_reference`, carrying its claim id |
| `C4` | the circulation is assumed, and says in its own words that it is NEXA's assumption |
| `C5` | **completion fills what it can and the assumed stair does not pass the gate** |
| `C6` | completion only adds, and every relation it makes touches a part it added itself |
| `C7` | with no knowledge store at all, the walls are still recovered and the door becomes an assumption |
| controls | no missing slots changes nothing; a provider default never satisfies a gate |

## 5. What is still not done

- The **completion request to the model** — asking the model to fill a need, showing it the candidates — is not built.
  Today a need the answer and the sources cannot meet goes straight to the provider default. That is the honest
  behaviour, but a model round trip would fill more needs with better provenance.
- **No model has been rerun.** Everything here is measured on the saved 7B answers, per the rule that a new trial waits
  until the fixture path is different. It now is, so a rerun is the next thing that would tell us something new.
- **Latency is untouched and uncredited.** It remains the separate N7P track, as the owner instructed.

## 6. A cost this change introduced, and what was done about it

Adding completion to the planning service tipped `apps/cli/nexa_cli.cpp` over an optimiser cliff. That one translation
unit includes every header-only module NEXA has, and at `-O3` GCC began inlining planning, completion, synthesis and
the providers into a handful of command functions: it went from about a minute to **over fifteen minutes**, with a
single compiler process at 1.6 GB. Measured, not guessed — one process, named, still accumulating CPU.

The CLI waits on files, a model and a person, so its own optimisation level buys nothing measurable. It is now compiled
at `-O1`, with the reason written above the line in `apps/cli/CMakeLists.txt`. **Every library keeps `-O3`.** Nothing
about the product's speed changes, and this is not latency work — latency remains the separate N7P track.
