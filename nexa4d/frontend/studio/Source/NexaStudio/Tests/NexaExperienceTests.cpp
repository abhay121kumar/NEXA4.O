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
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformProcess.h"
#include "ImageUtils.h"   // the surface-picture test writes its own small pictures (P10_44)
#include "Materials/MaterialInterface.h"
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

	// a test of a mechanism that works the same in every look (a typo read, a roof flattened, adds that do not fit, Inside's
	// glass), written with counts of NEXA's usual look before the owner's reference became the default (2026-11-08): the
	// look is set for the test after its world loads the styles, and given back however the test leaves. Declared here, ahead
	// of every test that uses it (the chain of 14:13 failed to compile when it stood below the first of them)
	struct FLookForTest
	{
		UNexaProjectionSubsystem* P;
		FLookForTest(UNexaProjectionSubsystem* InP, const TCHAR* Look) : P(InP) { if (P) P->SetDefaultLookForTests(Look); }
		~FLookForTest() { if (P) P->SetDefaultLookForTests(FString()); }   // the catalogue's own default back
	};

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
// asked three questions about it; from then on the part meant was offered and asked about. The owner's ruling of
// 2026-10-22 is never to ask first, and in the run of 2026-10-23 22:55 "remove the rood" was answered "Did you mean the
// Roof?" and said again. A sentence whose only fault is a near miss of one part's name is read with that name, done, and
// said ("Read as ..."); no model is started.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaNearMiss, "NexaStudio.Experience.P10_12_ATypoIsReadAsThePartMeantAndStartsNoModel", NexaXFlags)
bool FNexaNearMiss::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	FLookForTest UsualLook(P, TEXT("usual"));   // "make the roop flat" needs a pitched roof to flatten
	FString Reply;
	const FString Frozen = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/baseline-v4-20261001/run1-20261001-0054.json");
	TestTrue(TEXT("the frozen answer is brought back"), P->LoadUnderstanding(Frozen, Reply));
	int32 Guard = 0;
	while ((P->IsCreating() || P->HasPendingProjectionWork()) && Guard++ < 400) P->Tick(0.016f);
	const int32 Before = P->EntityCount();
	TestTrue(TEXT("the typo is read as the part meant and done"), P->Say(TEXT("make the roop flat"), Reply));
	AddInfo(Reply);
	TestTrue(TEXT("the reply says how it was read, first under Requested (the outcome contract, 2026-10-28)"), Reply.StartsWith(TEXT("Requested:")) && Reply.Contains(TEXT("Read as \"make the Roof flat\".")));
	TestFalse(TEXT("no model run was started"), P->IsUnderstanding());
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
		&& Reply.Contains(TEXT("the Walls on the First Floor")) && Reply.Contains(TEXT("the Roof")) && Reply.Contains(TEXT("Nothing else")) && Reply.Contains(TEXT("untouched pieces identical")));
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
	// the first reply of a finished house is the price list of everything bought (2026-11-08, the owner: "key value pair
	// only ... sofa - Rs5000"): lines of "item - Rs amount", a total, and never the account's blocks
	bool IsPriceList(const FString& Reply) { return Reply.Contains(TEXT(" - Rs ")) && Reply.Contains(TEXT("Total")) && !Reply.Contains(TEXT("Requested:")); }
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
	TestTrue(TEXT("\"why?\" is answered from that refusal, in its words"), P->Say(TEXT("why?"), Reply) && Reply.Contains(TEXT("Because: ")) && Reply.Contains(TEXT("local model")));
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
	FLookForTest UsualLook(P, TEXT("usual"));   // where two windows go, counted on the usual house's walls
	P->AllowLocalModel(false);
	FString Reply;
	const FString Frozen = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/baseline-v4-20261001/run1-20261001-0054.json");
	TestTrue(TEXT("the frozen answer is brought back"), P->LoadUnderstanding(Frozen, Reply));
	SettleProjection(P);
	const int32 Before = P->EntityCount();
	TestTrue(TEXT("yes with nothing offered says so"), !P->Say(TEXT("yes"), Reply) && Reply.Contains(TEXT("nothing to say yes to")));
	// never asked first (owner's ruling 2026-10-22; the owner's run of 2026-10-23 22:55): the place is not asked, and a
	// misspelt thing NEXA knows is read with the spelling it knows and made, and said
	TestTrue(TEXT("a misspelt thing is read with the spelling NEXA knows, added where NEXA can put it, and said"),
		P->Say(TEXT("add chimni"), Reply) && Reply.Contains(TEXT("Read as \"add chimney\".")) && Reply.Contains(TEXT("Added a chimney")) && Reply.Contains(TEXT("NEXA does not know yet where")));
	AddInfo(Reply);
	SettleProjection(P);
	TestEqual(TEXT("one piece more stands"), P->EntityCount(), Before + 1);
	// the sentence NEXA offers when what was asked does not fit is what "yes" takes, as the button does; the trials of
	// smaller numbers past NEXA's limit are refused by the admission on the way, which logs them (as in P10_29)
	AddExpectedError(TEXT("Admission : refused"), EAutomationExpectedErrorFlags::Contains, 0);
	AddExpectedError(TEXT("Admission refused because"), EAutomationExpectedErrorFlags::Contains, 0);
	TestTrue(TEXT("more windows than fit are refused, with the number that fits offered"), !P->Say(TEXT("add 50 windows"), Reply) && Reply.Contains(TEXT("For example: add ")) && !P->Suggestion().IsEmpty());
	AddInfo(Reply);
	const FString Offered = P->Suggestion();
	TestTrue(TEXT("yes takes the offered sentence and makes it"), P->Say(TEXT("yes"), Reply) && Reply.Contains(TEXT("Taking that as \"") + Offered + TEXT("\"")) && Reply.Contains(TEXT("Added ")));
	AddInfo(Reply);
	SettleProjection(P);
	TestTrue(TEXT("add window 2 is two windows, placed where NEXA reasons and said, not a part called window 2"), P->Say(TEXT("add window 2"), Reply) && Reply.Contains(TEXT("Added 2 windows")) && Reply.Contains(TEXT("NEXA chose where: ")) && !Reply.Contains(TEXT("window 2 ")));
	AddInfo(Reply);
	return true;
}

// The owner's ruling of 2026-10-22 (never ask first): "add windows 2" is made at once where NEXA reasons it should go,
// and NEXA says what it chose and why; the next words that name a floor or a side ("first floor, back") take that change
// back and make it again there; "yes" keeps it; a sentence of its own leaves what NEXA assumed standing. From 2026-10-19
// (ASK-NOT-GUESS) until then, NEXA asked which floor and which side first.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaAsksBeforeItPlaces, "NexaStudio.Experience.P10_25_NexaAssumesWhereAWindowGoesSaysWhyAndTheNextWordsMoveIt", NexaXFlags)
bool FNexaAsksBeforeItPlaces::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	P->AllowLocalModel(false);
	FString Reply;
	const FString Frozen = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/baseline-v4-20261001/run1-20261001-0054.json");
	TestTrue(TEXT("the frozen answer is brought back"), P->LoadUnderstanding(Frozen, Reply));
	SettleProjection(P);
	const int32 Before = P->EntityCount();
	TestTrue(TEXT("add windows 2 is made at once, and NEXA says where it chose and why"),
		P->Say(TEXT("add windows 2"), Reply) && Reply.Contains(TEXT("Added 2 windows")) && Reply.Contains(TEXT("NEXA chose where: ")) && P->HasPendingAssumption() && !P->HasPendingQuestion());
	AddInfo(Reply);
	SettleProjection(P);
	TestTrue(TEXT("pieces were added for them"), P->EntityCount() > Before);
	const uint64 HAssumed = P->ContentHash();
	TestTrue(TEXT("first floor, back moves them there"), P->Say(TEXT("first floor, back"), Reply) && Reply.Contains(TEXT("They go on the First Floor, at the back.")) && !P->HasPendingAssumption());
	AddInfo(Reply);
	SettleProjection(P);
	TestNotEqual(TEXT("and the world changed with it"), P->ContentHash(), HAssumed);
	TestTrue(TEXT("2nd floor is the First Floor counted from the ground, said so, and the side is chosen and said"),
		P->Say(TEXT("add 2 window at 2nd floor"), Reply) && Reply.Contains(TEXT("The 2nd floor counted from the ground is the First Floor.")) && Reply.Contains(TEXT("NEXA chose where: ")) && P->HasPendingAssumption());
	AddInfo(Reply);
	SettleProjection(P);
	const uint64 HKept = P->ContentHash();
	TestTrue(TEXT("yes keeps what NEXA chose"), !P->Say(TEXT("yes"), Reply) && Reply.Contains(TEXT("Kept as NEXA made it.")) && P->ContentHash() == HKept);
	TestTrue(TEXT("a sentence of its own is read as said"), P->Say(TEXT("Make the first floor 50 cm taller."), Reply) && Reply.Contains(TEXT("3.5 m")) && !P->HasPendingAssumption());
	SettleProjection(P);
	TestTrue(TEXT("four windows in the walls are one on each side, and nothing is assumed (N7)"), P->Say(TEXT("add four windows in the walls"), Reply) && Reply.Contains(TEXT("Added 4 windows")) && !P->HasPendingAssumption());
	SettleProjection(P);
	TestTrue(TEXT("one more door with no place is made where NEXA reasons, and said"), P->Say(TEXT("add another door"), Reply) && Reply.Contains(TEXT("NEXA chose where: ")) && P->HasPendingAssumption());
	AddInfo(Reply);
	SettleProjection(P);
	TestTrue(TEXT("ground floor, front moves it there"), P->Say(TEXT("ground floor, front"), Reply) && Reply.Contains(TEXT("It goes on the Ground Floor, at the front.")));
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
	TestTrue(TEXT("add door in back: made at the back, on the floor NEXA chose, and said why (owner's ruling 2026-10-22)"),
		P->Say(TEXT("add door in back"), Reply) && Reply.Contains(TEXT("It goes on the Ground Floor, at the back.")) && Reply.Contains(TEXT("NEXA chose where: ")) && P->HasPendingAssumption());
	AddInfo(Reply);
	TestTrue(TEXT("a sentence of its own is read as said and puts the door where it says"), P->Say(TEXT("add a door on the first floor at the front"), Reply) && Reply.Contains(TEXT("It goes on the First Floor, at the front.")) && !P->HasPendingAssumption());
	SettleProjection(P);
	const int32 BeforeWindow = P->EntityCount();
	TestTrue(TEXT("one window is taken away from the ground floor front"), P->Say(TEXT("remove 1 window in front of house ground floor"), Reply) && Reply.Contains(TEXT("Took away a window on the Ground Floor at the front")));
	AddInfo(Reply);
	SettleProjection(P);
	TestTrue(TEXT("and the world has fewer pieces"), P->EntityCount() < BeforeWindow);
	// a near miss of one part's name is read with the name and done, never asked (owner's ruling 2026-10-22; the owner's
	// run of 2026-10-23 22:55: "remove the rood" was asked "Did you mean the Roof?" and said again); take back returns it
	const uint64 HBeforeRood = P->ContentHash();
	TestTrue(TEXT("remove rood is read as the Roof, done and said"), P->Say(TEXT("remove rood"), Reply) && Reply.Contains(TEXT("Read as \"remove Roof\".")) && Reply.Contains(TEXT("Took away the Roof")));
	AddInfo(Reply);
	SettleProjection(P);
	TestTrue(TEXT("take back gives the roof back"), P->Say(TEXT("take back"), Reply));
	SettleProjection(P);
	TestEqual(TEXT("the home is as it was before"), P->ContentHash(), HBeforeRood);
	const uint64 HWithRoof = P->ContentHash();
	TestTrue(TEXT("the instruction inside the long sentence is found and done"),
		P->Say(TEXT("no i wanted do it, remove the roof i want to see how it look , after then i will take back"), Reply) && Reply.Contains(TEXT("Read as \"remove the roof\".")) && Reply.Contains(TEXT("Took away the Roof")));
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
	TestTrue(TEXT("remove the window takes the one NEXA reasons for, and says which and why"), P->Say(TEXT("remove the window"), Reply) && Reply.Contains(TEXT("Took away a window on")) && Reply.Contains(TEXT("NEXA chose which: ")) && P->HasPendingAssumption());
	SettleProjection(P);
	TestTrue(TEXT("first floor, back takes that one instead"), P->Say(TEXT("first floor, back"), Reply) && Reply.Contains(TEXT("Took away a window on the First Floor at the back")));
	SettleProjection(P);
	// a floor is taken away with what stood only on it, and said (the owner's runs of 18:51 and of 2026-10-23 22:55 asked
	// for it; it was refused until then); take back returns it
	const uint64 HTwoFloors = P->ContentHash();
	TestTrue(TEXT("a floor is taken away and said"), P->Say(TEXT("remove the first floor"), Reply) && Reply.Contains(TEXT("Took away the")) && Reply.Contains(TEXT("take that back")));
	AddInfo(Reply);
	SettleProjection(P);
	TestNotEqual(TEXT("the floor is gone from the world"), P->ContentHash(), HTwoFloors);
	TestTrue(TEXT("take back gives the floor back"), P->Say(TEXT("take back"), Reply));
	SettleProjection(P);
	TestEqual(TEXT("the home has its two floors again"), P->ContentHash(), HTwoFloors);
	TestNotEqual(TEXT("the run changed the home"), P->ContentHash(), H0);
	// the owner's rerun of 21:47: a room's floor, now assumed and said, and "ground flor" changes it - never the local model
	TestTrue(TEXT("add bathroom is made on the floor NEXA chose, said with why"), P->Say(TEXT("add bathroom"), Reply) && Reply.Contains(TEXT("Added a bathroom")) && Reply.Contains(TEXT("NEXA chose the")) && P->HasPendingAssumption());
	SettleProjection(P);
	TestTrue(TEXT("ground flor puts it there"), P->Say(TEXT("ground flor"), Reply) && Reply.Contains(TEXT("Added a bathroom")) && !P->HasPendingAssumption());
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

