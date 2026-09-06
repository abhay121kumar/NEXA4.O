// CP2 tests.
//
// Most of these prove a REFUSAL, because that is where the value is. It is
// easy to write a conversation that always produces something; the contract
// requires one that declines to invent an understanding, declines to record a
// conclusion with no provenance, and declines to let a later instruction
// quietly drop an earlier goal.
//
// The first test is the layering guard. It reads the actual source files of
// Nexa/Core/ and fails if any of them includes a domain header. Without it,
// "no stool-specific concept in the universal core" would be an intention
// rather than a fact.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Nexa/Core/NexaAccountableState.h"
#include "Nexa/Core/NexaIntentInterpreter.h"

namespace
{
	constexpr EAutomationTestFlags NexaTestFlags =
		EAutomationTestFlags::EditorContext
		| EAutomationTestFlags::CommandletContext
		| EAutomationTestFlags::ProductFilter;

	// A catalogue built in the test, so the core tests never depend on the
	// stool. That the core CAN be driven by a fabricated catalogue is itself
	// evidence the boundary holds.
	class FFakeCatalog final : public NexaCore::IEvidenceCatalog
	{
	public:
		TArray<NexaCore::FEvidenceHandle> List;

		virtual const TArray<NexaCore::FEvidenceHandle>& Handles()
			const override
		{
			return List;
		}
		virtual FString DomainDescription() const override
		{
			return TEXT("a test fixture, not a real domain");
		}

		void AddHandle(const FString& Id, const FString& Name,
		               const TArray<FString>& Terms,
		               NexaCore::EEvidenceStanding Standing, double Value)
		{
			NexaCore::FEvidenceHandle Handle;
			Handle.EvidenceId = Id;
			Handle.HumanName = Name;
			Handle.HumanTerms = Terms;
			Handle.Unit = TEXT("m");
			Handle.Standing = Standing;
			Handle.bNumeric = true;
			Handle.Value = Value;
			Handle.SourceNote = TEXT("test fixture");
			List.Add(Handle);
		}
	};

	NexaCore::FExpressionRecord MakeExpression(const FString& Words)
	{
		NexaCore::FExpressionRecord Record;
		Record.ExpressionId = TEXT("EXP-TEST");
		Record.VerbatimWords = Words;
		Record.Author = TEXT("test");
		return Record;
	}
}

// ---------------------------------------------------------------------
// 1. The universal core must not know about any domain.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaCoreIsDomainFreeTest,
	"NexaStool4D.Nexa.CoreIsDomainFree", NexaTestFlags)
bool FNexaCoreIsDomainFreeTest::RunTest(const FString& Parameters)
{
	const FString CoreDir = FPaths::ConvertRelativePathToFull(
		FPaths::Combine(FPaths::ProjectDir(),
		                TEXT("Source/NexaStool4D/Nexa/Core")));
	UTEST_TRUE(FString::Printf(TEXT("core directory exists (%s)"), *CoreDir),
	           IFileManager::Get().DirectoryExists(*CoreDir));

	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(CoreDir / TEXT("*.h")), true,
	                              false);
	TArray<FString> Sources;
	IFileManager::Get().FindFiles(Sources, *(CoreDir / TEXT("*.cpp")), true,
	                             false);
	Files.Append(Sources);
	UTEST_TRUE(TEXT("the core has files to check"), Files.Num() >= 6);

	// Every folder whose concepts must stay out of the core. Custody is
	// allowed: it is byte-level integrity, not domain meaning, and the core
	// legitimately needs strict JSON and SHA-256.
	const TCHAR* Forbidden[] = {
		TEXT("Domain/"), TEXT("Occupant/"), TEXT("Stability/"),
		TEXT("Motion/"), TEXT("LoadCases/"), TEXT("Projection/"),
		TEXT("Interaction/"), TEXT("Nexa/Evidence/"),
	};

	for (const FString& File : Files)
	{
		FString Text;
		const FString Path = CoreDir / File;
		UTEST_TRUE(FString::Printf(TEXT("read %s"), *File),
		           FFileHelper::LoadFileToString(Text, *Path));
		for (const TCHAR* Folder : Forbidden)
		{
			const FString Needle =
				FString::Printf(TEXT("#include \"%s"), Folder);
			UTEST_FALSE(
				FString::Printf(
					TEXT("%s must not include from %s - the core is "
					     "universal"), *File, Folder),
				Text.Contains(Needle));
		}
	}
	return true;
}

