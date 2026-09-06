#include "Nexa/Core/NexaReasoner.h"

namespace NexaCore
{

namespace
{
	// Which assessments concern the evidence the human's own words matched.
	// The purpose carries RelevantEvidenceIds (goal AND constraints); an
	// assessment is examined only when it concerns at least one of them.
	// An empty relevance list yields an empty result - the caller must then
	// ASK the human, never widen the reading on its own. (The earlier
	// `return All` placeholder let every purpose trigger every stool
	// finding, which privileged the one pre-configured repair; the owner
	// audit falsified CP4 over exactly that.)
	TArray<FAssessment> RelevantAssessments(
		const TArray<FAssessment>& All, const FPurposeRecord& Purpose,
		const FAccountableState& State)
	{
		TArray<FAssessment> Relevant;
		for (const FAssessment& Assessment : All)
		{
			for (const FId& Concern : Assessment.ConcernsEvidenceIds)
			{
				if (Purpose.RelevantEvidenceIds.Contains(Concern))
				{
					Relevant.Add(Assessment);
					break;
				}
			}
		}
		return Relevant;
	}

	// which of the purpose's matched ids selected this assessment - said in
	// the narration so the human can see WHY each question was examined
	FString WhySelected(const FAssessment& Assessment,
	                    const FPurposeRecord& Purpose)
	{
		FString Out;
		for (const FId& Concern : Assessment.ConcernsEvidenceIds)
		{
			if (Purpose.RelevantEvidenceIds.Contains(Concern))
			{
				if (!Out.IsEmpty())
				{
					Out += TEXT(", ");
				}
				Out += Concern;
			}
		}
		return Out;
	}