// The owner's run of 2026-10-21 22:28 (record docs/baseline/OWNER-RUN-2026-10-21-2228-RECORD.md), its answer frozen as
// the model gave it: one more chimini on the roof is a second block; four windows where two fit, and fifty, are refused
// in plain words with the two that fit offered and the home kept as it stood - never a sketch with the solver's words as
// questions; "yes" makes the two, on the First Floor only; a complaint with "means" in it is not taken as teaching; a
// sentence that asks for nothing is answered plainly without the local model; "take back" takes back the last change made.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaOwnerRun2228, "NexaStudio.Experience.P10_29_AddsThatDoNotFitAreRefusedPlainlyWithWhatFits", NexaXFlags)
bool FNexaOwnerRun2228::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	FLookForTest UsualLook(P, TEXT("usual"));   // how many windows fit, counted on the usual house's walls
	// the two refused changes are refused builds of the thing, which the product logs as errors
	AddExpectedError(TEXT("Admission refused because"), EAutomationExpectedErrorFlags::Contains, 0);
	AddExpectedError(TEXT("Admission : refused"), EAutomationExpectedErrorFlags::Contains, 0);
	P->AllowLocalModel(false);
	FString Reply;
	const FString Frozen = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/owner-20261021-chimney-windows/understanding.json");
	TestTrue(TEXT("the owner's answer is brought back"), P->LoadUnderstanding(Frozen, Reply));
	SettleProjection(P);
	TestTrue(TEXT("the home is built"), P->EntityCount() > 50 && P->OpenQuestions().Num() == 0 && P->RefusalText().IsEmpty());
	TestTrue(TEXT("the roof is made flat"), P->Say(TEXT("make roof flat"), Reply));
	SettleProjection(P);
	TestTrue(TEXT("a chimini goes on the roof"), P->Say(TEXT("add a chimini on the Roof"), Reply));
	SettleProjection(P);
	const int32 OneChimini = P->EntityCount();
	TestTrue(TEXT("one more chimini on the roof is said and built"), P->Say(TEXT("add one more chimini on the roof"), Reply) && Reply.Contains(TEXT("There are now 2 chiminis")) && !Reply.Contains(TEXT("Nothing that is built changed")));
	AddInfo(Reply);
	SettleProjection(P);
	TestEqual(TEXT("as one more block on the roof"), P->EntityCount(), OneChimini + 1);
	TestTrue(TEXT("the owner's complaint is not taken as teaching a phrase"),
		!P->Say(TEXT("you are saying wrong i said one more means total 2 chiminis but in the 4d model only 1 showing"), Reply) && !Reply.Contains(TEXT("is not kept")) && !Reply.Contains(TEXT("Say it as an instruction")));
	AddInfo(Reply);
	TestTrue(TEXT("a door at the front of the first floor"), P->Say(TEXT("add door on the first floor at the front"), Reply));
	SettleProjection(P);
	TestTrue(TEXT("two windows at the front of the first floor"), P->Say(TEXT("add 2 windows on the first floor at the front"), Reply));
	SettleProjection(P);
	const uint64 HTwo = P->ContentHash(); const int32 NTwo = P->EntityCount();
	TestTrue(TEXT("four more where two fit: refused plainly, two offered"),
		!P->Say(TEXT("add 4 window on the first floor at the front"), Reply) && Reply.Contains(TEXT("Only 2 more windows fit there, so NEXA has not added 4. Nothing has changed.")) && Reply.Contains(TEXT("asked first: only 2 more windows fit there"))
		&& P->Suggestion() == TEXT("add 2 windows on the first floor at the front"));
	AddInfo(Reply);
	SettleProjection(P);
	TestTrue(TEXT("and the home stands as it was, not a sketch with questions"), P->ContentHash() == HTwo && P->EntityCount() == NTwo && P->OpenQuestions().Num() == 0 && P->RefusalText().IsEmpty());
	TestTrue(TEXT("fifty: the same two offered, no solver words, nothing changed"),
		!P->Say(TEXT("add 50 windows on the first floor at the front"), Reply) && Reply.Contains(TEXT("Only 2 more windows fit there")) && !Reply.Contains(TEXT("openings_non_overlapping"))
		&& !Reply.Contains(TEXT("fitted precision")) && !Reply.Contains(TEXT("#")) && P->ContentHash() == HTwo && P->OpenQuestions().Num() == 0);
	AddInfo(Reply);
	SettleProjection(P);
	TestTrue(TEXT("yes makes the two that fit, on the first floor only"),
		P->Say(TEXT("yes"), Reply) && Reply.Contains(TEXT("Taking that as \"add 2 windows on the first floor at the front\"")) && Reply.Contains(TEXT("They go on the First Floor, at the front."))
		&& !Reply.Contains(TEXT("Ground Floor")));
	AddInfo(Reply);
	SettleProjection(P);
	const uint64 HFour = P->ContentHash();
	TestNotEqual(TEXT("and they are built"), HFour, HTwo);
	// a friendly sentence that asks for nothing is thanked, and the model is not asked (until the owner's run of 2026-10-23
	// 14:19 this was answered as a refusal, "... asks for nothing to be changed ...", shown in red to "good buddy it is
	// wroking"; a sentence with no kind word in it still gets that plain answer - P10_34)
	TestTrue(TEXT("a friendly sentence that asks for nothing is thanked; the model is not asked"),
		P->Say(TEXT("good i am checking that how you respond"), Reply) && Reply.Contains(TEXT("Thank you")) && !Reply.Contains(TEXT("local model")));
	AddInfo(Reply);
	TestEqual(TEXT("and nothing changed"), P->ContentHash(), HFour);
	TestTrue(TEXT("take back takes back the last change made: the two windows"), P->Say(TEXT("take back"), Reply) && Reply.Contains(TEXT("add 2 windows on the first floor at the front")));
	AddInfo(Reply);
	SettleProjection(P);
	TestEqual(TEXT("the home is as it was before them"), P->ContentHash(), HTwo);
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

// The owner's process of 2026-10-22: after a build NEXA says point-wise what it assumed and why - the parts it added,
// the sizes it chose, what it held against the documents its own model read (with their page) - and how to change each.
// One account for the Studio and the CLI (assumptions_account.hpp); until then the reply searched the builder's notes for
// set phrases ("door on the south face", "pitched roof was added").
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaSaysWhatItAssumed, "NexaStudio.Experience.P10_30_AfterABuildNexaSaysPointWiseWhatItAssumedAndWhy", NexaXFlags)
bool FNexaSaysWhatItAssumed::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	P->AllowLocalModel(false);
	FString Reply;
	const FString Frozen = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/owner-20261021-chimney-windows/understanding.json");
	TestTrue(TEXT("the owner's answer is brought back"), P->LoadUnderstanding(Frozen, Reply));
	SettleProjection(P);
	const FString First = P->BuildAcknowledgement();
	AddInfo(First);
	// 2026-11-08 (the owner): the first reply of a finished house is the price list; the account below - the four blocks,
	// composed as before - is what "explain" opens with
	TestTrue(TEXT("the first reply is the price list of everything bought"), IsPriceList(First));
	const FString Said = P->LastOutcomeAccount();
	AddInfo(Said);
	// the outcome contract (2026-10-28): the account is the four blocks, point-wise; the assumptions carry their level; the
	// reasons, the documents' pages and the sentences that change each come on "explain"
	const FString Whole = P->LastOutcomeDetail();
	TestTrue(TEXT("the reply lists what NEXA assumed, point-wise, under Assumed"), Said.StartsWith(TEXT("Requested:")) && Said.Contains(TEXT("\nAssumed:\n- ")) && Said.Contains(TEXT("\nVerified:\n- ")) && Said.Contains(TEXT("\nNow: ")));
	TestTrue(TEXT("with the parts it added, as assumptions to check"), Said.Contains(TEXT("assumed, check it: ")) && Said.Contains(TEXT("added ")));
	// checkpoint E (2026-10-31): nobody said where this house is built, so no document's rule is the rule here - the UK's
	// Approved Documents are for England - and the account says why nothing was held against one (a rule held against a
	// house where it is the rule, with its page, is unit_sourced_sizes' R1)
	TestTrue(TEXT("and why no document's rule was held against it, with no place said"), Whole.Contains(TEXT("no building rule was checked: you did not say where it is built"))
		&& !Whole.Contains(TEXT("Checked against the documents NEXA read: ")));
	TestTrue(TEXT("and how to change it, in the whole account"), Whole.Contains(TEXT("To change it, say: ")) && Whole.Contains(TEXT("[safe default]")) && Whole.Contains(TEXT("[visible]")));
	TestTrue(TEXT("and what is verified, by kind, with construction left to a professional"), Said.Contains(TEXT("planned pieces stand, counted in the built world")) && Said.Contains(TEXT("needs a professional: ")));
	TestFalse(TEXT("never the builder's own notes"), Said.Contains(TEXT("door on the south face")) || Said.Contains(TEXT("pitched roof was added")) || Whole.Contains(TEXT("door on the south face")));
	return true;
}

// The owner's run of 2026-10-23 00:11: "make 2 floor house", then "make roof flat". The model's answer has a part laid
// on the roof (its Ceiling carries the Roof). The deck went flat, but what lay on it kept two slopes at the old pitch,
// so the house on screen still looked pitched, and a second "make roof flat" said "Nothing that is built changed".
// Through the product path (load the frozen answer, say the sentence, look at the actors):
//   - after "make roof flat", nothing stands higher than the deck and what lies on it (the kernel's own boxes);
//   - what lies on the roof is no taller than the deck itself, on screen (actor bounds, scale-free);
//   - the screen is what a fresh projection shows; the reply names the Roof and what lies on it, and ends "Nothing else.";
//   - the foundation is untouched; a second "make roof flat" changes nothing; "take back" gives the pitched home back.
// Before the fix of 2026-10-23 the second check was red: the Ceiling's two slopes were about 1.8 m tall over a 0.2 m deck.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaFlatRoofCarriesWhatLiesOnIt, "NexaStudio.Experience.P10_31_MakeRoofFlatFlattensWhatLiesOnTheRoofToo", NexaXFlags)
bool FNexaFlatRoofCarriesWhatLiesOnIt::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	FLookForTest UsualLook(P, TEXT("usual"));   // "make roof flat" needs a pitched roof to flatten
	P->AllowLocalModel(false);
	FString Reply;
	const FString Frozen = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/owner-20261023-two-floor-house/understanding.json");
	TestTrue(TEXT("the owner's answer is brought back"), P->LoadUnderstanding(Frozen, Reply));
	SettleProjection(P);
	AddInfo(FString::Printf(TEXT("built: %d entities, %d actors, %d open questions, refusal '%s'"), P->EntityCount(), P->ActorCount(), P->OpenQuestions().Num(), *P->RefusalText()));
	if (!TestTrue(TEXT("the home is built"), P->EntityCount() > 50 && P->RefusalText().IsEmpty())) return false;
	auto IdOf = [&](const char* Name) { for (const auto& [Id, E] : P->GetKernel()->view().entities()) if (E.name == Name) return (uint64)Id; return (uint64)0; };
	auto Bounds = [&](uint64 Id) { nexa::foundation::Aabb All; for (const auto& B : nexa::world::occupancy(P->GetKernel()->view(), Id)) All.add(B); return All; };
	// the tallest actor of an understood part, on screen, in the engine's own units (no metres-to-units figure assumed)
	auto TallestActorOf = [&](const TCHAR* Part, int32& Count) {
		float Tallest = 0.f; Count = 0;
		for (uint64 E : P->ProjectedEntities())
		{
			if (P->UnderstoodPartOf(E) != Part) continue;
			const ANexaEntityActor* A = P->ActorFor(E); if (!A) continue;
			FVector Origin, Extent; A->GetActorBounds(false, Origin, Extent);
			if (Extent.Z <= 0.f) continue;   // the part's own actor is a frame for its pieces, not a solid
			++Count; Tallest = FMath::Max(Tallest, 2.f * (float)Extent.Z);
		}
		return Tallest;
	};
	const uint64 Foundation = IdOf("Foundation"), Roof = IdOf("Roof"), Ceiling = IdOf("Ceiling");
	if (!TestTrue(TEXT("the foundation, the roof and what lies on it are built"), Foundation != 0 && Roof != 0 && Ceiling != 0)) return false;
	const nexa::foundation::Aabb FoundationBefore = Bounds(Foundation);
	const uint64 HPitched = P->ContentHash();
	int32 CeilingPiecesBefore = 0; const float CeilingTallBefore = TallestActorOf(TEXT("Ceiling"), CeilingPiecesBefore);
	int32 RoofPiecesBefore = 0; const float RoofTallBefore = TallestActorOf(TEXT("Roof"), RoofPiecesBefore);
	AddInfo(FString::Printf(TEXT("pitched: the Ceiling's tallest piece %.0f units over %d pieces; the Roof's %.0f over %d"), CeilingTallBefore, CeilingPiecesBefore, RoofTallBefore, RoofPiecesBefore));
	TestTrue(TEXT("as first built, what lies on the pitched roof follows its two slopes"), CeilingPiecesBefore >= 2);

	TestTrue(TEXT("\"make roof flat\" is carried out"), P->Say(TEXT("make roof flat"), Reply));
	AddInfo(Reply);
	TestTrue(TEXT("the reply names the Roof and what lies on it, and nothing else"), Reply.Contains(TEXT("the Roof")) && Reply.Contains(TEXT("the Ceiling")) && Reply.Contains(TEXT("Nothing else")));
	SettleProjection(P);
	const nexa::foundation::Aabb Deck = Bounds(Roof), Lying = Bounds(Ceiling);
	double Highest = -1e9; for (const auto& [Id, E] : P->GetKernel()->view().entities()) { const nexa::foundation::Aabb B = Bounds((uint64)Id); if (!B.empty()) Highest = FMath::Max(Highest, B.max.z); }
	TestTrue(TEXT("nothing of the house stands higher than the flat deck and what lies on it"), !Deck.empty() && Highest <= Deck.max.z + 0.06);
	TestTrue(TEXT("what lies on the roof is one flat plate on the deck, not through it"), !Lying.empty() && Lying.max.z - Lying.min.z <= 0.05 && Lying.min.z >= Deck.min.z);
	int32 CeilingPieces = 0; const float CeilingTall = TallestActorOf(TEXT("Ceiling"), CeilingPieces);
	int32 RoofPieces = 0; const float RoofTall = TallestActorOf(TEXT("Roof"), RoofPieces);
	AddInfo(FString::Printf(TEXT("flat: the Ceiling's tallest piece %.0f units over %d pieces; the Roof's %.0f over %d"), CeilingTall, CeilingPieces, RoofTall, RoofPieces));
	TestTrue(TEXT("on screen, what lies on the flat roof is flatter than it was and no taller than the deck itself"), CeilingPieces >= 1 && RoofPieces >= 1 && CeilingTall < CeilingTallBefore && CeilingTall <= RoofTall);
	FString Wrong; int32 Actors = 0;
	const int32 Mismatches = ScreenDiffersFromAFreshProjection(P, Wrong, Actors);
	TestTrue(FString::Printf(TEXT("the screen shows what a fresh projection shows (%d actors)"), Actors), Mismatches == 0);
	if (Mismatches > 0) AddError(FString::Printf(TEXT("%d of %d actors differ:%s"), Mismatches, Actors, *Wrong));
	TestTrue(TEXT("the foundation is untouched"), nexa::foundation::approx(Bounds(Foundation).min, FoundationBefore.min, 1e-6) && nexa::foundation::approx(Bounds(Foundation).max, FoundationBefore.max, 1e-6));
	const uint64 HFlat = P->ContentHash(); const int32 EntitiesFlat = P->EntityCount();
	TestNotEqual(TEXT("and the home changed"), HFlat, HPitched);

	// "take back" takes back the LAST sentence, so it comes before the repeated sentence: a sentence that changed nothing
	// is still a revision of its own, and "take back" after it takes back nothing (seen in the chain of 01:49; the
	// product's rule since N8, not changed here)
	TestTrue(TEXT("\"take back\" gives the pitched home back"), P->Say(TEXT("take back"), Reply));
	AddInfo(Reply);
	SettleProjection(P);
	TestEqual(TEXT("the same home as first built"), P->ContentHash(), HPitched);
	// said again, the change is made again: the same boxes stand (the content hash covers entity ids, and the two
	// rebuilt pieces are fresh entities, so the hash is not the same - P10_17's rule; seen in the chain of 01:55)
	TestTrue(TEXT("\"make roof flat\" again makes the same flat home"), P->Say(TEXT("make roof flat"), Reply));
	SettleProjection(P);
	const nexa::foundation::Aabb Deck2 = Bounds(IdOf("Roof")), Lying2 = Bounds(IdOf("Ceiling"));
	TestTrue(TEXT("the same deck and the same plate on it"), !Deck2.empty() && !Lying2.empty() && nexa::foundation::approx(Deck2.min, Deck.min, 1e-6) && nexa::foundation::approx(Deck2.max, Deck.max, 1e-6)
		&& nexa::foundation::approx(Lying2.min, Lying.min, 1e-6) && nexa::foundation::approx(Lying2.max, Lying.max, 1e-6));
	TestEqual(TEXT("and as many pieces"), P->EntityCount(), EntitiesFlat);
	const uint64 HFlatAgain = P->ContentHash();
	TestTrue(TEXT("a repeated \"make roof flat\" changes nothing and says so"), P->Say(TEXT("make roof flat"), Reply) && Reply.Contains(TEXT("Nothing that is built changed")));
	AddInfo(Reply);
	SettleProjection(P);
	TestEqual(TEXT("the home is as it was after the first"), P->ContentHash(), HFlatAgain);
	return true;
}

