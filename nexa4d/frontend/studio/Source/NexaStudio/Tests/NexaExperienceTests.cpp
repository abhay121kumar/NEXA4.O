// Phase 10 automation tests (headless, -nullrhi). Frozen before the interface was wired.
// What is proven here is the part of the experience that only exists inside the engine: the camera easing, the
// view-only explode displacement, and the fact that the instruction box refuses ordinary words honestly while no
// language model is configured. Search, inventory, inspection, history and progress are proven in the core suite;
// what is checked here is that the app asks the core rather than reimplementing it.
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include <algorithm>

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Misc/Paths.h"
#include "NexaCameraPawn.h"
#include "NexaEntityActor.h"
#include "NexaProjectionSubsystem.h"
#include "nexa/world/origin.hpp"

namespace
{
	constexpr EAutomationTestFlags NexaXFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter;
	const FString XFixture = FString(TEXT(NEXA4D_ROOT)) / TEXT("backend/assets/fixtures/v1/piston_assembly.json");

	struct FXWorld
	{
		UWorld* World = nullptr;
		FXWorld()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("NexaExperienceTest"));
			FWorldContext& Ctx = GEngine->CreateNewWorldContext(EWorldType::Game); Ctx.SetCurrentWorld(World);
			FURL URL; World->InitializeActorsForPlay(URL); World->BeginPlay();
		}
		~FXWorld() { if (World) { GEngine->DestroyWorldContext(World); World->DestroyWorld(false); } }
		UNexaProjectionSubsystem* Projection() const { return World->GetSubsystem<UNexaProjectionSubsystem>(); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaSearchReachesTheCore, "NexaStudio.Experience.P10_1_SearchAndInventoryComeFromTheCore", NexaXFlags)
bool FNexaSearchReachesTheCore::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection(); FString Err;
	if (!P || !P->LoadWorldFile(XFixture, Err)) { AddError(Err); return false; }
	P->RefineSome(10000);
	auto hits = P->Search(TEXT("crankshaft"));
	TestTrue(TEXT("a part is found by name"), hits.Num() >= 1 && hits[0].Name == TEXT("crankshaft"));
	TestTrue(TEXT("the found part is a real projected entity"), P->ActorFor(hits[0].Entity) != nullptr);
	TestEqual(TEXT("nothing is invented"), P->Search(TEXT("chandelier")).Num(), 0);
	auto inventory = P->Inventory();
	int32 counted = 0;
	for (const auto& row : inventory) counted += row.Count;
	TestEqual(TEXT("the inventory accounts for every part"), counted, P->EntityCount());
	TestTrue(TEXT("the inventory is grouped, not a flat list"), inventory.Num() >= 1 && inventory.Num() < P->EntityCount());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaInspectionIsSimpleFirst, "NexaStudio.Experience.P10_2_InspectionIsSimpleUntilAsked", NexaXFlags)
bool FNexaInspectionIsSimpleFirst::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection(); FString Err;
	if (!P || !P->LoadWorldFile(XFixture, Err)) { AddError(Err); return false; }
	P->RefineSome(10000);
	uint64 Block = 0;
	for (const auto& Pair : P->GetKernel()->view().entities()) if (Pair.second.name == "block") Block = Pair.first;
	const FString simple = P->Inspect(Block, false);
	const FString technical = P->Inspect(Block, true);
	TestTrue(TEXT("the plain answer names the part"), simple.Contains(TEXT("This is the block")));
	TestFalse(TEXT("the plain answer shows no identifiers"), simple.Contains(TEXT("entity id")));
	TestTrue(TEXT("the technical answer is available"), technical.Contains(TEXT("entity id")) && technical.Contains(TEXT("component ")));
	TestTrue(TEXT("the technical answer still starts plainly"), technical.StartsWith(TEXT("This is the block")));
	TestTrue(TEXT("inspecting nothing gives nothing"), P->Inspect(999999, false).IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaExplodeIsAView, "NexaStudio.Experience.P10_3_ExplodeMovesActorsNotTheWorld", NexaXFlags)
