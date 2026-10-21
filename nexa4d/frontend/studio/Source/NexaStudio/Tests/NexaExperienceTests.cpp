// Phase 10 automation tests (headless, -nullrhi). Frozen before the interface was wired.
// What is proven here is the part of the experience that only exists inside the engine: the camera easing, the
// view-only explode displacement, and the fact that the instruction box refuses ordinary words honestly while no
// language model is configured. Search, inventory, inspection, history and progress are proven in the core suite;
// what is checked here is that the app asks the core rather than reimplementing it.
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include <filesystem>
#include <algorithm>

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Misc/Paths.h"
#include "NexaCameraPawn.h"
#include "NexaEntityActor.h"
#include "NexaProjectionSubsystem.h"
#include "nexa/application/layout_learning.hpp"
#include "nexa/world/geometry_query.hpp"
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
	// N8: the change is applied as a difference, and the reply says what it changed instead of "built again"
	TestTrue(TEXT("and the home has a flat roof: fewer pieces, no gable, and the reply says what changed"), Reply.Contains(TEXT("Nothing else.")) && Reply.Contains(TEXT("Roof")) && P->EntityCount() < Before && P->EntityCount() > 8);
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
	TestTrue(TEXT("and the reply says every copy changed, and what the change did"), Reply.Contains(TEXT("All 8 windows are one part")) && Reply.Contains(TEXT("Nothing else.")));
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

// N8 step 2 (2026-10-03): a sentence reaches the standing home as the difference between plans. The pieces that did
// not change are the same entities - the foundation the person had selected is still selected, by itself, in the same
// place - and only what changed is changed: the roof stands half a metre higher.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaChangeByDiff, "NexaStudio.Experience.P10_15_AChangeKeepsTheUnchangedPiecesAsTheSameEntities", NexaXFlags)
bool FNexaChangeByDiff::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	FString Reply;
	const FString Frozen = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/baseline-v4-20261001/run1-20261001-0054.json");
	TestTrue(TEXT("the frozen answer is brought back"), P->LoadUnderstanding(Frozen, Reply));
	int32 Guard = 0;
	while ((P->IsCreating() || P->HasPendingProjectionWork()) && Guard++ < 400) P->Tick(0.016f);
	auto IdOf = [&](const char* Name) { for (const auto& [Id, E] : P->GetKernel()->view().entities()) if (E.name == Name) return (uint64)Id; return (uint64)0; };
	auto Bounds = [&](uint64 Id) { nexa::foundation::Aabb All; for (const auto& B : nexa::world::occupancy(P->GetKernel()->view(), Id)) All.add(B); return All; };
	const uint64 Foundation = IdOf("Foundation"), Roof = IdOf("Roof");
	if (!TestTrue(TEXT("the foundation and the roof are built"), Foundation != 0 && Roof != 0)) return false;
	const nexa::foundation::Aabb FoundationBefore = Bounds(Foundation), RoofBefore = Bounds(Roof);
	const int32 ActorsBefore = P->ActorCount();
	P->Select(Foundation);
	P->Isolate(Foundation);   // "Only this": a rebuild used to drop it (carried from N7)
	TestTrue(TEXT("the change is carried out, and the reply names what it changed and nothing else"), P->Say(TEXT("Make the first floor 50 cm taller."), Reply)
		&& Reply.Contains(TEXT("the Walls on the First Floor")) && Reply.Contains(TEXT("the Roof")) && Reply.EndsWith(TEXT("Nothing else.")));
	AddInfo(Reply);
	Guard = 0;
	while ((P->IsCreating() || P->HasPendingProjectionWork()) && Guard++ < 400) P->Tick(0.016f);
	P->Tick(0.016f);
	TestTrue(TEXT("the foundation is the same entity in the same place"), P->GetKernel()->view().hasEntity(Foundation) && IdOf("Foundation") == Foundation
		&& nexa::foundation::approx(Bounds(Foundation).min, FoundationBefore.min, 1e-6) && nexa::foundation::approx(Bounds(Foundation).max, FoundationBefore.max, 1e-6));
	TestEqual(TEXT("and it is still the selected one, by itself"), P->SelectedEntity(), Foundation);
	const nexa::foundation::Aabb RoofAfter = Bounds(Roof);
	TestTrue(TEXT("the roof is the same entity, half a metre higher"), IdOf("Roof") == Roof && !RoofAfter.empty() && FMath::IsNearlyEqual((float)(RoofAfter.min.z - RoofBefore.min.z), 0.5f, 1e-4f));
	TestEqual(TEXT("no piece was made anew: as many actors as before"), P->ActorCount(), ActorsBefore);
	TestTrue(TEXT("and \"Only this\" is still on, by itself"), P->IsIsolating());
	return true;
}

// N8: what is on screen must be what a fresh projection of the same world shows - every actor in the same place, at
// the same size, none left in its coarse look. The projection is rebuilt from the kernel to compare; the number of
// actors that differ comes back, with the first few named in `Wrong`.
namespace
{
	void SettleProjection(UNexaProjectionSubsystem* P) { int32 Guard = 0; while ((P->IsCreating() || P->HasPendingProjectionWork()) && Guard++ < 600) P->Tick(0.016f); P->Tick(0.016f); }
	int32 ScreenDiffersFromAFreshProjection(UNexaProjectionSubsystem* P, FString& Wrong, int32& Actors)
	{
		struct FSeen { FTransform T; bool bCoarse = false; };
		auto Snapshot = [&]() { TMap<uint64, FSeen> M; for (const auto& [Id, E] : P->GetKernel()->view().entities()) if (const ANexaEntityActor* A = P->ActorFor((uint64)Id)) M.Add((uint64)Id, {A->GetActorTransform(), A->bCoarse}); return M; };
		auto NameOf = [&](uint64 Id) { return P->GetKernel()->view().hasEntity(Id) ? FString(UTF8_TO_TCHAR(P->GetKernel()->view().entity(Id).name.c_str())) : FString::Printf(TEXT("#%llu"), Id); };
		SettleProjection(P);
		const TMap<uint64, FSeen> AsShown = Snapshot();
		P->RebuildProjection();
		SettleProjection(P);
		const TMap<uint64, FSeen> Fresh = Snapshot();
		int32 Mismatches = 0; Wrong.Empty(); Actors = Fresh.Num();
		for (const auto& [Id, Seen] : Fresh)
		{
			const FSeen* Was = AsShown.Find(Id);
			if (!Was) { ++Mismatches; if (Mismatches <= 6) Wrong += TEXT(" [not on screen: ") + NameOf(Id) + TEXT("]"); continue; }
			const bool SamePlace = Was->T.GetLocation().Equals(Seen.T.GetLocation(), 0.5f) && Was->T.GetRotation().Equals(Seen.T.GetRotation(), 1e-3f) && Was->T.GetScale3D().Equals(Seen.T.GetScale3D(), 0.5f);
			if (!SamePlace || Was->bCoarse) { ++Mismatches; if (Mismatches <= 6) Wrong += FString::Printf(TEXT(" [%s: %s at %s, scale %s; fresh at %s, scale %s]"), *NameOf(Id), Was->bCoarse ? TEXT("coarse") : TEXT("stale"), *Was->T.GetLocation().ToString(), *Was->T.GetScale3D().ToString(), *Seen.T.GetLocation().ToString(), *Seen.T.GetScale3D().ToString()); }
		}
		for (const auto& [Id, Seen] : AsShown) if (!Fresh.Contains(Id)) { ++Mismatches; if (Mismatches <= 6) Wrong += TEXT(" [left on screen: ") + NameOf(Id) + TEXT("]"); }
		return Mismatches;
	}
}