// The owner's run of 2026-10-23 11:28: every answer came from the cache, the home was built at the sizes milestone and
// admitted, and the first reply said "NEXA understood the Two-Storey Family Home but could not build it yet ... 128 pieces"
// with no list of what NEXA assumed. The final answer had landed while the milestone build was still being drawn and was
// parked; the reply is written the moment the model's work ends, and was written from the parked answer, which had no
// build recorded in it yet. P10_22 replays the answers 0.4 s apart, so the final always landed after the drawing: this
// replays them as a warm run does, close together, until the final lands while the drawing is still under way, and
// reads the reply exactly when the panel writes it.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaWarmRunSaysItIsBuilt, "NexaStudio.Experience.P10_32_AWarmRunWhoseAnswerLandsWhileDrawingSaysItIsBuilt", NexaXFlags)
bool FNexaWarmRunSaysItIsBuilt::RunTest(const FString&)
{
	const FString FixtureDir = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/answers/home-7b-20261019");
	FString FixtureText;
	if (!TestTrue(TEXT("the recorded fixture exists"), FFileHelper::LoadFileToString(FixtureText, *(FixtureDir / TEXT("fixture.json"))))) return false;
	const nexa::foundation::Json Fixture = nexa::foundation::Json::parse(std::string(TCHAR_TO_UTF8(*FixtureText)));
	int32 Reproduced = 0;
	for (const double Delay : {0.0, 0.01, 0.02, 0.05, 0.1})
	{
		FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
		if (!TestNotNull(TEXT("projection"), P)) return false;
		P->GetComposition().UseAnswerCacheForTests(std::filesystem::path(TCHAR_TO_UTF8(*FixtureDir)), Fixture.value("model_identity", std::string()), Fixture.value("knowledge_source", std::string()), false, Delay);
		P->NewWorld(TEXT("warm"));
		FString Reply;
		if (!TestTrue(TEXT("the frozen prompt is accepted"), P->Say(TEXT("Create a small two-storey family home with a ground floor and a first floor."), Reply))) return false;
		// tick as the game does; the reply is written on the first tick the model's work is over
		int32 Guard = 0; bool bParked = false; FString FirstReply, FirstAccount;
		while (P->IsUnderstanding() && Guard++ < 20000) { P->Tick(0.016f); FPlatformProcess::Sleep(0.001f); }
		if (!P->IsUnderstanding() && P->HasUnderstanding())
		{
			// parked: read from the subsystem itself (the first version of this test judged it from the drawing after
			// the tick, which the same tick had already finished, and counted a parked answer as not parked)
			bParked = P->FinalAnswerWaiting();
			FirstReply = P->BuildAcknowledgement();
			FirstAccount = P->LastOutcomeAccount();
		}
		SettleProjection(P);
		P->BuildAcknowledgement();
		const FString LaterReply = P->LastOutcomeAccount();
		AddInfo(FString::Printf(TEXT("delay %.2f s: milestone %d, final parked while drawing %d; first reply: %s"), Delay, P->BuiltFromMilestone() ? 1 : 0, bParked ? 1 : 0, *FirstReply.Left(160)));
		if (bParked) ++Reproduced;
		// 2026-11-08: the first reply is the price list; its account (what "explain" opens with) says built and assumed
		TestTrue(FString::Printf(TEXT("delay %.2f s: the first reply is the price list, and its account says the home is built and what NEXA assumed"), Delay),
			IsPriceList(FirstReply) && FirstAccount.StartsWith(TEXT("Requested:")) && FirstAccount.Contains(TEXT("every part you named is in it")) && FirstAccount.Contains(TEXT("\nAssumed:\n- ")) && !FirstAccount.Contains(TEXT("could not build it yet")) && !FirstAccount.Contains(TEXT("NOT: not built")));
		TestTrue(FString::Printf(TEXT("delay %.2f s: and the home stands, as the reply says"), Delay), P->EntityCount() >= 120 && P->RefusalText().IsEmpty() && LaterReply.Contains(TEXT("planned pieces stand")));
	}
	AddInfo(FString::Printf(TEXT("the timings above fell the owner's way %d time(s) of 5"), Reproduced));
	// The owner's case made certain (2026-10-24: in the chain of 00:03 the race above never fell that way; in the chains of
	// 2026-10-23 15:01 and 17:08 it fell so at one timing of the five, so "at least once" was a race, not a check). The
	// answers come 0.25 s apart, the first build is started from the sizes milestone, and no frame is drawn while the last
	// answers land - as a busy frame of a warm run does - so the final answer lands while that build is still being drawn,
	// every time; then the reply is read exactly when the panel writes it.
	{
		FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
		if (!TestNotNull(TEXT("projection"), P)) return false;
		P->GetComposition().UseAnswerCacheForTests(std::filesystem::path(TCHAR_TO_UTF8(*FixtureDir)), Fixture.value("model_identity", std::string()), Fixture.value("knowledge_source", std::string()), false, 0.25);
		P->NewWorld(TEXT("warm, certain"));
		FString Reply;
		if (!TestTrue(TEXT("certain: the frozen prompt is accepted"), P->Say(TEXT("Create a small two-storey family home with a ground floor and a first floor."), Reply))) return false;
		int32 Guard = 0;
		// "still being built" as the subsystem itself parks on it: its staged creation is under way, or pieces wait to be drawn
		auto StillBuilding = [P]() { return P->IsCreating() || P->HasPendingProjectionWork(); };
		while (P->IsUnderstanding() && !(P->BuiltFromMilestone() && StillBuilding()) && Guard++ < 20000) { P->Tick(0.016f); FPlatformProcess::Sleep(0.001f); }
		TestTrue(TEXT("certain: the first build was started from the sizes milestone and is being built while the model works"), P->BuiltFromMilestone() && StillBuilding() && P->IsUnderstanding());
		double Waited = 0.0;
		while (P->IsUnderstanding() && !P->UnderstandingAnswerReady() && Waited < 20.0) { FPlatformProcess::Sleep(0.01f); Waited += 0.01; }
		P->Tick(0.016f);
		const bool bParked = P->FinalAnswerWaiting();
		const FString FirstReply = P->BuildAcknowledgement();
		const FString FirstAccount = P->LastOutcomeAccount();
		SettleProjection(P);
		AddInfo(FString::Printf(TEXT("certain: waited %.2f s for the last answer; parked %d; first reply: %s"), Waited, bParked ? 1 : 0, *FirstReply.Left(160)));
		TestTrue(TEXT("the owner's case - the final answer parked while the first build was drawn - is reproduced"), bParked);
		TestTrue(TEXT("and the first reply is the price list, its account saying the home is built and what NEXA assumed"),
			IsPriceList(FirstReply) && FirstAccount.StartsWith(TEXT("Requested:")) && FirstAccount.Contains(TEXT("every part you named is in it")) && FirstAccount.Contains(TEXT("\nAssumed:\n- ")) && !FirstAccount.Contains(TEXT("could not build it yet")) && !FirstAccount.Contains(TEXT("NOT: not built")));
		TestTrue(TEXT("and the home stands"), P->EntityCount() >= 120 && P->RefusalText().IsEmpty());
	}
	return true;
}

// The owner's run of 2026-10-23 11:28: typing "don't" opened the engine's debug overlay over the application ("Navmesh,
// AI, BehaviorTree ...", "No Controller"), because the apostrophe is its key. The project disabled it as a plugin, but
// in this engine it is a built-in module, so that did nothing; the engine's own switch is a console variable. The
// application has no debug overlay: the switch is off and no game world gets the debugger's actor.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaNoDebugOverlay, "NexaStudio.Experience.P10_33_TheApplicationHasNoDebugOverlay", NexaXFlags)
bool FNexaNoDebugOverlay::RunTest(const FString&)
{
	const IConsoleVariable* Auto = IConsoleManager::Get().FindConsoleVariable(TEXT("GameplayDebugger.AutoCreateGameplayDebuggerManager"));
	TestTrue(TEXT("the engine's debugger switch is off"), Auto != nullptr && !Auto->GetBool());
	FXWorld TW;
	int32 Debuggers = 0; FString Names;
	for (TActorIterator<AActor> It(TW.World); It; ++It) if (It->GetClass()->GetName().Contains(TEXT("GameplayDebugger"))) { ++Debuggers; Names += It->GetClass()->GetName() + TEXT(" "); }
	AddInfo(FString::Printf(TEXT("%d debugger actors in a new game world %s"), Debuggers, *Names));
	TestEqual(TEXT("a game world gets no debugger actor"), Debuggers, 0);
	return true;
}