bool FNexaExplodeIsAView::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection(); FString Err;
	if (!P || !P->LoadWorldFile(XFixture, Err)) { AddError(Err); return false; }
	P->RefineSome(10000);
	uint64 Piston = 0;
	for (const auto& Pair : P->GetKernel()->view().entities()) if (Pair.second.name == "piston_1") Piston = Pair.first;
	ANexaEntityActor* Actor = P->ActorFor(Piston);
	if (!TestNotNull(TEXT("piston actor"), Actor)) return false;
	const FVector before = Actor->GetActorLocation();
	const uint64 hashBefore = P->ContentHash();
	P->SetExplode(1.0f);
	const FVector after = Actor->GetActorLocation();
	TestTrue(TEXT("the part moved on screen"), FVector::Dist(before, after) > 10.0);
	TestTrue(TEXT("the world did not change"), P->ContentHash() == hashBefore);
	P->SetExplode(0.0f);
	TestTrue(TEXT("collapsing puts it back"), Actor->GetActorLocation().Equals(before, 0.5f));
	TestTrue(TEXT("and still nothing changed in the world"), P->ContentHash() == hashBefore);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaCameraEases, "NexaStudio.Experience.P10_4_CameraMovesSmoothlyAndArrives", NexaXFlags)
bool FNexaCameraEases::RunTest(const FString&)
{
	FXWorld TW;
	ANexaCameraPawn* Cam = TW.World->SpawnActor<ANexaCameraPawn>();
	if (!TestNotNull(TEXT("camera pawn"), Cam)) return false;
	Cam->SetSmoothing(true);
	Cam->WantedTarget = FVector(500.f, 0.f, 0.f);
	Cam->WantedDistanceCm = 900.f;
	const FVector start = Cam->GetActorLocation();
	Cam->Tick(0.016f);
	const FVector afterOneFrame = Cam->GetActorLocation();
	TestTrue(TEXT("one frame does not teleport the camera"), FVector::Dist(start, afterOneFrame) > 0.5 &&
	         !afterOneFrame.Equals(FVector(500.f - 900.f * FMath::Cos(FMath::DegreesToRadians(-25.f)), 0.f, 0.f), 1.f));
	TestTrue(TEXT("it is still travelling"), Cam->IsMoving());
	for (int32 i = 0; i < 400 && Cam->IsMoving(); ++i) Cam->Tick(0.016f);
	TestFalse(TEXT("it arrives"), Cam->IsMoving());
	TestTrue(TEXT("it arrives where it was sent"), FMath::IsNearlyEqual(Cam->DistanceCm, 900.f, 0.1f) &&
	         Cam->Target.Equals(FVector(500.f, 0.f, 0.f), 0.1f));
	Cam->SetSmoothing(false);
	Cam->WantedDistanceCm = 300.f;
	Cam->Zoom(1.0f);
	TestFalse(TEXT("smoothing can be switched off for an instant move"), Cam->IsMoving());
	return true;
}

