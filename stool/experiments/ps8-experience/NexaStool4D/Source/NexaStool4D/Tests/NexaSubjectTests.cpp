// WALLS 2 and 3 - the 3D view becomes answerable.
//
// Owner finding that motivated this: NEXA could answer about 13 numbers but
// was blind to the thing on screen, so "what is this" had no referent at
// all. And the earlier failure that shaped the matcher: substring matching
// resolved "seating" to the term "seat" and answered the wrong question.
//
// What these tests hold in place:
//   - a click resolves to a subject with an identity, a category and its
//     related quantities;
//   - "what is this" explains it, ALWAYS stating how much it may be
//     trusted - and says outright that the presentation shell is excluded
//     from every calculation;
//   - a named thing beats a stale selection;
//   - whole-word matching, so "seating" never resolves to "seat";
//   - a value question ("how tall is the seat") is NOT stolen by the
//     explain path;
//   - explaining is read-only: no purpose, no authority, no task, no
//     executor - proved at the real subsystem;
//   - the composer stays domain-free.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Domain/StoolRecords.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Nexa/Core/NexaAnswerComposer.h"
#include "Nexa/Core/NexaIntentInterpreter.h"
#include "Nexa/Evidence/StoolEvidenceCatalog.h"
#include "Nexa/Evidence/StoolSubjectCatalog.h"
#include "Nexa/UI/NexaConversationView.h"
#include "Occupant/Anthropometry.h"
#include "Occupant/OccupantPosture.h"

namespace
{
	constexpr EAutomationTestFlags NexaSubjectTestFlags =
		EAutomationTestFlags::EditorContext
		| EAutomationTestFlags::CommandletContext
		| EAutomationTestFlags::ProductFilter;

	struct FSubjectFixture
	{
		NexaDomain::FEvidencePackage Package;
		NexaOccupant::FWorkContext Context;
		NexaOccupant::FAnthropometryDataset Dataset;
		NexaEvidence::FStoolEvidenceCatalog Evidence;
		NexaEvidence::FStoolSubjectCatalog Subjects;

		void Build()
		{
			FString Error;
			const bool bDataset = NexaOccupant::LoadAnthropometryFromFile(
				NexaOccupant::DefaultDatasetPath(), Dataset, Error);
			Package.Baseline.SeatTopZ = 0.68;
			Package.Baseline.SupportRadius = 0.30;
			Package.Baseline.ArticleVersion = TEXT("1.3");
			Package.Baseline.DefinitionSha256 = TEXT("6CDC61FF6478AA00");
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
			Evidence.Build(&Package, &Context,
			               bDataset ? &Dataset : nullptr);
			Subjects.Build(&Package, &Context,
			               bDataset ? &Dataset : nullptr);
		}
	};

	NexaCore::FInterpretationRequest Ask(
		const FString& Words, const FSubjectFixture& Fixture,
		const FString& PointedId = FString())
	{
		NexaCore::FInterpretationRequest Request;
		Request.Expression.ExpressionId = TEXT("EXP-TEST");
		Request.Expression.VerbatimWords = Words;
		Request.Expression.Author = NexaCore::Actors::AutomationFixture;
		Request.Subjects = &Fixture.Subjects;
		Request.PointedSubjectId = PointedId;
		return Request;
	}

	FString Joined(const NexaCore::FComposedAnswer& Answer)
	{
		return FString::Join(Answer.Lines, TEXT(" | "));
	}
}

// ---------------------------------------------------------------------
// S1. A click gives "this" a referent, and the explanation always states
//     how much the thing may be trusted.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaExplainPointedSubjectTest,
	"NexaStool4D.Nexa.Subjects.PointedThingIsExplained",
	NexaSubjectTestFlags)