// The owner's run of 2026-10-23 14:19, through the Studio (docs/baseline/OWNER-RUN-2026-10-23-1419-RECORD.md):
//   - "nexa create ground floor house only" was refused as "a nexa create ground floor house": a sentence that opens with
//     NEXA's name is the rest of the sentence (here a stool, which a template makes with no model)
//   - "good buddy it is wroking" was refused in red as asking for nothing; a friendly sentence is thanked. A sentence with
//     no kind word that asks for nothing still gets the plain answer, and an action word keeps a sentence a request
//   - "make ground floor", replayed from the owner's own six answers (no model): built and admitted with nothing asked; the
//     first reply says what NEXA added, the foundation among it, and why
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaOwnerRun1419, "NexaStudio.Experience.P10_34_TheOwnersRunOf1419TheNameFriendlyWordsAndAGroundFloor", NexaXFlags)
bool FNexaOwnerRun1419::RunTest(const FString&)
{
	{ FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	  if (!TestNotNull(TEXT("projection"), P)) return false;
	  P->AllowLocalModel(false);
	  P->NewWorld(TEXT("named"));
	  FString Reply;
	  const bool bMade = P->Say(TEXT("nexa make me a simple three-legged wooden stool about 45 cm high."), Reply);
	  AddInfo(Reply);
	  int32 Guard = 0;
	  while ((P->IsCreating() || P->HasPendingProjectionWork() || P->GetKernel()->pendingJobs() > 0) && Guard++ < 400) P->Tick(0.016f);
	  TestTrue(TEXT("opened with NEXA's name, the stool is made"), bMade && Reply.Contains(TEXT("stool")) && !Reply.Contains(TEXT("nexa make")) && P->EntityCount() == 6); }
	{ FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	  if (!TestNotNull(TEXT("projection"), P)) return false;
	  P->AllowLocalModel(false);
	  FString Reply;
	  TestTrue(TEXT("the frozen home is brought back"), P->LoadUnderstanding(FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/owner-20261021-chimney-windows/understanding.json"), Reply));
	  SettleProjection(P);
	  const uint64 H0 = P->ContentHash();
	  TestTrue(TEXT("a friendly sentence is thanked, not refused"), P->Say(TEXT("good buddy it is wroking"), Reply) && Reply.Contains(TEXT("Thank you")));
	  AddInfo(Reply);
	  TestFalse(TEXT("a sentence with no kind word that asks for nothing still gets the plain answer"), P->Say(TEXT("i am checking how you respond"), Reply));
	  TestTrue(TEXT("which says NEXA found nothing to change"), Reply.Contains(TEXT("NEXA found nothing to change")));
	  // a change that does something in the owner's reference look, the default since 2026-11-08 (its roof is already flat)
	  TestTrue(TEXT("a kind word does not stop a request: two windows are added"), P->Say(TEXT("good, add 2 windows"), Reply) && Reply.Contains(TEXT("Added 2 windows")));
	  AddInfo(Reply);
	  SettleProjection(P);
	  TestNotEqual(TEXT("and the home changed"), P->ContentHash(), H0); }
	{ const FString FixtureDir = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/answers/ground-floor-7b-20261023");
	  FString FixtureText;
	  if (!TestTrue(TEXT("the owner's answers are frozen"), FFileHelper::LoadFileToString(FixtureText, *(FixtureDir / TEXT("fixture.json"))))) return false;
	  const nexa::foundation::Json Fixture = nexa::foundation::Json::parse(std::string(TCHAR_TO_UTF8(*FixtureText)));
	  FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	  if (!TestNotNull(TEXT("projection"), P)) return false;
	  P->AllowLocalModel(false);
	  P->GetComposition().UseAnswerCacheForTests(std::filesystem::path(TCHAR_TO_UTF8(*FixtureDir)), Fixture.value("model_identity", std::string()), Fixture.value("knowledge_source", std::string()), false, 0.0);
	  P->NewWorld(TEXT("ground floor"));
	  FString Reply;
	  TestTrue(TEXT("the owner's sentence is taken"), P->Say(TEXT("make ground floor"), Reply));
	  // E5: the owner's run promised "a new one takes a few minutes here" and the model took 11 minutes; the reply says
	  // what was measured on this machine, the range the Steps tab gives
	  TestTrue(TEXT("the first reply says how long a new answer has taken here, not \"a few minutes\""), Reply.Contains(TEXT("5 to 13 minutes")) && !Reply.Contains(TEXT("a few minutes")));
	  AddInfo(Reply);
	  int32 Guard = 0; FString FirstReply;
	  while (P->IsUnderstanding() && Guard++ < 20000) { P->Tick(0.016f); FPlatformProcess::Sleep(0.001f); }
	  FirstReply = P->BuildAcknowledgement();
	  const FString FirstAccount = P->LastOutcomeAccount();   // the account the price list replaced as the first reply (2026-11-08)
	  SettleProjection(P);
	  AddInfo(FirstReply.Left(600));
	  TestTrue(TEXT("no model was started"), !P->GetComposition().ModelRunning() && P->GetComposition().AnswersFromModel() == 0);
	  TestTrue(TEXT("it is built, with nothing asked"), P->RefusalText().IsEmpty() && P->OpenQuestions().Num() == 0 && P->EntityCount() > 20);
	  TestTrue(TEXT("the first reply is the price list; its account says it is built and what NEXA added, the foundation among it, and why on explain"),
		IsPriceList(FirstReply) && FirstAccount.Contains(TEXT("every part you named is in it")) && FirstAccount.Contains(TEXT("assumed, check it: ")) && FirstAccount.Contains(TEXT("added foundation"))
		&& P->LastOutcomeDetail().Contains(TEXT("foundation (every storey rests on something"))); }
	return true;
}

// The owner's run of 2026-10-23 22:55 (docs/baseline/OWNER-RUN-2026-10-23-2255-RECORD.md), on the owner's own home
// (qa/tests/fixtures/owner-20261023-2255-two-storey, the answers that run built from):
//   - "why you have added three different size of chimini ? ..." is answered from what was built - all the same size -
//     and a bare "why?" still asks about the last refusal (F2);
//   - after "undo" of "remove the roof" the clock rests at the end of the build, so nothing is drawn before its finish (F9);
//   - "remove fornt door" says the home now has no way in, with the builder's reason, and the owner's complaint after it
//     is answered about the door taken away (F5, F6);
//   - "remove first floor" takes the floor away and says what went with it; "take back" returns it (F4).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaOwnerRun2255, "NexaStudio.Experience.P10_35_TheOwnersRunOf2255QuestionsTakingAwayAndTheClock", NexaXFlags)
bool FNexaOwnerRun2255::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	P->AllowLocalModel(false);
	FString Reply;
	const FString Home = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/owner-20261023-2255-two-storey/understanding.json");
	TestTrue(TEXT("the owner's home is brought back"), P->LoadUnderstanding(Home, Reply));
	SettleProjection(P);
	auto Floors = [&]() { int32 N = 0; if (const auto* U = P->GetUnderstanding()) for (const auto& Part : U->validated.graph.parts) if (Part.role == nexa::knowledge::PartRole::Level) ++N; return N; };
	TestTrue(TEXT("make roof flat"), P->Say(TEXT("make roof flat"), Reply));
	SettleProjection(P);
	TestTrue(TEXT("add 3 chimini"), P->Say(TEXT("add 3 chimini"), Reply) && Reply.Contains(TEXT("3 chiminis")));
	SettleProjection(P);
	const uint64 HChim = P->ContentHash();
	TestTrue(TEXT("the owner's question is answered from what was built: all the same size"),
		P->Say(TEXT("why you have added three different size of chimini ? why not same size? when i am seeing the demision size then that is same but in original in ui you can see size is differ."), Reply)
		&& Reply.Contains(TEXT("all the same size")) && !Reply.Contains(TEXT("nothing to explain")));
	AddInfo(Reply);
	TestEqual(TEXT("and nothing changed"), P->ContentHash(), HChim);
	TestTrue(TEXT("a bare why still asks about the last refusal"), P->Say(TEXT("why?"), Reply) && Reply.Contains(TEXT("nothing to explain")));
	// the clock after taking back a removal (F9)
	TestTrue(TEXT("remove the roof"), P->Say(TEXT("remove the roof"), Reply));
	SettleProjection(P);
	TestTrue(TEXT("undo brings it back"), P->Say(TEXT("undo"), Reply) && Reply.Contains(TEXT("Taken back")));
	SettleProjection(P);
	TestEqual(TEXT("the home is as it was with its roof"), P->ContentHash(), HChim);
	TestTrue(TEXT("and the clock rests at the end of the build, so nothing is drawn before its finish"), P->GetDuration() > 0.0 && FMath::IsNearlyEqual(P->GetTime(), P->GetDuration(), 1e-3));
	AddInfo(FString::Printf(TEXT("clock %.2f s of %.2f s"), P->GetTime(), P->GetDuration()));
	// the only door (F5, F6)
	TestTrue(TEXT("remove fornt door says the home has no way in now, and why"), P->Say(TEXT("remove fornt door"), Reply) && Reply.Contains(TEXT("people go in and out of it")));
	AddInfo(Reply);
	SettleProjection(P);
	TestTrue(TEXT("the owner's complaint is answered about the door taken away"),
		P->Say(TEXT("you done wrong because if you remove the front door then how user can enter into the room house?"), Reply) && Reply.Contains(TEXT("taken away")) && Reply.Contains(TEXT("door")) && !Reply.Contains(TEXT("I can say how many")));
	AddInfo(Reply);
	TestTrue(TEXT("take back returns the door"), P->Say(TEXT("take back"), Reply));
	SettleProjection(P);
	TestEqual(TEXT("the home has its door again"), P->ContentHash(), HChim);
	// a floor (F4)
	TestEqual(TEXT("two floors stand"), Floors(), 2);
	TestTrue(TEXT("remove first floor takes it away and says what went with it"), P->Say(TEXT("remove first floor"), Reply) && Reply.Contains(TEXT("Took away the First Floor")) && Reply.Contains(TEXT("staircase")));
	AddInfo(Reply);
	SettleProjection(P);
	TestEqual(TEXT("one floor stands"), Floors(), 1);
	TestNotEqual(TEXT("and the world changed"), P->ContentHash(), HChim);
	TestTrue(TEXT("take back returns the floor"), P->Say(TEXT("take back"), Reply));
	SettleProjection(P);
	TestEqual(TEXT("the home has its two floors again"), P->ContentHash(), HChim);
	return true;
}

// Inside the home (2026-10-27): the owner's home of 2026-10-23, brought back, has rooms, what is in them, and the water,
// drains and wiring; "Inside" (the button, or the sentence) makes glass of the envelope that stands between the viewer
// and the rooms (the near walls, the roof from above, every slab) and leaves the far walls and everything inside solid
// (the second pass, 2026-10-28); the floors are finished by what each room is for and the lights are on; the flow
// pulses along the services and the fans turn, all without the world changing; "real view" puts it back.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaInsideTheHome, "NexaStudio.Experience.P10_36_InsideIsGlassOnlyBetweenTheViewerAndTheRoomsAndTheServicesFlow", NexaXFlags)
bool FNexaInsideTheHome::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	FLookForTest UsualLook(P, TEXT("usual"));   // "glass" here is a wall Inside made see-through; the reference's real panes are glass by design
	P->AllowLocalModel(false);
	FString Reply;
	const FString Frozen = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/owner-20261023-two-floor-house/understanding.json");
	TestTrue(TEXT("the owner's answer is brought back"), P->LoadUnderstanding(Frozen, Reply));
	SettleProjection(P);
	if (!TestTrue(TEXT("the home is built"), P->EntityCount() > 50 && P->RefusalText().IsEmpty())) return false;
	const nexa::world::World& W = P->GetKernel()->view();
	auto Named = [&](const TCHAR* Part) { int32 N = 0; for (const auto& [Id, E] : W.entities()) if (FString(UTF8_TO_TCHAR(E.name.c_str())).Contains(Part)) ++N; return N; };
	// what is inside: the rooms the model named (this answer names a kitchen, a bathroom and a living room, so none is
	// assumed on top of them), fittings by what each is for, three systems
	TestTrue(TEXT("the rooms the answer named are laid out"), Named(TEXT("Kitchen")) >= 1 && Named(TEXT("Bathroom")) >= 1 && Named(TEXT("Living")) >= 1);
	TestEqual(TEXT("and none is assumed on top of them"), Named(TEXT("room (assumed)")), 0);
	TestTrue(TEXT("a sink, a basin, a WC, a fan, a sofa and a person stand in them"), Named(TEXT("kitchen sink")) >= 1 && Named(TEXT("wash basin")) >= 1 && Named(TEXT("WC (assumed)")) >= 1
		&& Named(TEXT("ceiling fan")) >= 1 && Named(TEXT("sofa (assumed)")) >= 1 && Named(TEXT("a person (assumed)")) >= 1);
	TestTrue(TEXT("water, drains and wiring run through it"), Named(TEXT("Water supply")) >= 2 && Named(TEXT("Drainage")) >= 2 && Named(TEXT("Electricity")) >= 2 && Named(TEXT("inspection chamber")) >= 1);
	AddInfo(FString::Printf(TEXT("%d entities; %d service pieces on screen"), P->EntityCount(), P->ServicePieces()));
	TestTrue(TEXT("the service pieces are on screen"), P->ServicePieces() >= 20);
	// the stages: the services come after the storeys and before the finish; the mains with the foundation
	int32 ServicesStage = -1, FinishStage = -1, Stages = 0;
	for (const auto& S : nexa::behaviour::namedStates(W)) { if (S.target != nexa::foundation::kNoId) continue; const FString N = UTF8_TO_TCHAR(S.name.c_str()); if (N.Contains(TEXT("Water supply"))) ServicesStage = Stages; if (N.Contains(TEXT("finish"))) FinishStage = Stages; ++Stages; }
	TestTrue(FString::Printf(TEXT("a services stage stands before the finish (%d of %d, finish %d)"), ServicesStage, Stages, FinishStage), ServicesStage > 1 && ServicesStage < FinishStage);
	// the view: nothing is glass or lifted until asked; then only the envelope that stands between the viewer and the
	// inside is touched (the second pass, 2026-10-28): from above the south-west corner the south and west walls are
	// glass, the roof and every slab lifted away, the north and east walls solid, nothing inside touched; from the
	// north-east the walls change sides
	const uint64 Before = P->ContentHash();
	TestEqual(TEXT("nothing is glass in the real view"), P->GlassPieces(), 0);
	if (!TestTrue(TEXT("the plugin's see-through material is in this build"), ANexaEntityActor::GlassMaterialAvailable())) return false;
	FBox All(ForceInit); for (uint64 E : P->ProjectedEntities()) if (const ANexaEntityActor* A = P->ActorFor(E)) All += A->GetActorLocation();
	const FVector Centre = All.GetCenter(), Extent = All.GetExtent();
	const FVector SouthWest = Centre + FVector(-Extent.X - 400.f, -Extent.Y - 400.f, Extent.Z + 400.f);
	const FVector NorthEast = Centre + FVector(Extent.X + 400.f, Extent.Y + 400.f, Extent.Z + 400.f);
	// what the rule says each piece should be from a point, held against what the actor drew; pieces within the band
	// either side of edge-on are not judged (the actor keeps its last state there, by design)
	auto Audit = [&](const FVector& From, int32& OutGlass, int32& OutGlassWalls, int32& OutSolidWalls, TSet<uint64>& OutGlassSet, FString& OutOdd)
	{
		OutGlass = 0; OutGlassWalls = 0; OutSolidWalls = 0; OutGlassSet.Empty(); bool Right = true;
		for (uint64 E : P->ProjectedEntities())
		{
			const ANexaEntityActor* A = P->ActorFor(E); if (!A) continue;
			const FString L = A->LayerName();
			if (A->UsingGlass()) { ++OutGlass; OutGlassSet.Add(E); }
			if (L == TEXT("wall")) { if (A->UsingGlass()) ++OutGlassWalls; else ++OutSolidWalls; }
			const int32 Drawn = A->LiftedByView() ? 2 : A->UsingGlass() ? 1 : 0;   // 2 lifted away, 1 glass, 0 solid
			int32 Expect = 0;   // the same, or -1 for a piece within the band either side of edge-on
			if (L == TEXT("slab")) Expect = 2;
			else if (L == TEXT("shell")) Expect = 1;
			else if (L == TEXT("wall") || L == TEXT("roof"))
			{
				const FVector To = From - A->GetActorLocation();
				const double Along = FVector::DotProduct(A->OutwardDir(), To) / FMath::Max(To.Size(), 1.0);
				const int32 Facing = L == TEXT("roof") && A->OutwardDir().Z > 0.5 ? 2 : 1;   // the roof from above is lifted, a wall or a gable is glass
				Expect = Along > 0.06 ? Facing : Along < -0.06 ? 0 : -1;
			}
			if (Expect >= 0 && Drawn != Expect && Right)
			{
				Right = false;
				OutOdd = FString::Printf(TEXT("%s [%s] drawn=%d expected=%d"), *A->EntityName, *L, Drawn, Expect);
			}
		}
		return Right;
	};
	P->SetViewPoint(SouthWest);
	P->SetSeeInside(true);
	P->Tick(0.016f);
	int32 Glass = 0, GlassWalls = 0, SolidWalls = 0; TSet<uint64> GlassSW; FString Odd;
	const bool FromSouthWest = Audit(SouthWest, Glass, GlassWalls, SolidWalls, GlassSW, Odd);
	AddInfo(FString::Printf(TEXT("inside from the south-west: %d glass pieces, %d lifted away, of %d actors; walls %d glass, %d solid"), Glass, P->LiftedPieces(), P->ActorCount(), GlassWalls, SolidWalls));
	TestTrue(FString::Printf(TEXT("only the envelope between the viewer and the inside is glass or lifted away (%s)"), *Odd), FromSouthWest && Glass >= 10 && P->LiftedPieces() >= 2 && GlassWalls >= 1 && SolidWalls >= 1);
	P->SetViewPoint(NorthEast);
	P->Tick(0.016f);
	int32 Glass2 = 0, GlassWalls2 = 0, SolidWalls2 = 0; TSet<uint64> GlassNE; FString Odd2;
	const bool FromNorthEast = Audit(NorthEast, Glass2, GlassWalls2, SolidWalls2, GlassNE, Odd2);
	TestTrue(FString::Printf(TEXT("from the north-east the other walls are glass (%s)"), *Odd2), FromNorthEast && GlassWalls2 >= 1 && SolidWalls2 >= 1);
	bool Flipped = false; for (uint64 E : GlassSW) if (!GlassNE.Contains(E)) { if (const ANexaEntityActor* A = P->ActorFor(E)) if (A->LayerName() == TEXT("wall")) Flipped = true; }
	TestTrue(TEXT("a wall that was glass from the south-west is solid from the north-east"), Flipped);
	P->SetViewPoint(SouthWest);   // back to the first side, so the rest reads as the first audit did
	P->Tick(0.016f);
	// the finishes by what each room is for, and the lamps on
	bool KitchenTiled = false, LivingOak = false; int32 Lamps = 0, Lit = 0;
	for (uint64 E : P->ProjectedEntities())
	{
		const ANexaEntityActor* A = P->ActorFor(E); if (!A) continue;
		if (A->LayerName() == TEXT("room")) { if (A->EntityName.Contains(TEXT("Kitchen")) && A->MadeOf() == TEXT("ceramic")) KitchenTiled = true; if (A->EntityName.Contains(TEXT("Living")) && A->MadeOf() == TEXT("oak")) LivingOak = true; }
		if (A->IsLamp()) { ++Lamps; if (A->IsLit()) ++Lit; }
	}
	TestTrue(TEXT("the kitchen floor is tiled and the living room floor is oak"), KitchenTiled && LivingOak);
	TestTrue(FString::Printf(TEXT("every light is on while looking inside (%d of %d)"), Lit, Lamps), Lamps >= 2 && Lit == Lamps);
	// the fans turn and the flow moves, on the view's clock, and the world does not change
	uint64 BladeId = 0; for (const auto& [Id, E] : W.entities()) if (E.name.find("blade 1") != std::string::npos) { BladeId = (uint64)Id; break; }
	const ANexaEntityActor* Blade = BladeId ? P->ActorFor(BladeId) : nullptr;
	if (TestNotNull(TEXT("a fan blade is on screen"), Blade))
	{
		const FVector At = Blade->GetActorLocation();
		for (int32 i = 0; i < 20; ++i) P->Tick(0.05f);
		TestTrue(TEXT("the blade has moved about its hub"), !Blade->GetActorLocation().Equals(At, 0.5f));
	}
	TestEqual(TEXT("the view changed nothing in the world"), P->ContentHash(), Before);
	// by sentence, both ways; neither is a revision
	TestTrue(TEXT("\"real view\" puts the shell back"), P->Say(TEXT("real view"), Reply) && Reply.Contains(TEXT("solid again")));
	P->Tick(0.016f);
	TestEqual(TEXT("nothing is glass again"), P->GlassPieces(), 0);
	TestEqual(TEXT("nothing is lifted away again"), P->LiftedPieces(), 0);
	int32 LitAfter = 0; for (uint64 E : P->ProjectedEntities()) if (const ANexaEntityActor* A = P->ActorFor(E)) if (A->IsLit()) ++LitAfter;
	TestEqual(TEXT("and the lights are off"), LitAfter, 0);
	TestTrue(TEXT("\"show inside\" makes it glass again and says so"), P->Say(TEXT("show inside"), Reply) && Reply.Contains(TEXT("Looking inside")));
	AddInfo(Reply);
	P->Tick(0.016f);
	TestEqual(TEXT("the same pieces are glass"), P->GlassPieces(), Glass);
	TestEqual(TEXT("the world is still as it was"), P->ContentHash(), Before);
	// a change while looking inside keeps the view: the new pieces arrive as glass where they stand between the viewer and the rooms
	TestTrue(TEXT("make roof flat while inside"), P->Say(TEXT("make roof flat"), Reply));
	SettleProjection(P);
	TestTrue(TEXT("still looking inside after the change"), P->SeeInside() && P->GlassPieces() > 0);
	bool DeckLifted = false; for (const auto& [Id, E] : W.entities()) if (E.name == "roof deck") if (const ANexaEntityActor* A = P->ActorFor((uint64)Id)) DeckLifted = A->LiftedByView();
	TestTrue(TEXT("the new deck arrived lifted away, seen from above"), DeckLifted);
	return true;
}