// Changed 2026-09-07 with its reason: this check used to assert that ordinary words were refused because no language
// model was configured, which was true then. The application now reads ordinary words with its own interpreter, so
// the honest requirement is the opposite for words it understands, and the same for words it does not.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaInstructionHonesty, "NexaStudio.Experience.P10_5_WordsAreUnderstoodOrRefusedHonestly", NexaXFlags)
bool FNexaInstructionHonesty::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection(); FString Err;
	if (!P || !P->LoadWorldFile(XFixture, Err)) { AddError(Err); return false; }
	P->RefineSome(10000);
	const uint64 hashBefore = P->ContentHash();
	FString reply;
	const bool nonsense = P->Say(TEXT("frobnicate the piston"), reply);
	TestFalse(TEXT("words it cannot understand are not pretended to be understood"), nonsense);
	TestTrue(TEXT("and the word it did not know is named"), reply.Contains(TEXT("frobnicate")));
	TestTrue(TEXT("nothing changed"), P->ContentHash() == hashBefore);
	TestEqual(TEXT("but it is still remembered as asked for"), P->HistoryLines().Num(), 1);
	FString wider;
	const bool understood = P->Say(TEXT("make the block wider"), wider);
	TestTrue(TEXT("ordinary words it understands are carried out"), understood && P->ContentHash() != hashBefore);
	TestTrue(TEXT("the change is explained"), wider.Contains(TEXT("width of block")));
	const uint64 hashAfterWider = P->ContentHash();

	uint64 Crank = 0;
	for (const auto& Pair : P->GetKernel()->view().entities()) if (Pair.second.name == "crankshaft") Crank = Pair.first;
	const FString structured = FString::Printf(TEXT("{\"schema\":\"nexa.modification.v1\",\"action\":\"rename\",\"target\":\"crankshaft\",\"text\":\"main shaft\"}"));
	const bool applied = P->ApplyInstruction(structured, reply);
	TestTrue(TEXT("a structured instruction is carried out"), applied);
	TestTrue(TEXT("and it took effect"), P->GetKernel()->view().entity(Crank).name == "main shaft");
	TestEqual(TEXT("the history holds all three"), P->HistoryLines().Num(), 3);
	FString undoReply;
	TestTrue(TEXT("taking it back works"), P->UndoInstruction(undoReply));
	TestTrue(TEXT("and the world is exactly as it was before that instruction"), P->ContentHash() == hashAfterWider);
	TestTrue(TEXT("the history marks what was taken back"), P->HistoryLines()[2].StartsWith(TEXT("(undone)")));
	TestTrue(TEXT("and taking back the spoken change as well returns the world to the start"), P->UndoInstruction(undoReply) && P->ContentHash() == hashBefore);
	TestTrue(TEXT("putting the spoken change back works"), P->RedoInstruction(undoReply));
	FString redoReply;
	TestTrue(TEXT("putting it back works"), P->RedoInstruction(redoReply));
	TestTrue(TEXT("and it is applied again"), P->GetKernel()->view().entity(Crank).name == "main shaft");
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaProgressIsShown, "NexaStudio.Experience.P10_6_ProgressIsReportedWhileBuilding", NexaXFlags)
bool FNexaProgressIsShown::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection(); FString Err;
	if (!P || !P->LoadWorldFile(XFixture, Err)) { AddError(Err); return false; }
	P->RefineSome(10000);
	const FString idle = P->ProgressLine();
	TestTrue(TEXT("when nothing is being built it says so"), idle.StartsWith(TEXT("Finished")));
	const uint64 Root = P->GetKernel()->view().roots()[0];
	for (int32 c = 0; c < 6; ++c)
		P->GetKernel()->scheduleJob("gen", [Root, c](const std::atomic<bool>&) {
			nexa::transactions::WorldChangeSet cs;
			nexa::foundation::PropertyBag g; g.set("primitive", std::string("box")); g.set("x", nexa::foundation::metres(0.05));
			for (int32 i = 0; i < 50; ++i)
				cs.ops.push_back(nexa::transactions::ops::addEntityWith("p_" + std::to_string(c) + "_" + std::to_string(i), "generated.part", Root, {{"geometry", g}}));
			return cs;
		});
	const FString building = P->ProgressLine();
	TestTrue(TEXT("while work is pending it says what is happening"), building.StartsWith(TEXT("Building")));
	int32 guard = 0;
	while ((P->GetKernel()->pendingJobs() > 0 || P->HasPendingProjectionWork()) && guard++ < 4000) P->Tick(0.016f);
	TestTrue(TEXT("and finishes"), P->ProgressLine().StartsWith(TEXT("Finished")));
	TestEqual(TEXT("with every generated part present"), P->EntityCount(), 15 + 300);
	return true;
}

