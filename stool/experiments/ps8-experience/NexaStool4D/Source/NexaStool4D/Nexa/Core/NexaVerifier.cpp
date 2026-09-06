#include "Nexa/Core/NexaVerifier.h"

#include "Custody/NexaJson.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace NexaCore
{

FVerifierFinding FVerifier::Verify(const FExecutorRequest& Request,
                                   const FExecutorResponse& Response,
                                   const IAssessmentProvider& Assessor,
                                   const IIndependentCheck* Independent,
                                   const FId& AssessmentId,
                                   const FId& TargetId) const
{
	FVerifierFinding Finding;
	Finding.AdjustableTargetId = TargetId;

	// ---- 1. the proposal file, parsed strictly -----------------------
	Finding.ChecksRun.Add(TEXT("proposal parses under the strict parser"));
	const FString ProposalPath = FPaths::Combine(
		Request.WorkspaceAbsolutePath,
		Request.AllowedPaths.Num() > 0 ? Request.AllowedPaths[0] : TEXT(""),
		TEXT("proposal.json"));
	FString ProposalText;
	if (!FFileHelper::LoadFileToString(ProposalText, *ProposalPath))
	{
		Finding.FailureDetail = FString::Printf(
			TEXT("no proposal file at %s"), *ProposalPath);
		return Finding;
	}
	const FTCHARToUTF8 Utf8(*ProposalText);
	TArray<uint8> Bytes;
	Bytes.Append(reinterpret_cast<const uint8*>(Utf8.Get()), Utf8.Length());
	FString ParseError;
	const TSharedPtr<NexaCustody::FNexaJsonValue> Root =
		NexaCustody::ParseStrictJson(Bytes, ParseError);
	if (!Root.IsValid()
		|| Root->Type != NexaCustody::ENexaJsonType::Object)
	{
		Finding.FailureDetail = FString::Printf(
			TEXT("the proposal does not parse: %s"), *ParseError);
		return Finding;
	}

	// ---- 2 + 3. identity: right task, right field, right source -------
	Finding.ChecksRun.Add(TEXT("task id, field and source match the task"));
	FString TaskId;
	Root->TryGetString(TEXT("task_id"), TaskId);
	if (TaskId != Request.TaskId)
	{
		Finding.FailureDetail = FString::Printf(
			TEXT("the proposal answers task '%s', not '%s'"), *TaskId,
			*Request.TaskId);
		return Finding;
	}
	double ProposedValue = 0.0;
	if (!Root->TryGetNumber(TEXT("proposed_value"), ProposedValue))
	{
		Finding.FailureDetail = TEXT("the proposal carries no "
		                             "proposed_value");
		return Finding;
	}
	Finding.ProposedValue = ProposedValue;

	// the RIGHT TARGET: a correct number applied to the wrong field is not
	// a correct result
	FString ProposedField;
	Root->TryGetString(TEXT("field"), ProposedField);
	if (!ProposedField.Equals(TargetId, ESearchCase::IgnoreCase))
	{
		Finding.FailureDetail = FString::Printf(
			TEXT("the proposal sets '%s', but the task's target is '%s' - a "
			     "correct number on the wrong target is a wrong result"),
			*ProposedField, *TargetId);
		return Finding;
	}
	// the RIGHT UNIT: 0.29 m and 0.29 ft are different heights
	FString ProposedUnit;
	Root->TryGetString(TEXT("unit"), ProposedUnit);
	if (ProposedUnit.IsEmpty())
	{
		Finding.FailureDetail = TEXT("the proposal carries no unit - a "
		                             "number without its unit cannot be "
		                             "verified");
		return Finding;
	}

	// ---- 4. INDEPENDENT RECOMPUTATION --------------------------------
	// Fresh Assess() from the domain model. The executor never saw this
	// path; it parsed the evidence text. If the two disagree, the executor
	// is wrong or the evidence it was given was stale - either way the
	// result is not accepted.
	Finding.ChecksRun.Add(
		TEXT("required value recomputed from the domain model"));
	const TArray<FAssessment> Fresh = Assessor.Assess();
	const FAssessment* Target = nullptr;
	for (const FAssessment& Assessment : Fresh)
	{
		if (Assessment.AssessmentId == AssessmentId)
		{
			Target = &Assessment;
		}
	}
	if (!Target || !Target->bComputable)
	{
		Finding.Verdict = EVerificationVerdict::Rejected;
		Finding.FailureDetail = FString::Printf(
			TEXT("the assessment '%s' can no longer be computed - the "
			     "decision this task served is stale"), *AssessmentId);
		return Finding;
	}
	if (Target->bSatisfied)
	{
		// the world moved: the problem no longer exists, so applying a
		// repair for it would be acting on a stale premise
		Finding.Verdict = EVerificationVerdict::Rejected;
		Finding.FailureDetail = FString::Printf(
			TEXT("the finding '%s' is now satisfied without this proposal; "
			     "the premise is stale"), *AssessmentId);
		return Finding;
	}
	if (!Target->bRequiredValueDerived)
	{
		Finding.Verdict = EVerificationVerdict::Rejected;
		Finding.FailureDetail = TEXT("the domain can no longer derive the "
		                             "required value");
		return Finding;
	}
	// unit agreement with the production model
	if (!ProposedUnit.Equals(Target->RequiredValueUnit,
	                         ESearchCase::IgnoreCase))
	{
		Finding.FailureDetail = FString::Printf(
			TEXT("the proposal's unit '%s' does not match the requirement's "
			     "unit '%s' - the number is meaningless in that unit"),
			*ProposedUnit, *Target->RequiredValueUnit);
		return Finding;
	}
	Finding.Recomputation.Add(FString::Printf(
		TEXT("production model: required = %.9f %s (%s)"),
		Target->RequiredValue, *Target->RequiredValueUnit,
		*Target->RequiredValueDerivation));
	Finding.Recomputation.Add(FString::Printf(
		TEXT("executor proposed: %.9f %s"), ProposedValue, *ProposedUnit));

	// ---- 4b. the INDEPENDENT recomputation, disjoint code path ---------
	// Production and independent must agree with each other; then the
	// proposal must match them. A pair nobody can independently re-derive
	// is unverifiable and therefore rejected - never waved through.
	Finding.ChecksRun.Add(
		TEXT("required value re-derived by the independent check"));
	if (!Independent)
	{
		Finding.Verdict = EVerificationVerdict::Rejected;
		Finding.FailureDetail = TEXT("no independent check is bound; an "
		                             "unverifiable result is not accepted");
		return Finding;
	}
	double IndependentRequired = 0.0;
	FString IndependentUnit;
	FString IndependentDerivation;
	FString IndependentError;
	if (!Independent->Recompute(AssessmentId, TargetId, IndependentRequired,
	                            IndependentUnit, IndependentDerivation,
	                            IndependentError))
	{
		Finding.Verdict = EVerificationVerdict::Rejected;
		Finding.FailureDetail = FString::Printf(
			TEXT("the independent check cannot re-derive this requirement "
			     "(%s); an unverifiable result is not accepted"),
			*IndependentError);
		return Finding;
	}
	Finding.Recomputation.Add(FString::Printf(
		TEXT("independent check: required = %.9f %s (%s)"),
		IndependentRequired, *IndependentUnit, *IndependentDerivation));
	if (!IndependentUnit.Equals(Target->RequiredValueUnit,
	                            ESearchCase::IgnoreCase)
		|| FMath::Abs(IndependentRequired - Target->RequiredValue)
		       > ValueToleranceAbs)
	{
		// the two derivations disagree: one of NEXA's own models is wrong,
		// and until that is resolved NOTHING gets accepted
		Finding.Verdict = EVerificationVerdict::Rejected;
		Finding.FailureDetail = FString::Printf(
			TEXT("the production model (%.9f %s) and the independent "
			     "recomputation (%.9f %s) disagree; the result cannot be "
			     "accepted while NEXA's own derivations conflict"),
			Target->RequiredValue, *Target->RequiredValueUnit,
			IndependentRequired, *IndependentUnit);
		return Finding;
	}

	if (FMath::Abs(Target->RequiredValue - ProposedValue)
		> ValueToleranceAbs)
	{
		Finding.Verdict = EVerificationVerdict::CorrectionRequested;
		Finding.FailureDetail = FString::Printf(
			TEXT("the proposed value %.9f does not match the independently "
			     "recomputed requirement %.9f (tolerance %.1e); the executor "
			     "may correct and resubmit"),
			ProposedValue, Target->RequiredValue, ValueToleranceAbs);
		return Finding;
	}

	// ---- 5 + 6. what-if at the proposed value ------------------------
	Finding.ChecksRun.Add(
		TEXT("domain model re-run at the proposed value"));
	TArray<FAssessment> WhatIf;
	FString WhatIfError;
	if (!Assessor.AssessWith(TargetId, ProposedValue, WhatIf, WhatIfError))
	{
		Finding.Verdict = EVerificationVerdict::Rejected;
		Finding.FailureDetail = FString::Printf(
			TEXT("the what-if could not run: %s"), *WhatIfError);
		return Finding;
	}
	bool bRepaired = false;
	for (const FAssessment& After : WhatIf)
	{
		if (After.AssessmentId == AssessmentId)
		{
			bRepaired = After.bComputable && After.bSatisfied;
		}
		// a finding that WAS satisfied and no longer is = collateral damage
		for (const FAssessment& Before : Fresh)
		{
			if (Before.AssessmentId == After.AssessmentId
				&& Before.bComputable && Before.bSatisfied
				&& After.bComputable && !After.bSatisfied)
			{
				Finding.Verdict = EVerificationVerdict::Rejected;
				Finding.FailureDetail = FString::Printf(
					TEXT("at the proposed value, '%s' becomes unsatisfied: "
					     "%s"), *After.AssessmentId, *After.Finding);
				return Finding;
			}
		}
	}
	if (!bRepaired)
	{
		Finding.Verdict = EVerificationVerdict::Rejected;
		Finding.FailureDetail = FString::Printf(
			TEXT("at the proposed value the failing finding '%s' is still "
			     "not satisfied"), *AssessmentId);
		return Finding;
	}
	Finding.Recomputation.Add(FString::Printf(
		TEXT("what-if at %.9f: '%s' satisfied, no previously satisfied "
		     "finding worsened"), ProposedValue, *AssessmentId));

	Finding.Verdict = EVerificationVerdict::Accepted;
	return Finding;
}

FVerifierFinding FVerifier::VerifyDirected(
	const FExecutorRequest& Request, const FExecutorResponse& Response,
	const IAssessmentProvider& Assessor,
	const IIndependentCheck* Independent, const FId& TargetId,
	double ExpectedValueM, const FString& ExpectedUnit, double MinAllowed,
	double MaxAllowed) const
{
	FVerifierFinding Finding;
	Finding.AdjustableTargetId = TargetId;

	// ---- 1. the proposal file, parsed strictly -----------------------
	Finding.ChecksRun.Add(TEXT("proposal parses under the strict parser"));
	const FString ProposalPath = FPaths::Combine(
		Request.WorkspaceAbsolutePath,
		Request.AllowedPaths.Num() > 0 ? Request.AllowedPaths[0]
		                               : TEXT(""),
		TEXT("proposal.json"));
	FString ProposalText;
	if (!FFileHelper::LoadFileToString(ProposalText, *ProposalPath))
	{
		Finding.FailureDetail = FString::Printf(
			TEXT("no proposal file at %s"), *ProposalPath);
		return Finding;
	}
	const FTCHARToUTF8 Utf8(*ProposalText);
	TArray<uint8> Bytes;
	Bytes.Append(reinterpret_cast<const uint8*>(Utf8.Get()), Utf8.Length());
	FString ParseError;
	const TSharedPtr<NexaCustody::FNexaJsonValue> Root =
		NexaCustody::ParseStrictJson(Bytes, ParseError);
	if (!Root.IsValid()
		|| Root->Type != NexaCustody::ENexaJsonType::Object)
	{
		Finding.FailureDetail = FString::Printf(
			TEXT("the proposal does not parse: %s"), *ParseError);
		return Finding;
	}

	// ---- 2. identity: task, field, unit ------------------------------
	Finding.ChecksRun.Add(TEXT("task id, field and unit match the task"));
	FString TaskId;
	Root->TryGetString(TEXT("task_id"), TaskId);
	if (TaskId != Request.TaskId)
	{
		Finding.FailureDetail = FString::Printf(
			TEXT("the proposal answers task '%s', not '%s'"), *TaskId,
			*Request.TaskId);
		return Finding;
	}
	FString ProposedField;
	Root->TryGetString(TEXT("field"), ProposedField);
	if (!ProposedField.Equals(TargetId, ESearchCase::IgnoreCase))
	{
		Finding.FailureDetail = FString::Printf(
			TEXT("the proposal sets '%s', but the instruction was for "
			     "'%s'"), *ProposedField, *TargetId);
		return Finding;
	}
	FString ProposedUnit;
	Root->TryGetString(TEXT("unit"), ProposedUnit);
	if (!ProposedUnit.Equals(ExpectedUnit, ESearchCase::IgnoreCase))
	{
		Finding.FailureDetail = FString::Printf(
			TEXT("the proposal's unit '%s' does not match '%s'"),
			*ProposedUnit, *ExpectedUnit);
		return Finding;
	}

	// ---- 3. FIDELITY: the executor copied the instruction exactly ----
	Finding.ChecksRun.Add(
		TEXT("proposed value equals the human's instruction"));
	double ProposedValue = 0.0;
	if (!Root->TryGetNumber(TEXT("proposed_value"), ProposedValue))
	{
		Finding.FailureDetail = TEXT("the proposal carries no "
		                             "proposed_value");
		return Finding;
	}
	Finding.ProposedValue = ProposedValue;
	if (FMath::Abs(ProposedValue - ExpectedValueM) > ValueToleranceAbs)
	{
		Finding.Verdict = EVerificationVerdict::CorrectionRequested;
		Finding.FailureDetail = FString::Printf(
			TEXT("the executor proposed %.9f but the instruction was %.9f "
			     "- the instruction is not the executor's to change"),
			ProposedValue, ExpectedValueM);
		return Finding;
	}

	// ---- 4. ADMISSIBLE: inside the declared range ---------------------
	Finding.ChecksRun.Add(TEXT("value inside the declared adjustable "
	                           "range"));
	if (ProposedValue < MinAllowed || ProposedValue > MaxAllowed)
	{
		Finding.FailureDetail = FString::Printf(
			TEXT("%.3f %s is outside the declared range %.3f..%.3f %s"),
			ProposedValue, *ExpectedUnit, MinAllowed, MaxAllowed,
			*ExpectedUnit);
		return Finding;
	}

	// ---- 5. TRUTHFUL + PROTECTIVE: before/after over EVERYTHING -------
	Finding.ChecksRun.Add(
		TEXT("domain model re-run at the instructed value; every "
		     "consequence stated"));
	const TArray<FAssessment> Before = Assessor.Assess();
	TArray<FAssessment> After;
	FString WhatIfError;
	if (!Assessor.AssessWith(TargetId, ProposedValue, After, WhatIfError))
	{
		Finding.Verdict = EVerificationVerdict::Rejected;
		Finding.FailureDetail = FString::Printf(
			TEXT("the what-if could not run: %s"), *WhatIfError);
		return Finding;
	}
	for (const FAssessment& Now : After)
	{
		const FAssessment* Was = nullptr;
		for (const FAssessment& Candidate : Before)
		{
			if (Candidate.AssessmentId == Now.AssessmentId)
			{
				Was = &Candidate;
			}
		}
		if (!Was || !Was->bComputable || !Now.bComputable)
		{
			continue;
		}
		const TCHAR* Tag =
			(Was->bSatisfied == Now.bSatisfied
			 && Was->Finding == Now.Finding)
				? TEXT("UNCHANGED")
				: (!Was->bSatisfied && Now.bSatisfied
					   ? TEXT("IMPROVED")
					   : (Was->bSatisfied && !Now.bSatisfied
						      ? TEXT("WORSENED") : TEXT("CHANGED")));
		Finding.BeforeAfter.Add(FString::Printf(
			TEXT("[%s] %s: %s  ->  %s"), Tag, *Now.Question,
			*Was->Finding, *Now.Finding));
		if (Was->bSatisfied && !Now.bSatisfied)
		{
			Finding.Verdict = EVerificationVerdict::Rejected;
			Finding.FailureDetail = FString::Printf(
				TEXT("at %.3f %s, '%s' becomes unsatisfied: %s"),
				ProposedValue, *ExpectedUnit, *Now.AssessmentId,
				*Now.Finding);
			return Finding;
		}
	}

	// ---- 6. the derived requirement, FOR REFERENCE --------------------
	// The independent check re-derives what the domain would need; beside
	// a human instruction it informs, it does not veto.
	if (Independent)
	{
		double DerivedRequired = 0.0;
		FString DerivedUnit;
		FString Derivation;
		FString IndependentError;
		if (Independent->Recompute(TEXT("AS-FEET-SUPPORT"), TargetId,
		                           DerivedRequired, DerivedUnit,
		                           Derivation, IndependentError))
		{
			Finding.Recomputation.Add(FString::Printf(
				TEXT("for reference, the independently derived requirement "
				     "is %.3f %s (%s); your instruction is %.3f %s"),
				DerivedRequired, *DerivedUnit, *Derivation, ProposedValue,
				*ExpectedUnit));
		}
	}

	Finding.Verdict = EVerificationVerdict::Accepted;
	return Finding;
}

} // namespace NexaCore