// The outcome contract (2026-10-28, plan docs/roadmap/NEXA-OUTCOME-CONTRACT-CHECKPOINT-PLAN-2026-10-28.md): the whole
// journey a stranger makes with only the screen's own words, no model. Say it (the frozen sentence, its answers kept on
// this machine); see it (the first reply is Requested / Assumed / Verified / Now, and the home stands); correct it
// ("make the first floor 50 cm taller": the reply measures the First Floor on its built pieces and finds the untouched
// pieces identical); understand it ("explain" gives the whole account, nothing changes); trust it ("take that back":
// the home is exactly as it was, checked); keep it (the ledger on disk holds every turn, with the six measures beside it).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaStrangersJourney, "NexaStudio.Experience.P10_37_AStrangerSaysSeesCorrectsUnderstandsAndTrustsWithOnlyTheScreensWords", NexaXFlags)
bool FNexaStrangersJourney::RunTest(const FString&)
{
	const FString FixtureDir = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/answers/home-7b-20261019");
	FString FixtureText;
	if (!TestTrue(TEXT("the recorded answers exist"), FFileHelper::LoadFileToString(FixtureText, *(FixtureDir / TEXT("fixture.json"))))) return false;
	const nexa::foundation::Json Fixture = nexa::foundation::Json::parse(std::string(TCHAR_TO_UTF8(*FixtureText)));
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	P->AllowLocalModel(false);
	P->GetComposition().UseAnswerCacheForTests(std::filesystem::path(TCHAR_TO_UTF8(*FixtureDir)), Fixture.value("model_identity", std::string()), Fixture.value("knowledge_source", std::string()), false, 0.0);
	P->NewWorld(TEXT("a stranger"));
	FString Reply;
	// 1. say it
	TestTrue(TEXT("1. the sentence is taken"), P->Say(TEXT("Create a small two-storey family home with a ground floor and a first floor."), Reply));
	TestTrue(TEXT("   and the reply is the four blocks, saying nothing is built yet"), Reply.StartsWith(TEXT("Requested:")) && Reply.Contains(TEXT("nothing is built yet")) && Reply.Contains(TEXT("\nNow: ")));
	int32 Guard = 0;
	while (P->IsUnderstanding() && Guard++ < 20000) { P->Tick(0.016f); FPlatformProcess::Sleep(0.001f); }
	SettleProjection(P);
	// 2. see it
	const FString FirstList = P->BuildAcknowledgement();
	AddInfo(FirstList);
	// 2026-11-08 (the owner): the first reply is the price list of everything bought; the account - what was asked, assumed,
	// verified and what stands - is what "explain" opens with, composed as before
	TestTrue(TEXT("2. the first reply is the price list of everything bought"), IsPriceList(FirstList));
	const FString First = P->LastOutcomeAccount();
	AddInfo(First);
	TestTrue(TEXT("2. the home stands and its account says what was asked, what was assumed with its level, what is verified by kind, and what stands"),
		P->EntityCount() >= 120 && P->RefusalText().IsEmpty() && First.StartsWith(TEXT("Requested:\n- ")) && First.Contains(TEXT("2 floors")) && First.Contains(TEXT("\nAssumed:\n- "))
		&& First.Contains(TEXT("assumed, check it: ")) && First.Contains(TEXT("\nVerified:\n- every part you named is in it")) && First.Contains(TEXT("planned pieces stand, counted in the built world"))
		&& First.Contains(TEXT("needs a professional: ")) && First.Contains(TEXT("\nNow: ")) && First.Contains(TEXT(" pieces")) && First.Contains(TEXT("say \"explain\"")));
	TestFalse(TEXT("   and it is not a paragraph: no line but the Now line runs past 400 characters"), [&]() { TArray<FString> L; First.ParseIntoArrayLines(L); for (const FString& X : L) if (!X.StartsWith(TEXT("Now: ")) && X.Len() > 400) return true; return false; }());
	const uint64 H0 = P->ContentHash();
	// 3. correct it
	TestTrue(TEXT("3. the correction is carried out"), P->Say(TEXT("make the first floor 50 cm taller"), Reply));
	AddInfo(Reply);
	SettleProjection(P);
	const nexa::revision::OutcomeContract& C = P->LastOutcome();
	TestTrue(TEXT("   the reply says what was asked and how it was read"), Reply.StartsWith(TEXT("Requested:\n- make the first floor 50 cm taller")) && Reply.Contains(TEXT("The First Floor is now")));
	TestTrue(TEXT("   and what is verified: the First Floor measured on its built pieces, the untouched pieces identical, nothing else"),
		C.result == nexa::revision::OutcomeContract::Result::Changed && C.intent_verified && C.preservation_checked && C.preserved_all && C.overreached_pieces == 0
		&& Reply.Contains(TEXT("(measured)")) && Reply.Contains(TEXT("untouched pieces identical")) && Reply.Contains(TEXT("Nothing else")) && Reply.Contains(TEXT("needs a professional: ")));
	TestNotEqual(TEXT("   and the home changed"), P->ContentHash(), H0);
	// 4. understand it
	TestTrue(TEXT("4. \"explain\" gives the whole account of that reply and changes nothing"), P->Say(TEXT("explain"), Reply) && Reply.StartsWith(TEXT("The whole of it, for \"make the first floor 50 cm taller\"")) && Reply.Contains(TEXT("Verified, by kind:")) && Reply.Contains(TEXT("Record: attempted")));
	TestTrue(TEXT("   \"I did not understand\" does the same"), P->Say(TEXT("I did not understand"), Reply) && Reply.Contains(TEXT("Record: attempted")));
	const uint64 H1 = P->ContentHash();
	// 5. trust it
	TestTrue(TEXT("5. \"take that back\" is carried out and the reply says the home is exactly as it was, checked"), P->Say(TEXT("take that back"), Reply) && Reply.Contains(TEXT("exactly as it was")) && P->LastOutcome().preserved_all);
	AddInfo(Reply);
	SettleProjection(P);
	TestEqual(TEXT("   and it is: the same content, piece for piece"), P->ContentHash(), H0);
	TestNotEqual(TEXT("   (the change had changed it)"), H1, H0);
	// 6. keep it: the ledger on disk, one line per turn, the measures beside it
	const FString LedgerFile = P->OutcomeLedgerFile();
	FString LedgerText;
	TestTrue(TEXT("6. the ledger of this session is on disk"), !LedgerFile.IsEmpty() && FFileHelper::LoadFileToString(LedgerText, *LedgerFile));
	TArray<FString> Lines; LedgerText.ParseIntoArrayLines(Lines);
	int32 Built = 0, Changed = 0, TakenBack = 0;
	for (const FString& L : Lines) { if (L.Contains(TEXT("\"result\":\"built\""))) ++Built; if (L.Contains(TEXT("\"result\":\"changed\""))) ++Changed; if (L.Contains(TEXT("\"result\":\"taken back\""))) ++TakenBack; }
	TestTrue(TEXT("   with the build, the change and the take back recorded"), Built >= 1 && Changed >= 1 && TakenBack >= 1);
	const FString MeasuresFile = LedgerFile.Replace(TEXT("outcomes-"), TEXT("measures-")).Replace(TEXT(".jsonl"), TEXT(".json"));
	FString MeasuresText;
	TestTrue(TEXT("   and the six measures beside it, read from the records"), FFileHelper::LoadFileToString(MeasuresText, *MeasuresFile) && MeasuresText.Contains(TEXT("time_to_first_verified_change_s")) && MeasuresText.Contains(TEXT("preservation_rate")));
	AddInfo(MeasuresText.Left(600));
	return true;
}