// ---- the product loop, inside the application: a sentence makes a thing, another sentence changes it
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaSentenceMakesAThing, "NexaStudio.Experience.P10_7_ASentenceMakesARecognizableThing", NexaXFlags)
bool FNexaSentenceMakesAThing::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	P->NewWorld(TEXT("spoken"));
	FString reply;
	const bool started = P->Say(TEXT("Make me a simple three-legged wooden stool about 45 cm high."), reply);
	TestTrue(TEXT("the sentence is understood and creation begins"), started);
	TestTrue(TEXT("the reply says what was understood"), reply.Contains(TEXT("stool")) && reply.Contains(TEXT("3 legs")));
	TestTrue(TEXT("something is visible in the very first frame"), P->EntityCount() >= 1 && P->IsCreating());
	int32 guard = 0;
	while ((P->IsCreating() || P->HasPendingProjectionWork() || P->GetKernel()->pendingJobs() > 0) && guard++ < 400) P->Tick(0.016f);
	TestEqual(TEXT("the stool has its six parts"), P->EntityCount(), 6);
	TestEqual(TEXT("five of them are drawn (the whole stool itself has no shape of its own)"), P->ActorCount(), 5);
	// recognizable: the seat sits above the legs, the legs reach the floor and stand wider at the bottom
	uint64 Seat = 0; TArray<uint64> Legs;
	for (const auto& Pair : P->GetKernel()->view().entities()) { if (Pair.second.name == "seat") Seat = Pair.first; if (Pair.second.name.rfind("leg ", 0) == 0) Legs.Add(Pair.first); }
	const ANexaEntityActor* SeatActor = P->ActorFor(Seat);
	TestNotNull(TEXT("seat actor"), SeatActor);
	TestEqual(TEXT("three legs"), Legs.Num(), 3);
	bool legsBelowSeat = SeatActor != nullptr;
	for (uint64 L : Legs) { const ANexaEntityActor* A = P->ActorFor(L); if (!A || A->GetActorLocation().Z >= SeatActor->GetActorLocation().Z) legsBelowSeat = false; }
	TestTrue(TEXT("every leg is below the seat"), legsBelowSeat);
	// added 2026-09-07: a thing made from a sentence brings its own assembly with it, and the app can play it
	TestTrue(TEXT("the making has a length of time the app can play"), P->GetDuration() > 0.0);
	P->SetTime(P->GetDuration()); P->Tick(0.016f);   // assembled: at time zero the seat is still held above the legs
	TestTrue(TEXT("the seat top stands at the height asked for once assembled"), SeatActor && FMath::IsNearlyEqual(SeatActor->GetActorLocation().Z + 1.5f, 45.f, 0.05f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaSentenceChangesAThing, "NexaStudio.Experience.P10_8_ASentenceChangesTheThingAndUndoTakesItBack", NexaXFlags)
bool FNexaSentenceChangesAThing::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	P->NewWorld(TEXT("spoken"));
	FString reply;
	P->Say(TEXT("Make me a three-legged wooden stool about 45 cm high."), reply);
	int32 guard = 0;
	while ((P->IsCreating() || P->HasPendingProjectionWork()) && guard++ < 400) P->Tick(0.016f);
	const uint64 hashBefore = P->ContentHash();
	uint64 Root = P->GetKernel()->view().roots()[0];
	const bool taller = P->Say(TEXT("make it taller"), reply);
	TestTrue(TEXT("make it taller is carried out"), taller);
	const auto H = P->GetKernel()->view().readNumber(Root, "state.height_m");
	TestTrue(TEXT("the stool is taller"), H && FMath::IsNearlyEqual(*H, 0.54, 1e-6));
	TestTrue(TEXT("the consequences were named"), reply.Contains(TEXT("also changes")) && reply.Contains(TEXT("leg 1")));
	P->SetTime(P->GetDuration()); P->Tick(0.016f);
	uint64 Seat = 0; for (const auto& Pair : P->GetKernel()->view().entities()) if (Pair.second.name == "seat") Seat = Pair.first;
	const ANexaEntityActor* SeatActor = P->ActorFor(Seat);
	TestTrue(TEXT("the seat on screen moved up with it"), SeatActor && FMath::IsNearlyEqual(SeatActor->GetActorLocation().Z + 1.5f, 54.f, 0.05f));
	const bool wider = P->Say(TEXT("make the seat wider"), reply);
	TestTrue(TEXT("make the seat wider is carried out"), wider);
	FString undo;
	TestTrue(TEXT("one undo takes back the last change"), P->UndoInstruction(undo));
	TestTrue(TEXT("and a second returns the world to exactly what it was"), P->UndoInstruction(undo) && P->ContentHash() == hashBefore);
	TestEqual(TEXT("the history holds the making and both changes"), P->HistoryLines().Num(), 3);
	FString refusal;
	TestFalse(TEXT("an impossible height is refused"), P->Say(TEXT("make it 5 m tall"), refusal));
	TestTrue(TEXT("in the limits own words"), refusal.Contains(TEXT("would not be a stool")));
	return true;
}