// ---------------------------------------------------------------------
// 2. The human's words survive everything.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaVerbatimPreservedTest,
	"NexaStool4D.Nexa.VerbatimWordsPreserved", NexaTestFlags)
bool FNexaVerbatimPreservedTest::RunTest(const FString& Parameters)
{
	NexaCore::FAccountableState State;
	FString Error;

	const FString Original =
		TEXT("This stool does not work for a shorter person at this bench.");
	const NexaCore::FId ExpressionId =
		State.AddExpression(Original, NexaCore::Actors::AutomationFixture, Error);
	UTEST_FALSE(TEXT("the expression records"), ExpressionId.IsEmpty());

	// an empty expression is refused rather than stored as a blank
	UTEST_TRUE(TEXT("an empty expression is refused"),
	           State.AddExpression(TEXT("   "), NexaCore::Actors::AutomationFixture, Error)
	               .IsEmpty());

	NexaCore::FUnderstandingRecord Understanding;
	Understanding.ExpressionId = ExpressionId;
	Understanding.RestatedOutcome = TEXT("something entirely different");
	const NexaCore::FId UnderstandingId =
		State.AddUnderstanding(Understanding, Error);
	UTEST_FALSE(TEXT("the understanding records"), UnderstandingId.IsEmpty());

	// judging it appends a new record; the original stays exactly as stated
	const NexaCore::FId Judged = State.JudgeUnderstanding(
		UnderstandingId, NexaCore::EUnderstandingJudgement::Corrected,
		TEXT("no, I meant the bench is too high"), Error);
	UTEST_FALSE(TEXT("the judgement records"), Judged.IsEmpty());
	UTEST_EQUAL(TEXT("both understandings are kept, none overwritten"),
	            State.Understandings().Num(), 2);
	UTEST_TRUE(TEXT("the original understanding is untouched"),
	           State.FindUnderstanding(UnderstandingId)->Judgement
	               == NexaCore::EUnderstandingJudgement::Pending);

	// and the human's sentence is still byte-identical
	UTEST_EQUAL(TEXT("verbatim words unchanged"),
	            State.Expressions()[0].VerbatimWords, Original);

	// a second judgement on the same record is refused
	UTEST_TRUE(TEXT("re-judging the same understanding is refused"),
	           State.JudgeUnderstanding(
		           UnderstandingId,
		           NexaCore::EUnderstandingJudgement::Accepted, FString(),
		           Error).IsEmpty());
	// and a correction with no text is refused
	UTEST_TRUE(TEXT("an empty correction is refused"),
	           State.JudgeUnderstanding(
		           Judged, NexaCore::EUnderstandingJudgement::Corrected,
		           TEXT("  "), Error).IsEmpty());
	return true;
}

// ---------------------------------------------------------------------
// 3. Provenance and acyclicity are structural, not optional.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaProvenanceTest,
	"NexaStool4D.Nexa.ProvenanceAndAcyclicity", NexaTestFlags)