// Finding A4 of the owner's checkpoint A (2026-10-30): every in-engine test approved each proposal as it was made, so none
// held the approval itself. Here approval is the person's, as in the app (the owner's ruling of 2026-10-30, answer 16): the
// first design is proposed and nothing is built; "approve" builds it; a change is proposed and the world keeps its content;
// "reject" leaves the house as it was; the change proposed again and approved is built as the next version.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaApprovalIsThePersons, "NexaStudio.Experience.P10_38_NothingIsBuiltUntilTheProposalIsApproved", NexaXFlags)
bool FNexaApprovalIsThePersons::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	P->SetApproveEveryProposal(false);
	FString Reply;
	const FString Frozen = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/baseline-v4-20261001/run1-20261001-0054.json");
	P->LoadUnderstanding(Frozen, Reply);
	SettleProjection(P);
	AddInfo(Reply.Left(400));
	TestTrue(TEXT("1. the first design is proposed and nothing is built"), P->HasOpenProposal() && P->DesignVersion() == 0 && P->EntityCount() == 0);
	TestTrue(TEXT("2. \"approve\" builds it"), P->Say(TEXT("approve"), Reply));
	SettleProjection(P);
	const uint64 FirstVersion = P->DesignVersion(), FirstHash = P->ContentHash();
	TestTrue(TEXT("   as the first version, with its pieces, and no proposal open"), FirstVersion > 0 && P->EntityCount() > 8 && !P->HasOpenProposal());
	// a change that does something in the owner's reference look, the default since 2026-11-08 (its roof is already flat)
	P->Say(TEXT("add 2 windows"), Reply);
	SettleProjection(P);
	AddInfo(Reply.Left(400));
	TestTrue(TEXT("3. a change is proposed and the house is not touched"), P->HasOpenProposal() && P->ContentHash() == FirstHash && P->DesignVersion() == FirstVersion);
	P->Say(TEXT("reject"), Reply);
	SettleProjection(P);
	TestTrue(TEXT("4. rejected, the house stands as it was"), !P->HasOpenProposal() && P->ContentHash() == FirstHash && P->DesignVersion() == FirstVersion);
	P->Say(TEXT("add 2 windows"), Reply);
	SettleProjection(P);
	TestTrue(TEXT("5. proposed again and approved"), P->HasOpenProposal() && P->Say(TEXT("approve"), Reply));
	SettleProjection(P);
	AddInfo(Reply.Left(400));
	TestTrue(TEXT("   it is built as the next version"), !P->HasOpenProposal() && P->ContentHash() != FirstHash && P->DesignVersion() > FirstVersion);
	return true;
}

// The owner's own run of 2026-10-31 (mistakes 123 to 128): a draft is a thing on screen - drawn solid, looked inside, played,
// edited, taken back and put back - while nothing is built and nothing on screen changes.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaDraftIsAThingOnScreen, "NexaStudio.Experience.P10_39_ADraftIsLookedInsidePlayedEditedAndTakenBackWhileNothingIsBuilt", NexaXFlags)
bool FNexaDraftIsAThingOnScreen::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	FLookForTest UsualLook(P, TEXT("usual"));   // "solid" counts no see-through piece; the reference's real panes are see-through by design
	P->SetApproveEveryProposal(false);
	FString Reply;
	const FString Frozen = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/baseline-v4-20261001/run1-20261001-0054.json");
	P->LoadUnderstanding(Frozen, Reply);
	SettleProjection(P);
	const uint64 NothingBuilt = P->ContentHash();
	TestTrue(TEXT("1. the first design is a draft: drawn, not built"), P->HasOpenProposal() && P->DesignVersion() == 0 && P->EntityCount() == 0 && P->ProposalGhostCount() > 8);
	const uint64 FirstId = P->GetOpenProposal() ? P->GetOpenProposal()->id : 0;
	TestTrue(TEXT("2. in Real View the draft is solid"), !P->SeeInside() && P->GlassPieces() == 0);
	P->SetSeeInside(true); P->Tick(0.016f);
	TestTrue(TEXT("3. Inside makes the draft's shell glass and lifts the roof"), P->SeeInside() && P->GlassPieces() > 0 && P->LiftedPieces() > 0);
	P->SetSeeInside(false); P->Tick(0.016f);
	TestTrue(TEXT("   and Real View makes it solid again"), P->GlassPieces() == 0 && P->LiftedPieces() == 0);
	const double Duration = P->GetDuration();
	TestTrue(TEXT("4. the draft has a build to play"), Duration > 0.0);
	P->SetTime(Duration * 0.5);
	TestTrue(TEXT("   the slider moves its clock"), FMath::IsNearlyEqual(P->GetTime(), Duration * 0.5, 0.01));
	P->Play(); P->Tick(0.5f);
	TestTrue(TEXT("   and play advances it"), P->IsPlaying() && P->GetTime() > Duration * 0.5);
	P->Pause();
	TestTrue(TEXT("5. \"make the roof flat\" edits the draft into another"), P->Say(TEXT("make the roof flat"), Reply));
	SettleProjection(P);
	AddInfo(Reply.Left(300));
	const uint64 SecondId = P->GetOpenProposal() ? P->GetOpenProposal()->id : 0;
	TestTrue(TEXT("   a new draft stands open; still nothing built"), P->HasOpenProposal() && SecondId != FirstId && P->EntityCount() == 0 && P->ContentHash() == NothingBuilt);
	TestTrue(TEXT("6. \"take back\" undoes the edit"), P->Say(TEXT("take back"), Reply));
	SettleProjection(P);
	AddInfo(Reply.Left(300));
	TestTrue(TEXT("   the first draft stands again"), P->HasOpenProposal() && P->GetOpenProposal()->id == FirstId && Reply.Contains(TEXT("Taken back")));
	TestTrue(TEXT("7. \"put back\" restores the edit"), P->Say(TEXT("put back"), Reply));
	SettleProjection(P);
	TestTrue(TEXT("   the edited draft stands again"), P->HasOpenProposal() && P->GetOpenProposal()->id == SecondId && Reply.Contains(TEXT("Put back")));
	P->Say(TEXT("take back"), Reply); SettleProjection(P);
	TestTrue(TEXT("8. \"take back\" with no edit left withdraws the draft"), P->Say(TEXT("take back"), Reply));
	SettleProjection(P);
	AddInfo(Reply.Left(300));
	TestTrue(TEXT("   nothing stands, nothing was built, nothing on screen changed"), !P->HasOpenProposal() && P->ProposalGhostCount() == 0 && P->EntityCount() == 0 && P->DesignVersion() == 0 && P->ContentHash() == NothingBuilt);
	return true;
}

// The owner's run of 2026-10-31 17:49 (RCA of 2026-11-04): "add 2 windows" on the approved house rebuilt the wall around them,
// and the old wall in red and the new one in green were drawn in one place - the house looked blurred - with the view
// switched to Inside for a change of the outside alone. A new piece in the place of a standing one is drawn once; nothing
// is red that has something new in its place; a change of the walls and their windows keeps the view the person had.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaChangeIsDrawnOnce, "NexaStudio.Experience.P10_40_AChangeIsDrawnOnceInItsPlaceAndKeepsTheView", NexaXFlags)
bool FNexaChangeIsDrawnOnce::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	P->SetApproveEveryProposal(false);
	FString Reply;
	const FString Frozen = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/baseline-v4-20261001/run1-20261001-0054.json");
	P->LoadUnderstanding(Frozen, Reply);
	SettleProjection(P);
	TestTrue(TEXT("approved and built"), P->Say(TEXT("approve"), Reply));
	SettleProjection(P);
	const uint64 Built = P->ContentHash();
	TestTrue(TEXT("1. the house stands, seen from outside"), P->DesignVersion() > 0 && !P->SeeInside());
	TestTrue(TEXT("2. \"add 2 windows\" is proposed"), P->Say(TEXT("add 2 windows"), Reply) && P->HasOpenProposal());
	SettleProjection(P);
	AddInfo(Reply.Left(300));
	int32 Red = 0, InItsPlace = 0;
	for (uint64 E : P->ProjectedEntities()) if (const ANexaEntityActor* A = P->ActorFor(E)) { if (A->ProposalMark() == ENexaProposalMark::Removed) ++Red; if (A->ProposalMark() == ENexaProposalMark::Replaced) ++InItsPlace; }
	TestTrue(FString::Printf(TEXT("3. what the new pieces take the place of is not drawn twice (%d in their place, %d red)"), InItsPlace, Red), Red == 0);
	TestTrue(FString::Printf(TEXT("   and the new windows are green: nothing of the house stood where they will (%d green)"), P->ProposalGreenCount()), P->ProposalGreenCount() > 0);
	TestTrue(TEXT("4. a change of the walls and their windows keeps the real view"), !P->SeeInside());
	TestEqual(TEXT("5. nothing is built"), P->ContentHash(), Built);
	TestTrue(TEXT("6. \"take back\" withdraws it"), P->Say(TEXT("take back"), Reply) && !P->HasOpenProposal());
	SettleProjection(P);
	int32 Marked = 0; for (uint64 E : P->ProjectedEntities()) if (const ANexaEntityActor* A = P->ActorFor(E)) if (A->ProposalMark() != ENexaProposalMark::None) ++Marked;
	TestTrue(TEXT("   every standing piece is drawn as it was"), Marked == 0 && P->ContentHash() == Built && !P->SeeInside());
	// the live run of the owner's words (2026-11-04 02:35): a floor added on top is seen from outside - the view is kept, the
	// new floor green on top; a room added inside the house is seen from inside - the view looks in while it is proposed
	TestTrue(TEXT("7. \"add 1floor more\" is proposed"), P->Say(TEXT("add 1floor more"), Reply) && P->HasOpenProposal());
	SettleProjection(P);
	AddInfo(Reply.Left(300));
	TestTrue(FString::Printf(TEXT("   a floor on top keeps the real view, and is green (%d green)"), P->ProposalGreenCount()), !P->SeeInside() && P->ProposalGreenCount() > 0);
	TestTrue(TEXT("   \"reject\" keeps the house"), P->Say(TEXT("reject"), Reply) && !P->HasOpenProposal() && P->ContentHash() == Built);
	SettleProjection(P);
	TestTrue(TEXT("8. \"add a toilet\" is proposed"), P->Say(TEXT("add a toilet"), Reply) && P->HasOpenProposal());
	SettleProjection(P);
	AddInfo(Reply.Left(300));
	TestTrue(TEXT("   a room inside the house is looked at from inside"), P->SeeInside());
	TestTrue(TEXT("   \"reject\" keeps the house and the view comes back"), P->Say(TEXT("reject"), Reply) && !P->HasOpenProposal() && P->ContentHash() == Built);
	SettleProjection(P);
	TestTrue(TEXT("   seen from outside again"), !P->SeeInside());
	// the live run of 03:53: a block put on the roof is seen from outside; a bedroom said on that open draft is seen from inside,
	// where most of what is new stands
	TestTrue(TEXT("9. \"add a balcony\" is proposed"), P->Say(TEXT("add a balcony"), Reply) && P->HasOpenProposal());
	SettleProjection(P);
	TestTrue(TEXT("   a block on the roof keeps the real view"), !P->SeeInside());
	TestTrue(TEXT("10. \"make another bedroom\" changes the open draft"), P->Say(TEXT("make another bedroom"), Reply) && P->HasOpenProposal());
	SettleProjection(P);
	AddInfo(Reply.Left(300));
	TestTrue(TEXT("   the bedroom, inside the house, is looked at from inside"), P->SeeInside());
	TestTrue(TEXT("   \"reject\" keeps the house and the view comes back"), P->Say(TEXT("reject"), Reply) && !P->HasOpenProposal() && P->ContentHash() == Built);
	SettleProjection(P);
	TestTrue(TEXT("   seen from outside again"), !P->SeeInside());
	return true;
}