// The former test authorized a known-failing answer to replace the world with assumed geometry.
// Preserve that real answer as a negative control; a separate authored fixture exercises successful construction.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaUnderstandingBuildsAWorld, "NexaStudio.Experience.P10_9_IncompleteUnderstandingPreservesWorld", NexaXFlags)
bool FNexaUnderstandingBuildsAWorld::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	const FString Fixture = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/knowledge/home-understanding-3b-20260912.json");
	// The refusal IS the behaviour under test. NEXA logs every refusal reason at Error level (debug-log rule 2026-09-27),
	// and the automation runner fails a test on any Error it was not told to expect, so these lines are declared.
	AddExpectedError(TEXT("Admission : refused"), EAutomationExpectedErrorFlags::Contains, 0);
	AddExpectedError(TEXT("Admission refused because"), EAutomationExpectedErrorFlags::Contains, 0);
	FString reply;
	P->NewWorld(TEXT("existing"));
	P->Say(TEXT("Make me a three-legged wooden stool about 45 cm high."), reply);
	int32 guard = 0;
	while ((P->IsCreating() || P->HasPendingProjectionWork()) && guard++ < 400) P->Tick(0.016f);
	const uint64 Before = P->ContentHash();
	TestTrue(TEXT("the saved understanding is brought back"), P->LoadUnderstanding(Fixture, reply));
	TestTrue(TEXT("the reply names the thing"), reply.Contains(TEXT("family home")));
	guard = 0;
	while ((P->IsCreating() || P->HasPendingProjectionWork() || P->GetKernel()->pendingJobs() > 0) && guard++ < 400) P->Tick(0.016f);
	TestEqual(TEXT("refusal preserves the existing world exactly"), P->ContentHash(), Before);
	TestTrue(TEXT("refusal is explicit"), P->BuildAcknowledgement().Contains(TEXT("Not built yet")));
	TestFalse(TEXT("no replacement construction is running"), P->IsCreating());
	return true;
}

// Board cells C1-W3-FE / C1-W4-FE / C1-W3-QA (2026-10-02): the question card's data, in the engine. A frozen Week-0 answer
// given a third floor is refused for two things NEXA cannot settle itself - which two floors the staircase joins, and
// which floor was not asked for. Each is one plain question with a sentence that was tried and applies; the person sends
// the first, one question is left; the second, and the home is built with nothing open. The card redraws from exactly
// this list after every answer. (A missing door is not used here: in the Studio the knowledge pack supplies one, which
// is the product working, not a question.)
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaQuestionCard, "NexaStudio.Experience.P10_11_NexaAsksPlainQuestionsAndTheAnswersBuildTheHome", NexaXFlags)
bool FNexaQuestionCard::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	AddExpectedError(TEXT("Admission : refused"), EAutomationExpectedErrorFlags::Contains, 0);
	AddExpectedError(TEXT("Admission refused because"), EAutomationExpectedErrorFlags::Contains, 0);
	// the frozen answer with a Second Floor above its First Floor, written aside so the product's own loader reads it
	nexa::application::NexaApplication App(nullptr);
	nexa::application::UnderstandingResult R;
	const FString Frozen = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/baseline-v4-20261001/run1-20261001-0054.json");
	if (!TestTrue(TEXT("the frozen answer loads"), App.load(TCHAR_TO_UTF8(*Frozen), R))) return false;
	{
		nexa::knowledge::PhysicalPart Second; Second.id = "second_floor"; Second.name = "Second Floor"; Second.role = nexa::knowledge::PartRole::Level;
		if (const auto* Ground = R.validated.graph.part("ground_floor")) Second.system = Ground->system;
		R.validated.graph.parts.push_back(Second);
		nexa::knowledge::PhysicalRelation Up; Up.from = "second_floor"; Up.to = "first_floor"; Up.type = nexa::knowledge::RelationType::Above; R.validated.graph.relationships.push_back(Up);
		nexa::knowledge::PhysicalRelation Carried; Carried.from = "floors_2"; Carried.to = "second_floor"; Carried.type = nexa::knowledge::RelationType::Supports; R.validated.graph.relationships.push_back(Carried);
		R.validated = nexa::application::WorldPlanningService::revalidate(R.validated);
	}
	const FString ThreeFloors = FPaths::ProjectSavedDir() / TEXT("question-card-test-three-floors.json");
	if (!TestTrue(TEXT("the answer with three floors is written aside"), nexa::application::NexaApplication::save(R, TCHAR_TO_UTF8(*ThreeFloors)))) return false;
	FString Reply;
	TestTrue(TEXT("it is brought back"), P->LoadUnderstanding(ThreeFloors, Reply));
	int32 Guard = 0;
	while ((P->IsCreating() || P->HasPendingProjectionWork()) && Guard++ < 400) P->Tick(0.016f);
	TestFalse(TEXT("with three floors it is not built"), P->RefusalText().IsEmpty());
	TestEqual(TEXT("two questions are open"), P->OpenQuestions().Num(), 2);
	if (P->OpenQuestions().Num() != 2) return false;
	TestTrue(TEXT("the first asks which two floors the staircase joins, with the floors named"), P->OpenQuestions()[0].Ask.Contains(TEXT("Which two does it join: the Ground Floor, the First Floor or the Second Floor?")));
	TestTrue(TEXT("the second asks which floor was not asked for"), P->OpenQuestions()[1].Ask.Contains(TEXT("You asked for 2 floors")));
	TestTrue(TEXT("both offer a sentence that was tried and applies"), P->OpenQuestions()[0].bAnswerable && P->OpenQuestions()[1].bAnswerable);
	TestTrue(TEXT("the reply says it is not built and that NEXA has questions"), P->BuildAcknowledgement().Contains(TEXT("Not built yet")) && P->BuildAcknowledgement().Contains(TEXT("2 questions")));
	// the person sends each example, as the card's button puts it in the command bar; the list is recomputed each time
	const FString First = P->OpenQuestions()[0].Example;
	TestTrue(TEXT("the first sentence is understood and applied"), P->Say(First, Reply));
	Guard = 0;
	while ((P->IsCreating() || P->HasPendingProjectionWork()) && Guard++ < 400) P->Tick(0.016f);
	TestEqual(TEXT("one question is left"), P->OpenQuestions().Num(), 1);
	if (P->OpenQuestions().Num() != 1) return false;
	const FString Second = P->OpenQuestions()[0].Example;
	TestTrue(TEXT("the second sentence is understood and applied"), P->Say(Second, Reply));
	Guard = 0;
	while ((P->IsCreating() || P->HasPendingProjectionWork()) && Guard++ < 400) P->Tick(0.016f);
	TestTrue(TEXT("now it is built"), P->RefusalText().IsEmpty() && P->GetUnderstanding() && P->GetUnderstanding()->construction_gate.passed && P->EntityCount() > 8);
	TestEqual(TEXT("and nothing is open any more"), P->OpenQuestions().Num(), 0);
	IFileManager::Get().Delete(*ThreeFloors);
	return true;
}

