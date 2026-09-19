> **CORRECTION, 2026-09-18.** This record repeats N7A.1's claim that pass A2's rule blocked the wall. It did not: in
> every run the model named *Foundation* as a part under the *Foundation* system, and chose *Siding* under *Walls*
> freely. The model never proposed a wall, so nothing was lost to a rule. The repair below is still useful - a system
> named as a thing with only a surface under it is a gap worth naming - but it is a weaker finding than stated, and on
> the 22:02 run it did not fire: every system was already `materialized`. See the correction on N7A.1.

# Representation repair — a system may be a physical aggregate

Date 2026-09-13, evening. Ordered by the owner immediately after N7A.2R: *"Then repair the system/assembly/part
representation exposed by the 7B outputs."*

## 1. What the 7B outputs exposed

All three clean 7B runs of the frozen home prompt answered pass A1 with the same five systems:

| | |
|---|---|
| Systems | Foundation, Structural Frame, Roof, **Walls**, Floors |
| Parts under **Walls** | `siding` — and nothing else, in every run |

The only thing the model put under **Walls** was a covering. The understanding ended with no wall in it, the
construction gate reported no exterior walls, and nothing in the record said why.

**Why, corrected.** This section used to blame pass A2's rule *"A system is never a part"*. That is refuted by the same
files: under **Foundation** the model wrote a part called **Foundation** (NEXA's id uniquifier made it `foundation_2`),
so it was not following that rule at all. It chose *Siding* under Walls freely, and *Roof Trusses* under Roof. Left to
itself the 7B lists the materials a builder orders rather than the parts a person names, and it never proposed a wall.

What is still worth recording, and what this repair is for: a system sometimes became a thing and sometimes did not,
and **nothing wrote down which**. `Roof` produced a roof; `Walls` produced only a covering. That difference was
invisible.

## 2. The repair

A system now carries what it turned out to **be**, in `PhysicalSystem` (`libs/knowledge/.../graph.hpp`):

| State | Meaning |
|---|---|
| `not_physical` | a functional grouping. It organises parts and is not a thing itself |
| `materialized` | a physical aggregate whose parts include the thing itself |
| `unmaterialized` | **a physical aggregate with nothing under it that is the thing** — the gap |

with `note` (why, in ordinary words) and `materialised_by` (the part ids that make it real). `classifySystems()` in the
new `libs/knowledge/.../materialization.hpp` sets them. `nodesOf()` gives one tree — subject, then systems as
`System` or `Assembly`, then parts — so nothing downstream has to know that systems and parts are two vectors, and an
unmaterialized aggregate is visible as a **node** rather than as an absence.

### The rules, and why they are generic

No rule names a building, a wall or a house. The two that carry the weight are:

1. **A part that answers to the system's own name makes the aggregate real.** Digits are ignored, so `foundation_2`
   answers to *Foundation*. This is the model's own workaround, read as the signal it is.
2. **A system whose parts are all surfaces is unmaterialized.** A surface is a covering *of* something; if nothing
   under the system is the thing being covered, the thing is missing. This is what fires on *Walls* → `siding`.

Two weaker signals can also make a word name a thing: the request itself names it, or a licensed source proposes it as
a component (a **candidate**, per N7A.2R — never a requirement). An empty system is a gap as well, and says so.

On the three real runs these rules find **exactly one gap each, and it is Walls** — not Roof, not Foundation, not
Structural Frame. A rule that fired on everything would be useless, so the tests assert the negatives too.

## 3. What classification does not do

It adds no part, removes none, and renames none. `M5_classification_never_adds_removes_or_renames_a_part` asserts that
against the real run-1 file. Naming the gap is this checkpoint; **filling** it is the grounded-completion stage
(N7A.4), where a slot is filled by the strongest provenance available and is labelled with it.

## 4. Where it runs

In `UnderstandingRunner::understand()`, after pass B3 — roles are needed, and roles are asked last — and before
validation. Each gap is also written into the understanding's `uncertainties`, so a person reading the result sees:

> 'Walls' is named as a system of this thing, and every part under it is a surface ('siding'), and a surface covers
> something; nothing under it is the thing it covers.

`uncertainties` is informational: it is carried to the person and into the plan's `uncertainty` list, and **no gate and
no assessment dimension reads it**. This checkpoint changes no score. The home gate still fails, for the same reason,
and now says why.

## 5. Tests

`tests/unit/materialization_tests.cpp`, 24 checks and 3 detection controls, run as `unit_materialization`. The
fixtures are the three real 7B runs copied unaltered from `builds/bench/n7-20260913/` into
`tests/fixtures/understanding/`.

| Group | What it holds |
|---|---|
| M0, M1 | the defect as it stands in the real files: every run names Walls and contains no wall, while the same runs name Roof and do contain one |
| M2–M4 | per run: Walls is unmaterialized; Roof and Foundation are materialized; Structural Frame stays a grouping; **Walls is the only gap found** |
| M5 | each rule on a graph that names nothing from a building: surface-only, the same graph with the covered thing added, an ordinary grouping, an empty system, a candidate-named thing, and that no part is ever edited |
| M6 | the one tree; the finding survives save and load; a document written before the repair still loads and is simply unclassified |
| controls | no systems yields no gaps; an unclassified graph reports no gap; `answersTo` does not match an unrelated word |

Format compatibility: the three new keys are optional on read, so every understanding saved before today still loads.