	FString JoinIds(const TArray<FId>& Ids)
	{
		FString Out;
		for (int32 Index = 0; Index < Ids.Num(); ++Index)
		{
			if (Index > 0)
			{
				Out += TEXT(", ");
			}
			Out += Ids[Index];
		}
		return Out;
	}
}

FReasoningOutcome FReasoner::Reason(FAccountableState& State,
                                    const IEvidenceCatalog& Catalog,
                                    const IAssessmentProvider& Assessor) const
{
	FReasoningOutcome Outcome;
	FString Error;

	const FPurposeRecord* Purpose = State.CurrentPurpose();
	if (!Purpose || Purpose->Status != EPurposeStatus::Accepted)
	{
		Outcome.WhyNot = TEXT("no accepted purpose to reason about");
		return Outcome;
	}

	// ---- 1. inspect ---------------------------------------------------
	const TArray<FAssessment> All = Assessor.Assess();
	const TArray<FAssessment> Relevant =
		RelevantAssessments(All, *Purpose, State);
	if (Relevant.Num() == 0)
	{
		// The honest move is a QUESTION, never a widened reading: reasoning
		// about evidence the human did not refer to is how the one
		// pre-configured answer gets smuggled in.
		Outcome.bNeedsClarification = true;
		Outcome.WhyNot = All.Num() == 0
			? TEXT("the domain offers no assessment at all - nothing can be "
			       "established")
			: TEXT("the purpose does not connect to any evidence NEXA can "
			       "look up");
		FString CanExamine;
		for (const FAssessment& Assessment : All)
		{
			if (!CanExamine.IsEmpty())
			{
				CanExamine += TEXT("; ");
			}
			CanExamine += Assessment.Question;
		}
		Outcome.Narration.Add(All.Num() == 0
			? FString(TEXT("I have nothing I can examine in this domain "
			               "yet, so I cannot take your purpose further."))
			: FString::Printf(
				  TEXT("I could not connect what you want to anything I can "
				       "look up. The questions I CAN examine are: %s. Tell "
				       "me which of these your purpose concerns - or "
				       "correct me if you meant something else entirely."),
				  *CanExamine));
		return Outcome;
	}
	// say WHY each examined question was selected - the purpose's own words
	for (const FAssessment& Assessment : Relevant)
	{
		Outcome.Narration.Add(FString::Printf(
			TEXT("Examining '%s' because your words referred to: %s"),
			*Assessment.Question, *WhySelected(Assessment, *Purpose)));
	}

	// ---- 2. gap ---------------------------------------------------------
	TArray<const FAssessment*> Failing;
	TArray<const FAssessment*> NotComputable;
	TArray<FId> GapEvidence;
	for (const FAssessment& Assessment : Relevant)
	{
		if (!Assessment.bComputable)
		{
			NotComputable.Add(&Assessment);
		}
		else if (!Assessment.bSatisfied)
		{
			Failing.Add(&Assessment);
			GapEvidence.Append(Assessment.BasedOnEvidenceIds);
		}
	}

	FGapRecord Gap;
	Gap.PurposeId = Purpose->PurposeId;
	Gap.bEstablished = Failing.Num() > 0;
	if (Failing.Num() > 0)
	{
		Gap.Statement = FString::Printf(TEXT("%d finding(s) fail:"),
		                                Failing.Num());
		for (const FAssessment* Assessment : Failing)
		{
			Gap.Statement += FString::Printf(TEXT(" [%s] %s"),
			                                 *Assessment->AssessmentId,
			                                 *Assessment->Finding);
		}
	}
	else
	{
		Gap.Statement = TEXT("no examined finding fails");
	}
	for (const FAssessment* Assessment : NotComputable)
	{
		Gap.MissingFacts.Add(FString::Printf(
			TEXT("[%s] %s - %s"), *Assessment->AssessmentId,
			*Assessment->Question, *Assessment->NotComputableBecause));
	}
	// Deduplicate evidence parents; the store links them as provenance.
	TSet<FId> Unique(GapEvidence);
	Gap.EvidenceIds = Unique.Array();
	Outcome.GapId = State.AddGap(Gap, Error);
	if (Outcome.GapId.IsEmpty())
	{
		Outcome.WhyNot = FString::Printf(TEXT("gap refused: %s"), *Error);
		return Outcome;
	}
	Outcome.Narration.Add(FString::Printf(
		TEXT("What I established: %s"), *Gap.Statement));
	for (const FString& Missing : Gap.MissingFacts)
	{
		Outcome.Narration.Add(FString::Printf(
			TEXT("I could not check something: %s"), *Missing));
	}

	// ---- 3 + 4. routes, with what-if consequences ----------------------
	TArray<FId> AllRouteIds;
	FId NoChangeRouteId;
	FId InfoRouteId;
	FId InvestigateRouteId;
	struct FConfigurableRoute
	{
		FId RouteId;
		const FAssessment* Repairs = nullptr;
		bool bViolatesConstraint = false;
		bool bWhatIfSatisfies = false;
	};
	TArray<FConfigurableRoute> Configurables;
	FId ModificationRouteId;
	bool bModificationDerived = false;

	// NO_CHANGE - always derivable as a route; its standing depends on the
	// gap. Deriving it even when the gap is established keeps "consider at
	// least two" honest instead of manufactured.
	{
		FRouteRecord Route;
		Route.PurposeId = Purpose->PurposeId;
		Route.Kind = ERouteKind::NoChange;
		Route.Description = Gap.bEstablished
			? TEXT("leave everything as it is (the failing findings would "
			       "stand)")
			: TEXT("leave everything as it is - nothing examined fails");
		Route.DerivedFrom = { FString::Printf(
			TEXT("from the gap record %s"), *Outcome.GapId) };
		Route.EvidenceIds = { Outcome.GapId };
		Route.Standing = ERouteStanding::Derived;
		Route.StandingReason = TEXT("follows directly from the assessments");
		if (Gap.bEstablished)
		{
			Route.Consequences.Add(TEXT("the reported problem remains"));
		}
		NoChangeRouteId = State.AddRoute(Route, Error);
		AllRouteIds.Add(NoChangeRouteId);
	}

	// DIRECTED (capability F.2) - the human's own value for an adjustable.
	// Built like any other route: what-if consequences from the domain
	// model, admissibility from the declared range - never taken on faith
	// because a human said it, and never refused because NEXA derived a
	// different number.
	FId DirectedRouteId;
	bool bDirectedAdmissible = false;
	bool bDirectedViolatesConstraint = false;
	FString DirectedProblem;
	if (Purpose->bDirectedValueSet)
	{
		const FEvidenceHandle* Target =
			Catalog.Find(Purpose->DirectedTargetId);
		FRouteRecord Route;
		Route.PurposeId = Purpose->PurposeId;
		Route.Kind = ERouteKind::ConfigureExisting;
		Route.DerivedFrom = { FString::Printf(
			TEXT("your instruction%s"),
			Purpose->DirectedNote.IsEmpty()
				? TEXT("")
				: *FString::Printf(TEXT(" (%s)"),
				                   *Purpose->DirectedNote)) };
		Route.EvidenceIds = { Outcome.GapId };
		if (!Target || !Target->bAdjustable)
		{
			Route.Description = FString::Printf(
				TEXT("set %s to %.3f m as instructed"),
				*Purpose->DirectedTargetId, Purpose->DirectedValueM);
			Route.Standing = ERouteStanding::Inadmissible;
			DirectedProblem = FString::Printf(
				TEXT("'%s' is not an adjustable quantity"),
				*Purpose->DirectedTargetId);
			Route.StandingReason = DirectedProblem;
		}
		else if (Purpose->DirectedValueM < Target->AdjustableMin
			|| Purpose->DirectedValueM > Target->AdjustableMax)
		{
			Route.Description = FString::Printf(
				TEXT("set %s to %.3f %s as instructed"),
				*Target->HumanName, Purpose->DirectedValueM,
				*Target->Unit);
			Route.Standing = ERouteStanding::Inadmissible;
			DirectedProblem = FString::Printf(
				TEXT("%.3f %s is outside the declared adjustable range "
				     "%.3f..%.3f %s"),
				Purpose->DirectedValueM, *Target->Unit,
				Target->AdjustableMin, Target->AdjustableMax,
				*Target->Unit);
			Route.StandingReason = DirectedProblem;
		}
		else
		{
			Route.Description = FString::Printf(
				TEXT("set %s to %.3f %s as instructed (currently "
				     "%.3f %s)"),
				*Target->HumanName, Purpose->DirectedValueM, *Target->Unit,
				Target->Value, *Target->Unit);
			// consequences from the domain's own model, compared over ALL
			// assessments - a directed value that breaks something
			// protected must be caught here, before authority is asked
			TArray<FAssessment> WhatIf;
			FString WhatIfError;
			if (Assessor.AssessWith(Target->EvidenceId,
			                        Purpose->DirectedValueM, WhatIf,
			                        WhatIfError))
			{
				for (const FAssessment& After : WhatIf)
				{
					const FAssessment* Before = nullptr;
					for (const FAssessment& Candidate : All)
					{
						if (Candidate.AssessmentId == After.AssessmentId)
						{
							Before = &Candidate;
						}
					}
					if (Before && Before->bComputable && After.bComputable
						&& (Before->bSatisfied != After.bSatisfied
							|| Before->Finding != After.Finding))
					{
						Route.Consequences.Add(FString::Printf(
							TEXT("%s: %s"), *After.Question,
							*After.Finding));
						if (Before->bSatisfied && !After.bSatisfied)
						{
							bDirectedViolatesConstraint = true;
							DirectedProblem = FString::Printf(
								TEXT("at %.3f %s, '%s' would become "
								     "unsatisfied: %s"),
								Purpose->DirectedValueM, *Target->Unit,
								*After.AssessmentId, *After.Finding);
							Route.Consequences.Last() +=
								TEXT(" [this finding would get WORSE]");
						}
					}
				}
				Route.Standing = ERouteStanding::Derived;
				Route.StandingReason =
					TEXT("the domain model was re-run at your value and "
					     "its consequences are stated above");
				bDirectedAdmissible = !bDirectedViolatesConstraint;
			}
			else
			{
				Route.Standing = ERouteStanding::Underdetermined;
				Route.StandingReason = FString::Printf(
					TEXT("the what-if could not run: %s"), *WhatIfError);
				DirectedProblem = Route.StandingReason;
			}
		}
		DirectedRouteId = State.AddRoute(Route, Error);
		AllRouteIds.Add(DirectedRouteId);
	}

	// INFORMATION_REQUEST - derivable when something decisive is missing
	if (NotComputable.Num() > 0)
	{
		FRouteRecord Route;
		Route.PurposeId = Purpose->PurposeId;
		Route.Kind = ERouteKind::InformationRequest;
		Route.Description = FString::Printf(
			TEXT("obtain the %d missing fact(s) before deciding"),
			NotComputable.Num());
		for (const FAssessment* Assessment : NotComputable)
		{
			Route.DerivedFrom.Add(FString::Printf(
				TEXT("[%s] cannot be computed: %s"),
				*Assessment->AssessmentId,
				*Assessment->NotComputableBecause));
		}
		Route.EvidenceIds = { Outcome.GapId };
		Route.Standing = ERouteStanding::Derived;
		Route.StandingReason = TEXT("the absences are themselves on record");
		Route.Consequences.Add(TEXT("nothing changes until the facts "
		                            "arrive"));
		InfoRouteId = State.AddRoute(Route, Error);
		AllRouteIds.Add(InfoRouteId);
	}

	// CONFIGURE_EXISTING - one route per failing assessment that names an
	// adjustable target with a derived required value
	for (const FAssessment* Assessment : Failing)
	{
		if (Assessment->AdjustableTargetId.IsEmpty()
			|| !Assessment->bRequiredValueDerived)
		{
			continue;
		}
		const FEvidenceHandle* Target =
			Catalog.Find(Assessment->AdjustableTargetId);
		if (!Target || !Target->bAdjustable)
		{
			continue;
		}
		FRouteRecord Route;
		Route.PurposeId = Purpose->PurposeId;
		Route.Kind = ERouteKind::ConfigureExisting;
		Route.Description = FString::Printf(
			TEXT("set %s to %.3f %s (%s)"), *Target->HumanName,
			Assessment->RequiredValue, *Assessment->RequiredValueUnit,
			*Assessment->RequiredValueDerivation);
		Route.DerivedFrom = { Assessment->RequiredValueDerivation };
		Route.EvidenceIds = { Outcome.GapId };

		FConfigurableRoute Configurable;
		Configurable.Repairs = Assessment;

		// admissible range check first
		const bool bInRange =
			Assessment->RequiredValue >= Target->AdjustableMin
			&& Assessment->RequiredValue <= Target->AdjustableMax;
		if (!bInRange)
		{
			Route.Standing = ERouteStanding::Inadmissible;
			Route.StandingReason = FString::Printf(
				TEXT("the required %.3f %s is outside the adjustable range "
				     "%.3f..%.3f"),
				Assessment->RequiredValue, *Assessment->RequiredValueUnit,
				Target->AdjustableMin, Target->AdjustableMax);
		}
		else
		{
			// WHAT-IF through the domain's own model: consequences are
			// recomputed findings, not canned text
			TArray<FAssessment> WhatIf;
			FString WhatIfError;
			if (Assessor.AssessWith(Target->EvidenceId,
			                        Assessment->RequiredValue, WhatIf,
			                        WhatIfError))
			{
				for (const FAssessment& After : WhatIf)
				{
					// consequences are compared against ALL assessments,
					// not only the purpose-relevant ones: a repair that
					// worsens something the human never asked about is
					// exactly the consequence that must be exposed, and a
					// declared constraint guards findings whether or not
					// they were examined for the gap
					const FAssessment* Before = nullptr;
					for (const FAssessment& Candidate : All)
					{
						if (Candidate.AssessmentId == After.AssessmentId)
						{
							Before = &Candidate;
						}
					}
					if (After.AssessmentId == Assessment->AssessmentId)
					{
						Configurable.bWhatIfSatisfies =
							After.bComputable && After.bSatisfied;
					}
					// a finding that CHANGES is a consequence worth naming
					if (Before && Before->bComputable && After.bComputable
						&& (Before->bSatisfied != After.bSatisfied
							|| Before->Finding != After.Finding))
					{
						Route.Consequences.Add(FString::Printf(
							TEXT("%s: %s"), *After.Question, *After.Finding));
						// does it violate a declared constraint?
						if (Before->bSatisfied && !After.bSatisfied)
						{
							// A worsened finding violates a constraint when
							// any substantial word of the finding's question
							// appears in the constraint's words. Word-based,
							// because the constraint is the human's own
							// sentence and the question is the domain's -
							// neither quotes the other verbatim.
							for (const FString& Constraint
							     : Purpose->Constraints)
							{
								const FString LowerConstraint =
									Constraint.ToLower();
								TArray<FString> QuestionWords;
								After.Question.ToLower().ParseIntoArrayWS(
									QuestionWords);
								for (const FString& Raw : QuestionWords)
								{
									// strip punctuation: "stability?" must
									// match a constraint saying "stability"
									FString Word;
									for (const TCHAR Character : Raw)
									{
										if (FChar::IsAlnum(Character))
										{
											Word.AppendChar(Character);
										}
									}
									if (Word.Len() >= 6
										&& LowerConstraint.Contains(Word))
									{
										Configurable.bViolatesConstraint =
											true;
									}
								}
								if (LowerConstraint.Contains(
									    After.AssessmentId.ToLower()))
								{
									Configurable.bViolatesConstraint = true;
								}
							}
							Route.Consequences.Last() +=
								TEXT(" [this finding got WORSE]");
						}
					}
				}
				Route.Standing = Configurable.bWhatIfSatisfies
					? ERouteStanding::Derived
					: ERouteStanding::Underdetermined;
				Route.StandingReason = Configurable.bWhatIfSatisfies
					? TEXT("the domain model, re-run at the proposed "
					       "setting, satisfies the failing finding")
					: TEXT("the re-run did not satisfy the finding");
			}
			else
			{
				Route.Standing = ERouteStanding::Underdetermined;
				Route.StandingReason = FString::Printf(
					TEXT("what-if failed: %s"), *WhatIfError);
			}
		}
		Configurable.RouteId = State.AddRoute(Route, Error);
		AllRouteIds.Add(Configurable.RouteId);
		Configurables.Add(Configurable);
	}

	// BOUNDED_MODIFICATION - derivable when a failing assessment has a
	// derived required value but NO adjustable target: only changing the
	// article could meet it
	for (const FAssessment* Assessment : Failing)
	{
		if (!Assessment->AdjustableTargetId.IsEmpty()
			|| !Assessment->bRequiredValueDerived)
		{
			continue;
		}
		FRouteRecord Route;
		Route.PurposeId = Purpose->PurposeId;
		Route.Kind = ERouteKind::BoundedModification;
		Route.Description = FString::Printf(
			TEXT("modify the article so that: %s (requires %.3f %s; %s)"),
			*Assessment->Question, Assessment->RequiredValue,
			*Assessment->RequiredValueUnit,
			*Assessment->RequiredValueDerivation);
		Route.DerivedFrom = { Assessment->RequiredValueDerivation };
		Route.EvidenceIds = { Outcome.GapId };
		Route.Standing = ERouteStanding::Derived;
		Route.StandingReason =
			TEXT("the required value is derived from evidence");
		Route.Consequences.Add(
			TEXT("the article itself changes; the baseline stays untouched "
			     "and a proposal is created for approval"));
		ModificationRouteId = State.AddRoute(Route, Error);
		AllRouteIds.Add(ModificationRouteId);
		bModificationDerived = true;
	}

	// INVESTIGATION (verify vs accept) - when nothing fails, the genuine
	// alternative to "no change" is to verify the inputs the findings rest
	// on. Derived from the findings' own input standings: a finding resting
	// on DECLARED numbers can be accepted or measured, and that is a real
	// choice, not a manufactured one. Without this, the all-satisfied case
	// had one route, and the store rightly refuses a one-route decision.
	if (!Gap.bEstablished && NotComputable.Num() == 0)
	{
		FString Standings;
		for (const FAssessment& Assessment : Relevant)
		{
			Standings += FString::Printf(
				TEXT("[%s rests on %s inputs] "), *Assessment.AssessmentId,
				EvidenceStandingName(Assessment.WeakestInputStanding));
		}
		FRouteRecord Route;
		Route.PurposeId = Purpose->PurposeId;
		Route.Kind = ERouteKind::Investigation;
		Route.Description =
			TEXT("verify the inputs behind the findings instead of "
			     "accepting them as they stand");
		Route.DerivedFrom = { FString::Printf(
			TEXT("the findings' weakest inputs: %s"), *Standings) };
		Route.EvidenceIds = { Outcome.GapId };
		Route.Standing = ERouteStanding::Derived;
		Route.StandingReason =
			TEXT("the input standings are themselves on record");
		Route.Consequences.Add(TEXT("costs measurement effort; changes "
		                            "nothing physical"));
		InvestigateRouteId = State.AddRoute(Route, Error);
		AllRouteIds.Add(InvestigateRouteId);
	}

	// INVESTIGATION - derivable when the gap is established but nothing
	// derivable would repair it
	if (Gap.bEstablished && Configurables.Num() == 0
		&& ModificationRouteId.IsEmpty())
	{
		FRouteRecord Route;
		Route.PurposeId = Purpose->PurposeId;
		Route.Kind = ERouteKind::Investigation;
		Route.Description = TEXT("investigate: the problem is established "
		                         "but no repair can yet be derived");
		Route.DerivedFrom = { FString::Printf(
			TEXT("gap %s established with no derivable repair"),
			*Outcome.GapId) };
		Route.EvidenceIds = { Outcome.GapId };
		Route.Standing = ERouteStanding::Derived;
		Route.StandingReason = TEXT("follows from the gap and the absence "
		                            "of derivable repairs");
		InvestigateRouteId = State.AddRoute(Route, Error);
		AllRouteIds.Add(InvestigateRouteId);
	}

	for (const FId& RouteId : AllRouteIds)
	{
		if (const FRouteRecord* Route = State.FindRoute(RouteId))
		{
			Outcome.Narration.Add(FString::Printf(
				TEXT("A way this could go [%s, %s]: %s"),
				RouteKindName(Route->Kind),
				RouteStandingName(Route->Standing), *Route->Description));
			for (const FString& Consequence : Route->Consequences)
			{
				Outcome.Narration.Add(FString::Printf(
					TEXT("  consequence: %s"), *Consequence));
			}
		}
	}
	Outcome.RouteIds = AllRouteIds;

	// ---- 5. decide, by the numbered rules ------------------------------
	FDecisionRecord Decision;
	Decision.PurposeId = Purpose->PurposeId;
	Decision.ConsideredRouteIds = AllRouteIds;

	// D8 (capability F.2): the human's own directed value. An admissible
	// instruction IS the purpose and wins over every derived alternative;
	// an inadmissible or worsening one is an exact HOLD naming why - never
	// a silent fallback to a value the human did not ask for.
	if (Purpose->bDirectedValueSet)
	{
		if (bDirectedAdmissible)
		{
			Decision.ChosenRouteId = DirectedRouteId;
			Decision.Verdict = EDecisionVerdict::Chosen;
			Decision.bAuthorityRequired = true;
			Decision.Reason = TEXT(
				"D8: your explicit instruction, admissible within the "
				"declared range, with its consequences stated - acting on "
				"it needs your authority, then verification");
			Outcome.bDirected = true;
			Outcome.DirectedTargetId = Purpose->DirectedTargetId;
			Outcome.DirectedValueM = Purpose->DirectedValueM;
		}
		else
		{
			Decision.Verdict = EDecisionVerdict::Held;
			// out of the declared range and worsening a protected finding
			// are both violations of something DECLARED - the same hold
			Decision.HoldCondition =
				EHoldCondition::WouldWorsenDeclaredConstraint;
			Decision.Reason = FString::Printf(
				TEXT("D8-refused: %s"), *DirectedProblem);
			Outcome.bHeld = true;
			Outcome.HoldCondition = Decision.HoldCondition;
		}
		Outcome.DecisionId = State.AddDecision(Decision, Error);
		if (Outcome.DecisionId.IsEmpty())
		{
			Outcome.WhyNot = FString::Printf(
				TEXT("decision refused: %s"), *Error);
			return Outcome;
		}
		Outcome.Narration.Add(Decision.Verdict == EDecisionVerdict::Chosen
			? FString::Printf(
				  TEXT("Your instruction stands: %s. I need your "
				       "permission to act on it, and I will verify the "
				       "result before you accept it."),
				  *State.FindRoute(DirectedRouteId)->Description)
			: FString::Printf(
				  TEXT("I am NOT acting on that instruction. HOLD [%s]: "
				       "%s."),
				  HoldConditionName(Decision.HoldCondition),
				  *DirectedProblem));
		if (const FRouteRecord* Chosen =
			    State.FindRoute(DirectedRouteId))
		{
			for (const FString& Consequence : Chosen->Consequences)
			{
				Outcome.Narration.Add(FString::Printf(
					TEXT("  consequence: %s"), *Consequence));
			}
		}
		Outcome.bRan = true;
		return Outcome;
	}

	// D2: decisive fact missing
	const bool bDecisiveMissing =
		NotComputable.Num() > 0 && Failing.Num() == 0;
	// D3: everything satisfied
	const bool bAllSatisfied =
		Failing.Num() == 0 && NotComputable.Num() == 0;

	// count admissible repairs for D4/D6/D7
	TArray<const FConfigurableRoute*> AdmissibleConfigs;
	bool bAnyConstraintViolation = false;
	for (const FConfigurableRoute& Configurable : Configurables)
	{
		const FRouteRecord* Route = State.FindRoute(Configurable.RouteId);
		if (!Route)
		{
			continue;
		}
		if (Configurable.bViolatesConstraint)
		{
			bAnyConstraintViolation = true;
			continue;
		}
		if (Route->Standing == ERouteStanding::Derived
			&& Configurable.bWhatIfSatisfies)
		{
			AdmissibleConfigs.Add(&Configurable);
		}
	}

	if (bAllSatisfied)
	{
		Decision.Verdict = EDecisionVerdict::Chosen;
		Decision.ChosenRouteId = NoChangeRouteId;
		Decision.Reason = TEXT("D3: every examined finding is satisfied; "
		                       "the honest answer is that nothing needs to "
		                       "change");
	}
	else if (bDecisiveMissing)
	{
		if (!InfoRouteId.IsEmpty())
		{
			Decision.Verdict = EDecisionVerdict::Chosen;
			Decision.ChosenRouteId = InfoRouteId;
			Decision.Reason = TEXT("D2: a decisive fact is missing and can "
			                       "be asked for by name");
		}
		else
		{
			Decision.Verdict = EDecisionVerdict::Held;
			Decision.HoldCondition = EHoldCondition::MissingDecisiveFact;
			Decision.Reason = TEXT("D2: a decisive fact is missing and "
			                       "cannot even be named");
		}
	}
	else if (AdmissibleConfigs.Num() == 1)
	{
		Decision.Verdict = EDecisionVerdict::Chosen;
		Decision.ChosenRouteId = AdmissibleConfigs[0]->RouteId;
		Decision.bAuthorityRequired = true;   // acting needs permission
		Decision.Reason = TEXT("D4: configuring what already adjusts repairs "
		                       "the failing finding, verified by re-running "
		                       "the domain model, without violating any "
		                       "constraint and without modifying the "
		                       "article");
	}
	else if (AdmissibleConfigs.Num() > 1)
	{
		// D7: separable only if exactly one repairs ALL failing findings
		Decision.Verdict = EDecisionVerdict::Held;
		Decision.HoldCondition = EHoldCondition::RoutesInseparable;
		Decision.Reason = TEXT("D7: more than one admissible configuration "
		                       "repairs the findings and the evidence does "
		                       "not separate them; choosing would be a "
		                       "guess");
	}
	else if (bModificationDerived && !bAnyConstraintViolation)
	{
		Decision.Verdict = EDecisionVerdict::Chosen;
		Decision.ChosenRouteId = ModificationRouteId;
		Decision.bAuthorityRequired = true;
		Decision.Reason = TEXT("D5: no configuration can serve; a bounded "
		                       "modification with a derived required value "
		                       "is proposed for approval");
	}
	else if (bAnyConstraintViolation && AdmissibleConfigs.Num() == 0)
	{
		Decision.Verdict = EDecisionVerdict::Held;
		Decision.HoldCondition =
			EHoldCondition::WouldWorsenDeclaredConstraint;
		Decision.Reason = TEXT("D6: every route that would serve the purpose "
		                       "worsens something you asked to protect");
	}
	else if (!InvestigateRouteId.IsEmpty())
	{
		Decision.Verdict = EDecisionVerdict::Chosen;
		Decision.ChosenRouteId = InvestigateRouteId;
		Decision.Reason = TEXT("D5: the problem is established but no repair "
		                       "can be derived; a bounded investigation is "
		                       "the only honest next step");
	}
	else if (NotComputable.Num() > 0 && !InfoRouteId.IsEmpty())
	{
		Decision.Verdict = EDecisionVerdict::Chosen;
		Decision.ChosenRouteId = InfoRouteId;
		Decision.Reason = TEXT("D2: findings fail AND facts are missing; the "
		                       "missing facts come first");
	}
	else
	{
		Decision.Verdict = EDecisionVerdict::Held;
		Decision.HoldCondition = EHoldCondition::MissingDecisiveFact;
		Decision.Reason = TEXT("no rule produced a defensible direction");
	}

	Outcome.DecisionId = State.AddDecision(Decision, Error);
	if (Outcome.DecisionId.IsEmpty())
	{
		Outcome.WhyNot = FString::Printf(TEXT("decision refused: %s"),
		                                 *Error);
		return Outcome;
	}
	Outcome.bHeld = Decision.Verdict == EDecisionVerdict::Held;
	Outcome.HoldCondition = Decision.HoldCondition;

	if (Outcome.bHeld)
	{
		Outcome.Narration.Add(FString::Printf(
			TEXT("I am HOLDING [%s]: %s"),
			HoldConditionName(Decision.HoldCondition),
			HoldConditionHumanText(Decision.HoldCondition)));
	}
	else if (const FRouteRecord* Chosen =
	             State.FindRoute(Decision.ChosenRouteId))
	{
		Outcome.Narration.Add(FString::Printf(
			TEXT("My direction: %s. Because: %s"), *Chosen->Description,
			*Decision.Reason));
		if (Decision.bAuthorityRequired)
		{
			Outcome.Narration.Add(
				TEXT("Acting on this needs your permission; nothing happens "
				     "until you grant it."));
		}
	}
	Outcome.bRan = true;
	return Outcome;
}

} // namespace NexaCore