bool FNexaExplainPointedSubjectTest::RunTest(const FString& Parameters)
{
	FSubjectFixture Fixture;
	Fixture.Build();
	NexaCore::FStructuralInterpreter Interpreter;

	// the human clicked the seat, then asked about "this"
	const NexaCore::FInterpretation Reading = Interpreter.Interpret(
		Ask(TEXT("what is this?"), Fixture, TEXT("seat")),
		Fixture.Evidence);
	UTEST_TRUE(TEXT("'what is this' routes to EXPLAIN_SUBJECT"),
	           Reading.Primary
	               == NexaCore::EIntentClass::ExplainSubject);
	UTEST_EQUAL(TEXT("and resolves to the clicked thing"),
	            Reading.SubjectId, FString(TEXT("seat")));

	const NexaCore::FComposedAnswer Answer =
		NexaCore::ComposeSubjectExplanation(
			Fixture.Subjects, Fixture.Evidence,
			Fixture.Subjects.FindSubject(Reading.SubjectId));
	const FString Text = Joined(Answer);
	UTEST_TRUE(TEXT("it names the thing"), Text.Contains(TEXT("the seat")));
	UTEST_TRUE(TEXT("it says what it is for"),
	           Text.Contains(TEXT("sits on")));
	UTEST_TRUE(TEXT("it states the standing"),
	           Text.Contains(TEXT("VERIFIED")));
	UTEST_TRUE(TEXT("it says the calculations use it"),
	           Text.Contains(TEXT("calculations use it")));
	UTEST_TRUE(TEXT("it quotes the measurement it holds"),
	           Text.Contains(TEXT("0.680")));
	UTEST_TRUE(TEXT("it names where that came from"),
	           Text.Contains(TEXT("custody-verified")));
	UTEST_TRUE(TEXT("the answer rests on named evidence"),
	           Answer.FromEvidenceIds.Num() >= 1);
	return true;
}

// ---------------------------------------------------------------------
// R3-1. A tentative word suggestion may not silently overwrite a spatial
//       reference. This is the exact owner screenshot/session failure.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaSpatialLanguageConflictTest,
	"NexaStool4D.Nexa.R3.SpatialAndLanguageConflictIsExposed",
	NexaSubjectTestFlags)
bool FNexaSpatialLanguageConflictTest::RunTest(const FString& Parameters)
{
	FSubjectFixture Fixture;
	Fixture.Build();
	NexaCore::FStructuralInterpreter Interpreter;
	const NexaCore::FInterpretation Reading = Interpreter.Interpret(
		Ask(TEXT("i have circle in blue colour i want to know the name of "
		         "the part what i have circle may it is seat in orange colour"),
		    Fixture, TEXT("overlay.combined_com")),
		Fixture.Evidence);

	UTEST_TRUE(TEXT("the request remains an identity question"),
	           Reading.Primary == NexaCore::EIntentClass::ExplainSubject);
	UTEST_TRUE(TEXT("the conflict is explicit"),
	           Reading.bSubjectReferenceConflict);
	UTEST_EQUAL(TEXT("the spatial candidate is preserved"),
	            Reading.SpatialSubjectId,
	            FString(TEXT("overlay.combined_com")));
	UTEST_TRUE(TEXT("the named candidate is preserved"),
	           Reading.ReferencedSubjects.Num() > 0
	           && Reading.ReferencedSubjects[0]->SubjectId == TEXT("seat"));
	UTEST_TRUE(TEXT("neither candidate is silently selected"),
	           Reading.SubjectId.IsEmpty());
	UTEST_TRUE(TEXT("the restatement says it will not choose"),
	           Reading.RestatedOutcome.Contains(TEXT("will not silently choose")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaAccountablePathVisibleTest,
	"NexaStool4D.Nexa.R4.AccountableMiddleHasEveryNamedStage",
	NexaSubjectTestFlags)
bool FNexaAccountablePathVisibleTest::RunTest(const FString& Parameters)
{
	FSubjectFixture Fixture;
	Fixture.Build();
	NexaCore::FAccountableState EmptyState;
	const FString Summary = NexaUI::BuildAccountablePathSummary(
		EmptyState, Fixture.Evidence, 0);
	const TCHAR* Required[] = { TEXT("PURPOSE"), TEXT("REALITY"),
		TEXT("GAP"), TEXT("ROUTES"), TEXT("AUTHORITY"), TEXT("ACTION"),
		TEXT("VERIFY"), TEXT("RECONCILE") };
	for (const TCHAR* Stage : Required)
	{
		UTEST_TRUE(FString::Printf(TEXT("%s is visible"), Stage),
		           Summary.Contains(Stage));
	}
	UTEST_TRUE(TEXT("empty state is not presented as complete"),
	           Summary.Contains(TEXT("waiting"))
	           && Summary.Contains(TEXT("not started")));
	return true;
}

// ---------------------------------------------------------------------
// S2. THE HONESTY CASE: pointing at the presentation shell must be told
//     plainly that no calculation uses it. A viewer that lets decoration
//     pass for evidence is the failure this whole layer exists to stop.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaPresentationIsDisclosedTest,
	"NexaStool4D.Nexa.Subjects.PresentationOnlyIsDisclosed",
	NexaSubjectTestFlags)
bool FNexaPresentationIsDisclosedTest::RunTest(const FString& Parameters)
{
	FSubjectFixture Fixture;
	Fixture.Build();
	const NexaCore::FComposedAnswer Answer =
		NexaCore::ComposeSubjectExplanation(
			Fixture.Subjects, Fixture.Evidence,
			Fixture.Subjects.FindSubject(
				TEXT("presentation_only.backrest")));
	const FString Text = Joined(Answer);
	UTEST_TRUE(TEXT("the backrest is named"),
	           Text.Contains(TEXT("backrest")));
	UTEST_TRUE(TEXT("it is declared PRESENTATION"),
	           Text.Contains(TEXT("PRESENTATION")));
	UTEST_TRUE(TEXT("and no calculation uses it, in plain words"),
	           Text.Contains(TEXT("no calculation uses it")));
	UTEST_TRUE(TEXT("it refuses to quote a number for it"),
	           Text.Contains(TEXT("will not quote a number")));
	UTEST_TRUE(TEXT("the gap is on the record"),
	           Answer.NotAnswered.Num() >= 1);
	UTEST_EQUAL(TEXT("and it rests on NO evidence, because it has none"),
	            Answer.FromEvidenceIds.Num(), 0);
	return true;
}

// ---------------------------------------------------------------------
// S3. Whole-word matching, and the two capabilities not stealing each
//     other's sentences. This holds the owner's original failure shut.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaSubjectMatchingIsWholeWordTest,
	"NexaStool4D.Nexa.Subjects.MatchingIsWholeWordAndRoutingIsStable",
	NexaSubjectTestFlags)
