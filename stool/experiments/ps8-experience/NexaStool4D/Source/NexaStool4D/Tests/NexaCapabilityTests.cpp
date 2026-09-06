#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Nexa/Core/NexaCapability.h"
#include "Nexa/Evidence/StoolCapabilityCatalog.h"

namespace
{
	constexpr EAutomationTestFlags NexaCapabilityFlags =
		EAutomationTestFlags::EditorContext
		| EAutomationTestFlags::EngineFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaCapabilityTruthTest,
	"NexaStool4D.Nexa.R5.CapabilityInventoryStatesTruth", NexaCapabilityFlags)
bool FNexaCapabilityTruthTest::RunTest(const FString& Parameters)
{
	const NexaCore::FCapabilityRegistry Registry =
		NexaEvidence::BuildStoolCapabilityRegistry();
	UTEST_EQUAL(TEXT("five materially different capabilities"),
	            Registry.All().Num(), 5);
	const TArray<NexaCore::FCapabilityDescription> Colour =
		Registry.Find(TEXT("change-colour"), TEXT("subject"));
	UTEST_EQUAL(TEXT("colour is represented once"), Colour.Num(), 1);
	UTEST_FALSE(TEXT("colour is honestly unavailable"), Colour[0].bAvailable);
	UTEST_TRUE(TEXT("the hold names missing checks"),
	           Colour[0].AvailabilityReason.Contains(TEXT("verifier")));
	const TArray<NexaCore::FCapabilityDescription> Footring =
		Registry.Find(TEXT("set-height"), TEXT("footring"));
	UTEST_TRUE(TEXT("footring proposal is available"), Footring[0].bAvailable);
	UTEST_TRUE(TEXT("it has an independent verifier"),
	           !Footring[0].IndependentVerifierId.IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaCapabilityAdmissionTest,
	"NexaStool4D.Nexa.R5.MutationWithoutBoundaryIsRefused", NexaCapabilityFlags)
bool FNexaCapabilityAdmissionTest::RunTest(const FString& Parameters)
{
	NexaCore::FCapabilityRegistry Registry;
	NexaCore::FCapabilityDescription Unsafe;
	Unsafe.CapabilityId = TEXT("unsafe");
	Unsafe.Version = TEXT("1");
	Unsafe.Operation = TEXT("change");
	Unsafe.Effect = NexaCore::ECapabilityEffect::ModificationProposal;
	Unsafe.SupportedTargetTypes = { TEXT("thing") };
	Unsafe.bAvailable = true;
	FString Error;
	UTEST_FALSE(TEXT("mutation without executor/verifier/boundary is refused"),
	            Registry.Add(Unsafe, Error));
	UTEST_TRUE(TEXT("the failure is explicit"), Error.Contains(TEXT("MISSING")));
	return true;
}

#endif
