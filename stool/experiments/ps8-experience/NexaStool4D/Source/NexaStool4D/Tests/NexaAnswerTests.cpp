// CHECKPOINT E - intent routing and answering. Expected behaviour frozen
// BEFORE this implementation in nexa/docs/CHECKPOINT-E-EXPECTED-v1.0.md.
//
// The owner's live failure: "i want to know what is the length of stool"
// came back as "these words meant nothing to me: want, know, length, stool"
// while the catalogue held eight verified quantities.
//
// Per the anti-loop rule: the EXACT failing sentence is one test; the
// others use wording that appears nowhere in the source or fixtures.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Domain/StoolRecords.h"
#include "Nexa/Core/NexaAnswerComposer.h"
#include "Nexa/Core/NexaIntentInterpreter.h"
#include "Nexa/Evidence/StoolEvidenceCatalog.h"
#include "Occupant/Anthropometry.h"
#include "Occupant/OccupantPosture.h"

namespace
{
	constexpr EAutomationTestFlags NexaAnswerTestFlags =
		EAutomationTestFlags::EditorContext
		| EAutomationTestFlags::CommandletContext
		| EAutomationTestFlags::ProductFilter;

	// The REAL stool catalogue over fixture inputs - the same vocabulary
	// the live application answers from.
	struct FAnswerFixture
	{
		NexaDomain::FEvidencePackage Package;
		NexaOccupant::FWorkContext Context;
		NexaOccupant::FAnthropometryDataset Dataset;
		NexaEvidence::FStoolEvidenceCatalog Catalog;
		bool bDataset = false;

		void Build()
		{
			FString Error;
			bDataset = NexaOccupant::LoadAnthropometryFromFile(
				NexaOccupant::DefaultDatasetPath(), Dataset, Error);
			Package.Baseline.SeatTopZ = 0.68;
			Package.Baseline.SupportRadius = 0.30;
			Package.Baseline.ArticleVersion = TEXT("1.3");
			Package.Baseline.DefinitionSha256 = TEXT("ABCDEF0123456789");
			NexaDomain::FComponentRecord Seat;
			Seat.Name = TEXT("seat");
			Seat.Radius = 0.18;
			Package.Baseline.Components.Add(Seat);
			Package.MarginThresholdNm = 5.0;
			Context.bDeclared = true;
			Context.BenchHeightM = 0.90;
			Context.WorkDistanceM = 0.45;
			Context.bFootringDeclared = true;
			Context.FootringHeightM = 0.20;
			Context.FootringRadiusM = 0.22;
			Catalog.Build(&Package, &Context,
			              bDataset ? &Dataset : nullptr);
		}
	};

	NexaCore::FExpressionRecord Said(const FString& Words)
	{
		NexaCore::FExpressionRecord Record;
		Record.ExpressionId = TEXT("EXP-TEST");
		Record.VerbatimWords = Words;
		Record.Author = NexaCore::Actors::AutomationFixture;
		return Record;
	}

	FString JoinLines(const NexaCore::FComposedAnswer& Answer)
	{
		return FString::Join(Answer.Lines, TEXT(" | "));
	}
}

// ---------------------------------------------------------------------
// E1. THE OWNER'S EXACT SENTENCE. It must route to QUESTION and produce an
//     answer carrying real numbers - never "these words meant nothing".
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaOwnerQuestionTest,
	"NexaStool4D.Nexa.AnswerE.OwnerExactQuestionIsAnswered",
	NexaAnswerTestFlags)
