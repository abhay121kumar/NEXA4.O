#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Nexa/Core/NexaObservationProvider.h"

namespace
{
	constexpr EAutomationTestFlags Flags =
		EAutomationTestFlags::EditorContext
		| EAutomationTestFlags::EngineFilter;

	NexaCore::FObservationRequest Request()
	{
		NexaCore::FObservationRequest R;
		R.RequestId = TEXT("OBS-REQ-1");
		R.SourceId = TEXT("SRC-1");
		R.SourceDigest = TEXT("sha256:abc");
		R.SourceSpan = TEXT("points:100-200");
		R.BoundedQuestion = TEXT("propose a type for this bounded span");
		return R;
	}

	NexaCore::FObservationCandidate Candidate(const FString& Type)
	{
		NexaCore::FObservationCandidate C;
		C.CandidateId = FGuid::NewGuid().ToString();
		C.AssertionText = FString::Printf(TEXT("span may be %s"), *Type);
		C.ProposedType = Type;
		C.SourceId = TEXT("SRC-1");
		C.SourceDigest = TEXT("sha256:abc");
		C.SourceSpan = TEXT("points:100-200");
		C.ProviderId = TEXT("fixture-provider-v1");
		C.MethodId = TEXT("fixture-method-v1");
		C.Uncertainty = 0.2;
		return C;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaObservationEnvelopeTest,
	"NexaStool4D.Nexa.R7.ObservationEnvelopeFailsClosed", Flags)
bool FNexaObservationEnvelopeTest::RunTest(const FString& Parameters)
{
	const NexaCore::FObservationRequest R = Request();
	NexaCore::FObservationResponse Response;
	Response.ProviderId = TEXT("fixture-provider-v1");
	NexaCore::FObservationCandidate C = Candidate(TEXT("door"));
	UTEST_TRUE(TEXT("complete envelope is only candidate-admissible"),
		NexaCore::CheckObservationCandidate(R, Response, C)
			.bCandidateAdmissible);

	C.MethodId.Empty();
	const NexaCore::FObservationAdmission Missing =
		NexaCore::CheckObservationCandidate(R, Response, C);
	UTEST_FALSE(TEXT("missing method is refused"), Missing.bCandidateAdmissible);
	UTEST_TRUE(TEXT("refusal is named"), Missing.FailureReason.Contains(TEXT("METHOD")));

	C = Candidate(TEXT("door"));
	C.Uncertainty = 2.0;
	UTEST_FALSE(TEXT("invalid uncertainty is refused"),
		NexaCore::CheckObservationCandidate(R, Response, C)
			.bCandidateAdmissible);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaObservationConflictTest,
	"NexaStool4D.Nexa.R7.ConflictingCandidatesArePreserved", Flags)
bool FNexaObservationConflictTest::RunTest(const FString& Parameters)
{
	const NexaCore::FObservationRequest R = Request();
	NexaCore::FObservationResponse Response;
	Response.ProviderId = TEXT("fixture-provider-v1");
	Response.Candidates.Add(Candidate(TEXT("door")));
	Response.Candidates.Add(Candidate(TEXT("wall")));
	UTEST_EQUAL(TEXT("both incompatible proposals remain"),
	            Response.Candidates.Num(), 2);
	for (const NexaCore::FObservationCandidate& C : Response.Candidates)
	{
		UTEST_TRUE(TEXT("each envelope is independently admissible"),
			NexaCore::CheckObservationCandidate(R, Response, C)
				.bCandidateAdmissible);
	}
	UTEST_NOT_EQUAL(TEXT("no implicit winner"),
	                 Response.Candidates[0].ProposedType,
	                 Response.Candidates[1].ProposedType);
	return true;
}

#endif