// N8 step 2 (FE): what is on screen after a change applied as a difference must be what a fresh projection of the same
// world shows. The kernel world is proven equal to a full build by unit_modification (S1-S9); this is the projection's
// half. The pictures of 2026-10-03 (owner1304-1920x1080-20261003-182950) showed a white piece beside a window after
// "add four windows in the walls" that the full rebuild of 2026-10-02 never had (a run moved; its head, sill and pane,
// whose own data had not changed, were not drawn again).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaChangeProjectsLikeAFreshBuild, "NexaStudio.Experience.P10_16_AChangeAppliedAsADifferenceLooksLikeAFreshProjection", NexaXFlags)
bool FNexaChangeProjectsLikeAFreshBuild::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	FString Reply;
	const FString Frozen = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/baseline-v4-20261001/run1-20261001-0054.json");
	TestTrue(TEXT("the frozen answer is brought back"), P->LoadUnderstanding(Frozen, Reply));
	SettleProjection(P);
	static const TCHAR* Sentences[] = {TEXT("make the walls bigger"), TEXT("add four windows in the walls"), TEXT("put a chimney on the roof"), TEXT("add a kitchen on the ground floor"),
	                                   TEXT("make the Roof flat"), TEXT("Increase the height of the ground floor by 0.5 m."), TEXT("Make the ground-floor walls bigger."),
	                                   TEXT("add 2 window in first floor in back side of home"), TEXT("make the chimney bigger")};
	for (const TCHAR* S : Sentences)
	{
		if (!TestTrue(FString::Printf(TEXT("'%s' is carried out"), S), P->Say(S, Reply))) { AddInfo(Reply); continue; }
		FString Wrong; int32 Actors = 0;
		const int32 Mismatches = ScreenDiffersFromAFreshProjection(P, Wrong, Actors);
		TestTrue(FString::Printf(TEXT("after '%s' the screen shows what a fresh projection shows (%d actors)"), S, Actors), Mismatches == 0);
		if (Mismatches > 0) AddError(FString::Printf(TEXT("%d of %d actors differ after '%s':%s"), Mismatches, Actors, S, *Wrong));
	}
	return true;
}

// N8 step 3 (FE): "take that back" gives back the home as it was - the same content hash, ids included, what NEXA
// understood before the sentence, the selection kept - and "put that back" returns the change; the Take back button is
// the same function; with nothing to take back, NEXA says so and nothing moves; a new sentence after taking back drops
// what was taken back.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaTakeBackAndPutBack, "NexaStudio.Experience.P10_17_TakeThatBackGivesTheHomeAsItWasAndPutThatBackReturnsTheChange", NexaXFlags)
bool FNexaTakeBackAndPutBack::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	FString Reply;
	const FString Frozen = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/baseline-v4-20261001/run1-20261001-0054.json");
	TestTrue(TEXT("the frozen answer is brought back"), P->LoadUnderstanding(Frozen, Reply));
	SettleProjection(P);
	const uint64 H0 = P->ContentHash();
	TestFalse(TEXT("before any sentence there is nothing to take back"), P->Say(TEXT("take that back"), Reply));
	TestTrue(TEXT("and NEXA says so"), Reply.Contains(TEXT("nothing to take back")));
	TestEqual(TEXT("and nothing moved"), P->ContentHash(), H0);
	auto Understood = [&]() { return P->GetUnderstanding() ? FString(UTF8_TO_TCHAR(nexa::knowledge::toJson(P->GetUnderstanding()->validated.graph).dump().c_str())) : FString(); };
	const FString U0 = Understood();
	uint64 Foundation = 0;
	for (const auto& [Id, E] : P->GetKernel()->view().entities()) if (E.name == "Foundation") Foundation = (uint64)Id;
	P->Select(Foundation);
	TestTrue(TEXT("the kill sentence is carried out"), P->Say(TEXT("Make the first floor 50 cm taller."), Reply));
	SettleProjection(P);
	const uint64 H1 = P->ContentHash();
	TestTrue(TEXT("and it changed the home"), H1 != H0);
	TestTrue(TEXT("'take that back' is carried out"), P->Say(TEXT("take that back"), Reply));
	TestTrue(TEXT("and says the home is as it was"), Reply.Contains(TEXT("as it was")));
	SettleProjection(P);
	TestEqual(TEXT("the home is exactly as it was: the same content hash, ids included"), P->ContentHash(), H0);
	TestTrue(TEXT("and NEXA understands it as it did before the sentence"), Understood() == U0);
	TestEqual(TEXT("the foundation is still the selected one"), P->SelectedEntity(), Foundation);
	{
		FString Wrong; int32 Actors = 0;
		const int32 M = ScreenDiffersFromAFreshProjection(P, Wrong, Actors);
		TestTrue(TEXT("and the screen shows the home as it was"), M == 0);
		if (M > 0) AddError(FString::Printf(TEXT("%d of %d actors differ after taking back:%s"), M, Actors, *Wrong));
	}
	TestTrue(TEXT("'put that back' is carried out"), P->Say(TEXT("put that back"), Reply));
	SettleProjection(P);
	TestEqual(TEXT("the change is back exactly"), P->ContentHash(), H1);
	TestTrue(TEXT("the Take back button takes it back the same way"), P->UndoInstruction(Reply) && Reply.Contains(TEXT("as it was")));
	SettleProjection(P);
	TestEqual(TEXT("and the home is as it was"), P->ContentHash(), H0);
	TestFalse(TEXT("a second take back finds nothing to take back"), P->Say(TEXT("take that back"), Reply));
	TestTrue(TEXT("and says so"), Reply.Contains(TEXT("nothing to take back")));
	TestEqual(TEXT("and nothing moved"), P->ContentHash(), H0);
	TestTrue(TEXT("a new sentence after taking back is carried out"), P->Say(TEXT("Make the ground floor 50 cm taller."), Reply));
	SettleProjection(P);
	TestFalse(TEXT("and what was taken back can no longer be put back"), P->RedoInstruction(Reply));
	return true;
}

