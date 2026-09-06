# CP4 — PURPOSE-TO-REALITY REASONING — RECORD v1.0

Date: 2026-09-02. Owner: Nandha. Status: **PASSED** (machine scope).

## 1. What CP4 required

From the frozen roadmap: NEXA must, for an accepted purpose, inspect the
relevant state, establish the gap (or its absence), identify missing decisive
information, discover **multiple materially different routes**, evaluate them
with evidence, constraints and consequences, and either choose one route with
justification or **hold with a named condition**. Routes must be derived, not
selected from a hidden answer. Standing goals persist. At least one
consequence the human did not ask about is exposed. Removing evidence weakens
the conclusion.

## 2. What was built

| Piece | File | Role |
|---|---|---|
| Assessment contract | `Source/NexaStool4D/Nexa/Core/NexaAssessment.h` | `FAssessment` (question, computability, satisfaction, derived requirement) and `IAssessmentProvider` (`Assess`, `AssessWith` what-if) — the ONLY channel between reasoning and any domain |
| Reasoner | `Nexa/Core/NexaReasoner.h/.cpp` | gap → routes → decision, decision rules D1–D7 written in the header BEFORE any live expression |
| Stool evidence provider | `Nexa/Evidence/StoolAssessmentProvider.h/.cpp` | reuses the PS8 calculation/occupant/stability code as bounded evidence: AS-STABILITY, AS-FEET-SUPPORT, AS-ELBOW-BENCH |

The core (`Nexa/Core/`) contains no stool concept; the layering is enforced by
the `NexaStool4D.Nexa.CoreIsDomainFree` test.

## 3. Decision rules (fixed before any live run)

- D1: an assessment that cannot be computed is a missing fact, never a guess.
- D2: a missing decisive fact → INFORMATION_REQUEST (or HOLD MISSING_DECISIVE_FACT).
- D3: every finding satisfied → NO_CHANGE is chosen and said plainly.
- D4: exactly one admissible CONFIGURE_EXISTING route → chosen, authority required.
- D5: a derived BOUNDED_MODIFICATION with no admissible configuration → chosen, authority required.
- D6: every route worsens a declared constraint → HOLD WOULD_WORSEN_DECLARED_CONSTRAINT.
- D7: more than one admissible repair, inseparable on evidence → HOLD ROUTES_INSEPARABLE.

## 4. Pass evidence

Automation (all in `Tests/NexaReasonerTests.cpp`, suite log
`NexaStool4D/Saved/NexaTests/logs/suite-cp56-3.log`, 59/59 passed):

- `ReasonerDerivesNotSelects` — the SAME reasoner over six different fact
  sets (A–F) reaches NO_CHANGE, INFORMATION_REQUEST, CONFIGURE_EXISTING with
  authority, HOLD WOULD_WORSEN, INVESTIGATION and HOLD ROUTES_INSEPARABLE.
  No hidden answer could produce all six.
- `RemovingEvidenceWeakensConclusion` — deleting a necessary input flips the
  outcome to an information request; the conclusion depends on its evidence.
- `StoolAssessmentsRecompute` — the real stool provider recomputes findings,
  derives the footring requirement with its derivation in words, satisfies it
  in the what-if, and REFUSES to offer a repair for a degenerate footring.

Live (session `nexa/workspace/history/nexa-session-1788325280.jsonl`):
gap GAP-0025 establishes three failing findings; routes ROU-0026 (NO_CHANGE),
ROU-0027 (CONFIGURE_EXISTING, derivation quoted verbatim), ROU-0028
(BOUNDED_MODIFICATION, elbow-bench, no adjustable — honest); decision
DEC-0029 chose ROU-0027 by D4 with authority required. The unrequested
consequence ("the article itself changes; the baseline stays untouched…")
appears in the transcript.

## 5. Honest limits

- Relevance filtering is the wide reading: every assessment is considered
  relevant to every purpose (recorded in `RelevantAssessments`). Narrowing it
  needs purpose-to-evidence links that do not exist yet.
- The gap's `EvidenceIds` are domain catalogue references recorded as data,
  not store DAG parents (there is no evidence record kind in the store). This
  was found and fixed during CP5 testing — see the CP6 record §5.
- Machine scope: the reasoning has run against fixtures and the machine
  qualification probe. The owner's unseen expression is CP7's business.
