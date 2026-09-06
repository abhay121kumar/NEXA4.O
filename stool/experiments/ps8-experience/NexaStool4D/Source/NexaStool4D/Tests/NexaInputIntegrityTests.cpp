// CHECKPOINT A - input integrity. Expected behaviour frozen BEFORE this
// implementation in nexa/docs/CHECKPOINT-A-EXPECTED-v1.0.md.
//
// The owner's live failure: typing a sentence with an apostrophe opened
// Unreal's Gameplay Debugger over the product, and the Slate input box was
// disconnected from the input-protection mechanism. Per the anti-loop rule,
// one test uses the exact failure class and one uses unseen wording; the
// failure ledger in the expected-behaviour record keeps the failed run on
// the books regardless of these results.
//
// What these tests can and cannot prove is stated per test. OS-level
// keystroke routing through the real window is the owner's walkthrough -
// no unit test here claims it.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Nexa/Core/NexaAccountableState.h"
#include "Nexa/Core/NexaCoreTypes.h"

namespace
{
	constexpr EAutomationTestFlags NexaInputTestFlags =
		EAutomationTestFlags::EditorContext
		| EAutomationTestFlags::CommandletContext
		| EAutomationTestFlags::ProductFilter;

	// full round trip: the sentence goes into the store, through the JSON
	// history file on disk, and back out of a REPLAY - byte-identical or
	// the test fails. This is the strongest headless statement of "the
	// complete submitted text equals what the human typed".
	bool RoundTripsVerbatim(FAutomationTestBase& Test,
	                        const FString& Sentence, const FString& Tag)
	{
		const FString HistoryPath = FPaths::ConvertRelativePathToFull(
			FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("NexaTests"),
			                TEXT("input-integrity"),
			                Tag + TEXT(".jsonl")));
		IFileManager::Get().Delete(*HistoryPath, false, true, true);

		FString Error;
		{
			NexaCore::FAccountableState State;
			if (!State.OpenHistory(HistoryPath, Error))
			{
				Test.AddError(FString::Printf(
					TEXT("[%s] history did not open: %s"), *Tag, *Error));
				return false;
			}
			const NexaCore::FId Id = State.AddExpression(
				Sentence, NexaCore::Actors::AutomationFixture, Error);
			if (Id.IsEmpty())
			{
				Test.AddError(FString::Printf(
					TEXT("[%s] expression refused: %s"), *Tag, *Error));
				return false;
			}
			State.CloseHistory();
		}
		NexaCore::FAccountableState Replayed;
		if (!Replayed.ReplayFrom(HistoryPath, Error))
		{
			Test.AddError(FString::Printf(
				TEXT("[%s] replay refused: %s"), *Tag, *Error));
			return false;
		}
		if (Replayed.Expressions().Num() != 1)
		{
			Test.AddError(FString::Printf(
				TEXT("[%s] expected exactly one replayed expression"),
				*Tag));
			return false;
		}
		const FString& Back = Replayed.Expressions()[0].VerbatimWords;
		if (!Back.Equals(Sentence, ESearchCase::CaseSensitive))
		{
			Test.AddError(FString::Printf(
				TEXT("[%s] verbatim words changed through the round trip:\n"
				     "  typed:    '%s'\n  replayed: '%s'"),
				*Tag, *Sentence, *Back));
			return false;
		}
		return true;
	}
}

// ---------------------------------------------------------------------
// A1. Punctuation and non-ASCII input survive the full store->disk->replay
//     round trip exactly. EXACT: the owner's failure class, apostrophe
//     included. UNSEEN: heavier punctuation and non-English characters.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaVerbatimPunctuationTest,
	"NexaStool4D.Nexa.InputA.PunctuationSurvivesVerbatim",
	NexaInputTestFlags)