// N8 step 4 (FE): "what would change if ..." is answered with what the change would touch, from a copy: nothing moves,
// and the sentence is offered as the one-click suggestion that makes it.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaWhatWouldChange, "NexaStudio.Experience.P10_18_WhatWouldChangeIfIsAnsweredAndNothingMoves", NexaXFlags)
bool FNexaWhatWouldChange::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	FString Reply;
	const FString Frozen = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/baseline-v4-20261001/run1-20261001-0054.json");
	TestTrue(TEXT("the frozen answer is brought back"), P->LoadUnderstanding(Frozen, Reply));
	SettleProjection(P);
	const uint64 H0 = P->ContentHash();
	TestTrue(TEXT("the question is answered"), P->Say(TEXT("What would change if I make the first floor 50 cm taller?"), Reply));
	AddInfo(Reply);
	TestTrue(TEXT("with the parts it would touch, and nothing else"), Reply.Contains(TEXT("the Walls on the First Floor")) && Reply.Contains(TEXT("the Roof")) && Reply.Contains(TEXT("Nothing else.")));
	TestTrue(TEXT("and it says nothing has changed yet"), Reply.Contains(TEXT("Nothing has changed yet")));
	SettleProjection(P);
	TestEqual(TEXT("and nothing moved"), P->ContentHash(), H0);
	TestEqual(TEXT("the sentence is offered as the one-click suggestion"), P->Suggestion(), FString(TEXT("make the first floor 50 cm taller")));
	TestTrue(TEXT("and saying it makes the change"), P->Say(P->Suggestion(), Reply) && Reply.Contains(TEXT("Nothing else.")));
	SettleProjection(P);
	TestTrue(TEXT("and the home changed"), P->ContentHash() != H0);
	return true;
}

// N8 step 5, audit of 2026-10-14: a change sentence the rules do not read ("make it house without roof": a pronoun where
// the thing should be) is handed to the local model's closed reading, as the plan says, instead of being refused by the
// creation path's own rule, which hid the fallback in the owner's run. Without the model (every automation run) NEXA
// says so honestly, nothing moves, and the rules still answer what they can: a question, taking a part away.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaUnreadChangeGoesToTheModel, "NexaStudio.Experience.P10_19_AChangeTheRulesDoNotReadIsHandedToTheLocalModelNotRefused", NexaXFlags)
bool FNexaUnreadChangeGoesToTheModel::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	P->AllowLocalModel(false);   // the automation never starts the 7B
	FString Reply;
	const FString Frozen = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/baseline-v4-20261001/run1-20261001-0054.json");
	TestTrue(TEXT("the frozen answer is brought back"), P->LoadUnderstanding(Frozen, Reply));
	SettleProjection(P);
	const uint64 H0 = P->ContentHash();
	TestFalse(TEXT("a change the rules do not read is not carried out"), P->Say(TEXT("make it house without roof"), Reply));
	AddInfo(Reply);
	TestTrue(TEXT("it reached the local model's door, which is closed here, and NEXA says so"), Reply.Contains(TEXT("local model")));
	TestFalse(TEXT("and it is no longer refused as a thing to make or as an unknown word"), Reply.Contains(TEXT("as something to change")) || Reply.Contains(TEXT("could not tell what to make")));
	SettleProjection(P);
	TestEqual(TEXT("nothing moved"), P->ContentHash(), H0);
	TestTrue(TEXT("\"why?\" is answered from that refusal, in its words"), P->Say(TEXT("why?"), Reply) && Reply.StartsWith(TEXT("Because: ")) && Reply.Contains(TEXT("local model")));
	// owner's run 2026-10-19 18:51: taking a part away is done now, and "take back" gives it back
	TestTrue(TEXT("taking a part away is done by the rules themselves"), P->Say(TEXT("remove the roof"), Reply));
	AddInfo(Reply);
	TestTrue(TEXT("and said in plain words"), Reply.Contains(TEXT("Took away the Roof")));
	SettleProjection(P);
	TestNotEqual(TEXT("the roof is gone from the world"), P->ContentHash(), H0);
	TestTrue(TEXT("\"take back\" gives it back"), P->Say(TEXT("take back"), Reply));
	SettleProjection(P);
	TestEqual(TEXT("and the home is as it was"), P->ContentHash(), H0);
	return true;
}

// 2026-10-15: while the home is still a sketch with open questions, a sentence the rules cannot read is answered with
// that - not built yet, which questions are open - never with the one word NEXA did not know ("i said 2 Floors, you
// make only 1 Floors" was answered 'I do not know the word "i" as something to do').
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaSketchAnswersWithItsQuestions, "NexaStudio.Experience.P10_20_AnUnreadSentenceOnASketchIsAnsweredWithTheOpenQuestions", NexaXFlags)
bool FNexaSketchAnswersWithItsQuestions::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	AddExpectedError(TEXT("Admission refused because"), EAutomationExpectedErrorFlags::Contains, 0);
	AddExpectedError(TEXT("Admission : refused"), EAutomationExpectedErrorFlags::Contains, 0);
	P->AllowLocalModel(false);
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
	const FString ThreeFloors = FPaths::ProjectSavedDir() / TEXT("sketch-complaint-test-three-floors.json");
	if (!TestTrue(TEXT("the answer with three floors is written aside"), nexa::application::NexaApplication::save(R, TCHAR_TO_UTF8(*ThreeFloors)))) return false;
	FString Reply;
	TestTrue(TEXT("it is brought back"), P->LoadUnderstanding(ThreeFloors, Reply));
	int32 Guard = 0;
	while ((P->IsCreating() || P->HasPendingProjectionWork()) && Guard++ < 400) P->Tick(0.016f);
	TestEqual(TEXT("two questions are open"), P->OpenQuestions().Num(), 2);
	const uint64 H0 = P->ContentHash();
	TestFalse(TEXT("a complaint the rules cannot read is not carried out"), P->Say(TEXT("i said 2 floors, you make only 1 floors"), Reply));
	AddInfo(Reply);
	TestTrue(TEXT("and is answered with the state of the home and its open questions"), Reply.Contains(TEXT("not built yet")) && Reply.Contains(TEXT("2 questions")));
	TestFalse(TEXT("never with the one word NEXA did not know"), Reply.Contains(TEXT("I do not know the word")));
	TestEqual(TEXT("nothing moved"), P->ContentHash(), H0);
	TestEqual(TEXT("the questions are still open"), P->OpenQuestions().Num(), 2);
	IFileManager::Get().Delete(*ThreeFloors);
	return true;
}

