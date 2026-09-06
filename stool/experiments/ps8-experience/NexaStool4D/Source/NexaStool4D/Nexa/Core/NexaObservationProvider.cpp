#include "Nexa/Core/NexaObservationProvider.h"

namespace NexaCore
{
	FObservationAdmission CheckObservationCandidate(
		const FObservationRequest& Request,
		const FObservationResponse& Response,
		const FObservationCandidate& Candidate)
	{
		FObservationAdmission Result;
		auto Refuse = [&Result](const TCHAR* Why)
		{
			Result.FailureReason = Why;
			return Result;
		};

		if (Response.bRefused)
		{
			return Refuse(TEXT("PROVIDER_REFUSED"));
		}
		if (Request.SourceId.IsEmpty() || Request.SourceDigest.IsEmpty()
			|| (Request.SourceSpan.IsEmpty() && Request.ValidTimeRange.IsEmpty()))
		{
			return Refuse(TEXT("REQUEST_SOURCE_CUSTODY_INCOMPLETE"));
		}
		if (Candidate.CandidateId.IsEmpty()
			|| Candidate.AssertionText.IsEmpty()
			|| Candidate.ProposedType.IsEmpty())
		{
			return Refuse(TEXT("CANDIDATE_CONTENT_INCOMPLETE"));
		}
		if (Candidate.SourceId != Request.SourceId
			|| Candidate.SourceDigest != Request.SourceDigest
			|| (!Request.SourceSpan.IsEmpty()
				&& Candidate.SourceSpan != Request.SourceSpan)
			|| (!Request.ValidTimeRange.IsEmpty()
				&& Candidate.ValidTimeRange != Request.ValidTimeRange)
			|| (Candidate.SourceSpan.IsEmpty()
				&& Candidate.ValidTimeRange.IsEmpty()))
		{
			return Refuse(TEXT("CANDIDATE_PROVENANCE_MISMATCH"));
		}
		if (Response.ProviderId.IsEmpty()
			|| Candidate.ProviderId != Response.ProviderId
			|| Candidate.MethodId.IsEmpty())
		{
			return Refuse(TEXT("PROVIDER_OR_METHOD_IDENTITY_MISSING"));
		}
		if (!FMath::IsFinite(Candidate.Uncertainty)
			|| Candidate.Uncertainty < 0.0 || Candidate.Uncertainty > 1.0)
		{
			return Refuse(TEXT("UNCERTAINTY_OUT_OF_RANGE"));
		}

		Result.bCandidateAdmissible = true;
		return Result;
	}
}