// The live run of the owner's words (2026-11-04 02:35, the answer kept as a fixture): Inside on the pitched draft drew 52 pieces
// as glass, the near walls among them; after "make roof flat" it drew none, and on the approved two-floor house none - the near
// walls stayed solid and the rooms could only be seen from above. The plan replayed off the engine has ten wall pieces facing
// that viewer either way. Seen from the place the camera stood.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaInsideAfterAFlatRoof, "NexaStudio.Experience.P10_41_InsideSeesThroughTheNearWallsAfterTheRoofIsMadeFlat", NexaXFlags)
bool FNexaInsideAfterAFlatRoof::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	P->SetApproveEveryProposal(false);
	FString Reply;
	const FString Frozen = FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/owner-briefs-20261030/owner-brief-25-lakh-live-answer-20261104-0214.json");
	P->LoadUnderstanding(Frozen, Reply);
	SettleProjection(P);
	TestTrue(TEXT("1. the brief is a draft, not built"), P->HasOpenProposal() && P->EntityCount() == 0);
	P->SetViewPoint(FVector(-1411.f, -2590.f, 1669.f), true);   // where the camera stood in the live run
	auto WallsGlass = [P]()
	{
		int32 N = 0;
		for (uint64 E : P->ProjectedEntities()) if (const ANexaEntityActor* A = P->ActorFor(E)) if (A->LayerName() == TEXT("wall") && A->UsingGlass()) ++N;
		return N;
	};
	P->SetSeeInside(true); P->Tick(0.016f);
	const int32 PitchedGlass = P->GlassPieces();
	TestTrue(FString::Printf(TEXT("2. Inside on the pitched draft: the near walls and gables are glass (%d)"), PitchedGlass), PitchedGlass > 0);
	P->SetSeeInside(false); P->Tick(0.016f);
	TestTrue(TEXT("3. \"make roof flat\" changes the draft"), P->Say(TEXT("make roof flat"), Reply) && P->HasOpenProposal());
	SettleProjection(P);
	// the pieces that were drawn as glass are gone with the first draft; the engine's collector runs when it will (in the live
	// runs, minutes in, on a machine short of memory) - here it runs now, as it does in the app: the editor this test runs in
	// keeps a loaded asset alive (RF_Standalone), the app run with -game does not
	auto CollectAsTheAppDoes = []()
	{
		if (UMaterialInterface* GlassAsset = FindObject<UMaterialInterface>(nullptr, TEXT("/NexaProjection/M_NexaGlass.M_NexaGlass"))) GlassAsset->ClearFlags(RF_Standalone);
		CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
	};
	CollectAsTheAppDoes();
	P->SetSeeInside(true); P->Tick(0.016f);
	const int32 FlatGlass = P->GlassPieces();
	TestTrue(FString::Printf(TEXT("4. Inside on the flat-roofed draft: the near walls are glass (%d pieces)"), FlatGlass), FlatGlass > 0);
	P->SetSeeInside(false); P->Tick(0.016f);
	TestTrue(TEXT("5. \"add 1floor more\" changes the draft"), P->Say(TEXT("add 1floor more"), Reply) && P->HasOpenProposal());
	SettleProjection(P);
	P->Say(TEXT("approve"), Reply);
	TestTrue(TEXT("6. \"approve\" is refused over the 25 lakh budget, as in the live run"), P->DesignVersion() == 0 && Reply.Contains(TEXT("approve over budget")));
	TestTrue(TEXT("   \"approve over budget\" builds it"), P->Say(TEXT("approve over budget"), Reply) && P->DesignVersion() > 0);
	SettleProjection(P);
	AddInfo(Reply.Left(200));
	CollectAsTheAppDoes();   // the draft's pieces are gone with the approval
	P->SetSeeInside(true); P->Tick(0.016f);
	TestTrue(FString::Printf(TEXT("7. Inside on the built two-floor house: the near walls are glass (%d wall pieces)"), WallsGlass()), WallsGlass() > 0);
	P->SetSeeInside(false);
	return true;
}

