// CHECKPOINT B (accessible surface) + CHECKPOINT C (visible lifecycle) -
// the machine-checkable halves. Expected behaviour frozen BEFORE these
// implementations in nexa/docs/CHECKPOINT-B-EXPECTED-v1.0.md and
// CHECKPOINT-C-EXPECTED-v1.0.md.
//
// Readability itself is the owner's judgement; these tests pin the style
// FLOORS so a regression is a failing test, and prove the lifecycle's
// deferred states at the real subsystem.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Nexa/NexaOperatingSubsystem.h"

namespace
{
	constexpr EAutomationTestFlags NexaSurfaceTestFlags =
		EAutomationTestFlags::EditorContext
		| EAutomationTestFlags::CommandletContext
		| EAutomationTestFlags::ProductFilter;

	bool ParseIntConstant(const FString& Source, const FString& Name,
	                      int32& OutValue)
	{
		const FString Needle =
			FString::Printf(TEXT("%s = "), *Name);
		const int32 At = Source.Find(Needle);
		if (At == INDEX_NONE)
		{
			return false;
		}
		OutValue = FCString::Atoi(*Source.Mid(At + Needle.Len(), 8));
		return true;
	}

	bool ParseFloatConstant(const FString& Source, const FString& Name,
	                        float& OutValue)
	{
		const FString Needle =
			FString::Printf(TEXT("%s = "), *Name);
		const int32 At = Source.Find(Needle);
		if (At == INDEX_NONE)
		{
			return false;
		}
		OutValue = FCString::Atof(*Source.Mid(At + Needle.Len(), 12));
		return true;
	}
}

// ---------------------------------------------------------------------
// B1. The style floors hold, and every font in the panel uses the named
//     constants - a literal 9px font is a failing test, not a surprise
//     screenshot.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaSurfaceStyleFloorsTest,
	"NexaStool4D.Nexa.SurfaceB.StyleFloorsHold", NexaSurfaceTestFlags)
bool FNexaSurfaceStyleFloorsTest::RunTest(const FString& Parameters)
{
	FString Header;
	UTEST_TRUE(TEXT("the panel header reads"),
	           FFileHelper::LoadFileToString(
		           Header, *FPaths::ConvertRelativePathToFull(
			           FPaths::Combine(
				           FPaths::ProjectDir(),
				           TEXT("Source/NexaStool4D/Nexa/UI/"
				                "SNexaConversationPanel.h")))));
	int32 NormalSize = 0, HeadingSize = 0, ButtonHeight = 0, InputHeight = 0;
	UTEST_TRUE(TEXT("NormalTextSize is declared"),
	           ParseIntConstant(Header, TEXT("NormalTextSize"), NormalSize));
	UTEST_TRUE(TEXT("normal text is at least 16 px"), NormalSize >= 16);
	UTEST_TRUE(TEXT("HeadingTextSize is declared"),
	           ParseIntConstant(Header, TEXT("HeadingTextSize"),
	                            HeadingSize));
	UTEST_TRUE(TEXT("headings are 18-20 px"),
	           HeadingSize >= 18 && HeadingSize <= 20);
	UTEST_TRUE(TEXT("MinButtonHeight is declared"),
	           ParseIntConstant(Header, TEXT("MinButtonHeight"),
	                            ButtonHeight));
	UTEST_TRUE(TEXT("buttons are at least 40 px tall"), ButtonHeight >= 40);
	UTEST_TRUE(TEXT("MinInputHeight is declared"),
	           ParseIntConstant(Header, TEXT("MinInputHeight"),
	                            InputHeight));
	UTEST_TRUE(TEXT("the input row is at least 40 px tall"),
	           InputHeight >= 40);
	float WidthFraction = 0.0f;
	UTEST_TRUE(TEXT("PanelWidthFraction is declared"),
	           ParseFloatConstant(Header, TEXT("PanelWidthFraction"),
	                              WidthFraction));
	UTEST_TRUE(TEXT("the default panel width is 32-38% of the viewport"),
	           WidthFraction >= 0.32f && WidthFraction <= 0.38f);

	// every PanelFont() call in the implementation must use the named
	// constants - no literal sizes that could quietly undercut the floor
	FString Body;
	UTEST_TRUE(TEXT("the panel implementation reads"),
	           FFileHelper::LoadFileToString(
		           Body, *FPaths::ConvertRelativePathToFull(
			           FPaths::Combine(
				           FPaths::ProjectDir(),
				           TEXT("Source/NexaStool4D/Nexa/UI/"
				                "SNexaConversationPanel.cpp")))));
	int32 SearchFrom = 0;
	while (true)
	{
		const int32 At = Body.Find(TEXT("PanelFont("), ESearchCase::CaseSensitive,
		                           ESearchDir::FromStart, SearchFrom);
		if (At == INDEX_NONE)
		{
			break;
		}
		const TCHAR Next = Body[At + 10];
		UTEST_FALSE(FString::Printf(
			            TEXT("PanelFont at offset %d uses a literal size "
			                 "instead of a named constant"), At),
		            FChar::IsDigit(Next));
		SearchFrom = At + 10;
	}
	return true;
}

