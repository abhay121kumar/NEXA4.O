// NEXA CORE - replaceable perception/observation boundary. R7.
// Providers propose observations. They cannot establish reality, decide,
// obtain authority, execute, verify or release anything.

#pragma once

#include "CoreMinimal.h"
#include "Nexa/Core/NexaCoreTypes.h"

namespace NexaCore
{
	struct FObservationRequest
	{
		FId RequestId;
		FString SourceId;
		FString SourceDigest;
		FString SourceSpan;
		FString ValidTimeRange;
		FString BoundedQuestion;
	};

	struct FObservationCandidate
	{
		FId CandidateId;
		FString AssertionText;
		FString ProposedType;
		FString SourceId;
		FString SourceDigest;
		FString SourceSpan;
		FString ValidTimeRange;
		FString ProviderId;
		FString MethodId;
		double Uncertainty = 1.0;
	};

	struct FObservationResponse
	{
		FString ProviderId;
		bool bRefused = false;
		FString FailureReason;
		TArray<FObservationCandidate> Candidates;
	};

	class IObservationProvider
	{
	public:
		virtual ~IObservationProvider() = default;
		virtual FString ProviderId() const = 0;
		virtual bool IsAvailable(FString& OutWhyNot) const = 0;
		virtual bool Observe(const FObservationRequest& Request,
		                     FObservationResponse& OutResponse) = 0;
	};

	struct FObservationAdmission
	{
		bool bCandidateAdmissible = false;
		FString FailureReason;
	};

	FObservationAdmission CheckObservationCandidate(
		const FObservationRequest& Request,
		const FObservationResponse& Response,
		const FObservationCandidate& Candidate);
}

