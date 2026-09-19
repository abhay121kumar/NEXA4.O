# N7K — Qualify and control retrieval

Date 2026-09-17, 22:36 to 22:56. Evidence: `builds/bench/n7k-20260917/` (10 files, SHA256SUMS).

## 1. What the model was actually shown, and why it was wrong

From the diagnostic transcript of 2026-09-13 (`n7a-diag-20260913/diag-transcripts/002-request.json`): **67 candidate
lines** for a two-storey home. `window`, `door` and `roof` appeared three times each, `wall` twice. Among them:
`quark or lepton`, `intellectual property`, `collective ownership`, `title`, `rule`, `interaction`, `physical object`,
`natural resource`, and `house` itself.

Every one of those arrived the same way. Wikidata's probe walked `P279+`, the **transitive** superclass chain: a house
is a building, a building is a structure, a structure is matter, and matter has quarks. The pack recorded the class each
part was inherited from, and nothing read it.

## 2. The rule

**A part inherited from a class is shown only when the pack itself declares that class for the subject.**

This is generic. It names no category and contains no word list: it reads the taxonomy the source published about the
subject and refuses inheritance through anything else. To make it possible the Wikidata adapter now reads the `P279`
document the same probe saved, and emits the subject's own classes as `taxonomy` claims. For a house those are
**building, built structure, shelter, residential building**.

| Inherited from | Claims | Shown |
|---|---|---|
| building, residential building | 25 | **yes** — the source puts a house under these |
| property, system, dwelling, matter, resource, residential property, structure, accommodation, physical system, physical object | 21 | **no**, each refused by name |

Around it, in order, each with a recorded reason: provenance and licence validation, subject disambiguation,
self-reference, the inheritance rule, exact deduplication, specialisation (`flat roof` beside `roof`), relevance
ranking, and a cap.

## 3. Exit gate

| Owner's gate | Result |
|---|---|
| Candidate list contains no unrelated ontology inheritance noise | **met.** All fifteen named items are absent, and each is refused as `rejected_inherited_from_undeclared_class` naming the class |
| Each selected candidate is traceable to a source and slot | **met.** Every accepted candidate carries claim id, source, licence, relevance and, for a slot query, the slot |
| Removing the pack produces an honest coverage reduction | **met.** No pack: nothing shown, and the bundle says why. A configured pack that is gone: an honest failure, not an empty success |
| The requested storey count is preserved | **met, elsewhere.** See below |

**The storey count, honestly.** `basement` and `attic` are **direct** Wikidata parts of a house. Hiding a source's own
direct statement because it might mislead the model would be tuning, not qualification, so they are still shown. The
harm on 2026-09-13 was not that they were offered; it was that pass B3 called them **levels** and a two-storey request
silently became a four-storey gate. That is now impossible to do silently: the request's own number is read by the
anchor (`level_count`), carried into `Expectations`, and the validator raises **`LEVEL_COUNT_EXCEEDED`** naming every
level when the answer has more than the request asked for. It is a repairable diagnostic, so the model is asked rather
than the answer quietly reduced.

I had first written a test asserting that `basement` and `attic` must not be shown at all. That assertion was wrong and
is recorded here rather than quietly changed: it would have suppressed a source's direct statement to make a number
come out right.

## 4. Measured

| | 2026-09-13 | now |
|---|---|---|
| Candidate lines shown for the frozen home | 67 | 24, capped and ranked |
| Repeats of `window`, `door`, `roof` | 3 each | 1 each |
| Inheritance noise items | 15 | **0** |
| Omissions without a stated reason | all of them | **0** |

| | |
|---|---|
| Qualification suite | 20 checks, 3 detection controls, all green |
| Enabled suites | 39 of 39 (40 registered, `models_smoke` disabled) |
| Dependency contract | 121 files, 0 violations |
| Prompt-leakage scan | still 0 blocking |

## 5. What changed outside the qualification stage

- The shipped pack was **rebuilt** so it carries the subject's four declared classes: 68 claims became 72, and its
  hash changed from the N7R.0 freeze. Both alias statements were reapplied and are unchanged. The pre-rebuild pack is
  preserved in the evidence folder.
- `W1` in the knowledge suite asserted every raw claim is `has_part`; the adapter now also emits `is_a`, so it asserts
  both and that a taxonomy claim is present. That is a contract extension, recorded here.
- No model has been run under any of this. N7P measures the cost before anything else changes.