// ---------------------------------------------------------------------
// C1. RECEIVED and UNDERSTANDING are real, separate, paintable states at
//     the REAL subsystem: submission returns immediately; interpretation
//     happens ticks later; the exact owner-failure sentence flows through
//     this deferred path verbatim.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaDeferredLifecycleTest,
	"NexaStool4D.Nexa.LifecycleC.ReceivedIsARealState",
	NexaSurfaceTestFlags)
bool FNexaDeferredLifecycleTest::RunTest(const FString& Parameters)
{
	UGameInstance* GameInstance = NewObject<UGameInstance>(GEngine);
	GameInstance->InitializeStandalone();
	UNexaOperatingSubsystem* Nexa =
		GameInstance->GetSubsystem<UNexaOperatingSubsystem>();
	UTEST_TRUE(TEXT("the operating subsystem exists"), Nexa != nullptr);

	const FString Sentence = TEXT("I don't know what this part is");
	FString Error;
	UTEST_TRUE(TEXT("submission is accepted"),
	           Nexa->SubmitFromUi(Sentence,
	                              NexaCore::Actors::AutomationFixture,
	                              Error));
	UTEST_TRUE(TEXT("the state is RECEIVED immediately after submission"),
	           Nexa->OperationState() == ENexaOperationState::Received);
	UTEST_EQUAL(TEXT("no expression exists yet - the work is deferred"),
	            Nexa->State().Expressions().Num(), 0);

	Nexa->Tick(0.016f);
	UTEST_TRUE(TEXT("one tick later the state is UNDERSTANDING"),
	           Nexa->OperationState()
	               == ENexaOperationState::Understanding);
	UTEST_EQUAL(TEXT("and the interpretation has STILL not run - the "
	                 "state gets its paint frame first"),
	            Nexa->State().Expressions().Num(), 0);

	Nexa->Tick(0.016f);   // the announce/paint frame
	Nexa->Tick(0.016f);   // the work frame
	UTEST_EQUAL(TEXT("the expression now exists"),
	            Nexa->State().Expressions().Num(), 1);
	UTEST_TRUE(TEXT("verbatim, apostrophe intact, through the deferred "
	                "path"),
	           Nexa->State().Expressions()[0].VerbatimWords.Equals(
		           Sentence, ESearchCase::CaseSensitive));
	UTEST_TRUE(TEXT("and the state now says who is being waited on"),
	           Nexa->OperationState()
	               == ENexaOperationState::WaitingForClarification);

	// the status description is plain language, never an enum dump
	FString StateText, Detail;
	bool bWorking = true;
	Nexa->DescribeOperationState(StateText, Detail, bWorking);
	UTEST_TRUE(TEXT("the status says NEXA needs the human's judgement"),
	           StateText.Contains(TEXT("judgement")));
	UTEST_FALSE(TEXT("waiting on the human is not 'working'"), bWorking);

	// actor integrity holds in automation too: not even the drill's name
	// may be recorded here, let alone the owner's
	UTEST_FALSE(TEXT("automation cannot record the owner"),
	            Nexa->SubmitFromUi(TEXT("x"), NexaCore::Actors::Owner,
	                               Error));
	UTEST_FALSE(TEXT("automation cannot record the machine drill either"),
	            Nexa->SubmitFromUi(TEXT("x"),
	                               NexaCore::Actors::MachineTest, Error));

	GameInstance->Shutdown();
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