bool FNexaSubjectMatchingIsWholeWordTest::RunTest(const FString& Parameters)
{
	FSubjectFixture Fixture;
	Fixture.Build();
	NexaCore::FStructuralInterpreter Interpreter;

	// "seating" must NOT resolve to the subject term "seat"
	const TArray<const NexaCore::FSubjectHandle*> Seating =
		Fixture.Subjects.MatchSubjectsByText(
			TEXT("what is the weight of human seating in the chair"));
	for (const NexaCore::FSubjectHandle* Subject : Seating)
	{
		UTEST_TRUE(TEXT("'seating' never resolves to the seat"),
		           Subject->SubjectId != TEXT("seat"));
	}
	// and the person IS found in that sentence, by the word "human"
	bool bFoundPerson = false;
	for (const NexaCore::FSubjectHandle* Subject : Seating)
	{
		if (Subject->Category == NexaCore::ESubjectCategory::Person)
		{
			bFoundPerson = true;
		}
	}
	UTEST_TRUE(TEXT("the word 'human' finds the modelled person"),
	           bFoundPerson);

	// a naked value question is NOT hijacked by the explain path
	const NexaCore::FInterpretation Value = Interpreter.Interpret(
		Ask(TEXT("how tall is the seat?"), Fixture, TEXT("base")),
		Fixture.Evidence);
	UTEST_TRUE(TEXT("'how tall is the seat' stays a value QUESTION"),
	           Value.Primary == NexaCore::EIntentClass::Question);

	// a NAMED thing beats a stale click
	const NexaCore::FInterpretation Named = Interpreter.Interpret(
		Ask(TEXT("explain the backrest"), Fixture, TEXT("column")),
		Fixture.Evidence);
	UTEST_TRUE(TEXT("naming a thing is an explain request"),
	           Named.Primary == NexaCore::EIntentClass::ExplainSubject);
	UTEST_TRUE(TEXT("and the NAMED thing wins over what was clicked"),
	           Named.SubjectId.Contains(TEXT("backrest")));

	// "what is this" with nothing pointed at: an ANSWER listing what can
	// be explained, never "your words meant nothing"
	const NexaCore::FInterpretation Nothing = Interpreter.Interpret(
		Ask(TEXT("what is this"), Fixture), Fixture.Evidence);
	UTEST_TRUE(TEXT("it is still an explain request"),
	           Nothing.Primary == NexaCore::EIntentClass::ExplainSubject);
	const NexaCore::FComposedAnswer Answer =
		NexaCore::ComposeSubjectExplanation(Fixture.Subjects,
		                                    Fixture.Evidence, nullptr);
	const FString Text = Joined(Answer);
	UTEST_TRUE(TEXT("it lists what CAN be explained"),
	           Text.Contains(TEXT("VERIFIED"))
	               && Text.Contains(TEXT("PRESENTATION")));
	UTEST_TRUE(TEXT("and asks the human to point or name"),
	           Answer.bAsksBack);
	return true;
}

