// NEXA CORE - purpose-to-reality reasoning. CP4.
//
// Six steps, each producing records the CP2 store accepts or refuses:
//
//   1. inspect   - which assessments concern what the human referred to;
//   2. gap       - is the reported problem ESTABLISHED by evidence, refuted
//                  by it, or undecidable because a decisive fact is absent;
//   3. routes    - derive every applicable route KIND (all six are
//                  derivable, none is pre-selected);
//   4. evaluate  - what-if each configurable route through the domain's own
//                  model, collect consequences, check them against the
//                  purpose's constraints;
//   5. decide    - choose one route or HOLD, by rules fixed here BEFORE any
//                  live expression exists;
//   6. expose    - at least one consequence the human did not ask about.
//
// The decision rules, fixed now and numbered so the record can cite them:
//
//   D1 a purpose that is UNRESOLVED never reaches a decision (HOLD:
//      PURPOSE_UNRESOLVED - enforced upstream at CP2).
//   D2 if a decisive assessment is not computable, the decision is
//      INFORMATION_REQUEST when the missing fact is nameable and askable,
//      else HOLD: MISSING_DECISIVE_FACT.
//   D3 if every relevant assessment is satisfied, the decision is NO_CHANGE.
//      For an EVALUATE purpose the finding is reported either way and the
//      decision is NO_CHANGE - the human asked for a judgement, not a
//      change.
//   D4 if a gap is established and a CONFIGURE_EXISTING route exists whose
//      what-if satisfies the failing assessment without violating any
//      constraint, it is preferred over BOUNDED_MODIFICATION - configuring
//      what exists is reversible and needs no article change.
//   D5 if only BOUNDED_MODIFICATION could serve, it is chosen only when its
//      required value is DERIVED; otherwise INVESTIGATION.
//   D6 if every route that would serve the purpose violates a constraint,
//      HOLD: WOULD_WORSEN_DECLARED_CONSTRAINT.
//   D7 if two admissible routes cannot be separated on the evidence,
//      HOLD: ROUTES_INSEPARABLE - a tie is not broken by preference.
//
// These rules contain no domain words and no expected answer. Which rule
// fires depends entirely on what the catalogue and assessments say at run
// time.

#pragma once

#include "CoreMinimal.h"
#include "Nexa/Core/NexaAccountableState.h"
#include "Nexa/Core/NexaAssessment.h"

namespace NexaCore
{
	struct FReasoningOutcome
	{
		bool bRan = false;
		FString WhyNot;
		// true when the purpose could not be connected to any evidence NEXA
		// can look up: the honest next step is asking the human, and the
		// Narration carries that question
		bool bNeedsClarification = false;

		FId GapId;
		TArray<FId> RouteIds;
		FId DecisionId;
		bool bHeld = false;
		EHoldCondition HoldCondition = EHoldCondition::None;
		// CAPABILITY F.2: set when the chosen route is the human's own
		// directed value; the engine dispatches and verifies against THIS
		// value, not a derived requirement
		bool bDirected = false;
		FId DirectedTargetId;
		double DirectedValueM = 0.0;
		// what NEXA should SAY, composed here so the surface only styles it
		TArray<FString> Narration;
	};

	class FReasoner
	{
	public:
		// Reasons about the CURRENT purpose in State. Appends gap, route and
		// decision records through the store (so every store refusal
		// applies), and narrates each step. Never dispatches anything -
		// action is CP5's job and needs authority first.
		FReasoningOutcome Reason(FAccountableState& State,
		                         const IEvidenceCatalog& Catalog,
		                         const IAssessmentProvider& Assessor) const;
	};
}