// N9 (2026-10-18): the home is shown being built. Loaded and built, the clock rests at the end and everything stands;
// at t = 0 nothing stands; once the foundation's stage is over the foundation stands and the roof does not; back at 0
// it is gone again; time never changes the world's content; the stage name follows the time; the frozen sentence plays
// and names the stages; a taller first floor puts the roof higher at the end of the build.
// N10 (2026-10-19): the whole product path on a RECORDED fixture - the owner's run of 07:30 turned into an answer
// cache (qa/tests/fixtures/answers/home-7b-20261019). Every pass is answered from the cache, so no model starts; the
// home is built for real at the sizes milestone, before the materials are read; the rest of the answer arrives and is
// applied as a difference (same pieces, surfaces changed); the saved understanding is the final one; "take that back"
// has nothing to take back; the acknowledgement, the selection and a change are measured against the programme.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaRecordedRunNoModel, "NexaStudio.Experience.P10_22_TheRecordedRunReplaysWithNoModelAndBuildsAtTheSizesMilestone", NexaXFlags)
bool FNexaRecordedRunNoModel::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	const FString FixtureDir = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/answers/home-7b-20261019");
	FString FixtureText;
	if (!TestTrue(TEXT("the recorded fixture exists (nexa cache-from-transcripts)"), FFileHelper::LoadFileToString(FixtureText, *(FixtureDir / TEXT("fixture.json"))))) return false;
	const nexa::foundation::Json Fixture = nexa::foundation::Json::parse(std::string(TCHAR_TO_UTF8(*FixtureText)));
	// replayed at 0.4 s an answer, so the recorded run keeps its shape: the sizes land, the home is built, and the
	// materials answer arrives afterwards (on a warm run everything lands at once and the one build is the final one)
	P->GetComposition().UseAnswerCacheForTests(std::filesystem::path(TCHAR_TO_UTF8(*FixtureDir)), Fixture.value("model_identity", std::string()), Fixture.value("knowledge_source", std::string()), false, 0.4);
	P->NewWorld(TEXT("recorded"));
	FString Reply;
	const double TSaid = FPlatformTime::Seconds();
	TestTrue(TEXT("the frozen prompt is accepted"), P->Say(TEXT("Create a small two-storey family home with a ground floor and a first floor."), Reply));
	TestTrue(TEXT("the acknowledgement is under 200 ms"), P->LastAckMs < 200.0);
	AddInfo(FString::Printf(TEXT("ack %.1f ms: %s"), P->LastAckMs, *Reply));
	// the understanding runs on its thread from the cache; the game thread builds the milestone and then takes the rest
	int32 Guard = 0; double TBuilt = -1.0; int32 PiecesAtMilestone = 0; uint64 HashAtMilestone = 0;
	while ((P->IsUnderstanding() || P->IsCreating() || P->HasPendingProjectionWork()) && Guard++ < 20000)
	{
		P->Tick(0.016f);
		// the moment the milestone build stands (not a coarse preview before it): built for real, drawn, nothing pending
		if (TBuilt < 0.0 && P->BuiltFromMilestone() && !P->IsCreating() && !P->HasPendingProjectionWork() && !P->RefusalText().Len())
		{ TBuilt = FPlatformTime::Seconds() - TSaid; PiecesAtMilestone = P->EntityCount(); HashAtMilestone = P->ContentHash(); }
		FPlatformProcess::Sleep(0.001f);
	}
	for (int32 I = 0; I < 5; ++I) P->Tick(0.016f);
	TestTrue(TEXT("the understanding finished"), !P->IsUnderstanding() && P->HasUnderstanding());
	TestEqual(TEXT("no model runtime was started"), P->GetComposition().AnswersFromModel() <= 1 && !P->GetComposition().ModelRunning(), true);
	TestTrue(TEXT("the passes were answered from the cache"), P->GetComposition().AnswersFromCache() >= 9);
	AddInfo(FString::Printf(TEXT("answers from cache %d, asked of the model %d, built after %.1f s with %d pieces, final hash %llu"), P->GetComposition().AnswersFromCache(), P->GetComposition().AnswersFromModel(), TBuilt, PiecesAtMilestone, (unsigned long long)P->ContentHash()));
	TestTrue(TEXT("the home stood before the understanding ended (built at the sizes milestone)"), TBuilt > 0.0 && P->BuiltFromMilestone());
	TestTrue(TEXT("the home stands with its pieces"), P->EntityCount() >= 120 && P->RefusalText().IsEmpty());
	TestEqual(TEXT("the rest of the answer changed surfaces at most, not the count of pieces"), P->EntityCount(), PiecesAtMilestone);
	TestTrue(TEXT("the rest of the answer reached the standing home as a difference, not a second build"), P->RefinedFromMilestone());
	// the understanding on hand is the final one: it carries the materials note (on this 7B, "0 of 7 parts given a material")
	bool bFinalWords = false; for (const auto& N : P->GetUnderstanding()->narrative) if (N.find("parts given a material") != std::string::npos) bFinalWords = true;
	TestTrue(TEXT("the understanding on hand is the final one"), bFinalWords);
	AddInfo(FString::Printf(TEXT("hash at the milestone %llu, after the rest of the answer %llu"), (unsigned long long)HashAtMilestone, (unsigned long long)P->ContentHash()));
	TestTrue(TEXT("a built thing on a warm run stands within 30 s"), TBuilt < 30.0);
	TestTrue(TEXT("the first picture is within 10 s"), TBuilt < 10.0);
	// nothing of NEXA's own finishing is a thing to take back
	TestTrue(TEXT("take that back has nothing to take back"), P->Say(TEXT("take that back"), Reply) == false && Reply.Contains(TEXT("nothing to take back")));
	// the programme's clocks on this home
	uint64 Foundation = 0; for (const auto& Pair : P->GetKernel()->view().entities()) if (Pair.second.name == "Foundation") Foundation = Pair.first;
	const double TSel = FPlatformTime::Seconds(); P->Select(Foundation); const double SelMs = (FPlatformTime::Seconds() - TSel) * 1000.0;
	TestTrue(TEXT("a selection answers under 100 ms"), SelMs < 100.0);
	const uint64 HashBeforeChange = P->ContentHash();
	TestTrue(TEXT("the first floor is made taller"), P->Say(TEXT("Make the first floor 50 cm taller."), Reply));
	SettleProjection(P);
	TestTrue(TEXT("the change is applied and drawn under 2 s"), P->LastChangeMs > 0.0 && P->LastChangeMs < 2000.0 && P->ContentHash() != HashBeforeChange);
	AddInfo(FString::Printf(TEXT("select %.1f ms, change %.0f ms"), SelMs, P->LastChangeMs));
	// the frozen evaluator's input: the saved understanding is the final one
	const FString Saved = FPaths::ProjectSavedDir() / TEXT("understandings") / TEXT("last.json");
	FString SavedText; TestTrue(TEXT("the understanding was saved"), FFileHelper::LoadFileToString(SavedText, *Saved) && SavedText.Contains(TEXT("\"material\"")));
	return true;
}