bool FNexaVerbatimPunctuationTest::RunTest(const FString& Parameters)
{
	// the EXACT failure class from the owner's live run
	UTEST_TRUE(TEXT("the owner's apostrophe sentence round-trips"),
	           RoundTripsVerbatim(
		           *this, TEXT("I don't know what this part is"),
		           TEXT("exact-apostrophe")));
	// UNSEEN wording: quotes, em dash, comma, question mark, non-ASCII
	UTEST_TRUE(TEXT("an unseen sentence with heavy punctuation and "
	                "non-ASCII characters round-trips"),
	           RoundTripsVerbatim(
		           *this,
		           FString(TEXT("Wait — isn't the \"seat\" too high "
		                        "for señora Müller, at 0.68 m?")),
		           TEXT("unseen-unicode")));
	return true;
}

// ---------------------------------------------------------------------
// A2. The Gameplay Debugger is DISABLED in the product definition - not
//     re-keyed, not recoloured. Re-enabling it becomes a failing test.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaDebuggerDisabledTest,
	"NexaStool4D.Nexa.InputA.GameplayDebuggerIsDisabled",
	NexaInputTestFlags)
bool FNexaDebuggerDisabledTest::RunTest(const FString& Parameters)
{
	const FString ProjectFile = FPaths::ConvertRelativePathToFull(
		FPaths::Combine(FPaths::ProjectDir(), TEXT("NexaStool4D.uproject")));
	FString Text;
	UTEST_TRUE(TEXT("the project definition reads"),
	           FFileHelper::LoadFileToString(Text, *ProjectFile));
	const int32 At = Text.Find(TEXT("\"GameplayDebugger\""));
	UTEST_TRUE(TEXT("the project explicitly names the GameplayDebugger "
	                "plugin (silence would mean engine-default ENABLED)"),
	           At != INDEX_NONE);
	// the Enabled flag inside this plugin's entry must be false
	const FString Entry = Text.Mid(At, 120);
	UTEST_TRUE(TEXT("the GameplayDebugger entry disables it"),
	           Entry.Contains(TEXT("\"Enabled\": false")));
	UTEST_FALSE(TEXT("and does not enable it"),
	            Entry.Contains(TEXT("\"Enabled\": true")));
	return true;
}

// ---------------------------------------------------------------------
// A3. Wiring tripwires (labelled as such): the panel derives the typing-
//     protection state from Slate keyboard focus, and the viewport client
//     swallows unconsumed keys while that state holds. These source scans
//     cannot prove OS-level key routing - the owner's walkthrough does -
//     but they make silently removing the wiring a visible test failure.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaTypingWiringTripwireTest,
	"NexaStool4D.Nexa.InputA.TypingProtectionWiringTripwire",
	NexaInputTestFlags)
bool FNexaTypingWiringTripwireTest::RunTest(const FString& Parameters)
{
	FString Panel;
	UTEST_TRUE(TEXT("the conversation panel source reads"),
	           FFileHelper::LoadFileToString(
		           Panel, *FPaths::ConvertRelativePathToFull(FPaths::Combine(
			           FPaths::ProjectDir(),
			           TEXT("Source/NexaStool4D/Nexa/UI/"
			                "SNexaConversationPanel.cpp")))));
	UTEST_TRUE(TEXT("the panel reads Slate keyboard focus"),
	           Panel.Contains(TEXT("HasKeyboardFocus")));
	UTEST_TRUE(TEXT("and drives the typing-protection state from it"),
	           Panel.Contains(TEXT("SetTypingActive(bFocused)")));

	FString ViewportClient;
	UTEST_TRUE(TEXT("the viewport client source reads"),
	           FFileHelper::LoadFileToString(
		           ViewportClient,
		           *FPaths::ConvertRelativePathToFull(FPaths::Combine(
			           FPaths::ProjectDir(),
			           TEXT("Source/NexaStool4D/Nexa/UI/"
			                "NexaGameViewportClient.cpp")))));
	UTEST_TRUE(TEXT("the viewport client checks the typing state"),
	           ViewportClient.Contains(TEXT("IsTypingActive()")));
	UTEST_TRUE(TEXT("and swallows keys while typing"),
	           ViewportClient.Contains(
		           TEXT("every other key is swallowed")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