bool FNexaProvenanceTest::RunTest(const FString& Parameters)
{
	NexaCore::FAccountableState State;
	FString Error;

	// a record naming a source that does not exist is refused
	NexaCore::FUnderstandingRecord Orphan;
	Orphan.ExpressionId = TEXT("EXP-DOES-NOT-EXIST");
	Orphan.RestatedOutcome = TEXT("something");
	UTEST_TRUE(TEXT("an understanding with an unknown source is refused"),
	           State.AddUnderstanding(Orphan, Error).IsEmpty());

	const NexaCore::FId ExpressionId =
		State.AddExpression(TEXT("make it work"), NexaCore::Actors::AutomationFixture, Error);
	NexaCore::FUnderstandingRecord Understanding;
	Understanding.ExpressionId = ExpressionId;
	Understanding.RestatedOutcome = TEXT("you want it corrected");
	const NexaCore::FId UnderstandingId =
		State.AddUnderstanding(Understanding, Error);

	NexaCore::FPurposeRecord Purpose;
	Purpose.UnderstandingId = UnderstandingId;
	Purpose.OutcomeStatement = TEXT("correct the situation");
	Purpose.Status = NexaCore::EPurposeStatus::Accepted;
	const NexaCore::FId PurposeId = State.AddPurpose(Purpose, Error);
	UTEST_FALSE(TEXT("the purpose records"), PurposeId.IsEmpty());

	// a route with no derivation is refused: it could never be audited
	NexaCore::FRouteRecord Undocumented;
	Undocumented.PurposeId = PurposeId;
	Undocumented.Description = TEXT("just do it");
	UTEST_TRUE(TEXT("a route with no derivation is refused"),
	           State.AddRoute(Undocumented, Error).IsEmpty());
	UTEST_TRUE(TEXT("and it says why"),
	           Error.Contains(TEXT("derived")));

	NexaCore::FRouteRecord RouteA;
	RouteA.PurposeId = PurposeId;
	RouteA.Kind = NexaCore::ERouteKind::NoChange;
	RouteA.Description = TEXT("nothing needs to change");
	RouteA.DerivedFrom = { TEXT("the state already satisfies the purpose") };
	const NexaCore::FId RouteAId = State.AddRoute(RouteA, Error);

	NexaCore::FRouteRecord RouteB;
	RouteB.PurposeId = PurposeId;
	RouteB.Kind = NexaCore::ERouteKind::ConfigureExisting;
	RouteB.Description = TEXT("set an existing adjustment");
	RouteB.DerivedFrom = { TEXT("an adjustable quantity exists") };
	const NexaCore::FId RouteBId = State.AddRoute(RouteB, Error);

	// a decision considering only ONE route is refused: that is a template
	NexaCore::FDecisionRecord Single;
	Single.PurposeId = PurposeId;
	Single.Verdict = NexaCore::EDecisionVerdict::Chosen;
	Single.ChosenRouteId = RouteAId;
	Single.ConsideredRouteIds = { RouteAId };
	Single.Reason = TEXT("because");
	UTEST_TRUE(TEXT("a one-route decision is refused"),
	           State.AddDecision(Single, Error).IsEmpty());
	UTEST_TRUE(TEXT("and it says one route is not a choice"),
	           Error.Contains(TEXT("not a choice")));

	// a HOLD that names no condition is refused
	NexaCore::FDecisionRecord VagueHold;
	VagueHold.PurposeId = PurposeId;
	VagueHold.Verdict = NexaCore::EDecisionVerdict::Held;
	VagueHold.ConsideredRouteIds = { RouteAId, RouteBId };
	VagueHold.Reason = TEXT("not sure");
	UTEST_TRUE(TEXT("a HOLD with no named condition is refused"),
	           State.AddDecision(VagueHold, Error).IsEmpty());

	// a chosen decision that also names a hold condition is refused
	NexaCore::FDecisionRecord Both;
	Both.PurposeId = PurposeId;
	Both.Verdict = NexaCore::EDecisionVerdict::Chosen;
	Both.ChosenRouteId = RouteAId;
	Both.ConsideredRouteIds = { RouteAId, RouteBId };
	Both.HoldCondition = NexaCore::EHoldCondition::MissingDecisiveFact;
	Both.Reason = TEXT("both at once");
	UTEST_TRUE(TEXT("choosing and holding at once is refused"),
	           State.AddDecision(Both, Error).IsEmpty());

	// a well-formed decision is accepted
	NexaCore::FDecisionRecord Good;
	Good.PurposeId = PurposeId;
	Good.Verdict = NexaCore::EDecisionVerdict::Chosen;
	Good.ChosenRouteId = RouteBId;
	Good.ConsideredRouteIds = { RouteAId, RouteBId };
	Good.Reason = TEXT("the adjustable route serves the purpose without "
	                   "modifying the article");
	const NexaCore::FId DecisionId = State.AddDecision(Good, Error);
	UTEST_FALSE(FString::Printf(TEXT("a proper decision records (%s)"),
	                            *Error),
	            DecisionId.IsEmpty());

	FString Offender;
	UTEST_TRUE(FString::Printf(TEXT("every derived record has provenance "
	                                "(offender: %s)"), *Offender),
	           State.EveryDerivedRecordHasProvenance(Offender));
	UTEST_TRUE(TEXT("the graph is acyclic"), State.IsAcyclic());

	// staleness propagates from the purpose the decision rests on
	const int32 Marked = State.MarkStaleByEvidence(PurposeId);
	UTEST_EQUAL(TEXT("the decision was marked stale, not deleted"), Marked,
	            1);
	UTEST_TRUE(TEXT("the decision still exists, flagged"),
	           State.FindDecision(DecisionId)->bStale);
	return true;
}