// N10 step 5 (2026-10-19): the clocks on the frozen home, no model: a click answers under 100 ms, a change under 2 s,
// the acknowledgement of a sentence under 200 ms, and the time strip still rests at the end of the build.
// The owner's run of 2026-10-19 13:02: "add chimni" asked where; "yes" to the example was answered "I do not know the
// word yes". Now "yes" takes the offered sentence, as the button does, through every step: the example (with the
// typo), then the spelling NEXA suggests, until the chimney stands; "yes" with nothing offered says so.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaYesTakesTheOffer, "NexaStudio.Experience.P10_24_YesTakesTheSentenceNexaOffered", NexaXFlags)
bool FNexaYesTakesTheOffer::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	P->AllowLocalModel(false);
	FString Reply;
	const FString Frozen = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/baseline-v4-20261001/run1-20261001-0054.json");
	TestTrue(TEXT("the frozen answer is brought back"), P->LoadUnderstanding(Frozen, Reply));
	SettleProjection(P);
	const int32 Before = P->EntityCount();
	TestTrue(TEXT("yes with nothing offered says so"), !P->Say(TEXT("yes"), Reply) && Reply.Contains(TEXT("nothing to say yes to")));
	TestTrue(TEXT("a thing without a place is asked where, with an example offered"), !P->Say(TEXT("add chimni"), Reply) && Reply.Contains(TEXT("Where should it go")) && !P->Suggestion().IsEmpty());
	AddInfo(Reply);
	TestTrue(TEXT("yes takes the example and gets the spelling NEXA suggests"), !P->Say(TEXT("yes"), Reply) && Reply.Contains(TEXT("Taking that as")) && Reply.Contains(TEXT("Did you mean a chimney")) && P->Suggestion().Contains(TEXT("chimney")));
	AddInfo(Reply);
	TestTrue(TEXT("yes again adds the chimney"), P->Say(TEXT("ok"), Reply) && Reply.Contains(TEXT("Taking that as")) && Reply.Contains(TEXT("Added a chimney")));
	SettleProjection(P);
	TestEqual(TEXT("one piece more stands"), P->EntityCount(), Before + 1);
	TestTrue(TEXT("add window 2 is two windows and is asked where, not a part called window 2"), !P->Say(TEXT("add window 2"), Reply) && Reply.Contains(TEXT("Which floor, and which side?")) && !Reply.Contains(TEXT("window 2 ")));
	AddInfo(Reply);
	return true;
}

// ASK-NOT-GUESS (2026-10-19): the owner's run of 15:35 - "add windows 2" went into a wall of NEXA's choosing; "add 2
// window at 1st floors" went to the part named Floors. Now NEXA asks which floor and which side, names what it found,
// offers an example; the next words answer it ("first floor, back"), or "yes" takes the example, or a sentence of its
// own drops the question; a floor said by its order in digits is that floor and NEXA says how it counted.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaAsksBeforeItPlaces, "NexaStudio.Experience.P10_25_NexaAsksWhichFloorAndWhichSideBeforeItPlacesAWindow", NexaXFlags)
bool FNexaAsksBeforeItPlaces::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	P->AllowLocalModel(false);
	FString Reply;
	const FString Frozen = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/baseline-v4-20261001/run1-20261001-0054.json");
	TestTrue(TEXT("the frozen answer is brought back"), P->LoadUnderstanding(Frozen, Reply));
	SettleProjection(P);
	const int32 Before = P->EntityCount(); const uint64 H0 = P->ContentHash();
	TestTrue(TEXT("add windows 2 is asked which floor and which side, and nothing is added"),
		!P->Say(TEXT("add windows 2"), Reply) && Reply.Contains(TEXT("Which floor, and which side?")) && Reply.Contains(TEXT("Ground Floor and First Floor")) && P->HasPendingQuestion() && P->ContentHash() == H0);
	AddInfo(Reply);
	TestTrue(TEXT("first floor, back answers it and the two windows go there"), P->Say(TEXT("first floor, back"), Reply) && Reply.Contains(TEXT("They go on the First Floor, at the back.")) && !P->HasPendingQuestion());
	AddInfo(Reply);
	SettleProjection(P);
	TestTrue(TEXT("pieces were added for them"), P->EntityCount() > Before);
	TestTrue(TEXT("2nd floor is the First Floor counted from the ground, said so, and the side is asked"),
		!P->Say(TEXT("add 2 window at 2nd floor"), Reply) && Reply.Contains(TEXT("The 2nd floor counted from the ground is the First Floor.")) && Reply.Contains(TEXT("Which side of the First Floor")) && P->HasPendingQuestion());
	AddInfo(Reply);
	TestTrue(TEXT("yes takes the example"), P->Say(TEXT("yes"), Reply) && Reply.Contains(TEXT("Taking that as")) && Reply.Contains(TEXT("They go on the First Floor, at the back.")));
	SettleProjection(P);
	TestTrue(TEXT("1st floors is the First Floor and the side is asked"), !P->Say(TEXT("add 2 window at 1st floors"), Reply) && Reply.Contains(TEXT("Which side of the First Floor")));
	TestTrue(TEXT("a sentence of its own drops the question and is read as said"), P->Say(TEXT("Make the first floor 50 cm taller."), Reply) && Reply.Contains(TEXT("3.5 m")) && !P->HasPendingQuestion());
	SettleProjection(P);
	TestTrue(TEXT("four windows in the walls are one on each side, not asked (N7)"), P->Say(TEXT("add four windows in the walls"), Reply) && Reply.Contains(TEXT("Added 4 windows")) && !P->HasPendingQuestion());
	SettleProjection(P);
	TestTrue(TEXT("one more door with no place is asked (asking for THE door claims the one NEXA assumed, N7)"), !P->Say(TEXT("add another door"), Reply) && Reply.Contains(TEXT("Which floor, and which side?")));
	TestTrue(TEXT("the front alone is asked the floor next, one question at a time"), !P->Say(TEXT("the front"), Reply) && Reply.Contains(TEXT("Which floor")) && P->HasPendingQuestion());
	AddInfo(Reply);
	TestTrue(TEXT("ground floor completes it"), P->Say(TEXT("ground floor"), Reply) && Reply.Contains(TEXT("It goes on the Ground Floor, at the front.")));
	AddInfo(Reply);
	return true;
}