// 2026-10-02, the owner's run: "make the roop flat" (a typo) ran the model for four minutes on a thing called "Roop" and
// asked three questions about it. A sentence about a part this thing does not have is answered at once: it names the
// part meant, offers the sentence to say, starts nothing and leaves the world as it is; the offered sentence then applies.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaNearMiss, "NexaStudio.Experience.P10_12_ATypoNamesThePartMeantAndStartsNothing", NexaXFlags)
bool FNexaNearMiss::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	FString Reply;
	const FString Frozen = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/baseline-v4-20261001/run1-20261001-0054.json");
	TestTrue(TEXT("the frozen answer is brought back"), P->LoadUnderstanding(Frozen, Reply));
	int32 Guard = 0;
	while ((P->IsCreating() || P->HasPendingProjectionWork()) && Guard++ < 400) P->Tick(0.016f);
	const int32 Before = P->EntityCount(); const uint64 Hash = P->ContentHash();
	TestFalse(TEXT("the typo is refused"), P->Say(TEXT("make the roop flat"), Reply));
	TestTrue(TEXT("the reply names the part meant and the sentence to say"), Reply.Contains(TEXT("has no part called 'roop'")) && Reply.Contains(TEXT("Did you mean the Roof?")) && Reply.Contains(TEXT("Say: make the Roof flat")));
	TestEqual(TEXT("the sentence to say is offered"), P->Suggestion(), FString(TEXT("make the Roof flat")));
	TestFalse(TEXT("no model run was started"), P->IsUnderstanding());
	TestEqual(TEXT("the world is untouched"), P->ContentHash(), Hash);
	TestTrue(TEXT("the offered sentence applies"), P->Say(P->Suggestion(), Reply));
	Guard = 0;
	while ((P->IsCreating() || P->HasPendingProjectionWork()) && Guard++ < 400) P->Tick(0.016f);
	TestTrue(TEXT("and the home is built again with a flat roof: fewer pieces, no gable"), Reply.Contains(TEXT("Built again")) && P->EntityCount() < Before && P->EntityCount() > 8);
	return true;
}