// ---------------------------------------------------------------------
// 4. A task that cannot be judged, or is unbounded, is refused.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaTaskBoundsTest,
	"NexaStool4D.Nexa.TaskMustBeBounded", NexaTestFlags)
bool FNexaTaskBoundsTest::RunTest(const FString& Parameters)
{
	NexaCore::FAccountableState State;
	FString Error;
	const NexaCore::FId ExpressionId =
		State.AddExpression(TEXT("do the thing"), NexaCore::Actors::AutomationFixture, Error);
	NexaCore::FUnderstandingRecord Understanding;
	Understanding.ExpressionId = ExpressionId;
	Understanding.RestatedOutcome = TEXT("you want the thing done");
	const NexaCore::FId UnderstandingId =
		State.AddUnderstanding(Understanding, Error);
	NexaCore::FPurposeRecord Purpose;
	Purpose.UnderstandingId = UnderstandingId;
	Purpose.OutcomeStatement = TEXT("do the thing");
	const NexaCore::FId PurposeId = State.AddPurpose(Purpose, Error);

	NexaCore::FRouteRecord R1, R2;
	R1.PurposeId = R2.PurposeId = PurposeId;
	R1.Description = TEXT("route one");
	R2.Description = TEXT("route two");
	R1.DerivedFrom = R2.DerivedFrom = { TEXT("test") };
	R1.Kind = NexaCore::ERouteKind::NoChange;
	R2.Kind = NexaCore::ERouteKind::BoundedModification;
	const NexaCore::FId R1Id = State.AddRoute(R1, Error);
	const NexaCore::FId R2Id = State.AddRoute(R2, Error);

	NexaCore::FDecisionRecord Decision;
	Decision.PurposeId = PurposeId;
	Decision.Verdict = NexaCore::EDecisionVerdict::Chosen;
	Decision.ChosenRouteId = R2Id;
	Decision.ConsideredRouteIds = { R1Id, R2Id };
	Decision.Reason = TEXT("test");
	const NexaCore::FId DecisionId = State.AddDecision(Decision, Error);

	// no allowed paths: unbounded, refused
	NexaCore::FTaskContractRecord Unbounded;
	Unbounded.DecisionId = DecisionId;
	Unbounded.Objective = TEXT("change something");
	Unbounded.AcceptanceConditions = { TEXT("it works") };
	UTEST_TRUE(TEXT("a task with no allowed paths is refused"),
	           State.AddTaskContract(Unbounded, Error).IsEmpty());

	// no acceptance conditions: unjudgeable, refused
	NexaCore::FTaskContractRecord Unjudgeable;
	Unjudgeable.DecisionId = DecisionId;
	Unjudgeable.Objective = TEXT("change something");
	Unjudgeable.AllowedPaths = { TEXT("proposals/T1/") };
	UTEST_TRUE(TEXT("a task with no acceptance conditions is refused"),
	           State.AddTaskContract(Unjudgeable, Error).IsEmpty());
	UTEST_TRUE(TEXT("and it says the judgement must be fixed first"),
	           Error.Contains(TEXT("before it runs")));

	NexaCore::FTaskContractRecord Good;
	Good.DecisionId = DecisionId;
	Good.Objective = TEXT("write a proposal document");
	Good.AllowedPaths = { TEXT("proposals/T1/") };
	Good.AllowedOperations = { TEXT("create") };
	Good.AcceptanceConditions = { TEXT("the file parses"),
	                              TEXT("no baseline path is touched") };
	Good.TimeoutSeconds = 30.0;
	UTEST_FALSE(TEXT("a bounded, judgeable task records"),
	            State.AddTaskContract(Good, Error).IsEmpty());

	// a verification with no verdict, or a rejection with no detail, refused
	NexaCore::FExecutorResultRecord Result;
	Result.TaskId = State.Tasks()[0].TaskId;
	Result.ProviderId = TEXT("mock");
	Result.RawPayload = TEXT("{}");
	const NexaCore::FId ResultId = State.AddExecutorResult(Result, Error);
	UTEST_FALSE(TEXT("the result records"), ResultId.IsEmpty());
	UTEST_FALSE(TEXT("the payload was hashed on the way in"),
	            State.Results()[0].ReturnedPayloadSha256.IsEmpty());

	NexaCore::FVerificationRecord Silent;
	Silent.ResultId = ResultId;
	Silent.ChecksRun = { TEXT("parsed") };
	Silent.Verdict = NexaCore::EVerificationVerdict::Rejected;
	UTEST_TRUE(TEXT("a rejection with no detail is refused"),
	           State.AddVerification(Silent, Error).IsEmpty());
	return true;
}