// The owner's run of 2026-10-19 18:51 as it must now go (plan docs/roadmap/OWNER-RUN-2026-10-19-1851-GAPS-PLAN.md):
// the side said is said back, a window is taken away from where it stands, the roof goes and comes back, the
// instruction inside a long sentence is found, "take back" takes back, and teaching "take back" is answered.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaOwnerRun1851, "NexaStudio.Experience.P10_26_TheOwnersRunOf1851TakingAwayTakingBackAndTheWordsInside", NexaXFlags)
bool FNexaOwnerRun1851::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	P->AllowLocalModel(false);
	FString Reply;
	const FString Frozen = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/baseline-v4-20261001/run1-20261001-0054.json");
	TestTrue(TEXT("the frozen answer is brought back"), P->LoadUnderstanding(Frozen, Reply));
	SettleProjection(P);
	const uint64 H0 = P->ContentHash();
	TestTrue(TEXT("add door in back: the back is said back and only the floor is asked"),
		!P->Say(TEXT("add door in back"), Reply) && Reply.Contains(TEXT("You asked to add a door at the back, but not on which floor.")) && Reply.Contains(TEXT("Ground Floor or First Floor")) && P->HasPendingQuestion());
	AddInfo(Reply);
	TestTrue(TEXT("a sentence of its own drops it and puts the door where it says"), P->Say(TEXT("add a door on the first floor at the front"), Reply) && Reply.Contains(TEXT("It goes on the First Floor, at the front.")));
	SettleProjection(P);
	const int32 BeforeWindow = P->EntityCount();
	TestTrue(TEXT("one window is taken away from the ground floor front"), P->Say(TEXT("remove 1 window in front of house ground floor"), Reply) && Reply.Contains(TEXT("Took away a window on the Ground Floor at the front")));
	AddInfo(Reply);
	SettleProjection(P);
	TestTrue(TEXT("and the world has fewer pieces"), P->EntityCount() < BeforeWindow);
	TestTrue(TEXT("remove rood is offered the Roof"), !P->Say(TEXT("remove rood"), Reply) && Reply.Contains(TEXT("Did you mean the Roof?")));
	const uint64 HWithRoof = P->ContentHash();
	TestTrue(TEXT("the instruction inside the long sentence is found and done"),
		P->Say(TEXT("no i wanted do it, remove the roof i want to see how it look , after then i will take back"), Reply) && Reply.StartsWith(TEXT("Read as \"remove the roof\".")) && Reply.Contains(TEXT("Took away the Roof")));
	AddInfo(Reply);
	SettleProjection(P);
	TestNotEqual(TEXT("the roof is gone from the world"), P->ContentHash(), HWithRoof);
	TestTrue(TEXT("teaching take back is answered, and nothing is taken back by it"),
		P->Say(TEXT("take back means what ever previous recent pompt i have given you need to undo"), Reply) && Reply.Contains(TEXT("already reads \"take back\"")));
	SettleProjection(P);
	TestNotEqual(TEXT("the roof is still gone"), P->ContentHash(), HWithRoof);
	TestTrue(TEXT("take back gives the roof back"), P->Say(TEXT("take back"), Reply));
	AddInfo(Reply);
	SettleProjection(P);
	TestEqual(TEXT("the home is as it was with its roof"), P->ContentHash(), HWithRoof);
	TestTrue(TEXT("remove the window asks which, and nothing moves"), !P->Say(TEXT("remove the window"), Reply) && Reply.Contains(TEXT("Which floor, and which side?")) && P->HasPendingQuestion() && P->ContentHash() == HWithRoof);
	TestTrue(TEXT("first floor, back answers it"), P->Say(TEXT("first floor, back"), Reply) && Reply.Contains(TEXT("Took away a window on the First Floor at the back")));
	SettleProjection(P);
	TestTrue(TEXT("a floor is not taken away, said plainly"), !P->Say(TEXT("remove the first floor"), Reply) && Reply.Contains(TEXT("cannot take a whole floor away")));
	TestNotEqual(TEXT("the run changed the home"), P->ContentHash(), H0);
	// the owner's rerun of 21:47: a room's floor question is held, and "ground flor" answers it - never the local model
	TestTrue(TEXT("add bathroom asks the floor and waits"), !P->Say(TEXT("add bathroom"), Reply) && Reply.Contains(TEXT("Which floor should it be on")) && P->HasPendingQuestion());
	TestTrue(TEXT("ground flor answers it"), P->Say(TEXT("ground flor"), Reply) && Reply.Contains(TEXT("Added a bathroom")) && !P->HasPendingQuestion());
	AddInfo(Reply);
	return true;
}