// 2026-10-02 13:04, the owner's run: the sketch showed a window on every side and the finished home one; "there are six
// windows?" was applied as a statement and took a window away; "make this bigger" with window 5 selected was read as a
// part called "window 5". The windows nobody counted are one on each side of each floor, a question is answered and
// changes nothing, and a selected copy is its part - a change to it is a change to them all, said so.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaQuestionAndCopies, "NexaStudio.Experience.P10_13_AQuestionIsAnsweredAndASelectedCopyIsItsPart", NexaXFlags)
bool FNexaQuestionAndCopies::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	FString Reply;
	const FString Frozen = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/baseline-v4-20261001/run1-20261001-0054.json");
	TestTrue(TEXT("the frozen answer is brought back"), P->LoadUnderstanding(Frozen, Reply));
	int32 Guard = 0;
	while ((P->IsCreating() || P->HasPendingProjectionWork()) && Guard++ < 400) P->Tick(0.016f);
	int32 Windows = 0; uint64 Copy = 0;
	for (const auto& [Id, E] : P->GetKernel()->view().entities())
	{
		if (E.category != "understood.part") continue;
		const auto O = nexa::world::originOf(P->GetKernel()->view(), Id);
		if (O && O->semantic_entity_id == "window") { ++Windows; if (E.name == "window 5") Copy = Id; }
	}
	TestEqual(TEXT("nobody said how many windows: one on each side of each floor"), Windows, 8);
	const uint64 Hash = P->ContentHash();
	TestTrue(TEXT("a question is answered"), P->Say(TEXT("there are six windows?"), Reply) && Reply.Contains(TEXT("No: there are 8 windows")));
	TestEqual(TEXT("and nothing changed"), P->ContentHash(), Hash);
	TestEqual(TEXT("the sentence that would make it so is offered"), P->Suggestion(), FString(TEXT("there are six windows")));
	if (!TestTrue(TEXT("a counted copy is on screen"), Copy != 0)) return false;
	P->Select(Copy);
	TestEqual(TEXT("the selected copy is its part"), P->UnderstoodPartOf(Copy), FString(TEXT("window")));
	TestTrue(TEXT("make this bigger is carried out"), P->Say(TEXT("make this bigger"), Reply));
	Guard = 0;
	while ((P->IsCreating() || P->HasPendingProjectionWork()) && Guard++ < 400) P->Tick(0.016f);
	TestTrue(TEXT("and the reply says every copy changed, and that it was built again"), Reply.Contains(TEXT("All 8 windows are one part")) && Reply.Contains(TEXT("Built again")));
	// the rebuild made every entity anew; the copy the person had selected is selected again, so its card shows the
	// change beside the reply (2026-10-02: "make the chimney bigger" closed the chimney's card)
	const uint64 After = P->SelectedEntity();
	TestTrue(TEXT("the copy the person had selected is selected again in the rebuilt home"),
		After != 0 && P->EntityName(After) == TEXT("window 5") && P->UnderstoodPartOf(After) == TEXT("window"));
	return true;
}