// ---------------------------------------------------------------------
// S4. Things that cannot be clicked yet say so, instead of failing
//     silently - and the overlays are explained as RESULTS, not objects.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaOverlaysAreExplainableTest,
	"NexaStool4D.Nexa.Subjects.OverlaysAndPersonAreExplainable",
	NexaSubjectTestFlags)
bool FNexaOverlaysAreExplainableTest::RunTest(const FString& Parameters)
{
	FSubjectFixture Fixture;
	Fixture.Build();

	const NexaCore::FComposedAnswer Arrow =
		NexaCore::ComposeSubjectExplanation(
			Fixture.Subjects, Fixture.Evidence,
			Fixture.Subjects.FindSubject(TEXT("overlay.force_arrow")));
	const FString ArrowText = Joined(Arrow);
	UTEST_TRUE(TEXT("an overlay is explained as a computed result"),
	           ArrowText.Contains(TEXT("COMPUTED"))
	               && ArrowText.Contains(TEXT("what the numbers say")));
	// EXPECTATION MOVED, and the reason belongs in the code: this used
	// to assert "cannot click". That sentence was true until checkpoint
	// R2 built the pen, and then it became a stale limitation stated as
	// a fact - the owner drew around one of these in their own live run
	// and was told they could not point at it. What must be asserted now
	// is that the answer tells them HOW to point at it, not that it
	// refuses. The old wording is deliberately asserted ABSENT so it
	// cannot creep back.
	UTEST_TRUE(TEXT("and it says how to point at it, now that the pen "
	                "exists"),
	           ArrowText.Contains(TEXT("draw around it with the pen")));
	UTEST_FALSE(TEXT("and no longer claims it cannot be pointed at"),
	            ArrowText.Contains(TEXT("cannot click")));

	// the person: explained from the dataset, or honestly absent when no
	// dataset shipped
	if (const NexaCore::FSubjectHandle* Person =
		    Fixture.Subjects.FindSubject(TEXT("occupant")))
	{
		const NexaCore::FComposedAnswer Answer =
			NexaCore::ComposeSubjectExplanation(Fixture.Subjects,
			                                    Fixture.Evidence, Person);
		const FString Text = Joined(Answer);
		UTEST_TRUE(TEXT("the person is explained as modelled from data"),
		           Text.Contains(TEXT("MODELLED_PERSON"))
		               && Text.Contains(TEXT("percentile")));
		UTEST_TRUE(TEXT("with the body quantities NEXA holds"),
		           Answer.FromEvidenceIds.Num() >= 1);
	}
	else
	{
		AddInfo(TEXT("no shipped dataset - the person is honestly absent "
		             "from the subject catalogue"));
	}
	return true;
}

// ---------------------------------------------------------------------
// S4b. THE TWO LIVE TRAPS, held shut. Both were substring matching, found
//      in real runs, one in the catalogue and one in the cue tables:
//        - "declared" contains "red", which turned a clarification into a
//          request to repaint something;
//        - an earlier sentence's size word made a later "what is this?"
//          into a size question answered with four numbers.
//      And the correction case: the newest words must be able to win.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaWordBoundaryTrapsTest,
	"NexaStool4D.Nexa.Subjects.WordBoundaryAndNewestWordsWin",
	NexaSubjectTestFlags)
