// NEXA CORE - independent verification. CP6.
//
// The executor derived its number by PARSING THE EVIDENCE TEXT the task
// supplied. This verifier never reads that text: it goes back to the domain
// model itself - the assessment provider - recomputes the required value
// fresh, and re-runs the what-if at the proposed value. Different inputs,
// different code, same question. That is the "no shared result-producing
// logic" the contract demands, and it is what catches A4: a payload that is
// perfectly well-formed and numerically wrong.
//
// Checks, in order, every one recorded:
//   1. the payload parses under the strict custody parser;
//   2. the payload's task id is the task actually dispatched;
//   3. the proposed field/source match what the task named;
//   4. RECOMPUTATION: the domain's freshly derived required value equals the
//      proposed value (tolerance stated, not hidden);
//   5. WHAT-IF: at the proposed value the failing finding is satisfied;
//   6. CONSTRAINTS: no finding that was satisfied before is unsatisfied at
//      the proposed value.
//
// The verdict is Accepted / Rejected / CorrectionRequested. Only a human can
// turn an Accepted verification into accepted proposal STATE - this class
// judges correctness, never authority.

#pragma once

#include "CoreMinimal.h"
#include "Nexa/Core/NexaAssessment.h"
#include "Nexa/Core/NexaExecutor.h"
#include "Nexa/Core/NexaRecords.h"

namespace NexaCore
{
	struct FVerifierFinding
	{
		EVerificationVerdict Verdict = EVerificationVerdict::Rejected;
		TArray<FString> ChecksRun;
		TArray<FString> Recomputation;   // the independent numbers, in words
		// CAPABILITY F.2: the precise BEFORE/AFTER over every assessment -
		// improved, worsened and unchanged all named, so the human can see
		// exactly what the change does and does not do
		TArray<FString> BeforeAfter;
		FString FailureDetail;           // exact, when rejected
		double ProposedValue = 0.0;
		FId AdjustableTargetId;
	};

	class FVerifier
	{
	public:
		// AssessmentId: the failing assessment the chosen route repairs.
		// TargetId: the adjustable the proposal sets.
		// Independent: a recomputation whose CODE PATH is disjoint from the
		// production assessment provider. Null, or a pair it cannot
		// re-derive, is a rejection - a value nobody can independently
		// recompute is unverifiable, never accepted. Production and
		// independent must agree with each other AND with the proposal.
		FVerifierFinding Verify(const FExecutorRequest& Request,
		                        const FExecutorResponse& Response,
		                        const IAssessmentProvider& Assessor,
		                        const IIndependentCheck* Independent,
		                        const FId& AssessmentId,
		                        const FId& TargetId) const;

		// CAPABILITY F.2: verification of a HUMAN-CHOSEN value. The
		// question is no longer "does it equal the derived requirement" -
		// the human may deliberately choose another number. It becomes:
		//   (a) FIDELITY  - the executor copied the instruction exactly;
		//   (b) ADMISSIBLE - inside the declared adjustable range;
		//   (c) TRUTHFUL  - every consequence recomputed from the domain
		//       model, stated as before/after;
		//   (d) PROTECTIVE - a previously-satisfied finding that the value
		//       would break is a rejection, never a silent pass.
		// The independent check's derived requirement is reported FOR
		// REFERENCE beside the instruction - information, not a veto.
		FVerifierFinding VerifyDirected(
			const FExecutorRequest& Request,
			const FExecutorResponse& Response,
			const IAssessmentProvider& Assessor,
			const IIndependentCheck* Independent,
			const FId& TargetId, double ExpectedValueM,
			const FString& ExpectedUnit, double MinAllowed,
			double MaxAllowed) const;

		// Comparison tolerance for the recomputed value, stated once.
		static constexpr double ValueToleranceAbs = 1e-9;
	};
}