// 2026-10-02, the owner's size with a part's card open: the home stood behind both the conversation column and the
// card, because the camera kept its distance when the room beside the thing shrank. While the view follows its fit, the
// thing is fitted to the room the column and the cards leave; a distance the person chose is theirs and is kept.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaFitsTheRoomLeft, "NexaStudio.Experience.P10_14_TheThingIsFittedToTheRoomTheCardsLeave", NexaXFlags)
bool FNexaFitsTheRoomLeft::RunTest(const FString&)
{
	FXWorld TW;
	ANexaCameraPawn* Cam = TW.World->SpawnActor<ANexaCameraPawn>();
	if (!TestNotNull(TEXT("camera pawn"), Cam)) return false;
	Cam->SetSmoothing(false);
	Cam->SetViewInsets(0.4f, 0.f);                          // the conversation column alone
	Cam->FitTo(FBox(FVector(-500.f), FVector(500.f)));      // a thing 10 m across
	const float Alone = Cam->DistanceCm;
	Cam->SetViewInsets(0.4f, 0.35f);                        // a part's card opens on the right
	TestTrue(TEXT("with a card open the camera steps back, so the thing fits the room left beside it"), Cam->DistanceCm > Alone * 1.1f);
	TestTrue(TEXT("but never more than a quarter farther, where the white air would pale it"), Cam->DistanceCm <= Alone * 1.25f + 1.f);
	Cam->SetViewInsets(0.4f, 0.f);
	TestTrue(TEXT("and comes back when the card closes"), FMath::IsNearlyEqual(Cam->DistanceCm, Alone, 0.5f));
	Cam->SetViewInsets(0.4f, 0.05f);                        // a narrow card: the room is still enough
	TestTrue(TEXT("a card that leaves room enough does not move the camera"), FMath::IsNearlyEqual(Cam->DistanceCm, Alone, 0.5f));
	Cam->Zoom(0.8f);
	const float Chosen = Cam->DistanceCm;
	Cam->SetViewInsets(0.4f, 0.35f);
	TestTrue(TEXT("a distance the person chose is kept when a card opens"), FMath::IsNearlyEqual(Cam->DistanceCm, Chosen, 0.5f));
	Cam->PresetHome();
	TestTrue(TEXT("and the home view goes back to the fit for the room there is now"), Cam->DistanceCm > Alone * 1.1f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaAdmittedUnderstanding, "NexaStudio.Experience.P10_10_AdmittedPlanBuildsAndReloads", NexaXFlags)
bool FNexaAdmittedUnderstanding::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	FString reply;
	const FString Fixture = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/understanding/complete-envelope-bridge.json");
	TestTrue(TEXT("authored bridge fixture loads"), P->LoadUnderstanding(Fixture, reply));
	int32 guard = 0;
	while ((P->IsCreating() || P->HasPendingProjectionWork()) && guard++ < 400) P->Tick(0.016f);
	TestTrue(TEXT("admitted plan has visible generated pieces"), P->EntityCount() > 8 && P->ActorCount() > 8);
	TestTrue(TEXT("construction gate passed for the fixture scope"), P->GetUnderstanding() && P->GetUnderstanding()->construction_gate.passed);
	const uint64 Before = P->ContentHash();
	const FString Saved = FPaths::ProjectSavedDir() / TEXT("bridge-test-world.json");
	TestTrue(TEXT("world saves"), P->SaveWorldFile(Saved, reply));
	TestTrue(TEXT("world reloads"), P->LoadWorldFile(Saved, reply));
	TestEqual(TEXT("world identity and content survive reload"), P->ContentHash(), Before);
	return true;
}

// ---- killing the application must not cost the work: what is being made is written aside every few seconds
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaRecoveryKeepsTheWork, "NexaStudio.Experience.P11_1_WhatWasBeingMadeSurvivesTheApplicationStopping", NexaXFlags)
bool FNexaRecoveryKeepsTheWork::RunTest(const FString&)
{
	const FString Recovery = FString(TEXT(NEXA4D_ROOT)) / TEXT("builds/ue/test-recovery.json");
	IFileManager::Get().Delete(*Recovery, false, true, true);
	uint64 HashBeforeStopping = 0;
	{
		FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
		if (!TestNotNull(TEXT("projection"), P)) return false;
		P->SetRecoveryFile(Recovery);
		P->SetAutosaveSeconds(1.f);
		P->NewWorld(TEXT("spoken"));
		FString reply;
		P->Say(TEXT("Make me a three-legged wooden stool about 45 cm high."), reply);
		int32 guard = 0;
		while ((P->IsCreating() || P->HasPendingProjectionWork()) && guard++ < 400) P->Tick(0.016f);
		TestFalse(TEXT("nothing has been written aside yet"), P->HasRecovery());
		for (int32 i = 0; i < 70; ++i) P->Tick(0.016f);      // more than a second of ordinary running
		TestTrue(TEXT("what is being made is written aside while it runs"), P->HasRecovery());
		P->Say(TEXT("make it taller"), reply);
		HashBeforeStopping = P->ContentHash();
		for (int32 i = 0; i < 70; ++i) P->Tick(0.016f);
		// the world here is simply abandoned: no clean exit, no save on the way out, as in a kill
	}
	{
		FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
		if (!TestNotNull(TEXT("projection after starting again"), P)) return false;
		P->SetRecoveryFile(Recovery);
		FString reply;
		TestTrue(TEXT("starting again brings back what was unfinished"), P->RecoverIfPresent(reply));
		TestTrue(TEXT("and says so in ordinary words"), reply.Contains(TEXT("brought back")) && reply.Contains(TEXT("6 parts")));
		TestTrue(TEXT("and it is exactly what it was"), P->ContentHash() == HashBeforeStopping);
		const auto H = P->GetKernel()->view().readNumber(P->GetKernel()->view().roots()[0], "state.height_m");
		TestTrue(TEXT("including the change made just before it stopped"), H && FMath::IsNearlyEqual(*H, 0.54, 1e-6));
		P->ClearRecovery();
		TestFalse(TEXT("a clean finish leaves nothing to bring back"), P->HasRecovery());
	}
	return true;
}

#endif