// ---------------------------------------------------------------------
// 5. The interpreter states what it does NOT understand.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaInterpreterHonestyTest,
	"NexaStool4D.Nexa.InterpreterReportsWhatItMissed", NexaTestFlags)
bool FNexaInterpreterHonestyTest::RunTest(const FString& Parameters)
{
	FFakeCatalog Catalog;
	Catalog.AddHandle(TEXT("EV-A"), TEXT("bench height"),
	                  { TEXT("bench") },
	                  NexaCore::EEvidenceStanding::Declared, 0.90);
	Catalog.AddHandle(TEXT("EV-B"), TEXT("stability margin"),
	                  { TEXT("stability") },
	                  NexaCore::EEvidenceStanding::Verified, 5.0);
	Catalog.AddHandle(TEXT("EV-C"), TEXT("seat travel"),
	                  { TEXT("adjust") },
	                  NexaCore::EEvidenceStanding::Absent, 0.0);

	NexaCore::FStructuralInterpreter Interpreter;

	// words it cannot map must be reported, never quietly dropped
	const NexaCore::FInterpretation Nonsense = Interpreter.Interpret(
		MakeExpression(TEXT("The flibbertigibbet wobbles the grommet.")),
		Catalog);
	UTEST_TRUE(TEXT("unmapped words are reported"),
	           Nonsense.UnmappedPhrases.Num() > 0);
	UTEST_TRUE(TEXT("an unintelligible request produces questions, not an "
	                "answer"),
	           Nonsense.OpenQuestions.Num() > 0);
	UTEST_TRUE(TEXT("the intent is admitted to be unclear"),
	           Nonsense.Primary == NexaCore::EIntentClass::Unclear);

	// a protect clause becomes a separate constraint, not part of the goal
	const NexaCore::FInterpretation Protected = Interpreter.Interpret(
		MakeExpression(TEXT("Fix the bench without making stability worse.")),
		Catalog);
	UTEST_TRUE(TEXT("the protect clause is detected"),
	           Protected.bHasProtectClause);
	UTEST_TRUE(TEXT("the protect clause keeps the human's words"),
	           Protected.ProtectClause.Contains(TEXT("stability")));
	UTEST_TRUE(TEXT("the intent is read as a correction"),
	           Protected.Primary == NexaCore::EIntentClass::Improve);
	UTEST_TRUE(TEXT("it is restated for judgement"),
	           !Protected.RestatedOutcome.IsEmpty());
	UTEST_TRUE(TEXT("the restatement mentions the protected thing"),
	           Protected.RestatedOutcome.Contains(TEXT("protect")));

	// referring to something ABSENT must produce a question about it
	const NexaCore::FInterpretation Missing = Interpreter.Interpret(
		MakeExpression(TEXT("Can we adjust it?")), Catalog);
	bool bAsksAboutAbsent = false;
	for (const FString& Question : Missing.OpenQuestions)
	{
		if (Question.Contains(TEXT("seat travel")))
		{
			bAsksAboutAbsent = true;
		}
	}
	UTEST_TRUE(TEXT("referring to an absent quantity raises a question"),
	           bAsksAboutAbsent);

	// an evaluation request is not read as a request to change anything
	const NexaCore::FInterpretation Evaluate = Interpreter.Interpret(
		MakeExpression(TEXT("Is it ok for the bench?")), Catalog);
	UTEST_TRUE(TEXT("an evaluation is read as an evaluation"),
	           Evaluate.Primary == NexaCore::EIntentClass::Evaluate);
	UTEST_TRUE(TEXT("and says so, so no change is implied"),
	           Evaluate.RestatedOutcome.Contains(TEXT("not a change")));

	// the interpreter never mutates the expression it was given
	NexaCore::FExpressionRecord Original =
		MakeExpression(TEXT("Fix the bench."));
	const FString Before = Original.VerbatimWords;
	Interpreter.Interpret(Original, Catalog);
	UTEST_EQUAL(TEXT("the expression is untouched by interpretation"),
	            Original.VerbatimWords, Before);
	return true;
}