// The pre-N11 learning checkpoint L1 through the Studio (plan docs/roadmap/PRE-N11-LEARNING-CHECKPOINT-PLAN-2026-10-19.md,
// step 6): rooms added by talking are laid out; a layout model (trained here on the planner's own answers - a mechanism
// test, never evidence) proposes each band's widths with their spread; the hard checks decide; in "use" an accepted
// proposal is built, in "shadow" only recorded; saved and read back, the same proposals; the model never moves anything
// in shadow.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaLayoutModelPath, "NexaStudio.Experience.P10_27_ALayoutModelProposesTheHardChecksDecide", NexaXFlags)
bool FNexaLayoutModelPath::RunTest(const FString&)
{
	namespace ll = nexa::application::layout_learning;
	// a small model from the planner's own answers, labelled so (a mechanism test, never evidence)
	ll::TrainOptions O; O.members = 3; O.epochs = 40; O.with_synthetic = true;
	const ll::TrainOutcome T = ll::trainLayout(ll::synthesise(300, 4242), O);
	if (!TestTrue(TEXT("a model trains from the planner's own answers, and its verdict says the evidence is pending"), T.ok && T.verdict == "mechanism implemented; independent learning evidence pending")) return false;
	const std::string ModelId = T.model.id();
	const FString Frozen = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/baseline-v4-20261001/run1-20261001-0054.json");
	// the same home and the same two sentences in every world below, each world fresh, so their builds count alike
	auto Rooms = [&](UNexaProjectionSubsystem* P)
	{
		FString Reply;
		TestTrue(TEXT("the frozen answer is brought back"), P->LoadUnderstanding(Frozen, Reply));
		SettleProjection(P);
		TestTrue(TEXT("a kitchen is added on the ground floor"), P->Say(TEXT("add a kitchen on the ground floor"), Reply));
		SettleProjection(P);
		TestTrue(TEXT("two bedrooms are added on the first floor"), P->Say(TEXT("add 2 bedrooms on the first floor"), Reply));
		SettleProjection(P);
	};
	uint64 HShadow = 0;
	// ---- shadow: proposed, checked, recorded with inputs, widths, spread and model; the planner's own layout is built
	{
		FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
		if (!TestNotNull(TEXT("projection"), P)) return false;
		P->AllowLocalModel(false);
		P->GetComposition().UseLayoutProposerForTests(std::make_shared<ll::LearnedLayoutProposer>(T.model, false));
		Rooms(P);
		HShadow = P->ContentHash();
		const nexa::foundation::Json Shadow = nexa::foundation::Json::parse(TCHAR_TO_UTF8(*P->LayoutProposalsJson()));
		AddInfo(UTF8_TO_TCHAR(Shadow.dump().c_str()));
		bool bShadowOk = Shadow.is_array() && !Shadow.empty();
		for (const auto& R : Shadow) bShadowOk = bShadowOk && R.value("mode", std::string()) == "shadow" && R.value("offered", false) && !R.value("used", true)
			&& R.value("model_id", std::string()) == ModelId && R.at("inputs").size() == 21 && R.at("spread").size() == R.at("widths").size();
		TestTrue(TEXT("in shadow every band has a proposal with its inputs, widths, spread and model, and none is built"), bShadowOk);
	}
	// ---- use: every valid proposal is built, every refused one is not; saved and read back, the same proposals
	{
		FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
		if (!TestNotNull(TEXT("projection"), P)) return false;
		P->AllowLocalModel(false);
		P->GetComposition().UseLayoutProposerForTests(std::make_shared<ll::LearnedLayoutProposer>(T.model, true));
		Rooms(P);
		const nexa::foundation::Json Use = nexa::foundation::Json::parse(TCHAR_TO_UTF8(*P->LayoutProposalsJson()));
		AddInfo(UTF8_TO_TCHAR(Use.dump().c_str()));
		bool bUseOk = Use.is_array() && !Use.empty();
		for (const auto& R : Use) bUseOk = bUseOk && R.value("mode", std::string()) == "use" && (R.value("valid", false) == R.value("used", false));
		TestTrue(TEXT("in use every valid proposal is built and every refused one is not"), bUseOk);
		FString Reply;
		const FString Saved = FPaths::ProjectSavedDir() / TEXT("understandings") / TEXT("p10-27-layout.json");
		TestTrue(TEXT("the home with its rooms is saved"), P->SaveUnderstanding(Saved));
		const FString Before = P->LayoutProposalsJson();
		TestTrue(TEXT("and read back"), P->LoadUnderstanding(Saved, Reply));
		SettleProjection(P);
		TestEqual(TEXT("read back, the same proposals"), P->LayoutProposalsJson(), Before);
	}
	// ---- no model: the planner lays out alone, nothing is proposed, and the world is the one shadow built
	{
		FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
		if (!TestNotNull(TEXT("projection"), P)) return false;
		P->AllowLocalModel(false);
		P->GetComposition().UseLayoutProposerForTests(nullptr);
		Rooms(P);
		TestEqual(TEXT("shadow built exactly what the planner builds alone"), P->ContentHash(), HShadow);
		TestEqual(TEXT("and with no model nothing is proposed"), P->LayoutProposalsJson(), FString(TEXT("[]")));
	}
	return true;
}

// The owner's run of 2026-10-20 07:17 ("create two floors house"), its answer frozen as it came from the model: one
// part "Floors" for the two floors, Windows and Doors mounted in the Walls. It must build as two storeys with nothing
// asked, and answer the owner's own question about the floors (derivations.hpp rules 0e and 1b).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaTwoFloorsFromOneFloorsPart, "NexaStudio.Experience.P10_28_TwoFloorsAskedForAreBuiltFromTheModelsOneFloorsPart", NexaXFlags)
bool FNexaTwoFloorsFromOneFloorsPart::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	P->AllowLocalModel(false);
	FString Reply;
	const FString Frozen = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/owner-20261020-two-floors/understanding.json");
	TestTrue(TEXT("the owner's answer is brought back"), P->LoadUnderstanding(Frozen, Reply));
	SettleProjection(P);
	AddInfo(Reply);
	TestTrue(TEXT("the home is built, not a sketch with questions"), P->EntityCount() > 50 && P->OpenQuestions().Num() == 0 && P->RefusalText().IsEmpty());
	TestTrue(TEXT("asked how many floors, NEXA says two by name"), P->Say(TEXT("how many floors are there?"), Reply) && Reply.Contains(TEXT("2 floors")) && Reply.Contains(TEXT("Ground Floor")) && Reply.Contains(TEXT("First Floor")));
	AddInfo(Reply);
	TestTrue(TEXT("the owner's own question is answered with the floors there are"), P->Say(TEXT("i said two floors but you make 1 floor onyl why?"), Reply) && Reply.Contains(TEXT("2 floors")));
	AddInfo(Reply);
	const uint64 H0 = P->ContentHash();
	TestTrue(TEXT("a window on the first floor at the back is placed"), P->Say(TEXT("add 2 windows on the first floor at the back"), Reply) && Reply.Contains(TEXT("They go on the First Floor, at the back.")));
	SettleProjection(P);
	TestNotEqual(TEXT("and built"), P->ContentHash(), H0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaInteractionClocks, "NexaStudio.Experience.P10_23_SelectionAndChangeAnswerWithinTheProgrammesClocks", NexaXFlags)