bool FNexaWordBoundaryTrapsTest::RunTest(const FString& Parameters)
{
	FSubjectFixture Fixture;
	Fixture.Build();
	NexaCore::FStructuralInterpreter Interpreter;

	// TRAP 1: an ordinary word containing a colour name
	const NexaCore::FInterpretation Declared = Interpreter.Interpret(
		Ask(TEXT("treat the bench as declared and answer on that basis"),
		    Fixture), Fixture.Evidence);
	UTEST_TRUE(TEXT("'declared' is NOT read as a colour request"),
	           Declared.Primary
	               != NexaCore::EIntentClass::UnsupportedChange);
	UTEST_TRUE(TEXT("and no capability is falsely named"),
	           Declared.UnsupportedCapability.IsEmpty());
	// a REAL colour request still is one
	const NexaCore::FInterpretation Colour = Interpreter.Interpret(
		Ask(TEXT("make the cushion red"), Fixture), Fixture.Evidence);
	UTEST_TRUE(TEXT("an actual colour word is still caught"),
	           Colour.Primary
	               == NexaCore::EIntentClass::UnsupportedChange);

	// TRAP 2: an earlier size word must not reclassify a later question
	NexaCore::FInterpretationRequest Later =
		Ask(TEXT("what is this?"), Fixture, TEXT("column"));
	Later.EarlierWords = {
		TEXT("what is the height of the seat?"),
		TEXT("is the bench height right for a shorter person?") };
	const NexaCore::FInterpretation Explain =
		Interpreter.Interpret(Later, Fixture.Evidence);
	UTEST_TRUE(TEXT("'what is this?' after size questions still EXPLAINS"),
	           Explain.Primary
	               == NexaCore::EIntentClass::ExplainSubject);
	UTEST_FALSE(TEXT("and is not treated as a size question"),
	            Explain.bAsksDimension);
	UTEST_EQUAL(TEXT("it explains the thing pointed at"),
	            Explain.SubjectId, FString(TEXT("column")));

	// THE CORRECTION: the newest words own the reading
	NexaCore::FInterpretationRequest Correction =
		Ask(TEXT("wrong i have asked weight of human"), Fixture);
	Correction.EarlierWords = {
		TEXT("what is the weight of human seating in the chair?") };
	const NexaCore::FInterpretation Corrected =
		Interpreter.Interpret(Correction, Fixture.Evidence);
	UTEST_TRUE(TEXT("a correction is recognised as one"),
	           Corrected.bCorrectsPreviousReading);
	bool bFoundBodyMass = false;
	bool bFoundSeatHeight = false;
	for (const NexaCore::FEvidenceHandle* Handle
	     : Corrected.ReferencedEvidence)
	{
		if (Handle->EvidenceId == TEXT("EV-LARGEST-WEIGHT"))
		{
			bFoundBodyMass = true;
		}
		if (Handle->EvidenceId == TEXT("EV-SEAT-HEIGHT"))
		{
			bFoundSeatHeight = true;
		}
	}
	if (Fixture.Evidence.Find(TEXT("EV-LARGEST-WEIGHT")))
	{
		UTEST_TRUE(TEXT("the corrected question resolves to BODY MASS"),
		           bFoundBodyMass);
	}
	else
	{
		AddInfo(TEXT("no shipped dataset - body mass is honestly absent "
		             "from the catalogue, so this leg is skipped"));
	}
	UTEST_FALSE(TEXT("and no longer to the seat height it wrongly picked"),
	            bFoundSeatHeight);
	return true;
}

// ---------------------------------------------------------------------
// S5. The subject-answering code stays DOMAIN-FREE in the core: the
//     composer must contain no stool vocabulary of its own.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaSubjectCoreIsDomainFreeTest,
	"NexaStool4D.Nexa.Subjects.CoreSubjectCodeIsDomainFree",
	NexaSubjectTestFlags)
bool FNexaSubjectCoreIsDomainFreeTest::RunTest(const FString& Parameters)
{
	const TCHAR* Files[] = { TEXT("NexaAnswerComposer.cpp"),
	                         TEXT("NexaSubjectCatalog.cpp") };
	const TCHAR* DomainWords[] = { TEXT("stool"), TEXT("seat"),
	                               TEXT("footring"), TEXT("bench"),
	                               TEXT("backrest"), TEXT("column") };
	for (const TCHAR* File : Files)
	{
		FString Source;
		UTEST_TRUE(FString::Printf(TEXT("%s reads"), File),
		           FFileHelper::LoadFileToString(
			           Source, *FPaths::ConvertRelativePathToFull(
				           FPaths::Combine(
					           FPaths::ProjectDir(),
					           TEXT("Source/NexaStool4D/Nexa/Core"),
					           File))));
		for (const TCHAR* Word : DomainWords)
		{
			UTEST_FALSE(FString::Printf(
				            TEXT("%s contains no domain word '%s'"), File,
				            Word),
			            Source.Contains(Word));
		}
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