// ---------------------------------------------------------------------
// 5b. The fallback is honest ABOUT ITSELF (owner correction 3): it labels
//     itself STRUCTURAL_FALLBACK in every reading, REFUSES what it cannot
//     interpret instead of guessing confidently, says when a reading could
//     go more than one way, and carries standing constraints into every
//     later reading. Probed with paraphrases outside the tuned phrases.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaFallbackSelfHonestyTest,
	"NexaStool4D.Nexa.FallbackInterpreterHonestAboutItself", NexaTestFlags)
bool FNexaFallbackSelfHonestyTest::RunTest(const FString& Parameters)
{
	FFakeCatalog Catalog;
	Catalog.AddHandle(TEXT("EV-A"), TEXT("bench height"),
	                  { TEXT("bench") },
	                  NexaCore::EEvidenceStanding::Declared, 0.90);
	Catalog.AddHandle(TEXT("EV-B"), TEXT("stability margin"),
	                  { TEXT("stability") },
	                  NexaCore::EEvidenceStanding::Verified, 5.0);
	NexaCore::FStructuralInterpreter Interpreter;

	auto AssumptionsMention =
		[](const NexaCore::FInterpretation& Reading, const FString& Needle)
	{
		for (const FString& Assumption : Reading.Assumptions)
		{
			if (Assumption.Contains(Needle))
			{
				return true;
			}
		}
		return false;
	};

	// an unseen paraphrase with mappable words: readable, and labelled
	const NexaCore::FInterpretation Paraphrase = Interpreter.Interpret(
		MakeExpression(TEXT("Could someone still manage at the bench "
		                    "without trouble?")), Catalog);
	UTEST_TRUE(TEXT("a readable paraphrase is not refused"),
	           Paraphrase.Standing
	               != NexaCore::EInterpretationStanding::Refused);
	UTEST_TRUE(TEXT("every reading names STRUCTURAL_FALLBACK, never "
	                "language understanding"),
	           AssumptionsMention(Paraphrase, TEXT("STRUCTURAL_FALLBACK")));

	// An unrelated request: an explicit REFUSAL, not a confident guess.
	//
	// This sentence was changed on 2026-09-02, and the reason matters: it
	// used to be "Paint it blue for the trade show next month", which was
	// genuinely unreadable when the interpreter had no capability routing.
	// Checkpoint E gave it one, so that sentence now correctly routes to
	// UNSUPPORTED_CAPABILITY ("I understood the outcome and target, but
	// there is no verified capability") - which is the owner's required
	// behaviour, and is proved by
	// NexaStool4D.Nexa.AnswerE.HeldOutWordingsRouteCorrectly. The REFUSED
	// path still needs a case with no cue, no capability and no domain
	// word at all, and this is one. The expectation moved because the
	// behaviour improved, not to turn a red test green.
	const NexaCore::FInterpretation Unrelated = Interpreter.Interpret(
		MakeExpression(TEXT("The quarterly logistics review was "
		                    "rescheduled again.")), Catalog);
	UTEST_TRUE(TEXT("what it cannot read, it refuses to interpret"),
	           Unrelated.Standing
	               == NexaCore::EInterpretationStanding::Refused);
	UTEST_TRUE(TEXT("the refusal says why"),
	           !Unrelated.RefusalReason.IsEmpty());
	UTEST_TRUE(TEXT("and still asks rather than going silent"),
	           Unrelated.OpenQuestions.Num() > 0);

	// mapped words with no readable intent: the ambiguity is SAID
	const NexaCore::FInterpretation Ambiguous = Interpreter.Interpret(
		MakeExpression(TEXT("The bench. The stability.")), Catalog);
	UTEST_TRUE(TEXT("mapped words without an intent are tentative"),
	           Ambiguous.Standing
	               == NexaCore::EInterpretationStanding::Tentative);
	UTEST_TRUE(TEXT("the ambiguity is stated, not silently resolved"),
	           Ambiguous.Ambiguities.Num() > 0);

	// standing constraints ride along into every later reading
	NexaCore::FInterpretationRequest Request;
	Request.Expression = MakeExpression(TEXT("Is the bench ok?"));
	Request.StandingConstraints = {
		TEXT("from your own words: \"without making stability worse\"") };
	const NexaCore::FInterpretation Constrained =
		Interpreter.Interpret(Request, Catalog);
	UTEST_TRUE(TEXT("a standing constraint is restated with the reading"),
	           AssumptionsMention(Constrained, TEXT("still in force")));
	return true;
}