bool FNexaOwnerQuestionTest::RunTest(const FString& Parameters)
{
	FAnswerFixture Fixture;
	Fixture.Build();
	NexaCore::FStructuralInterpreter Interpreter;

	const NexaCore::FInterpretation Reading = Interpreter.Interpret(
		Said(TEXT("i want to know what is the length of stool")),
		Fixture.Catalog);
	UTEST_TRUE(TEXT("the owner's sentence routes to QUESTION"),
	           Reading.Primary == NexaCore::EIntentClass::Question);
	UTEST_TRUE(TEXT("it is recognised as asking about a measurement"),
	           Reading.bAsksDimension);
	UTEST_TRUE(TEXT("the reading is not a refusal"),
	           Reading.Standing
	               != NexaCore::EInterpretationStanding::Refused);
	// the exact regression: the old code reported these as meaningless
	for (const FString& Question : Reading.OpenQuestions)
	{
		UTEST_FALSE(TEXT("NEXA never says the words meant nothing to it"),
		            Question.Contains(TEXT("meant nothing")));
	}

	const NexaCore::FComposedAnswer Answer = NexaCore::ComposeAnswer(
		Fixture.Catalog, Reading.ReferencedEvidence,
		Reading.bAsksDimension);
	const FString Text = JoinLines(Answer);
	UTEST_TRUE(TEXT("the answer carries the verified seat height 0.680"),
	           Text.Contains(TEXT("0.680")));
	UTEST_TRUE(TEXT("and the base support radius 0.300"),
	           Text.Contains(TEXT("0.300")));
	UTEST_TRUE(TEXT("each number says how solid it is"),
	           Text.Contains(TEXT("verified")));
	UTEST_TRUE(TEXT("the answer names the evidence it came from"),
	           Answer.FromEvidenceIds.Num() >= 2);
	UTEST_TRUE(TEXT("and asks which measurement was meant, in the same "
	                "message"),
	           Answer.bAsksBack
	               && Text.Contains(TEXT("Which of those did you mean")));
	return true;
}

// ---------------------------------------------------------------------
// E2. HELD-OUT wordings, none of which appear in the source or fixtures.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaHeldOutRoutingTest,
	"NexaStool4D.Nexa.AnswerE.HeldOutWordingsRouteCorrectly",
	NexaAnswerTestFlags)
bool FNexaHeldOutRoutingTest::RunTest(const FString& Parameters)
{
	FAnswerFixture Fixture;
	Fixture.Build();
	NexaCore::FStructuralInterpreter Interpreter;

	// a) a specific value, asked plainly
	{
		const NexaCore::FInterpretation Reading = Interpreter.Interpret(
			Said(TEXT("how tall is the seat?")), Fixture.Catalog);
		UTEST_TRUE(TEXT("'how tall is the seat' is a question"),
		           Reading.Primary == NexaCore::EIntentClass::Question);
		const NexaCore::FComposedAnswer Answer = NexaCore::ComposeAnswer(
			Fixture.Catalog, Reading.ReferencedEvidence,
			Reading.bAsksDimension);
		UTEST_TRUE(TEXT("and it is answered with the seat height"),
		           JoinLines(Answer).Contains(TEXT("0.680")));
	}
	// b) asking what exists at all
	{
		const NexaCore::FInterpretation Reading = Interpreter.Interpret(
			Said(TEXT("what do you know about this workstation")),
			Fixture.Catalog);
		UTEST_TRUE(TEXT("'what do you know' is an inventory request"),
		           Reading.Primary == NexaCore::EIntentClass::Inventory);
		const NexaCore::FComposedAnswer Answer =
			NexaCore::ComposeInventory(Fixture.Catalog);
		const FString Text = JoinLines(Answer);
		UTEST_TRUE(TEXT("the inventory separates verified from declared"),
		           Text.Contains(TEXT("Measured and verified"))
		               && Text.Contains(TEXT("Told to me, not measured")));
		UTEST_TRUE(TEXT("and names what is missing"),
		           Text.Contains(TEXT("Things I know I am missing")));
	}
	// c) a change with no capability: understood, then held
	{
		const NexaCore::FInterpretation Reading = Interpreter.Interpret(
			Said(TEXT("turn the cushion blue please")), Fixture.Catalog);
		UTEST_TRUE(TEXT("a colour request is an unsupported capability"),
		           Reading.Primary
		               == NexaCore::EIntentClass::UnsupportedChange);
		UTEST_TRUE(TEXT("and the missing capability is named"),
		           Reading.UnsupportedCapability.Contains(TEXT("colour")));
		UTEST_TRUE(TEXT("the restatement shows NEXA understood it"),
		           Reading.RestatedOutcome.Contains(TEXT("colour")));
	}
	// d) a size change: also unsupported, named as geometry
	{
		const NexaCore::FInterpretation Reading = Interpreter.Interpret(
			Said(TEXT("can you make the footrest bigger")),
			Fixture.Catalog);
		UTEST_TRUE(TEXT("a size change is an unsupported capability"),
		           Reading.Primary
		               == NexaCore::EIntentClass::UnsupportedChange);
		UTEST_TRUE(TEXT("named as changing geometry size"),
		           Reading.UnsupportedCapability.Contains(TEXT("size")));
	}
	// e) a genuine evaluation still routes to the purpose loop
	{
		const NexaCore::FInterpretation Reading = Interpreter.Interpret(
			Said(TEXT("is this stool suitable for a shorter operator")),
			Fixture.Catalog);
		UTEST_TRUE(TEXT("an evaluation is NOT hijacked by the answer path"),
		           Reading.Primary == NexaCore::EIntentClass::Evaluate);
	}
	return true;
}

