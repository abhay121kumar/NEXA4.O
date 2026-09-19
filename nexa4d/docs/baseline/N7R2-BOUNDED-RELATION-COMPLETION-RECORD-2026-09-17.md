# N7R.2 — Bounded relation completion

Date 2026-09-17, 22:03 to 22:23. Evidence: `builds/bench/n7r2-20260917/` (14 files, SHA256SUMS).

## 1. What it does

After the passes land and the roles are known, every relation slot the answer leaves **open** is asked of the model as
**one bounded question about exactly that slot** (`libs/application/include/nexa/application/relation_completion.hpp`).
The open slots come from `openRelationQuestions()` in N7R.1: an opening nothing hosts, a level whose load chain does
not reach the bottom of the structure.

| Rule from the owner | How it is met |
|---|---|
| IDs are enums derived from the accepted graph | the hosting question's `host` enum is exactly the parts the opening touches plus `unknown`; the load-path `chain` items are the intermediates plus `unknown`, never the source, never the bottom |
| No free-form IDs, no coordinates, no new parts | the schema has no free string field; `applyRelationAnswer` refuses any id outside the enumeration; `g.parts` is never touched |
| One bounded attempt, then at most one repair | `completeRelations(g, ask, max_repairs = 1)`; the repair names the problem with the first answer in ordinary words |
| Preserve the original answer | nothing the model said before is removed or rewritten; `doors intersects walls_2` is still there after completion |
| Provenance for every accepted relation | `model_inferred`, `source = "bounded relation completion (hosting|load path), attempt N"`, and a note naming the question |
| `unknown` remains allowed | `unknown` is in every enumeration; it leaves the slot open and says so |
| Never silently convert `attached_to` or `intersects` into `opens_through` | only the model, answering the bounded question, can make an opening host; a `mounted_on` answer records an attachment and **leaves the hosting open** |

The instructions define what an aperture, a host and a load path are. They name no kind of thing and carry no example
from a building; a test scans them for door, window, wall, stair, floor, roof, house, home, building and foundation.

## 2. Where it runs

In `understand()`, after pass B3 has given the roles and the storey order has been derived, and before validation.
A model that cannot answer (the scripted model in tests, or a runtime failure) leaves the question open with the
offered choices recorded, and costs no tokens. The round is recorded in the understanding as `relation_completion`
and saved with it. Every request and response goes through the same model client as the passes, so the raw
transcripts are preserved automatically.

## 3. The exit gate, on the diagnostic run's real answer

| Owner's requirement | Test | Result |
|---|---|---|
| valid completion | `C1` | doors and windows hosted by `walls_2`; the first floor's chain becomes first_floor → floors_2 → structural_frame_2 → foundation_2, every step the model's own answer, every relation stamped |
| invalid endpoint rejection | `C2` | `attic` is not a part the doors touch: refused and named; the repair's second answer accepted; one repair counted |
| inverse normalisation | `C3` | `hosts` says the opening hosts the wall, which is inverted for an aperture: **refused, not flipped**; `hosted_by` then lands as `opens_through(doors, walls_2)` |
| contradiction rejection | `C4` | a chain through `floors_2` when the answer already says `first_floor supports floors_2`: refused whole, the stated relation survives; the repaired chain through the frame is accepted |
| honest unresolved output | `C5` | `unknown` leaves the hosting open; `mounted_on` adds an attachment and still leaves it open; a model that gives no answer leaves it open and says so; the `intersects` edges are untouched and no part was added |

| | |
|---|---|
| Completion suite | 15 checks, 2 detection controls, all green |
| Enabled suites | 37 of 37 (38 registered, `models_smoke` disabled) |
| Dependency contract | 120 files, 0 violations |

## 4. Three defects of mine that the tests caught, and one flake

- **A crash.** With a stray `first_floor supports floors_2` edge, my "bottom of the structure" heuristic took the first
  dead end of the longest walk and chose the first floor as the bottom of the house; the load-path question vanished
  and the test dereferenced a missing record and died with an illegal instruction. The bottom is now *the unsupported
  part that carries the most*, `R9c` pins it, and the tests never dereference a record that might not exist.
- **An accounting error.** A `mounted_on` answer adds a true attachment but does not answer the hosting question; my
  report counted it as answered. Unresolved is now judged before accepted, and `C5` holds it.
- **A missing detail.** The open-question note no longer named the hosts the model was offered; it does now.
- **One transient failure.** `unit_knowledge_pack` failed once under the full suite at 22:06 (`P1`, the shipped pack's
  sources), then passed four times in a row with the pack files' hashes identical to the N7R.0 freeze. I cannot explain
  it and I am not pretending to; it is recorded here so a recurrence is not treated as new.

## 5. What this does not claim

No model has been run under it. Everything above is measured on the saved diagnostic answer with scripted replies to
the bounded questions. The first live run waits for N7R.3, because the relationship protocol must be frozen at v2
before any benchmark under it.