// ---------------------------------------------------------------------
// 6. All six route kinds exist and are distinct.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaAllRouteKindsTest,
	"NexaStool4D.Nexa.AllSixRouteKindsExist", NexaTestFlags)
bool FNexaAllRouteKindsTest::RunTest(const FString& Parameters)
{
	// The contract requires all six to be reachable. A system that can only
	// produce a modification proposal is a template, not reasoning.
	UTEST_EQUAL(TEXT("six route kinds"), NexaCore::AllRouteKinds().Num(), 6);
	TSet<FString> Names;
	for (const NexaCore::ERouteKind Kind : NexaCore::AllRouteKinds())
	{
		const FString Name = NexaCore::RouteKindName(Kind);
		UTEST_FALSE(FString::Printf(TEXT("%s is named"), *Name),
		            Name == TEXT("UNKNOWN"));
		UTEST_FALSE(TEXT("each kind has plain-language text"),
		            FString(NexaCore::RouteKindHumanText(Kind)).IsEmpty());
		Names.Add(Name);
	}
	UTEST_EQUAL(TEXT("all six names are distinct"), Names.Num(), 6);

	// every HOLD condition must be nameable and explainable
	const NexaCore::EHoldCondition Conditions[] = {
		NexaCore::EHoldCondition::MissingDecisiveFact,
		NexaCore::EHoldCondition::RoutesInseparable,
		NexaCore::EHoldCondition::WouldWorsenDeclaredConstraint,
		NexaCore::EHoldCondition::AuthorityRefused,
		NexaCore::EHoldCondition::ResultUnverifiable,
		NexaCore::EHoldCondition::PurposeUnresolved,
	};
	for (const NexaCore::EHoldCondition Condition : Conditions)
	{
		UTEST_FALSE(TEXT("the hold condition is named"),
		            FString(NexaCore::HoldConditionName(Condition))
			            == TEXT("UNKNOWN"));
		UTEST_TRUE(TEXT("and explained in plain words"),
		           FString(NexaCore::HoldConditionHumanText(Condition))
			           .Len() > 20);
	}
	return true;
}

// ---------------------------------------------------------------------
// 7. History round-trip: the conversation replays from the file.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaHistoryReplayTest,
	"NexaStool4D.Nexa.HistoryReplays", NexaTestFlags)