// The owner's request of 2026-11-04 (the look of the owner's NEXA-3 viewer): every room is named with its size in feet; a floor
// can be seen alone, its walls cut low and the floors above lifted away; the lamps are lit at night and the house casts the
// sun's shadow. All of it is the view: the world's content never moves.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaLookOfABuilding, "NexaStudio.Experience.P10_42_RoomsAreNamedAFloorIsSeenAloneAndTheLightIsAView", NexaXFlags)
bool FNexaLookOfABuilding::RunTest(const FString&)
{
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	P->SetApproveEveryProposal(false);
	FString Reply;
	// a sentence's pieces are queued on the frame after it (ApplyDeltas runs in Tick): that frame first, then until nothing is
	// left to draw (the first run of this test checked two frames after "approve", before the house's pieces had landed)
	auto Settle = [P]() { P->Tick(0.016f); SettleProjection(P); P->Tick(0.016f); };
	P->LoadUnderstanding(FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/owner-briefs-20261030/owner-brief-25-lakh-live-answer-20261104-0214.json"), Reply);
	Settle();
	TestTrue(TEXT("1. the draft is a building: it has storeys"), P->HasOpenProposal() && P->IsABuilding() && P->StoreyNames().Num() >= 1);
	TArray<UNexaProjectionSubsystem::FRoomTag> Tags = P->RoomTags();
	FString Names; int32 Anchors = 0;
	for (const UNexaProjectionSubsystem::FRoomTag& T : Tags) { Names += T.Name + FString::Printf(TEXT(" %d'x%d' (storey %d, tier %d); "), T.WidthFeet, T.DepthFeet, T.Storey, T.Tier); if (T.Tier == 1) ++Anchors; }
	AddInfo(Names.Left(600));
	TestTrue(FString::Printf(TEXT("2. every room of the draft is named with its size in feet (%d rooms)"), Tags.Num()), Tags.Num() > 0 && Tags.FindByPredicate([](const UNexaProjectionSubsystem::FRoomTag& T) { return T.Name.IsEmpty() || T.WidthFeet <= 0 || T.DepthFeet <= 0 || T.Storey < 0; }) == nullptr);
	TestTrue(FString::Printf(TEXT("   where people live or cook, and the biggest room they sleep in, always speak (%d)"), Anchors), Anchors > 0);
	TestTrue(TEXT("3. \"add 1floor more\" changes the draft"), P->Say(TEXT("add 1floor more"), Reply) && P->HasOpenProposal());
	Settle();
	TestTrue(FString::Printf(TEXT("   the draft has two storeys (%s)"), *FString::Join(P->StoreyNames(), TEXT(", "))), P->StoreyNames().Num() >= 2);
	TestTrue(TEXT("4. \"approve over budget\" builds it"), P->Say(TEXT("approve over budget"), Reply) && P->DesignVersion() > 0);
	Settle();
	const uint64 Built = P->ContentHash();
	TestTrue(FString::Printf(TEXT("   the built house has storeys (%s) and named rooms (%d)"), *FString::Join(P->StoreyNames(), TEXT(", ")), P->RoomTags().Num()), P->StoreyNames().Num() >= 2 && P->RoomTags().Num() > 0);
	// a floor at a time
	auto Count = [P](TFunction<bool(const ANexaEntityActor&)> Is) { int32 N = 0; for (uint64 E : P->ProjectedEntities()) if (const ANexaEntityActor* A = P->ActorFor(E)) if (Is(*A)) ++N; return N; };
	P->SetShownStorey(0);
	TestTrue(TEXT("5. the ground floor alone: looking inside"), P->ShownStorey() == 0 && P->SeeInside());
	const int32 UpperShown = Count([P](const ANexaEntityActor& A) { return A.IsEnvelope() && P->StoreyIndexOf(&A) >= 1 && !A.IsHidden(); });
	const int32 UpperAway = Count([P](const ANexaEntityActor& A) { return A.IsEnvelope() && P->StoreyIndexOf(&A) >= 1 && A.CutAwayByFloor(); });
	TestTrue(FString::Printf(TEXT("   the floors above are lifted away (%d pieces away, %d still drawn)"), UpperAway, UpperShown), UpperAway > 0 && UpperShown == 0);
	const int32 CutLow = Count([P](const ANexaEntityActor& A) { return P->StoreyIndexOf(&A) == 0 && (A.LayerName() == TEXT("wall") || A.LayerName() == TEXT("partition")) && !A.IsHidden() && A.GetComponentsBoundingBox(true).Max.Z < A.BaseBoundsCm().Max.Z - 50.0; });
	TestTrue(FString::Printf(TEXT("   its walls are cut low (%d pieces)"), CutLow), CutLow > 0);
	const int32 GroundRooms = P->RoomTags().FilterByPredicate([](const UNexaProjectionSubsystem::FRoomTag& T) { return T.Storey == 0; }).Num();
	const int32 UpperRooms = P->RoomTags().FilterByPredicate([](const UNexaProjectionSubsystem::FRoomTag& T) { return T.Storey >= 1; }).Num();
	TestTrue(FString::Printf(TEXT("   its rooms are named, the rooms above are not (%d and %d)"), GroundRooms, UpperRooms), GroundRooms > 0 && UpperRooms == 0);
	TestEqual(TEXT("   nothing is built"), P->ContentHash(), Built);
	P->SetShownStorey(1);
	const int32 GroundAway = Count([P](const ANexaEntityActor& A) { return A.IsEnvelope() && P->StoreyIndexOf(&A) == 0 && A.CutAwayByFloor(); });
	TestTrue(FString::Printf(TEXT("6. the first floor alone: the floor below stands (%d of its pieces away)"), GroundAway), P->ShownStorey() == 1 && GroundAway == 0);
	P->SetSeeInside(false);
	TestTrue(TEXT("7. Real View ends it: the whole house, nothing lifted away"), P->ShownStorey() == -1 && Count([](const ANexaEntityActor& A) { return A.CutAwayByFloor() || A.InFloorView(); }) == 0);
	TestEqual(TEXT("   nothing is built"), P->ContentHash(), Built);
	// the light: the lamps at night, the house's shadow in the sun
	const int32 Lamps = Count([](const ANexaEntityActor& A) { return A.IsLamp(); });
	P->SetNight(true);
	const int32 Lit = Count([](const ANexaEntityActor& A) { return A.IsLamp() && A.IsLit(); });
	TestTrue(FString::Printf(TEXT("8. at night every lamp is lit in the real view (%d of %d)"), Lit, Lamps), Lit == Lamps);
	P->SetNight(false);
	TestTrue(TEXT("   and dark again by day"), Count([](const ANexaEntityActor& A) { return A.IsLamp() && A.IsLit(); }) == 0);
	P->SetSunShadows(true);
	const int32 Casting = Count([](const ANexaEntityActor& A) { return A.CastsSunShadow(); });
	const int32 SmallCasting = Count([](const ANexaEntityActor& A) { return A.CastsSunShadow() && (A.IsService() || A.LayerName() == TEXT("fitting")); });
	TestTrue(FString::Printf(TEXT("9. the house's envelope casts the sun's shadow (%d pieces), its pipes and fittings never do (%d)"), Casting, SmallCasting), Casting > 0 && SmallCasting == 0);
	P->SetSunShadows(false);
	TestEqual(TEXT("   nothing is built"), P->ContentHash(), Built);
	// the times of day the look file gives, as the panel's chips set them
	P->SetTimesOfDay({TEXT("morning"), TEXT("night")}, {TEXT("Morning"), TEXT("Night")}, TEXT("night"));
	TestTrue(TEXT("10. the first time of day is the file's default"), P->TimeOfDay() == TEXT("night"));
	P->SetDayPassing(true); P->SetTimeOfDay(TEXT("morning"), true);
	TestTrue(TEXT("    the day passing moves on and keeps passing"), P->TimeOfDay() == TEXT("morning") && P->DayPassing());
	P->SetTimeOfDay(TEXT("night"));
	TestTrue(TEXT("    a time chosen stops the day passing"), P->TimeOfDay() == TEXT("night") && !P->DayPassing());
	P->SetTimeOfDay(TEXT("noon"));
	TestTrue(TEXT("    a time the file does not have changes nothing"), P->TimeOfDay() == TEXT("night"));
	// the brief's plot and its road, read for the ground around the house
	P->LoadUnderstanding(FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/owner-briefs-20261030/owner-brief-25-lakh-live-answer-20261104-0157.json"), Reply);
	Settle();
	FVector2D Plot; FString Side;
	TestTrue(FString::Printf(TEXT("11. the brief's plot is read: %.0f by %.0f cm"), P->BriefPlotCm(Plot) ? Plot.X : 0.0, P->BriefPlotCm(Plot) ? Plot.Y : 0.0), P->BriefPlotCm(Plot) && FMath::IsNearlyEqual(Plot.X, 1828.8, 1.0) && FMath::IsNearlyEqual(Plot.Y, 914.4, 1.0));
	TestTrue(TEXT("    and the road beside it, its side not said"), P->BriefRoadSide(Side) && Side.IsEmpty());
	return true;
}

// The owner's visual-quality review of 2026-11-05, item G, word for word: "Avoid showing the underside of the building as the
// default view"; and the owner on 2026-11-07: "earlier I was able to rotate ... I never said you to make changes here" (item
// 12; mistake 195 - until then this test held the person's own tilt above the ground). The view NEXA chooses when it frames a
// thing is never from underneath; the person turns and tilts freely, over the top and underneath, a full turn and more. A
// floor seen alone showed pipes and the stair standing up through its cut: a floor at a time cuts them at its plane.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaGroundAndTheCut, "NexaStudio.Experience.P10_43_TheDefaultViewIsNeverTheUndersideThePersonTurnsFreelyAndAFloorCutsItsPipesAndStair", NexaXFlags)
bool FNexaGroundAndTheCut::RunTest(const FString&)
{
	{
		FXWorld TW;
		ANexaCameraPawn* Cam = TW.World->SpawnActor<ANexaCameraPawn>();
		if (!TestNotNull(TEXT("camera pawn"), Cam)) return false;
		Cam->SetSmoothing(false);
		const FBox House(FVector(-500.f, -400.f, 0.f), FVector(500.f, 400.f, 700.f));   // a house 10 by 8 m and 7 m tall, on the ground
		Cam->FitTo(House);
		Cam->PresetHome();
		Cam->SetGround(true, 0.f);
		float Lowest = TNumericLimits<float>::Max();
		const float Yaw0 = Cam->TotalYawDeg;
		for (int32 Sign = -1; Sign <= 1; Sign += 2)
			for (int32 i = 0; i < 72; ++i) { Cam->Orbit(2.f, Sign * 5.f); Lowest = FMath::Min(Lowest, static_cast<float>(Cam->GetActorLocation().Z)); }
		TestTrue(FString::Printf(TEXT("1. the person tilts round both ways, under the ground too (lowest %.0f cm)"), Lowest), Lowest < 0.f);
		TestTrue(TEXT("   and every drag turned it"), FMath::IsNearlyEqual(Cam->TotalYawDeg - Yaw0, 288.f, 0.5f));
		Cam->PresetHome();
		const float Yaw1 = Cam->TotalYawDeg;
		for (int32 i = 0; i < 80; ++i) Cam->Orbit(5.f, 0.f);
		TestTrue(TEXT("   a full turn and more round the house"), FMath::IsNearlyEqual(Cam->TotalYawDeg - Yaw1, 400.f, 0.5f));
		for (int32 i = 0; i < 30; ++i) Cam->Orbit(0.f, 5.f);   // tilted until the eye is under the ground
		TestTrue(FString::Printf(TEXT("2. the person's own view goes underneath (eye %.0f cm)"), Cam->GetActorLocation().Z), Cam->GetActorLocation().Z < 0.f);
		Cam->FitTo(House);
		TestTrue(FString::Printf(TEXT("3. a view NEXA chooses is never the underside: framing the house again stands above the ground (eye %.0f cm)"), Cam->GetActorLocation().Z),
			Cam->GetActorLocation().Z >= Cam->GroundMarginCm - 1.f);
		Cam->Zoom(3.f);
		Cam->Pan(FVector(0.f, 0.f, -3000.f));
		TestTrue(FString::Printf(TEXT("4. a zoom out and a pan down are the person's too: not stopped at the ground (eye %.0f cm)"), Cam->GetActorLocation().Z), Cam->GetActorLocation().Z < 0.f);
		Cam->SetGround(false, 0.f);
		Cam->FitTo(FBox(FVector(-500.f, -400.f, 0.f), FVector(500.f, 400.f, 700.f)));   // the pan above moved the pivot down
		Cam->PresetHome();
		float Under = TNumericLimits<float>::Max();
		for (int32 i = 0; i < 72; ++i) { Cam->Orbit(0.f, -5.f); Under = FMath::Min(Under, static_cast<float>(Cam->GetActorLocation().Z)); }
		for (int32 i = 0; i < 72; ++i) { Cam->Orbit(0.f, 5.f); Under = FMath::Min(Under, static_cast<float>(Cam->GetActorLocation().Z)); }
		TestTrue(FString::Printf(TEXT("5. with no ground the camera goes underneath, as it always has (lowest %.0f cm)"), Under), Under < 0.f);
	}
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	FString Reply;
	// the frozen two-storey home of 2026-10-01: a staircase between its floors, rooms assumed, water, drains and wiring
	TestTrue(TEXT("4. the frozen two-storey home is built"), P->LoadUnderstanding(FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/baseline-v4-20261001/run1-20261001-0054.json"), Reply));
	P->Tick(0.016f); SettleProjection(P); P->Tick(0.016f); SettleProjection(P);
	TestTrue(FString::Printf(TEXT("   %d storeys"), P->StoreyNames().Num()), P->StoreyNames().Num() >= 2);
	P->SetShownStorey(0);
	const FBox Ground = [P]() { FBox B(ForceInit); for (uint64 E : P->ProjectedEntities()) if (const ANexaEntityActor* A = P->ActorFor(E)) if (P->StoreyIndexOf(A) == 0 && A->LayerName() == TEXT("room")) B += A->BaseBoundsCm(); return B; }();
	const float Cut = Ground.IsValid ? static_cast<float>(Ground.Min.Z) + 140.f : 140.f;
	int32 Services = 0, ServicesThrough = 0, Stair = 0, StairThrough = 0;
	FString Through;
	for (uint64 E : P->ProjectedEntities())
		if (const ANexaEntityActor* A = P->ActorFor(E))
		{
			if (A->IsHidden() || (A->LayerName() != TEXT("service") && A->LayerName() != TEXT("structure"))) continue;
			const FBox Drawn = A->GetComponentsBoundingBox(true);
			const bool bThrough = Drawn.IsValid && Drawn.Max.Z > Cut + 2.0;
			if (A->IsService()) { ++Services; if (bThrough) { ++ServicesThrough; Through += A->EntityName + TEXT("; "); } }
			else { ++Stair; if (bThrough) { ++StairThrough; Through += A->EntityName + TEXT("; "); } }
		}
	AddInfo(Through.Left(600));
	TestTrue(FString::Printf(TEXT("5. the ground floor alone: no pipe or cable stands up through its cut (%d of %d drawn)"), ServicesThrough, Services), Services > 0 && ServicesThrough == 0);
	TestTrue(FString::Printf(TEXT("   and nothing of the stair does (%d of %d drawn)"), StairThrough, Stair), Stair > 0 && StairThrough == 0);
	P->SetShownStorey(-1); P->SetSeeInside(false);
	int32 Restored = 0;
	for (uint64 E : P->ProjectedEntities()) if (const ANexaEntityActor* A = P->ActorFor(E)) if (A->LayerName() == TEXT("structure") && !A->IsHidden() && A->GetComponentsBoundingBox(true).Max.Z > Cut + 2.0) ++Restored;
	TestTrue(FString::Printf(TEXT("6. the whole house again: the stair stands whole (%d of its pieces above the cut)"), Restored), Restored > 0);
	return true;
}

// The owner, 2026-11-15: "most priority is plain colour fix first ... nexa need to use for real photo frame generation and
// used in 4d". A piece shows the surface picture made for its part when the texture list's "drawn_from" names its layer and
// the piece's word and the set's material agree (plurals either way; the fewer words apart the better); a piece of a layer
// drawn from no folder, or with no such set, keeps its flat colour. The list and its pictures are made here, so the check
// does not depend on which surface pictures this machine has; the product's own list is read again however the test leaves.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaSurfacePictures, "NexaStudio.Experience.P10_44_APieceShowsTheSurfacePictureOfItsPartAndWord", NexaXFlags)
bool FNexaSurfacePictures::RunTest(const FString&)
{
	struct FProductListAgain { ~FProductListAgain() { NexaRender::LoadTextureCatalogue(FString(TEXT(NEXA4D_ROOT)) / TEXT("backend/assets/knowledge/vocabulary/textures-v1.json")); } } ProductListAgain;
	const FString PictureFolder = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("NexaTests/surface-pictures"));
	IFileManager::Get().MakeDirectory(*PictureFolder, true);
	auto WritePicture = [&PictureFolder](const TCHAR* FileName, const FColor& Colour)
	{
		TArray<FColor> Pixels; Pixels.Init(Colour, 16);
		TArray64<uint8> Png;
		FImageUtils::PNGCompressImageArray(4, 4, TArrayView64<const FColor>(Pixels.GetData(), Pixels.Num()), Png);
		return FFileHelper::SaveArrayToFile(Png, *(PictureFolder / FileName));
	};
	if (!TestTrue(TEXT("the test's five pictures are written"), WritePicture(TEXT("plaster.png"), FColor(200, 200, 200)) && WritePicture(TEXT("brick.png"), FColor(160, 90, 70)) && WritePicture(TEXT("boards.png"), FColor(150, 110, 70))
		&& WritePicture(TEXT("roof.png"), FColor(140, 140, 140)) && WritePicture(TEXT("grass.png"), FColor(90, 140, 60)))) return false;
	const FString ListPath = PictureFolder / TEXT("textures-for-the-test.json");
	const FString ListText = FString(TEXT("{ \"schema\": \"nexa.textures.v1\", \"folder\": \".\", \"drawn_from\": { \"wall\": \"parts/walls\", \"room\": \"parts/floors\", \"roof\": \"parts/roofs\", \"ground\": \"outside/lawn\", \"road\": \"outside/roads\" }, \"sets\": [ "))
		+ TEXT("{ \"material\": \"painted plaster\", \"part\": \"parts/walls\", \"set\": \"test-plaster\", \"folder\": \"\", \"color\": \"plaster.png\", \"size_cm\": 200, \"mean_grey\": 0.58 }, ")
		+ TEXT("{ \"material\": \"red brick\", \"part\": \"parts/walls\", \"set\": \"test-brick\", \"folder\": \"\", \"color\": \"brick.png\", \"size_cm\": 150, \"mean_grey\": 0.15 }, ")
		+ TEXT("{ \"material\": \"wood boards\", \"part\": \"parts/floors\", \"set\": \"test-boards\", \"folder\": \"\", \"color\": \"boards.png\", \"size_cm\": 300, \"mean_grey\": 0.2 }, ")
		+ TEXT("{ \"material\": \"flat\", \"named\": \"flat concrete roof terrace\", \"part\": \"parts/roofs\", \"set\": \"test-roof\", \"folder\": \"\", \"color\": \"roof.png\", \"size_cm\": 600, \"mean_grey\": 0.26 }, ")
		+ TEXT("{ \"material\": \"grass\", \"named\": \"grass lawn\", \"part\": \"outside/lawn\", \"set\": \"test-grass\", \"folder\": \"\", \"color\": \"grass.png\", \"size_cm\": 400, \"mean_grey\": 0.22 } ] }");
	if (!TestTrue(TEXT("the test's list is written"), FFileHelper::SaveStringToFile(ListText, *ListPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))) return false;
	const FString Why = NexaRender::LoadTextureCatalogue(ListPath);
	TestTrue(FString::Printf(TEXT("1. the list is read: %d sets (%s)"), NexaRender::TextureSetCount(), *Why), Why.IsEmpty() && NexaRender::TextureSetCount() == 5);
	auto SetOf = [](const TCHAR* LayerWord, const TCHAR* MadeOfWord) { const NexaRender::FTextureSet* Found = NexaRender::TextureSetFor(LayerWord, MadeOfWord); return Found ? Found->SetId : FString(TEXT("none")); };
	TestTrue(TEXT("2. a wall of painted plaster shows the plaster picture"), SetOf(TEXT("wall"), TEXT("painted plaster")) == TEXT("test-plaster"));
	TestTrue(TEXT("   a wall of brick shows the red brick picture: the set's material holds the word"), SetOf(TEXT("wall"), TEXT("brick")) == TEXT("test-brick"));
	TestTrue(TEXT("   and of bricks, said in the plural"), SetOf(TEXT("wall"), TEXT("bricks")) == TEXT("test-brick"));
	TestTrue(TEXT("   a room's floor of wood shows the wood boards picture"), SetOf(TEXT("room"), TEXT("wood")) == TEXT("test-boards"));
	TestTrue(TEXT("   a wall of wood has no picture here: the boards are a floor's"), SetOf(TEXT("wall"), TEXT("wood")) == TEXT("none"));
	TestTrue(TEXT("   a fitting of wood has none: its layer is drawn from no folder"), SetOf(TEXT("fitting"), TEXT("wood")) == TEXT("none"));
	TestTrue(TEXT("   glass in a wall has none"), SetOf(TEXT("wall"), TEXT("glass")) == TEXT("none"));
	TestTrue(TEXT("   a roof of concrete shows the photo named a flat concrete roof terrace: its folder says the roof's kind, its name the material"), SetOf(TEXT("roof"), TEXT("concrete")) == TEXT("test-roof"));
	TestTrue(TEXT("   a roof of steel has none"), SetOf(TEXT("roof"), TEXT("steel")) == TEXT("none"));
	TestTrue(TEXT("   a wall of concrete has none: the roof's photo is not a wall's"), SetOf(TEXT("wall"), TEXT("concrete")) == TEXT("none"));
	TestTrue(TEXT("   outdoors, the ground covered with grass shows the lawn's picture"), SetOf(TEXT("ground"), TEXT("grass")) == TEXT("test-grass"));
	TestTrue(TEXT("   and a road of asphalt has none while no road photo gave a surface"), SetOf(TEXT("road"), TEXT("asphalt")) == TEXT("none"));
	// the owner's brief, built: its plastered walls and its wooden floors show their pictures; glass, frames and furniture do not
	FXWorld TW; UNexaProjectionSubsystem* P = TW.Projection();
	if (!TestNotNull(TEXT("projection"), P)) return false;
	NexaRender::LoadTextureCatalogue(ListPath);   // the world's own start read the product's list
	P->SetApproveEveryProposal(false);
	FString Reply;
	auto Settle = [P]() { P->Tick(0.016f); SettleProjection(P); P->Tick(0.016f); };
	P->LoadUnderstanding(FString(TEXT(NEXA4D_ROOT)) / TEXT("qa/tests/fixtures/owner-briefs-20261030/owner-brief-25-lakh-live-answer-20261104-0214.json"), Reply);
	Settle();
	P->Say(TEXT("approve"), Reply);
	if (P->DesignVersion() == 0) P->Say(TEXT("approve over budget"), Reply);
	Settle();
	TestTrue(TEXT("3. the owner's brief is built"), P->DesignVersion() > 0);
	int32 PlasterWalls = 0, PlasterShown = 0, WoodFloors = 0, WoodFloorsShown = 0, PlainPieces = 0, PlainShown = 0;
	for (uint64 E : P->ProjectedEntities())
		if (const ANexaEntityActor* A = P->ActorFor(E))
		{
			if (A->bCoarse) continue;
			const FString Kind = A->LayerName();
			if (Kind == TEXT("wall") && A->MadeOf() == TEXT("painted plaster")) { ++PlasterWalls; if (A->UsingTexture()) ++PlasterShown; }
			else if (Kind == TEXT("room") && A->MadeOf() == TEXT("wood")) { ++WoodFloors; if (A->UsingTexture()) ++WoodFloorsShown; }
			else if (Kind == TEXT("fitting") || Kind == TEXT("service") || (Kind == TEXT("wall") && (A->MadeOf() == TEXT("glass") || A->MadeOf() == TEXT("white")))) { ++PlainPieces; if (A->UsingTexture()) ++PlainShown; }
		}
	TestTrue(FString::Printf(TEXT("4. every plastered wall piece shows the plaster picture (%d of %d)"), PlasterShown, PlasterWalls), PlasterWalls > 0 && PlasterShown == PlasterWalls);
	TestTrue(FString::Printf(TEXT("   every wooden floor shows the boards picture (%d of %d)"), WoodFloorsShown, WoodFloors), WoodFloors > 0 && WoodFloorsShown == WoodFloors);
	TestTrue(FString::Printf(TEXT("   glass, frames, furniture and pipes keep their flat colour (%d of %d show a picture)"), PlainShown, PlainPieces), PlainPieces > 0 && PlainShown == 0);
	return true;
}

#endif