// ---------------------------------------------------------------------
// E3. An answer NEVER invents: asking about something the catalogue names
//     as ABSENT reports the absence by name, and offers no number.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaAnswerNeverInventsTest,
	"NexaStool4D.Nexa.AnswerE.AbsenceIsAnsweredNotInvented",
	NexaAnswerTestFlags)
bool FNexaAnswerNeverInventsTest::RunTest(const FString& Parameters)
{
	FAnswerFixture Fixture;
	Fixture.Build();
	NexaCore::FStructuralInterpreter Interpreter;

	// the catalogue names floor friction as a deliberate absence
	const NexaCore::FInterpretation Reading = Interpreter.Interpret(
		Said(TEXT("tell me the friction of the floor")), Fixture.Catalog);
	UTEST_TRUE(TEXT("it is read as a question"),
	           Reading.Primary == NexaCore::EIntentClass::Question);
	const NexaCore::FComposedAnswer Answer = NexaCore::ComposeAnswer(
		Fixture.Catalog, Reading.ReferencedEvidence,
		Reading.bAsksDimension);
	const FString Text = JoinLines(Answer);
	UTEST_TRUE(TEXT("the absence is stated plainly"),
	           Text.Contains(TEXT("I do not have this")));
	UTEST_TRUE(TEXT("the missing thing is named on the record"),
	           Answer.NotAnswered.Num() >= 1);
	UTEST_TRUE(TEXT("and NEXA says it will not invent it"),
	           Text.Contains(TEXT("will not invent")));
	return true;
}

// ---------------------------------------------------------------------
// E4. The composer is DOMAIN-FREE: an empty catalogue produces an honest
//     "I hold nothing" rather than a crash or a fabricated answer, and the
//     core file mentions no stool vocabulary.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaAnswerComposerIsUniversalTest,
	"NexaStool4D.Nexa.AnswerE.ComposerIsDomainFree",
	NexaAnswerTestFlags)
bool FNexaAnswerComposerIsUniversalTest::RunTest(const FString& Parameters)
{
	NexaEvidence::FStoolEvidenceCatalog Empty;
	Empty.Build(nullptr, nullptr, nullptr);
	const NexaCore::FComposedAnswer Answer =
		NexaCore::ComposeInventory(Empty);
	UTEST_TRUE(TEXT("an empty catalogue answers honestly"),
	           JoinLines(Answer).Contains(TEXT("nothing"))
	               || Answer.NotAnswered.Num() > 0);

	FString Source;
	UTEST_TRUE(TEXT("the composer source reads"),
	           FFileHelper::LoadFileToString(
		           Source, *FPaths::ConvertRelativePathToFull(
			           FPaths::Combine(
				           FPaths::ProjectDir(),
				           TEXT("Source/NexaStool4D/Nexa/Core/"
				                "NexaAnswerComposer.cpp")))));
	const TCHAR* DomainWords[] = { TEXT("stool"), TEXT("seat"),
	                               TEXT("footring"), TEXT("bench"),
	                               TEXT("occupant") };
	for (const TCHAR* Word : DomainWords)
	{
		UTEST_FALSE(FString::Printf(
			            TEXT("the universal composer contains no domain "
			                 "word '%s'"), Word),
		            Source.Contains(Word));
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