bool FNexaHistoryReplayTest::RunTest(const FString& Parameters)
{
	const FString Path = FPaths::ConvertRelativePathToFull(
		FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("NexaTests"),
		                TEXT("replay.jsonl")));
	IFileManager::Get().Delete(*Path, false, true, true);

	const FString Sentence =
		TEXT("It \"does not\" work for a shorter person \\ at this bench.");

	{
		NexaCore::FAccountableState State;
		FString Error;
		UTEST_TRUE(FString::Printf(TEXT("history opens (%s)"), *Error),
		           State.OpenHistory(Path, Error));
		const NexaCore::FId ExpressionId =
			State.AddExpression(Sentence, NexaCore::Actors::AutomationFixture, Error);
		UTEST_FALSE(TEXT("expression records"), ExpressionId.IsEmpty());
		State.AddTranscript(NexaCore::ESpeaker::Human, Sentence,
		                    ExpressionId);
		State.AddTranscript(NexaCore::ESpeaker::Nexa,
		                    TEXT("What I think you want: ..."),
		                    ExpressionId);
		State.CloseHistory();
	}

	NexaCore::FAccountableState Replayed;
	FString Error;
	UTEST_TRUE(FString::Printf(TEXT("history replays (%s)"), *Error),
	           Replayed.ReplayFrom(Path, Error));
	UTEST_EQUAL(TEXT("the expression came back"),
	            Replayed.Expressions().Num(), 1);
	// quotes and backslashes must survive the round trip byte for byte
	UTEST_EQUAL(TEXT("verbatim words survive escaping and replay"),
	            Replayed.Expressions()[0].VerbatimWords, Sentence);
	UTEST_EQUAL(TEXT("both transcript lines came back"),
	            Replayed.Transcript().Num(), 2);
	UTEST_TRUE(TEXT("the speaker is preserved"),
	           Replayed.Transcript()[0].Speaker
	               == NexaCore::ESpeaker::Human);

	// a corrupt line is a refusal, never a silent skip
	FFileHelper::SaveStringToFile(
		FString(TEXT("{\"record\":\"expression\",\"id\":\"EXP-0001\"}\n"
		             "this is not json\n")),
		*Path);
	NexaCore::FAccountableState Broken;
	FString BrokenError;
	UTEST_FALSE(TEXT("a corrupt history is refused, not partly replayed"),
	            Broken.ReplayFrom(Path, BrokenError));
	UTEST_TRUE(TEXT("and it names the line"),
	           BrokenError.Contains(TEXT("line 2")));

	IFileManager::Get().Delete(*Path, false, true, true);
	return true;
}

// ---------------------------------------------------------------------
// 8. A constraint stated once must survive later instructions.
//
//    This test exists because a live qualification run failed it. The
//    opening sentence carried "without making stability worse", the human
//    answered a follow-up question, and the purpose formed from the answer
//    alone - dropping the constraint. That is the exact failure the frozen
//    contract forbids, so it is locked here.
// ---------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaConstraintPersistsTest,
	"NexaStool4D.Nexa.ConstraintSurvivesLaterInstructions", NexaTestFlags)
bool FNexaConstraintPersistsTest::RunTest(const FString& Parameters)
{
	// the extractor keeps the human's own words, not a lower-cased copy
	FString Clause;
	UTEST_TRUE(TEXT("a protect clause is found"),
	           NexaCore::ExtractProtectClause(
		           TEXT("Fix the bench without making Stability worse."),
		           Clause));
	UTEST_EQUAL(TEXT("the clause is the human's own text"), Clause,
	            FString(TEXT("without making Stability worse.")));

	UTEST_FALSE(TEXT("a sentence with no protect clause reports none"),
	            NexaCore::ExtractProtectClause(
		            TEXT("Raise the seat please."), Clause));

	// every protect cue must be detected, or a constraint could slip through
	const TCHAR* Sentences[] = {
		TEXT("do it without worsening stability"),
		TEXT("do it without breaking stability"),
		TEXT("do it but keep stability"),
		TEXT("do it but do not touch stability"),
		TEXT("do it as long as stability holds"),
		TEXT("do it while keeping stability"),
		TEXT("do it without losing stability"),
	};
	for (const TCHAR* Sentence : Sentences)
	{
		UTEST_TRUE(FString::Printf(TEXT("protect clause found in: %s"),
		                           Sentence),
		           NexaCore::ExtractProtectClause(Sentence, Clause));
	}

	// the earliest cue wins, so the whole tail of THAT sentence is captured
	UTEST_TRUE(TEXT("the earliest cue is used"),
	           NexaCore::ExtractProtectClause(
		           TEXT("A but keep B without losing C"), Clause));
	UTEST_TRUE(TEXT("so the clause spans to the end of the sentence"),
	           Clause.Contains(TEXT("without losing C")));

	// but it must STOP at the sentence end. A live run joined the whole
	// conversation and the clause swallowed the next, unrelated utterance
	// into the constraint.
	UTEST_TRUE(TEXT("a clause is found in the first sentence"),
	           NexaCore::ExtractProtectClause(
		           TEXT("Fix it without making stability worse? Now treat "
		                "the bench as declared."), Clause));
	UTEST_EQUAL(TEXT("the clause ends at its own sentence"), Clause,
	            FString(TEXT("without making stability worse?")));
	UTEST_FALSE(TEXT("and does not swallow the next utterance"),
	            Clause.Contains(TEXT("declared")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