bool FNexaInteractionClocks::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	P->AllowLocalModel(false);
	FString Reply;
	const FString Frozen = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/baseline-v4-20261001/run1-20261001-0054.json");
	TestTrue(TEXT("the frozen answer is brought back"), P->LoadUnderstanding(Frozen, Reply));
	SettleProjection(P);
	double WorstSelect = 0.0; int32 Clicks = 0;
	for (const auto& Pair : P->GetKernel()->view().entities())
	{
		if (!P->ActorFor((uint64)Pair.first)) continue;
		const double T0 = FPlatformTime::Seconds(); P->Select((uint64)Pair.first);
		WorstSelect = FMath::Max(WorstSelect, (FPlatformTime::Seconds() - T0) * 1000.0);
		if (++Clicks >= 40) break;
	}
	P->Select(0);
	TestTrue(TEXT("every one of 40 selections answers under 100 ms"), Clicks >= 40 && WorstSelect < 100.0);
	TestTrue(TEXT("a sentence that changes nothing is acknowledged under 200 ms"), P->Say(TEXT("hello"), Reply) && P->LastAckMs < 200.0);
	const uint64 H0 = P->ContentHash();
	TestTrue(TEXT("the first floor is made taller"), P->Say(TEXT("Make the first floor 50 cm taller."), Reply));
	SettleProjection(P);
	TestTrue(TEXT("the change is applied under 2 s"), P->LastChangeMs > 0.0 && P->LastChangeMs < 2000.0 && P->ContentHash() != H0);
	TestTrue(TEXT("and the clock rests at the end of the build"), FMath::IsNearlyEqual(P->GetTime(), P->GetDuration(), 0.01));
	AddInfo(FString::Printf(TEXT("worst selection %.1f ms over %d clicks; ack %.1f ms; change %.0f ms"), WorstSelect, Clicks, P->LastAckMs, P->LastChangeMs));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaHomeThroughTime, "NexaStudio.Experience.P10_21_TheHomeIsShownBeingBuiltFromFoundationToRoof", NexaXFlags)
bool FNexaHomeThroughTime::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	FString Reply;
	// edge: the sentence before anything is built is answered plainly and starts nothing (owner's run of 2026-10-19)
	P->NewWorld(TEXT("empty"));
	TestTrue(TEXT("with nothing built the sentence is refused"), !P->Say(TEXT("Show the home being constructed from foundation to roof."), Reply) && Reply.Contains(TEXT("Nothing is built yet")) && !P->IsPlaying() && !P->IsCreating());
	const FString Frozen = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/baseline-v4-20261001/run1-20261001-0054.json");
	TestTrue(TEXT("the frozen answer is brought back"), P->LoadUnderstanding(Frozen, Reply));
	SettleProjection(P);
	const double D = P->GetDuration();
	TestTrue(TEXT("the built home has a story over time"), D > 5.0);
	TestTrue(TEXT("the clock rests at the end after the build"), FMath::IsNearlyEqual(P->GetTime(), D, 0.01));
	uint64 Foundation = 0, Roof = 0, RoofPiece = 0;
	for (const auto& Pair : P->GetKernel()->view().entities()) { if (Pair.second.name == "Foundation") Foundation = Pair.first; if (Pair.second.name == "Roof") Roof = Pair.first; }
	if (Roof) for (uint64 C : P->GetKernel()->view().descendants(Roof)) if (P->ActorFor(C)) { RoofPiece = C; break; }
	ANexaEntityActor* FA = P->ActorFor(Foundation); ANexaEntityActor* RA = P->ActorFor(RoofPiece);
	if (!TestNotNull(TEXT("the foundation's actor"), FA) || !TestNotNull(TEXT("a roof piece's actor"), RA)) return false;
	const uint64 H0 = P->ContentHash();
	TestTrue(TEXT("at the end everything stands"), !FA->IsHidden() && !RA->IsHidden());
	P->SetTime(0.0);
	TestTrue(TEXT("at the start nothing stands"), FA->IsHidden() && RA->IsHidden());
	TestEqual(TEXT("and the time is the site"), P->StageNameAt(0.0), FString(TEXT("site")));
	const auto States = nexa::behaviour::namedStates(P->GetKernel()->view());
	if (!TestTrue(TEXT("at least five stages"), States.size() >= 5)) return false;
	const double FoundationDone = States[2].t;
	P->SetTime(FoundationDone + 0.01);
	TestTrue(TEXT("once the foundation stage is over the foundation stands and the roof does not"), !FA->IsHidden() && RA->IsHidden());
	TestEqual(TEXT("the stage name follows the time"), P->StageNameAt(FoundationDone + 0.01), FString(UTF8_TO_TCHAR(States[2].name.c_str())));
	P->SetTime(0.0);
	TestTrue(TEXT("back at the start the foundation is gone again"), FA->IsHidden() && RA->IsHidden());
	TestEqual(TEXT("time never changes the world's content"), P->ContentHash(), H0);
	// edge: "only this" and time hide for their own reasons and never fight: isolated and not yet built stays hidden,
	// isolated and built shows, the rest stays hidden whatever the time, and clearing the isolation gives time back
	P->Isolate(Foundation);
	TestTrue(TEXT("the isolated foundation is still not there at the start"), FA->IsHidden() && RA->IsHidden());
	P->SetTime(D);
	TestTrue(TEXT("at the end the isolated foundation shows and the roof stays away"), !FA->IsHidden() && RA->IsHidden());
	P->ClearIsolation();
	TestTrue(TEXT("with the isolation cleared everything stands again"), !FA->IsHidden() && !RA->IsHidden());
	P->SetTime(0.0);
	TestTrue(TEXT("and at the start everything is gone again"), FA->IsHidden() && RA->IsHidden());
	TestTrue(TEXT("the frozen sentence plays the build"), P->Say(TEXT("Show the home being constructed from foundation to roof."), Reply) && P->IsPlaying());
	AddInfo(Reply);
	TestTrue(TEXT("and the reply names the stages"), Reply.Contains(TEXT("stages")) && Reply.Contains(UTF8_TO_TCHAR(States[1].name.c_str())) && Reply.Contains(UTF8_TO_TCHAR(States[2].name.c_str())));
	P->Pause();
	P->SetTime(D);
	const FVector RoofAtEndBefore = RA->GetActorLocation();
	TestTrue(TEXT("the first floor is made taller"), P->Say(TEXT("Make the first floor 50 cm taller."), Reply));
	SettleProjection(P);
	P->SetTime(P->GetDuration());
	TestTrue(TEXT("at the end of the build the roof now stands 50 cm higher"), FMath::IsNearlyEqual(RA->GetActorLocation().Z - RoofAtEndBefore.Z, 50.f, 1.f));
	TestTrue(TEXT("and the home still tells its build story"), nexa::creation::hasConstructionStory(P->GetKernel()->view()));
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
