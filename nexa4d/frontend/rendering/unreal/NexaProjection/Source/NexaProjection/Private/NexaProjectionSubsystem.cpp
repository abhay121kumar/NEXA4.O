#include "NexaProjectionSubsystem.h"
#include "NexaLog.h"
#include "NexaComposition.h"
#include "nexa/application/planning_service.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/application/open_questions.hpp"
#include "nexa/application/assumptions_account.hpp"
#include "nexa/world/origin.hpp"
#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <TlHelp32.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif
#include "Async/Async.h"
#include "Misc/Paths.h"
#include "HAL/PlatformProcess.h"
#include "Engine/Engine.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "NexaEntityActor.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "nexa/creation/synthesis.hpp"
#include "nexa/creation/templates/all.hpp"
#include "nexa/intent/compiler.hpp"
#include "nexa/intent/interpreter.hpp"
#include "nexa/interaction/conversation.hpp"
#include "nexa/interaction/modification.hpp"
#include "nexa/planning/capability.hpp"

#include <filesystem>
#include <string>

using nexa::runtime::WorldKernel;
using nexa::runtime::Delta;
using nexa::runtime::DeltaEntry;

// Everything a creation in progress needs, kept together so a creation can be dropped or finished as one thing.
struct UNexaProjectionSubsystem::FCreation
{
	struct FSink final : nexa::revision::IRevisionWorld
	{
		WorldKernel* Kernel = nullptr;
		nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& CS) override { return Kernel->submit(CS); }
		const nexa::world::World* view() const override { return Kernel ? &Kernel->view() : nullptr; }   // a regeneration reads what a piece already has
		// N8 step 3 (2026-10-14): a whole change undone or redone as one, through the kernel - the contract the shared
		// change path (nexa::revision) moves a revision back and forth through; the CLI meets it with its log
		bool undoGroup(const std::vector<std::uint64_t>& Numbers) override { return Kernel && Kernel->undoGroup(Numbers); }
		bool redoGroup(const std::vector<std::uint64_t>& Numbers) override { return Kernel && Kernel->redoGroup(Numbers); }
		bool canRedoGroup(const std::vector<std::uint64_t>& Numbers) const override { return Kernel && Kernel->canRedoGroup(Numbers); }
		std::uint64_t newestTransaction() const override { return Kernel ? Kernel->newestTransaction() : 0; }
	};
	nexa::planning::CreationPlan Plan;
	nexa::creation::UserEdits Edits;
	nexa::creation::SynthesisState State;
	FSink Sink;
	std::unique_ptr<nexa::creation::Synthesiser> Synthesiser;
	FString Explanation;
	bool bFromUnderstanding = false;   // built from what NEXA understood (not a template): its finished build starts the revisions
};

bool UNexaProjectionSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* W = Cast<UWorld>(Outer);
	return W && (W->WorldType == EWorldType::Game || W->WorldType == EWorldType::PIE);
}

void UNexaProjectionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

// Built on first use. The executable's own directory is where a nexa-model.json may point at the runtime and weights;
// a packaged build is a launcher with the real binary two folders down, so both places are looked in.
FNexaComposition& UNexaProjectionSubsystem::Compose()
{
	if (!Composition)
	{
		FString Dir = FPaths::ConvertRelativePathToFull(FPlatformProcess::BaseDir());
		for (int32 Up = 0; Up < 4; ++Up)
		{
			if (FPaths::FileExists(FPaths::Combine(Dir, TEXT("nexa-model.json")))) break;
			const FString Parent = FPaths::GetPath(Dir.TrimChar('/').TrimChar('\\'));
			if (Parent.IsEmpty() || Parent == Dir) break;
			Dir = Parent;
		}
		// the project folder is the reliable anchor for anything shipped beside the source (the knowledge pack): an
		// editor run's BaseDir is the engine's own folder, which may be on another drive entirely.
		const FString ProjectDir = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir());
		Composition = MakeUnique<FNexaComposition>(std::string(TCHAR_TO_UTF8(*Dir)), std::string(TCHAR_TO_UTF8(*ProjectDir)));
		Composition->SetProjector(this);   // the composition root owns the kernel and knows its projector; the kernel knows neither
		NEXA_UE_LOG(Display, TEXT("NexaModel: runtime %s | weights %s | via %s | configured=%s"),
			UTF8_TO_TCHAR(Composition->ModelConfig().server_exe.string().c_str()),
			UTF8_TO_TCHAR(Composition->ModelConfig().model_gguf.filename().string().c_str()),
			UTF8_TO_TCHAR(Composition->ModelConfig().how_resolved.c_str()),
			Composition->ModelConfigured() ? TEXT("yes") : TEXT("no"));
		// say which knowledge this run uses, in the words the CLI prints too (nexa/knowledge/pack_location.hpp), so a
		// person can see at a glance whether NEXA is running with its shipped knowledge or unaided. Running unaided
		// without having asked for it is a Warning: that is how the 2026-09-26 path break should have been noticed.
		if (Composition->KnowledgeAvailable() || Composition->KnowledgeSwitchedOff())
			NEXA_UE_LOG(Display, TEXT("NexaKnowledge: %s%s"), UTF8_TO_TCHAR(Composition->KnowledgeStatus().c_str()),
				Composition->KnowledgeAvailable() ? TEXT("") : TEXT("; this run answers unaided"));
		else
			NEXA_UE_LOG(Warning, TEXT("NexaKnowledge: %s; this run answers unaided"), UTF8_TO_TCHAR(Composition->KnowledgeStatus().c_str()));
		NEXA_UE_LOG(Display, TEXT("NexaTranscripts: %s"),
			Composition->Transcripts().empty() ? TEXT("not recorded") : UTF8_TO_TCHAR(Composition->Transcripts().c_str()));
	}
	return *Composition;
}

void UNexaProjectionSubsystem::CancelUnderstanding(const FString& Reason)
{
	if (!CancelToken || CancelToken->cancelled()) return;   // nothing in flight, or somebody already stopped it
	FString Note; int32 Stage = -1;
	{ FScopeLock L(&ProgressLock); Note = ProgressNote; Stage = ProgressStage; }
	// what was abandoned, and where. A run that simply stops logging explains nothing afterwards.
	NEXA_UE_LOG(Display, TEXT("NexaCancel: stop requested - %s (was at stage=%d \"%s\")"), *Reason, Stage, *Note);
	CancelToken->cancel(TCHAR_TO_UTF8(*Reason));
}

// ASK-NOT-GUESS 4b: one line to the running record the decider learns from (`nexa learn ask-decider` reads it)
void UNexaProjectionSubsystem::RecordAdd(FAddSeen& Seen, nexa::application::Decision Outcome, const TCHAR* Followed)
{
	if (Seen.bSettled) return;
	Seen.bSettled = true;
	if (GIsAutomationTesting || nexa::application::AskDecider::recordingOff()) return;   // a test's adds are not a person's
	if (LearningRecordPath.IsEmpty()) LearningRecordPath = UTF8_TO_TCHAR(nexa::application::AskDecider::defaultRecord(std::filesystem::path(TCHAR_TO_UTF8(*FPaths::ProjectDir()))).string().c_str());
	const bool bWritten = nexa::learning::Examples::appendLine(std::string(TCHAR_TO_UTF8(*LearningRecordPath)),
		nexa::application::AskDecider::exampleOf(Seen.Reading, Outcome, "studio " + nexa::foundation::runStamp(), std::string(TCHAR_TO_UTF8(*Seen.Sentence)) + " -> " + std::string(TCHAR_TO_UTF8(Followed))));
	NEXA_UE_LOG(Display, TEXT("NexaLearn: \"%s\" %s -> example of %s%s"), *Seen.Sentence, Followed, UTF8_TO_TCHAR(nexa::application::name(Outcome)), bWritten ? TEXT("") : TEXT(" (NOT written)"));
}

void UNexaProjectionSubsystem::Deinitialize()
{
	for (FAddSeen& Seen : AddsSeen) if (!Seen.bSettled && Seen.Decided == nexa::application::Decision::Act) RecordAdd(Seen, nexa::application::Decision::Act, TEXT("stood to the end"));
	// Order matters, and this order is the fix for what the 2026-09-20 log shows. Raise the stop flag FIRST: the
	// worker reads it at every pass boundary and before every model call, so from this instant no new question is
	// asked. Only then stop the runtime, which makes a call already in flight fail fast instead of running on for
	// minutes. Waiting comes last, and is then short, because nothing can start up behind it.
	// Before this, closing the window left the pipeline running for 4.2 s past PreExit and it asked one more question.
	CancelUnderstanding(TEXT("the window was closed"));
	if (Composition) Composition->StopModel();
	if (UnderstandingFuture.IsValid())
	{
		const double StoppedAt = FPlatformTime::Seconds();
		UnderstandingFuture.Wait();
		NEXA_UE_LOG(Display, TEXT("NexaCancel: the worker stopped %.2fs after the stop was raised"), FPlatformTime::Seconds() - StoppedAt);
		UnderstandingFuture = TFuture<nexa::application::UnderstandingResult>();
	}
	if (ClosedFuture.IsValid()) { ClosedFuture.Wait(); ClosedFuture = TFuture<nexa::application::ClosedReading>(); if (GEngine) GEngine->SetMaxFPS(FrameRateBefore); }
	CancelToken.reset();
	Creation.Reset();
	Actors.Empty();
	Kernel = nullptr;          // owned by the composition root, which goes next
	Composition.Reset();
	Super::Deinitialize();
}

bool UNexaProjectionSubsystem::NewWorld(const FString& Name)
{
	Creation.Reset();
	bWorldIsPreview = false;   // whatever replaces the world is not a preview until a preview says so
	Revisions.forget();        // a new world has a new log: nothing before it can be taken back through it (N8 step 3)
	Kernel = Compose().ResetKernel(nexa::world::World(std::string(TCHAR_TO_UTF8(*Name))));
	for (auto& Pair : Actors) if (Pair.Value) Pair.Value->Destroy();
	Actors.Empty(); ClearQueues(); Hidden.Empty(); SelectedId = 0; IsolatedId = 0; LastAppliedGeneration = Kernel->generation();
	return true;
}

bool UNexaProjectionSubsystem::LoadWorldFile(const FString& Path, FString& OutError)
{
	FString Text;
	if (!FFileHelper::LoadFileToString(Text, *Path)) { OutError = TEXT("FILE_NOT_FOUND: ") + Path; return false; }
	try
	{
		nexa::world::World W = nexa::world::World::fromString(std::string(TCHAR_TO_UTF8(*Text)));
		Kernel = Compose().ResetKernel(std::move(W));
		Revisions.forget();   // a world read from a file has no log of how it came to be (N8 step 3)
	}
	catch (const std::exception& Ex) { OutError = FString::Printf(TEXT("PARSE_ERROR: %s"), UTF8_TO_TCHAR(Ex.what())); Kernel = nullptr; Compose().DropKernel(); return false; }
	for (auto& Pair : Actors) if (Pair.Value) Pair.Value->Destroy();
	Actors.Empty(); ClearQueues(); SelectedId = 0; IsolatedId = 0; LastAppliedGeneration = 0;
	ProjectAll();
	RestAtTheEndOfTheBuild();
	return true;
}

bool UNexaProjectionSubsystem::SaveWorldFile(const FString& Path, FString& OutError) const
{
	if (!Kernel) { OutError = TEXT("NO_WORLD"); return false; }
	auto S = Kernel->save(std::filesystem::path(TCHAR_TO_UTF8(*Path)));
	if (!S.ok()) { OutError = UTF8_TO_TCHAR((S.error().code + ": " + S.error().detail).c_str()); return false; }
	return true;
}

uint64 UNexaProjectionSubsystem::ContentHash() const { return Kernel ? Kernel->view().contentHash() : 0; }
int32 UNexaProjectionSubsystem::EntityCount() const { return Kernel ? static_cast<int32>(Kernel->view().entities().size()) : 0; }
FString UNexaProjectionSubsystem::UnderstoodPartOf(uint64 Entity) const
{
	// the selection itself when it is an understood part, else the nearest understood part above it: a wall segment
	// belongs to the walls. Generated pieces carry names like "Segment 1 of the south wall", which a sentence cannot
	// name (the reader takes the "1" for an amount), so a card action must never paste a piece's name into a sentence.
	// The name is the UNDERSTANDING's, found through the entity's origin: a counted copy is drawn as "window 5" and is
	// the part "window" (2026-10-02: "make this bigger" with window 5 selected was read as a part called "window 5").
	if (const nexa::knowledge::PhysicalPart* P = UnderstoodPartRecordOf(Entity)) return FString(UTF8_TO_TCHAR(P->name.c_str()));
	if (!Kernel) return FString();
	const auto& All = Kernel->view().entities();
	nexa::foundation::Id At = static_cast<nexa::foundation::Id>(Entity);
	for (int Guard = 0; At != nexa::foundation::kNoId && Guard < 64; ++Guard)
	{
		const auto It = All.find(At);
		if (It == All.end()) break;
		if (It->second.category == "understood.part") return FString(UTF8_TO_TCHAR(It->second.name.c_str()));
		At = It->second.parent;
	}
	return FString();
}

const nexa::knowledge::PhysicalPart* UNexaProjectionSubsystem::UnderstoodPartRecordOf(uint64 Entity) const
{
	if (!Kernel || !Understanding.IsValid()) return nullptr;
	const auto& W = Kernel->view();
	nexa::foundation::Id At = static_cast<nexa::foundation::Id>(Entity);
	for (int Guard = 0; At != nexa::foundation::kNoId && Guard < 64 && W.hasEntity(At); ++Guard)
	{
		const auto& E = W.entity(At);
		if (E.category == "understood.part")
			if (const auto O = nexa::world::originOf(W, At))
				if (const auto* P = Understanding->validated.graph.part(O->semantic_entity_id)) return P;
		At = E.parent;
	}
	return nullptr;
}

uint64 UNexaProjectionSubsystem::EntityOfPart(const FString& PartId) const
{
	if (!Kernel || PartId.IsEmpty()) return 0;
	const std::string Want(TCHAR_TO_UTF8(*PartId));
	const auto& W = Kernel->view();
	uint64 Best = 0;
	for (const auto& [Id, E] : W.entities())
	{
		if (E.category != "understood.part") continue;
		const auto O = nexa::world::originOf(W, Id);
		if (O && O->semantic_entity_id == Want && (Best == 0 || Id < Best)) Best = Id;   // the first copy: the lowest id
	}
	return Best;
}

// The understood part an entity is or belongs to, as the understanding's part id ("window" for "window 5", "walls" for
// a segment of a wall); empty when it belongs to none.
static std::string UnderstoodPartIdOf(const nexa::world::World& W, uint64 Entity)
{
	nexa::foundation::Id At = static_cast<nexa::foundation::Id>(Entity);
	for (int Guard = 0; At != nexa::foundation::kNoId && Guard < 64 && W.hasEntity(At); ++Guard)
	{
		const auto& E = W.entity(At);
		if (E.category == "understood.part")
			if (const auto O = nexa::world::originOf(W, At)) return O->semantic_entity_id;
		At = E.parent;
	}
	return std::string();
}

// 2026-10-02, the owner's run: "make the chimney bigger", said with the chimney selected, closed its card, so its new
// size was never shown beside the change. A rebuild makes every entity anew; what is kept is what the selection IS -
// the understood part it belongs to and its own name ("window 5", "Segment 1 of the south wall, Ground Floor") - and it
// is found again as the rebuilt pieces land: the same piece, else the part's first copy, else nothing (the part is gone).
// A selection the person makes in the meantime replaces it (Select clears what is kept).
void UNexaProjectionSubsystem::KeepSelectionThroughRebuild()
{
	KeptPart.Empty(); KeptName.Empty();
	if (!Kernel || !SelectedId || !Kernel->view().hasEntity(SelectedId)) return;
	const std::string Part = UnderstoodPartIdOf(Kernel->view(), SelectedId);
	if (Part.empty()) return;
	KeptPart = UTF8_TO_TCHAR(Part.c_str());
	KeptName = UTF8_TO_TCHAR(Kernel->view().entity(SelectedId).name.c_str());
}

void UNexaProjectionSubsystem::RestoreKeptSelection()
{
	if (KeptPart.IsEmpty() || !Kernel) return;
	const std::string Part(TCHAR_TO_UTF8(*KeptPart)), Name(TCHAR_TO_UTF8(*KeptName));
	const auto& W = Kernel->view();
	uint64 Same = 0;
	for (const auto& [Id, E] : W.entities())
		if (E.name == Name && (Same == 0 || Id < Same) && UnderstoodPartIdOf(W, Id) == Part) Same = Id;
	if (!Same && Creation.IsValid()) return;   // still being made: the piece itself may yet land
	const uint64 Found = Same ? Same : EntityOfPart(KeptPart);
	const FString Was = KeptName;
	KeptPart.Empty(); KeptName.Empty();
	if (Found) { Select(Found); NEXA_UE_LOG(Display, TEXT("NexaSelect: kept through the rebuild: %s -> %s"), *Was, *EntityName(Found)); }
	else NEXA_UE_LOG(Display, TEXT("NexaSelect: %s is not in the rebuilt thing; nothing is selected"), *Was);
}

FString UNexaProjectionSubsystem::EntityName(uint64 Entity) const
{
	if (!Kernel || Entity == 0) return FString();
	const auto& All = Kernel->view().entities();
	const auto It = All.find(static_cast<nexa::foundation::Id>(Entity));
	return It == All.end() ? FString() : FString(UTF8_TO_TCHAR(It->second.name.c_str()));
}

void UNexaProjectionSubsystem::Tick(float DeltaTime)
{
	PollUnderstanding();
	PollClosedReading();
	LogRuntimeDiagnostics(DeltaTime);
	Super::Tick(DeltaTime);
	if (!Kernel) return;
	const double T0 = FPlatformTime::Seconds();
	Kernel->tick(TickBudgetMs);
	StepCreation();
	RestoreKeptSelection();   // cheap when nothing is kept
	ApplyDeltas();
	AutosaveTick(DeltaTime);
	SpawnSome(MinSpawnPerTick, SpawnBudgetMs);
	RefineSome(RefinePerTick, RefineBudgetMs);
	// a rebuild brings new actors with no explode offset: the view the person chose is applied to them as they arrive
	// (2026-10-02: the Explode button stayed lit while every rebuilt home stood assembled)
	if (Explode > 0.f && Actors.Num() != ActorsAtExplode) SetExplode(Explode);
	ApplyDynamicState();
	// inside the home (2026-10-27): the flow along the services and the turning of the fans, on the view's own clock,
	// only while looking inside - in the real view every piece stands exactly where a fresh projection puts it, which is
	// what a change applied as a difference is held to (P10_16)
	if (bSeeInside)
	{
		UpdateViewPoint(false);   // the second pass: the walls between the camera and the rooms follow the camera
		ViewSeconds += FMath::Clamp(static_cast<double>(DeltaTime), 0.0, 0.1);
		for (auto& Pair : Actors) if (Pair.Value) { Pair.Value->ApplyFlow(ViewSeconds); Pair.Value->ApplyTurning(ViewSeconds); }
	}
	LastTickMs = (FPlatformTime::Seconds() - T0) * 1000.0;
	MaxTickMs = FMath::Max(MaxTickMs, LastTickMs);
}

// ---------------- projection

ANexaEntityActor* UNexaProjectionSubsystem::Spawn(uint64 Entity)
{
	UWorld* W = GetWorld(); if (!W || !Kernel) return nullptr;
	NexaRender::FRenderItem Coarse = NexaRender::BuildCoarse(Kernel->view(), Entity);
	if (!Coarse.bHasGeometry) return nullptr;
	FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ANexaEntityActor* A = W->SpawnActor<ANexaEntityActor>(ANexaEntityActor::StaticClass(), Coarse.Transform, P);
	if (!A) return nullptr;
	A->Configure(Coarse, true);
	if (bViewPointKnown) A->SetViewPoint(LastViewPointCm);   // where the viewer is, before the view decides what is glass
	A->SetSeeInside(bSeeInside);   // the view the person chose is applied to a piece as it arrives (as the explode is)
	Actors.Add(Entity, A);
	RefineQueue.Add(Entity);
	SpawnedTotalCount++;
	return A;
}

void UNexaProjectionSubsystem::Enqueue(uint64 Entity)
{
	if (Actors.Contains(Entity) || SpawnPending.Contains(Entity)) return;
	SpawnPending.Add(Entity); SpawnQueue.Add(Entity);
}

void UNexaProjectionSubsystem::ClearQueues()
{
	SpawnQueue.Empty(); SpawnPending.Empty(); RefineQueue.Empty(); RefineHead = 0;
}

int32 UNexaProjectionSubsystem::SpawnSome(int32 MinCount, double BudgetMs)
{
	const double T0 = FPlatformTime::Seconds();
	int32 Done = 0, Head = 0;
	while (Head < SpawnQueue.Num())
	{
		if (Done >= MinCount && (FPlatformTime::Seconds() - T0) * 1000.0 >= BudgetMs) break;
		const uint64 Entity = SpawnQueue[Head++];
		SpawnPending.Remove(Entity);
		if (Kernel && Kernel->view().hasEntity(Entity) && !Actors.Contains(Entity)) Spawn(Entity);
		Done++;
	}
	if (Head > 0) SpawnQueue.RemoveAt(0, Head, EAllowShrinking::No);
	if (Done > 0) RefreshIsolation();
	return Done;
}

void UNexaProjectionSubsystem::Reconfigure(uint64 Entity)
{
	if (SpawnPending.Contains(Entity)) return;   // not projected yet: the queued spawn reads the current state
	ANexaEntityActor** Found = Actors.Find(Entity);
	if (!Found || !*Found) { Spawn(Entity); return; }
	NexaRender::FRenderItem Item = NexaRender::BuildItem(Kernel->view(), Entity);
	if (!Item.bHasGeometry) { Remove(Entity); return; }
	(*Found)->Configure(Item, false);
	(*Found)->SetHighlighted(Entity == SelectedId);
}

void UNexaProjectionSubsystem::Remove(uint64 Entity)
{
	ANexaEntityActor** Found = Actors.Find(Entity);
	if (Found && *Found) (*Found)->Destroy();
	Actors.Remove(Entity);
	if (SpawnPending.Remove(Entity) > 0) SpawnQueue.RemoveSingle(Entity);
	for (int32 I = RefineHead; I < RefineQueue.Num(); ++I) if (RefineQueue[I] == Entity) { RefineQueue.RemoveAt(I); break; }
	if (SelectedId == Entity) SelectedId = 0;
	if (IsolatedId == Entity) { IsolatedId = 0; RefreshIsolation(); }
}

void UNexaProjectionSubsystem::ProjectAll()
{
	if (!Kernel) return;
	for (const auto& Pair : Kernel->view().entities()) if (!Actors.Contains(Pair.first)) Spawn(Pair.first);
	LastAppliedGeneration = Kernel->generation();
	RefreshIsolation();
}

void UNexaProjectionSubsystem::RebuildProjection()
{
	for (auto& Pair : Actors) if (Pair.Value) Pair.Value->Destroy();
	Actors.Empty(); ClearQueues();
	ProjectAll();
	if (SelectedId) Select(SelectedId);
}

void UNexaProjectionSubsystem::ApplyDeltas()
{
	if (!Kernel) return;
	Delta D = Kernel->deltaSince(LastAppliedGeneration);
	if (!D.complete) { RebuildProjection(); return; }
	projectDelta(*Kernel, D);
}

// ---- IWorldProjector: the seam the composition root holds. The kernel never calls this; the tick above does.
void UNexaProjectionSubsystem::projectAll(const nexa::runtime::WorldKernel& K)
{
	if (&K != Kernel) return;   // this projector follows the kernel it was handed; another kernel is not its business
	ProjectAll();
}

void UNexaProjectionSubsystem::projectDelta(const nexa::runtime::WorldKernel& K, const Delta& D)
{
	if (&K != Kernel) return;
	// An actor stands at its entity's WORLD transform, which is composed up the parents. The kernel's delta names the
	// entity whose own data changed; when that entity moved, everything under it moved with it in the world and nothing
	// in the delta says so. So a changed entity's descendants are drawn again too (2026-10-03, found by P10_16: after
	// "make the walls bigger" the head, sill and pane at the centre of a run - whose own placement is x = 0 before and
	// after - stayed at the old wall plane, 0.8 m inside the new wall, while the run itself had moved).
	TSet<uint64> Settled, Redraw;
	for (const DeltaEntry& E : D.entries) if (E.kind != DeltaEntry::Kind::Changed) Settled.Add(E.id);
	for (const DeltaEntry& E : D.entries)
	{
		switch (E.kind)
		{
			case DeltaEntry::Kind::Added: Enqueue(E.id); break;   // spawned by SpawnSome under the per-tick budget
			case DeltaEntry::Kind::Changed:
				Redraw.Add(E.id);
				if (Kernel->view().hasEntity(E.id)) for (const auto Below : Kernel->view().descendants(E.id)) if (!Settled.Contains((uint64)Below)) Redraw.Add((uint64)Below);
				break;
			case DeltaEntry::Kind::Removed: Remove(E.id); break;
		}
	}
	for (const uint64 Id : Redraw) if (!Settled.Contains(Id)) Reconfigure(Id);
	LastAppliedGeneration = D.to_generation;
	if (!D.entries.empty()) RefreshIsolation();
}

void UNexaProjectionSubsystem::clearProjection()
{
	for (auto& Pair : Actors) if (Pair.Value) Pair.Value->Destroy();
	Actors.Empty(); ClearQueues();
}

int32 UNexaProjectionSubsystem::RefineSome(int32 MaxCount, double BudgetMs)
{
	const double T0 = FPlatformTime::Seconds();
	int32 Done = 0;
	while (Done < MaxCount && RefineHead < RefineQueue.Num())
	{
		if (BudgetMs > 0.0 && Done > 0 && (FPlatformTime::Seconds() - T0) * 1000.0 >= BudgetMs) break;
		const uint64 Entity = RefineQueue[RefineHead++];
		ANexaEntityActor** Found = Actors.Find(Entity);
		if (Found && *Found && Kernel && Kernel->view().hasEntity(Entity))
		{
			NexaRender::FRenderItem Item = NexaRender::BuildItem(Kernel->view(), Entity);
			(*Found)->Configure(Item, false);
			(*Found)->SetHighlighted(Entity == SelectedId);
		}
		Done++;
	}
	if (RefineHead >= RefineQueue.Num()) { RefineQueue.Reset(); RefineHead = 0; }
	else if (RefineHead > 1024 && RefineHead * 2 > RefineQueue.Num()) { RefineQueue.RemoveAt(0, RefineHead, EAllowShrinking::No); RefineHead = 0; }
	return Done;
}

void UNexaProjectionSubsystem::ApplyDynamicState()
{
	if (!Kernel) return;
	auto Dyn = Kernel->dynamicStateAt(Kernel->clock().time());
	for (const auto& [Id, Bag] : Dyn)
	{
		ANexaEntityActor** Found = Actors.Find(Id);
		if (Found && *Found) { (*Found)->SetBuilt(NexaRender::DynamicBuilt(Bag)); (*Found)->ApplyDynamic(NexaRender::DynamicOffset(Bag)); }
	}
}

// ---------------- recovery

void UNexaProjectionSubsystem::SetRecoveryFile(const FString& Path)
{
	RecoveryPath = Path;
	SinceAutosave = 0.f;
	HashAtAutosave = 0;                      // the next save writes whatever is there now
}

bool UNexaProjectionSubsystem::HasRecovery() const
{
	const FString Path = RecoveryPath.IsEmpty() ? FPaths::ProjectSavedDir() / TEXT("Recovery/world.json") : RecoveryPath;
	return IFileManager::Get().FileExists(*Path);
}

// Written to a neighbouring file first and then moved into place, so a kill in the middle of a save cannot leave a
// half-written world where the recovery file should be.
bool UNexaProjectionSubsystem::AutosaveNow()
{
	if (!Kernel || Kernel->view().entities().empty()) return false;
	if (RecoveryPath.IsEmpty()) RecoveryPath = FPaths::ProjectSavedDir() / TEXT("Recovery/world.json");
	const FString Part = RecoveryPath + TEXT(".part");
	FString Error;
	if (!SaveWorldFile(Part, Error))
	{
		NEXA_UE_LOG(Warning, TEXT("NexaStudio: could not write the recovery file: %s"), *Error);
		return false;
	}
	if (!IFileManager::Get().Move(*RecoveryPath, *Part, true, true))
	{
		NEXA_UE_LOG(Warning, TEXT("NexaStudio: could not put the recovery file in place: %s"), *RecoveryPath);
		return false;
	}
	HashAtAutosave = ContentHash();
	SinceAutosave = 0.f;
	return true;
}

void UNexaProjectionSubsystem::AutosaveTick(float DeltaSeconds)
{
	if (AutosaveEverySeconds <= 0.f || !Kernel) return;
	SinceAutosave += DeltaSeconds;
	if (SinceAutosave < AutosaveEverySeconds) return;
	SinceAutosave = 0.f;
	if (ContentHash() == HashAtAutosave) return;       // nothing has changed since the last one
	AutosaveNow();
}

bool UNexaProjectionSubsystem::RecoverIfPresent(FString& OutReply)
{
	if (RecoveryPath.IsEmpty()) RecoveryPath = FPaths::ProjectSavedDir() / TEXT("Recovery/world.json");
	if (!IFileManager::Get().FileExists(*RecoveryPath)) { OutReply = TEXT("There was nothing left unfinished."); return false; }
	FString Error;
	if (!LoadWorldFile(RecoveryPath, Error))
	{
		OutReply = FString::Printf(TEXT("I found what you were working on but could not read it: %s"), *Error);
		return false;
	}
	HashAtAutosave = ContentHash();
	OutReply = FString::Printf(TEXT("I brought back what you were working on: %d parts."), EntityCount());
	History.record("(brought back what was unfinished)", {TCHAR_TO_UTF8(*OutReply)}, 0, false);
	return true;
}

void UNexaProjectionSubsystem::ClearRecovery()
{
	if (RecoveryPath.IsEmpty()) RecoveryPath = FPaths::ProjectSavedDir() / TEXT("Recovery/world.json");
	if (IFileManager::Get().FileExists(*RecoveryPath)) IFileManager::Get().Delete(*RecoveryPath, false, true, true);
	HashAtAutosave = ContentHash();
}

// ---------------- words

// One synthesis stage per tick: the thing appears as a coarse shape at once and refines while the person watches.
void UNexaProjectionSubsystem::StepCreation()
{
	if (!Creation || !Kernel) return;
	if (Creation->State.done())
	{
		// what the standing world was built from: the next sentence is applied to it as a difference (N8)
		LastPlanApplied = Creation->Plan; LastState = Creation->State; LastEdits = Creation->Edits; LastChangeTransactions.clear(); LastChangeDiff = nexa::creation::PlanDiff();
		// a finished build of what NEXA understood is the first revision: what is said next can be taken back to it
		// (step 3). A preview is a sketch of an answer still coming, never something to return to.
		const bool bBuiltThing = Creation->bFromUnderstanding && !bWorldIsPreview && Understanding.IsValid() && Understanding->ok;
		if (bBuiltThing)
		{
			Revisions.start({std::string(), *Understanding, Creation->Plan, Creation->State, {}, Kernel->newestTransaction()});
			HashAtRevision.clear(); HashAtRevision[0] = ContentHash();
			NEXA_UE_LOG(Display, TEXT("NexaWorld: hash %llu, %d pieces, revision 1 of 1, after the build"), (unsigned long long)ContentHash(), EntityCount());
		}
		else Revisions.forget();
		RestAtTheEndOfTheBuild();
		++Shown;
		Creation.Reset(); bCreationFinished = true;
		// the build stands whole: its contract goes to the ledger now (the panel may have asked for the words while the
		// pieces were still being drawn; the record is of what stands)
		if (bBuiltThing) { BuildAcknowledgement(); LedgerRef().append(LastContract); }
		return;
	}
	const auto Outcome = Creation->Synthesiser->runNext(Creation->State);
	if (Outcome.stage == nexa::creation::Stage::TimeModel) RestAtTheEndOfTheBuild();   // N9: the keys just landed; the pieces already drawn stay in view
	if (!Outcome.ok)
	{
		NEXA_UE_LOG(Warning, TEXT("NexaStudio: creation stopped at %s: %s"), UTF8_TO_TCHAR(nexa::creation::stageName(Outcome.stage)), UTF8_TO_TCHAR(Outcome.detail.c_str()));
		Creation.Reset(); bCreationFinished = true;
	}
}

bool UNexaProjectionSubsystem::CreationJustFinished()
{
	const bool Finished = bCreationFinished;
	bCreationFinished = false;
	return Finished;
}

// The words a person opens with when they want a thing made. Deliberately a short list and deliberately the first
// word only: this gate exists so that an unknown verb aimed at an existing part ("frobnicate the piston") is refused
// and named, exactly as before, while "Create a four-stroke engine" reaches the model.
static bool LooksLikeARequestToMake(const FString& Words)
{
	FString First = Words.TrimStartAndEnd().ToLower();
	int32 Space; if (First.FindChar(TEXT(' '), Space)) First.LeftInline(Space);
	static const TCHAR* Verbs[] = { TEXT("create"), TEXT("make"), TEXT("build"), TEXT("design"), TEXT("show"), TEXT("give"),
	                                TEXT("construct"), TEXT("model"), TEXT("draw"), TEXT("generate"), TEXT("produce"), TEXT("let"),
	                                TEXT("i"), TEXT("please"), TEXT("could"), TEXT("can") };
	for (const TCHAR* V : Verbs) if (First == V) return true;
	return false;
}

/** "good nexa", "thanks", "hello": not an instruction, and not something to refuse (2026-10-02: the owner's "good nexa"
 *  was answered 'I do not know the word "good" as something to do'). Every word must be one of these - or, for a short
 *  remark, at least one is, and nothing in it could be a change: no word the change reader acts on or knows, no number,
 *  no word of a part's name (`Graph`). The owner's run of 2026-10-23 14:19: "good buddy it is wroking" was refused in
 *  red as asking for nothing. */
static bool IsPleasantry(const FString& Words, bool& bGreeting, bool& bFarewell, const nexa::knowledge::PhysicalGraph* Graph = nullptr)
{
	static const TSet<FString> Kind = { TEXT("hello"), TEXT("hi"), TEXT("hey"), TEXT("thanks"), TEXT("thank"), TEXT("you"), TEXT("good"), TEXT("nice"), TEXT("great"),
	                                    TEXT("well"), TEXT("done"), TEXT("job"), TEXT("work"), TEXT("perfect"), TEXT("ok"), TEXT("okay"), TEXT("cool"), TEXT("awesome"),
	                                    TEXT("love"), TEXT("like"), TEXT("it"), TEXT("this"), TEXT("that"), TEXT("nexa"), TEXT("wow"), TEXT("super"), TEXT("fine"),
	                                    TEXT("excellent"), TEXT("amazing"), TEXT("brilliant"), TEXT("lovely"), TEXT("beautiful"), TEXT("impressive"), TEXT("correct"),
	                                    TEXT("right"), TEXT("exactly"), TEXT("very"), TEXT("so"), TEXT("really"), TEXT("much"), TEXT("a"), TEXT("lot"), TEXT("please"),
	                                    TEXT("bye"), TEXT("goodbye"), TEXT("i") };
	TArray<FString> Parts;
	Words.ToLower().Replace(TEXT("!"), TEXT(" ")).Replace(TEXT("."), TEXT(" ")).Replace(TEXT(","), TEXT(" ")).ParseIntoArrayWS(Parts);
	if (Parts.Num() == 0 || Parts.Num() > 8) return false;
	bGreeting = false; bFarewell = false;
	bool bAllKind = true, bAnyKind = false;
	for (const FString& P : Parts)
	{
		if (!Kind.Contains(P)) { bAllKind = false; continue; }
		bAnyKind = true;
		if (P == TEXT("hello") || P == TEXT("hi") || P == TEXT("hey")) bGreeting = true;
		if (P == TEXT("bye") || P == TEXT("goodbye")) bFarewell = true;
	}
	if (bAllKind && Parts.Num() <= 7) return true;
	// the words that make a remark friendly - not the fillers of the list above ("i", "you", "it"), which any sentence has
	static const TSet<FString> Warm = { TEXT("hello"), TEXT("hi"), TEXT("hey"), TEXT("thanks"), TEXT("thank"), TEXT("good"), TEXT("nice"), TEXT("great"), TEXT("perfect"),
	                                    TEXT("cool"), TEXT("awesome"), TEXT("wow"), TEXT("super"), TEXT("fine"), TEXT("excellent"), TEXT("amazing"), TEXT("brilliant"),
	                                    TEXT("lovely"), TEXT("beautiful"), TEXT("impressive"), TEXT("correct"), TEXT("exactly"), TEXT("love"), TEXT("bye"), TEXT("goodbye") };
	bool bAnyWarm = false; for (const FString& P : Parts) if (Warm.Contains(P)) bAnyWarm = true;
	if (!bAnyKind || !bAnyWarm) return false;
	// a short remark with a kind word in it: friendly only when no other word in it could be a change
	TSet<FString> PartWords;
	if (Graph) for (const auto& Part : Graph->parts) for (const auto& W : nexa::planning::vocabulary::wordsOf(Part.name)) PartWords.Add(UTF8_TO_TCHAR(W.c_str()));
	for (const FString& P : Parts)
	{
		if (Kind.Contains(P)) continue;
		const std::string W = TCHAR_TO_UTF8(*P);
		if (nexa::intent::ModificationInterpreter::isActionWord(W) || nexa::intent::ModificationInterpreter::knowsWord(W) || PartWords.Contains(P)) return false;
		for (const TCHAR C : P) if (FChar::IsDigit(C)) return false;
	}
	bGreeting = false; bFarewell = false;
	return true;
}

/** "make me a stool", "create a car", "build another one": a request for a thing of its own, not a sentence about the
 *  thing on screen ("make the roof flat"). An indefinite object and no "the". */
static bool AsksForAnotherThing(const FString& Words)
{
	const FString Padded = TEXT(" ") + Words.TrimStartAndEnd().ToLower().Replace(TEXT(","), TEXT(" ")) + TEXT(" ");
	if (Padded.Contains(TEXT(" the "))) return false;
	return Padded.Contains(TEXT(" a ")) || Padded.Contains(TEXT(" an ")) || Padded.Contains(TEXT(" another ")) || Padded.Contains(TEXT(" new "));
}

bool UNexaProjectionSubsystem::BeginCreation(const FString& Words, FString& OutReply, bool* bOutReplyStands)
{
	if (bOutReplyStands) *bOutReplyStands = false;
	// Everything that interprets or plans is owned by the composition root; this function only asks it.
	FNexaComposition& Root = Compose();
	auto Compiled = Root.Compile(std::string(TCHAR_TO_UTF8(*Words)));
	if (!Compiled.ok)
	{
		// N8 step 5 (audit of 2026-10-14): "make it house without roof" is a change to the thing on screen that the rules
		// did not read, so the local model is asked what it means, as for any other such sentence. This path's own
		// refusal used to come first and hide that fallback, so the model was never asked. When the model cannot be
		// asked (not in use, busy, nothing built yet), NEXA says so, and that answer stands.
		if (HasUnderstanding())
		{
			if (Compiled.document.about_existing_thing && StartClosedReading(Words, OutReply)) return true;
			// a change sentence the model cannot be asked about, or any sentence while the home is still a sketch: the honest
			// reason stands (2026-10-15: "i said 2 Floors, you make only 1 Floors" got 'I do not know the word "i"')
			if (Compiled.document.about_existing_thing || HomeIsASketch()) { if (bOutReplyStands) *bOutReplyStands = true; OutReply = WhyNoReading(); return false; }
		}
		OutReply = TEXT("I could not tell what to make from that. Say what the thing is, for example: make me a wooden stool.");
		for (const auto& L : Compiled.document.limitations) { OutReply += TEXT(" "); OutReply += UTF8_TO_TCHAR(L.c_str()); OutReply += TEXT("."); }
		return false;
	}
	auto Planned = Root.PlanWithTemplates(Compiled.document);
	// No template knows this thing. For a sentence that asks for something to be made, that is where the local model
	// comes in: NEXA works out what the thing is made of and shows it, labelled as a concept, not as geometry. For any
	// other sentence it stays what it always was - an honest refusal that names what was not understood. The
	// interpreter cannot tell the two apart ("frobnicate the piston" compiles to a piston with an odd adjective), so
	// the sentence's own first word decides: people ask for things with "make", "create", "build", "show me".
	if (!Planned.ok)
	{
		// With a thing already understood on screen, only a request for ANOTHER thing ("make me a stool", "create a
		// car") starts the model again. A sentence about "the ..." is about this thing; when nothing could read it, the
		// honest answer says so and what can be said (2026-10-02: "make the roop flat" ran the model for four minutes
		// on a thing called "Roop").
		if (LooksLikeARequestToMake(Words) && (!HasUnderstanding() || AsksForAnotherThing(Words))) return BeginUnderstanding(Words, OutReply);
		if (HasUnderstanding())
		{
			// N8 step 5: the rules do not read it; the local model is asked what it means, in a closed form
			if (StartClosedReading(Words, OutReply)) return true;
			// not built yet (a sketch, open questions): that is the answer, not the word NEXA did not know (2026-10-15)
			if (HomeIsASketch()) { if (bOutReplyStands) *bOutReplyStands = true; OutReply = WhyNoReading(); return false; }
			if (!NotForTheModel.IsEmpty()) { if (bOutReplyStands) *bOutReplyStands = true; OutReply = NotForTheModel; return false; }
			const auto& G = Understanding->validated.graph;
			OutReply = TEXT("I did not understand that. You can add a part, say where a part is, what it is, or how big it is.");
			if (!G.parts.empty()) OutReply += FString::Printf(TEXT(" For example: make the %s 2 m long."), UTF8_TO_TCHAR(G.parts.front().name.c_str()));
			return false;
		}
		OutReply = UTF8_TO_TCHAR(Planned.detail.c_str()); OutReply += TEXT(".");
		return false;
	}
	// A request to make something makes that something, in a world of its own. Creating into whatever happened to be
	// loaded put a wooden stool on top of a cast-iron engine block, told the person their stool was a "Machine", and
	// listed "14 x Machine.part" among its parts. Nobody asking for a stool means "a stool and also the engine".
	if (!Kernel || !Kernel->view().entities().empty()) NewWorld(TEXT("spoken"));
	TSharedPtr<FCreation> C = MakeShared<FCreation>();
	C->Plan = Planned.plan;
	C->Sink.Kernel = Kernel;
	C->Synthesiser = std::make_unique<nexa::creation::Synthesiser>(C->Plan, C->Sink, C->Edits);
	FString Reply;
	for (const auto& L : Compiled.document.explanation()) { Reply += UTF8_TO_TCHAR(L.c_str()); Reply += TEXT(" "); }
	for (const auto& A : C->Plan.assumptions) { Reply += TEXT("I assumed: "); Reply += UTF8_TO_TCHAR(A.c_str()); Reply += TEXT(". "); }
	for (const auto& L : C->Plan.limitations) { Reply += TEXT("Not done: "); Reply += UTF8_TO_TCHAR(L.c_str()); Reply += TEXT(". "); }
	C->Explanation = Reply;
	Creation = C;
	StepCreation();   // the first stage lands now, so something is visible in this very frame
	SaidKind = ESaidKind::Built;
	OutReply = Reply;
	History.record(TCHAR_TO_UTF8(*Words), {TCHAR_TO_UTF8(*Reply)}, Kernel ? Kernel->generation() : 0, true);
	return true;
}

// "why?" is answered from the last refusal, in its own words (the owner's run of 2026-10-14: "why?" after "NEXA cannot
// take a part away yet" was answered with the roof's description). Every other sentence is read by SayImpl, whose
// refusals are remembered here for that question.
// The outcome contract (2026-10-28, plan docs/roadmap/NEXA-OUTCOME-CONTRACT-CHECKPOINT-PLAN-2026-10-28.md): what stands
// before the sentence is fingerprinted, the sentence is read and done exactly as before (SayRead), and the reply is
// composed from what its path produced and what the world now shows - Requested, Assumed, Verified, Now - never from
// the words alone. "explain" and its kin give the whole account of the last reply and change nothing.
bool UNexaProjectionSubsystem::Say(const FString& Words, FString& OutReply)
{
	const double T0 = FPlatformTime::Seconds();
	SaidKind = ESaidKind::Nothing; bHasAmendment = false; bHasChange = false; LastCopiesNote.Empty();
	FString Asked = Words.TrimStartAndEnd();
	while (!Asked.IsEmpty() && (Asked[0] == TEXT('"') || Asked[0] == TEXT('\''))) Asked.RemoveAt(0);
	const FString Unaddressed = UTF8_TO_TCHAR(nexa::application::withoutAddress(std::string(TCHAR_TO_UTF8(*Asked))).c_str());
	if (nexa::revision::asksForDetail(std::string(TCHAR_TO_UTF8(*Unaddressed))))
	{
		OutReply = LastOutcomeDetail();
		History.record(TCHAR_TO_UTF8(*Asked), {std::string(TCHAR_TO_UTF8(*OutReply.Left(200)))}, 0, false);
		NEXA_UE_LOG(Display, TEXT("NexaExplain: \"%s\" -> the whole account of the last reply (%d characters)"), *Asked, OutReply.Len());
		return bHasOutcome;
	}
	const nexa::planning::CreationPlan PlanBefore = LastPlanApplied;
	const TArray<FString> AddedBefore = LastBuildAdded;
	const nexa::revision::Fingerprints Before = FingerprintsNow();
	const std::vector<nexa::revision::StatedFact> StatedBefore = Understanding.IsValid() && Understanding->ok ? nexa::revision::statedFactsOf(Understanding->validated.graph) : std::vector<nexa::revision::StatedFact>();
	FString ReadNote, Old;
	const bool bOk = SayRead(Words, Old, ReadNote);
	ComposeOutcome(Unaddressed, ReadNote, Old, bOk, PlanBefore, AddedBefore, Before, StatedBefore, FPlatformTime::Seconds() - T0, OutReply);
	return bOk;
}

bool UNexaProjectionSubsystem::SayRead(const FString& Words, FString& OutReply, FString& OutReadNote)
{
	FString Asked = Words.TrimStartAndEnd();
	while (!Asked.IsEmpty() && (Asked[0] == TEXT('"') || Asked[0] == TEXT('\''))) Asked.RemoveAt(0);
	// NEXA's own name at the start is how the person speaks to it, not part of what they ask (owner's run of 2026-10-23
	// 14:19: "nexa create ground floor house only" was refused as "a nexa create ground floor house"); the one function
	// the CLI calls too
	{
		const FString Unaddressed = UTF8_TO_TCHAR(nexa::application::withoutAddress(std::string(TCHAR_TO_UTF8(*Asked))).c_str());
		if (Unaddressed != Asked) { NEXA_UE_LOG(Display, TEXT("NexaRead: \"%s\" read without NEXA's name: \"%s\""), *Asked, *Unaddressed); Asked = Unaddressed; }
	}
	const FString Lower = Asked.ToLower();
	// Only a bare "why" ("why?", "why not", "why is that", "why did you do that") asks about the last refusal. A question
	// that goes on to name what it asks about is read like any other, so the reader answers it from what was built (the
	// owner's run of 2026-10-23 22:55: "why you have added three different size of chimini ? ..." was answered "There is
	// nothing to explain: the last thing NEXA did was not a refusal.").
	bool bBareWhy = false;
	{
		TArray<FString> WhyWords;
		FString Plain = Lower; for (TCHAR& Ch : Plain) if (!FChar::IsAlnum(Ch)) Ch = TEXT(' ');
		Plain.ParseIntoArray(WhyWords, TEXT(" "), true);
		static const TCHAR* const BareWords[] = { TEXT("why"), TEXT("not"), TEXT("is"), TEXT("was"), TEXT("that"), TEXT("this"), TEXT("so"), TEXT("it"), TEXT("did"),
		                                          TEXT("do"), TEXT("does"), TEXT("you"), TEXT("u"), TEXT("nexa"), TEXT("please"), TEXT("then"), TEXT("though") };
		bBareWhy = WhyWords.Num() > 0 && WhyWords[0] == TEXT("why");
		for (const FString& Wd : WhyWords) { bool bKnown = false; for (const TCHAR* Bw : BareWords) if (Wd == Bw) { bKnown = true; break; } if (!bKnown) { bBareWhy = false; break; } }
	}
	if (bBareWhy)
	{
		OutReply = LastRefusalReply.IsEmpty() ? TEXT("There is nothing to explain: the last thing NEXA did was not a refusal.") : TEXT("Because: ") + LastRefusalReply;
		return true;
	}
	// "yes", "ok", "do it" after NEXA offered a sentence takes that sentence, as the button does (the owner's run of
	// 2026-10-19 13:02: "yes" to "For example: add a chimini on the Roof" was answered "I do not know the word yes")
	static const TCHAR* const Assents[] = { TEXT("yes"), TEXT("yes please"), TEXT("yes do it"), TEXT("ok"), TEXT("okay"), TEXT("sure"), TEXT("do it"), TEXT("go ahead"), TEXT("please do"), TEXT("yeah"), TEXT("yep"), TEXT("do that"), TEXT("that one") };
	FString Bare = Lower; Bare.RemoveFromEnd(TEXT(".")); Bare.RemoveFromEnd(TEXT("!")); Bare.TrimStartAndEndInline();
	bool bAssent = false; for (const TCHAR* W : Assents) if (Bare == W) { bAssent = true; break; }
	if (bAssent)
	{
		// what NEXA assumed in the last change is the newest thing it said, so "yes" answers that first and keeps it - as
		// the CLI reads it (owner's process of 2026-10-22). Found by P10_25: "yes" after "add 2 window at 2nd floor" was
		// answered "There is nothing to say yes to right now".
		if (PendingAssumed.open())
		{
			PendingAssumed = {};
			SaidKind = ESaidKind::Answered;
			OutReply = TEXT("Kept as NEXA made it.");
			History.record(TCHAR_TO_UTF8(*Words), {TCHAR_TO_UTF8(*OutReply)}, 0, false, true);
			NEXA_UE_LOG(Display, TEXT("NexaAssumptionKept: \"%s\""), *Words.Left(60));
			return false;
		}
		if (LastSuggestion.IsEmpty())
		{
			OutReply = TEXT("There is nothing to say yes to right now. Say what to make or change.");
			LastRefusalReply = OutReply;
			return false;
		}
		const FString Taken = LastSuggestion;
		PendingQuestion = {};   // the example answers the question whole; it is read as a sentence, not folded into one
		const double T0 = FPlatformTime::Seconds();
		const bool bDone = SayImpl(Taken, OutReply);
		OutReadNote = TEXT("Taking that as \"") + Taken + TEXT("\".");
		LastRefusalReply = bDone ? FString() : OutReply;
		LastAckMs = (FPlatformTime::Seconds() - T0) * 1000.0;
		NEXA_UE_LOG(Display, TEXT("NexaAck: %.1f ms from \"%s\" (taken as \"%s\") to the reply%s"), LastAckMs, *Words.Left(60), *Taken.Left(60), bDone ? TEXT("") : TEXT(" (a refusal)"));
		return bDone;
	}
	// N10: the acknowledgement, measured - from the sentence arriving to the reply standing (the programme's 200 ms)
	const double T0 = FPlatformTime::Seconds();
	// 2026-10-19 (owner's run 18:51): a phrase being taught, a phrase taught before, or the instruction inside a longer
	// sentence - decided before anything is read, by the one function the CLI also calls. A teaching is recognised before
	// "take back", so "take back means ... undo" teaches and takes nothing back.
	FString ToRead = Asked, ReadNote;   // what was said, without quotes around it or NEXA's name in front (2026-10-23)
	if (Understanding.IsValid() && Understanding->ok && !IsUnderstanding() && !Revisions.empty() && !Asked.StartsWith(TEXT("{")))
	{
		const bool bPerson = !GIsAutomationTesting && !nexa::application::AskDecider::recordingOff();
		if (!bTaughtLoaded)
		{
			bTaughtLoaded = true;
			TaughtFilePath = UTF8_TO_TCHAR(nexa::application::TaughtWords::defaultFile(std::filesystem::path(TCHAR_TO_UTF8(*FPaths::ProjectDir()))).string().c_str());
			if (bPerson) Taught.load(std::filesystem::path(TCHAR_TO_UTF8(*TaughtFilePath)));
		}
		const nexa::application::SentenceToRead R = nexa::application::sentenceToRead(Understanding->validated.graph, std::string(TCHAR_TO_UTF8(*Asked)), Taught, &LastBuiltSizes);
		if (R.teaching.is_teaching)
		{
			if (R.teaching.learned && bPerson) Taught.save(std::filesystem::path(TCHAR_TO_UTF8(*TaughtFilePath)));
			OutReply = UTF8_TO_TCHAR(R.teaching.reply.c_str());
			NEXA_UE_LOG(Display, TEXT("NexaTaught: \"%s\" -> \"%s\" (%s)"), UTF8_TO_TCHAR(R.teaching.phrase.c_str()), UTF8_TO_TCHAR(R.teaching.meaning.c_str()), R.teaching.learned ? TEXT("kept") : TEXT("not kept"));
			History.record(TCHAR_TO_UTF8(*Asked), {TCHAR_TO_UTF8(*OutReply)}, 0, false);
			LastRefusalReply = R.teaching.learned ? FString() : OutReply;
			return R.teaching.learned || R.teaching.reply.rfind("NEXA already", 0) == 0;
		}
		if (R.sentence != std::string(TCHAR_TO_UTF8(*Asked)))
		{
			ToRead = UTF8_TO_TCHAR(R.sentence.c_str()); ReadNote = UTF8_TO_TCHAR(R.note.c_str());
			NEXA_UE_LOG(Display, TEXT("NexaRead: \"%s\" read as \"%s\""), *Asked, *ToRead);
		}
	}
	const bool bOk = SayImpl(ToRead, OutReply);
	OutReadNote = ReadNote;
	LastRefusalReply = bOk ? FString() : OutReply;
	LastAckMs = (FPlatformTime::Seconds() - T0) * 1000.0;
	NEXA_UE_LOG(Display, TEXT("NexaAck: %.1f ms from \"%s\" to the reply%s"), LastAckMs, *Words.Left(60), bOk ? TEXT("") : TEXT(" (a refusal)"));
	return bOk;
}

bool UNexaProjectionSubsystem::SayImpl(const FString& Words, FString& OutReply)
{
	FString Trimmed = Words.TrimStartAndEnd();
	// quotation marks around a sentence are not part of it (2026-10-02: a sentence pasted in curly quotes was refused)
	auto IsQuote = [](TCHAR C) { return C == TEXT('"') || C == TEXT('\'') || C == 0x201C || C == 0x201D || C == 0x2018 || C == 0x2019; };
	while (Trimmed.Len() > 0 && IsQuote(Trimmed[0])) Trimmed.RemoveAt(0);
	while (Trimmed.Len() > 0 && IsQuote(Trimmed[Trimmed.Len() - 1])) Trimmed.RemoveAt(Trimmed.Len() - 1);
	Trimmed.TrimStartAndEndInline();
	if (Trimmed.IsEmpty()) { OutReply = TEXT("Say what you would like made or changed."); return false; }
	if (Trimmed.StartsWith(TEXT("{"))) return ApplyInstruction(Trimmed, OutReply);
	LastSuggestion.Empty();
	// While the model is still working, a sentence is not read as a change (2026-10-02: "make the walls bigger", typed
	// during a run, went past the understanding and scaled the pieces on screen). It is answered plainly, and "stop"
	// stops the run.
	if (IsUnderstanding())
	{
		if (Trimmed.Equals(TEXT("stop"), ESearchCase::IgnoreCase) || Trimmed.Equals(TEXT("stop."), ESearchCase::IgnoreCase))
		{
			CancelUnderstanding(TEXT("the person said stop"));
			OutReply = TEXT("Stopping. Nothing half-made reaches the world; what was understood so far stays on the card.");
			return true;
		}
		OutReply = FString::Printf(TEXT("I am still working on your last sentence, \"%s\". Wait for it to finish, or say stop."), *UnderstandingPrompt);
		return false;
	}
	// a kind word is answered in kind, not refused
	bool bGreeting = false, bFarewell = false;
	if (IsPleasantry(Trimmed, bGreeting, bFarewell, Understanding.IsValid() && Understanding->ok ? &Understanding->validated.graph : nullptr))
	{
		OutReply = bFarewell ? TEXT("Bye for now. Your work stays as it is.")
		         : bGreeting ? TEXT("Hello. Say what to make or change.")
		                     : TEXT("Thank you. Tell me what to change next, or click any part.");
		return true;
	}
	// N9: a request to SEE the thing over time ("show the home being built from foundation to roof") plays its build;
	// read before the readers of changes, so no part word in it is taken as a change
	if (nexa::intent::playRequest(std::string(TCHAR_TO_UTF8(*Trimmed)))) { SaidKind = ESaidKind::View; return PlayConstruction(OutReply); }
	// inside the home (2026-10-27): a request to see INSIDE ("show inside", "see through the walls") or the outside again
	// ("real view") is a view, never a change; read before the readers of changes, so no part word in it is taken as one
	if (const int View = nexa::intent::insideViewRequest(std::string(TCHAR_TO_UTF8(*Trimmed))); View != 0)
	{
		if (!Kernel || Kernel->view().entities().empty()) { OutReply = TEXT("There is nothing on screen to look inside yet. Say what to make first."); return false; }
		SaidKind = ESaidKind::View;
		SetSeeInside(View > 0);
		if (View > 0)
		{
			const int32 Glass = GlassPieces(), Lifted = LiftedPieces(), Services = ServicePieces();
			OutReply = Glass + Lifted > 0 ? FString::Printf(TEXT("Looking inside: the roof and the floors are lifted away (%d pieces), the walls nearest you are glass (%d), the walls behind the rooms stay solid, and %d pieces of water, drains and wiring show their flow. Turn the home to look into any room; say \"real view\" to see it from outside again."), Lifted, Glass, Services)
			         : ANexaEntityActor::GlassMaterialAvailable() ? TEXT("Looking inside, but nothing here is a shell to see through yet.")
			         : TEXT("NEXA cannot make the shell glass in this build: its see-through material is missing. The inside is still there to select.");
		}
		else OutReply = TEXT("Back to the real view: the walls, floors and roof are solid again.");
		NEXA_UE_LOG(Display, TEXT("NexaView: %s -> %s"), *Trimmed, *OutReply);
		History.record(TCHAR_TO_UTF8(*Trimmed), {TCHAR_TO_UTF8(*OutReply)}, 0, false);
		return true;
	}
	// "make this taller", "make it flat" with a part selected are about that part (owner's review, 2026-10-02): its
	// name takes the place of the pointing word, and the sentence is read as if it had been said that way. A counted
	// part's copies are that one part, so a change to one is a change to all of them, and the reply says so.
	FString CopiesNote;
	if (SelectedId != 0 && Understanding.IsValid() && Understanding->ok)
	{
		const nexa::intent::ModificationIntent M = nexa::intent::ModificationInterpreter::read(std::string(TCHAR_TO_UTF8(*Trimmed)));
		const FString Part = UnderstoodPartOf(SelectedId);
		if (M.understood && M.target_is_whole && !Part.IsEmpty() && (M.verb == "resize" || M.verb == "reshape" || M.verb == "material" || M.verb == "colour"))
		{
			TArray<FString> Parts; Trimmed.ParseIntoArrayWS(Parts);
			for (int32 n = 1; n < Parts.Num(); ++n)
			{
				const FString W = Parts[n].ToLower();
				if (W == TEXT("it") || W == TEXT("this") || W == TEXT("that")) { Parts[n] = TEXT("the ") + Part; break; }
			}
			const FString Said = FString::Join(Parts, TEXT(" "));
			if (Said != Trimmed) { NEXA_UE_LOG(Display, TEXT("NexaSay: \"%s\" is about the selected %s: read as \"%s\""), *Trimmed, *Part, *Said); Trimmed = Said; }
			if (const nexa::knowledge::PhysicalPart* Rec = UnderstoodPartRecordOf(SelectedId); Rec && Rec->count > 1)
				CopiesNote = FString::Printf(TEXT(" All %d %s are one part, so they all change together."), Rec->count,
					UTF8_TO_TCHAR(nexa::application::amendment_detail::plural(Rec->name).c_str()));
		}
	}
	LastCopiesNote = CopiesNote;   // the contract says it under Requested
	// Owner ruling 2026-09-27: a sentence about a part NEXA understood changes the UNDERSTANDING - a size or a shape,
	// stated by the person, with provenance - and the thing is planned and built again from it. Only a sentence that
	// is not about the understanding (a colour, a view, a part of a template world) goes to the world-level conversation.
	if (Understanding.IsValid() && Understanding->ok && !IsUnderstanding())
	{
		// "take that back" / "put that back" about the understood thing: the same as the Take back and Put back buttons
		// (N8 step 3) - the last sentence's whole change, and what NEXA understood before it
		if (!Revisions.empty())
		{
			const nexa::intent::ModificationIntent H = nexa::intent::ModificationInterpreter::read(std::string(TCHAR_TO_UTF8(*Trimmed)));
			if (H.understood && (H.verb == "undo" || H.verb == "redo"))
			{
				// nothing is recorded here: a new entry would drop what was taken back and can still be put back
				return H.verb == "redo" ? RedoInstruction(OutReply) : UndoInstruction(OutReply);
			}
			// "what would change if I make the first floor taller?": answered from a copy; nothing changes (step 4)
			if (const std::string Asked = nexa::intent::hypotheticalChange(std::string(TCHAR_TO_UTF8(*Trimmed))); !Asked.empty())
				return AnswerWhatWouldChange(UTF8_TO_TCHAR(Asked.c_str()), OutReply);
		}
		// What NEXA assumed in the last change instead of asking (owner's process of 2026-10-22: never ask first - assume,
		// build, say why), changed by these words: "first floor, back" after "add 2 windows" takes that change back and
		// makes it again where they said; "yes" keeps it; anything else is a sentence of its own and the assumption stands
		if (PendingAssumed.open())
		{
			const nexa::application::PendingAsk Was = PendingAssumed;
			PendingAssumed = {};
			const std::string Said = std::string(TCHAR_TO_UTF8(*Trimmed));
			if (nexa::application::asking::isAssent(nexa::application::asking::wordsOf(nexa::application::asking::foldWords(Said))))
			{
				SaidKind = ESaidKind::Answered;
				OutReply = TEXT("Kept as NEXA made it.");
				History.record(Said, {TCHAR_TO_UTF8(*OutReply)}, 0, false, true);
				return false;
			}
			std::string Found;
			const std::string Again = nexa::application::answerAsk(Was, Said, &Found);
			FString Back;
			if (!Again.empty() && UndoInstruction(Back))
			{
				NEXA_UE_LOG(Display, TEXT("NexaAssumptionChanged: \"%s\" read as \"%s\" (%s) instead of what NEXA assumed for \"%s\""), *Trimmed, UTF8_TO_TCHAR(Again.c_str()), UTF8_TO_TCHAR(Found.c_str()), UTF8_TO_TCHAR(Was.sentence.c_str()));
				Trimmed = UTF8_TO_TCHAR(Again.c_str());
			}
		}
		// ASK-NOT-GUESS: NEXA asked which floor and which side; the person's next words are read as that answer first
		// ("first floor, back" -> "add 2 windows on the First Floor at the back"); words that answer nothing of it are a
		// sentence of their own and the question is dropped - one question at a time, never a stale one
		if (PendingQuestion.open())
		{
			std::string Found;
			const std::string Completed = nexa::application::answerAsk(PendingQuestion, std::string(TCHAR_TO_UTF8(*Trimmed)), &Found);
			const FString Asked = UTF8_TO_TCHAR(PendingQuestion.sentence.c_str());
			PendingQuestion = {};
			// answered: the ask was right; dropped for another sentence: nothing is known of what the person wanted, no example
			for (FAddSeen& Seen : AddsSeen) if (Seen.Sentence == Asked) { if (Completed.empty()) Seen.bSettled = true; else RecordAdd(Seen, nexa::application::Decision::Ask, TEXT("answered")); }
			if (!Completed.empty())
			{
				NEXA_UE_LOG(Display, TEXT("NexaAskAnswered: \"%s\" read as \"%s\" (%s) for \"%s\""), *Trimmed, UTF8_TO_TCHAR(Completed.c_str()), UTF8_TO_TCHAR(Found.c_str()), *Asked);
				Trimmed = UTF8_TO_TCHAR(Completed.c_str());
			}
			else NEXA_UE_LOG(Display, TEXT("NexaAskDropped: \"%s\" answers nothing of \"%s\"; read as a sentence of its own"), *Trimmed, *Asked);
		}
		nexa::knowledge::PhysicalGraph Trial = Understanding->validated.graph;
		// the sizes on screen now are what a relative change starts from when the understanding holds none (2026-10-02)
		const nexa::application::Amendment A = nexa::application::amendUnderstanding(Trial, std::string(TCHAR_TO_UTF8(*Trimmed)), &LastBuiltSizes);
		LastAmendment = A; bHasAmendment = true;   // for the contract: what the sentence was read to mean
		// a question, or a part's name alone: answered from what NEXA knows; nothing changes, and the part asked about
		// is selected, so its card is beside the answer (2026-10-02: "there are six windows?" took a window away)
		if (!A.answer.empty())
		{
			SaidKind = ESaidKind::Answered;
			OutReply = UTF8_TO_TCHAR(A.answer.c_str());
			LastSuggestion = UTF8_TO_TCHAR(A.suggestion.c_str());
			if (const uint64 Asked = EntityOfPart(UTF8_TO_TCHAR(A.part_id.c_str()))) Select(Asked);
			NEXA_UE_LOG(Display, TEXT("NexaAnswer: \"%s\" -> %s"), *Trimmed, *OutReply);
			return true;
		}
		if (A.applied)
		{
			const nexa::knowledge::ValidatedPhysicalGraph Before = Understanding->validated;
			nexa::knowledge::ValidatedPhysicalGraph Changed = Before; Changed.graph = Trial;
			Understanding->validated = nexa::application::WorldPlanningService::revalidate(Changed);
			if (Before.assessment.degraded) Understanding->validated.markDegraded(Before.original_diagnostics, Before.removed_information);
			Understanding->narrative.push_back("amended: " + std::string(TCHAR_TO_UTF8(*Trimmed)));
			// N8: the change reaches the standing home as the difference between its plan and the new one - the pieces
			// that did not change are the same entities, so the selection, the camera and "only this" stay by themselves.
			// When that is not possible (nothing stands yet, a sketch is on screen, or the new plan is refused), the
			// amended thing is drawn as a preview and judged as a final build, as in N7: a refused final keeps the preview
			// on screen and says why, and what the person had selected is found again by name.
			if (A.has_reading)
			{
				NEXA_UE_LOG(Display, TEXT("NexaDecide: %s for \"%s\" - %s"), UTF8_TO_TCHAR(nexa::application::name(A.decision.decision)), *Trimmed, UTF8_TO_TCHAR(A.decision.why.c_str()));
				AddsSeen.Add({Trimmed, A.reading, A.decision.decision, false});
			}
			const int32 RevisionBeforeFinal = BuildRevision;
			const bool bByDiff = ChangeByDiff(Trimmed);
			// a part taken away that the home cannot be built without (2026-10-19), or a change whose plan was refused - it
			// does not fit, it cannot stand (2026-10-21: "add 50 windows on the first floor at the front"): the
			// understanding goes back as it was and the reason is said in plain words, with the number that does fit
			// offered, never a sketch with the solver's words as questions
			const bool bRemoval = A.measure == "removed" || A.measure == "taken";
			if (!bByDiff && !LastChangeRefusal.IsEmpty() && (bRemoval || bLastChangePlanRefused))
			{
				SaidKind = ESaidKind::Refused;
				Understanding->validated = Before;
				if (!Understanding->narrative.empty()) Understanding->narrative.pop_back();
				OutReply = bRemoval ? TEXT("NEXA cannot take that away: ") + LastChangeRefusal + TEXT(" Nothing has changed.")
				         : !LastChangeRefusalWords.IsEmpty() ? LastChangeRefusalWords : TEXT("NEXA could not build that, so nothing has changed: ") + LastChangeRefusal;
				if (!bRemoval) LastSuggestion = LastChangeOffer;   // "yes" or the button says the sentence that fits
				// nothing was built, so the add says nothing about asking or acting: no example is kept of it
				for (int32 I = AddsSeen.Num() - 1; I >= 0; --I) if (AddsSeen[I].Sentence == Trimmed && !AddsSeen[I].bSettled) { AddsSeen[I].bSettled = true; break; }   // this sentence's own add only
				History.record(TCHAR_TO_UTF8(*Trimmed), {TCHAR_TO_UTF8(*OutReply)}, 0, false, true);
				return false;
			}
			if (!bByDiff)
			{
				KeepSelectionThroughRebuild();
				bWorldIsPreview = true;
				BuildFromUnderstanding(true);
				BuildFromUnderstanding(false);
			}
			FString Reply;
			for (const auto& L : A.explanation) { Reply += UTF8_TO_TCHAR(L.c_str()); Reply += TEXT(" "); }
			if (!CopiesNote.IsEmpty()) { Reply += CopiesNote.TrimStart(); Reply += TEXT(" "); }
			// the person hears what happened to the thing, not only to what NEXA knows (2026-10-02, C1-W5-QA): built again,
			// with its pieces, or not built and where the open questions are
			if (!LastRefusal.IsEmpty())
				Reply += Questions.Num() == 1 ? TEXT("Still not built; one question is still open.")
				       : Questions.Num() > 1 ? FString::Printf(TEXT("Still not built; %d questions are still open."), Questions.Num())
				       : TEXT("Still not built; the reason stands.");
			else if (bByDiff) Reply += LastChangeWords;   // N8 step 4: what the change did, by part and floor; nothing else changed
			else if (BuildRevision != RevisionBeforeFinal && LastBuildEntities > 0) Reply += FString::Printf(TEXT("Built again: %d pieces you can select and change."), LastBuildEntities);
			SaidKind = !LastRefusal.IsEmpty() ? ESaidKind::NotBuilt : bByDiff ? ESaidKind::Changed : ESaidKind::Rebuilt;
			OutReply = Reply;
			History.record(TCHAR_TO_UTF8(*Trimmed), A.explanation, Kernel ? Kernel->generation() : 0, true);
			const FString Dir = FPaths::ProjectSavedDir() / TEXT("understandings");
			IFileManager::Get().MakeDirectory(*Dir, true);
			SaveUnderstanding(Dir / TEXT("last.json"));
			if (A.assumed.open()) { PendingAssumed = A.assumed; NEXA_UE_LOG(Display, TEXT("NexaAssumed: \"%s\" - NEXA chose %s; the next words can change it"), *Trimmed, UTF8_TO_TCHAR(A.assumed.what().c_str())); }
			return true;
		}
		// understood, refused for a reason the person should hear (which measure, no size known yet, which part) -
		// unless the sentence was simply not about the understanding, which the world-level conversation may still take
		// A sentence that states a relation is always about the understanding: its refusal (which part, which one of
		// several) is the answer. It must never fall through to the world-level conversation, which on 2026-10-01 replied
		// 'I do not know the word "the" as something to do' to "the staircase connects the ground floor and the first floor".
		// The same holds for a sentence that adds or counts something, or says where a part is or what it is ("add four
		// windows in the walls", "the door is in the walls"): reply_is_final.
		if (A.understood && (A.reply_is_final || !A.relation.empty() || (A.problem.find("nothing in the understanding is called") == std::string::npos
		    && A.problem.find("changes how the thing is shown") == std::string::npos)))
		{
			LastSuggestion = UTF8_TO_TCHAR(A.suggestion.c_str());   // "make the Roof flat" for "make the roop flat"; the panel offers it as a button
			SaidKind = ESaidKind::Refused;
			OutReply = UTF8_TO_TCHAR(A.problem.c_str());
			if (A.has_reading) NEXA_UE_LOG(Display, TEXT("NexaDecide: %s for \"%s\" - %s"), UTF8_TO_TCHAR(nexa::application::name(A.decision.decision)), *Trimmed, UTF8_TO_TCHAR(A.decision.why.c_str()));
			if (A.ask.open())
			{
				PendingQuestion = A.ask;
				if (A.has_reading) AddsSeen.Add({Trimmed, A.reading, A.decision.decision, false});
				NEXA_UE_LOG(Display, TEXT("NexaAsk: \"%s\" needs %s; offered \"%s\""), *Trimmed, UTF8_TO_TCHAR(A.ask.what().c_str()), UTF8_TO_TCHAR(A.ask.example.c_str()));
			}
			History.record(TCHAR_TO_UTF8(*Trimmed), {TCHAR_TO_UTF8(*OutReply)}, 0, false, true);
			return false;
		}
	}
	// then: is this a change to what exists?
	if (Kernel && !Kernel->view().entities().empty())
	{
		nexa::interaction::Conversation Talk(Kernel->view());
		auto Out = Talk.say(std::string(TCHAR_TO_UTF8(*Trimmed)));
		if (Out.understood)
		{
			FString Reply;
			for (const auto& L : Out.explanation) { Reply += UTF8_TO_TCHAR(L.c_str()); Reply += TEXT(" "); }
			// a question about what is here: answered, nothing changes
			if (Out.answer)
			{
				OutReply = Reply.IsEmpty() ? TEXT("I have no answer to that.") : Reply;
				History.record(TCHAR_TO_UTF8(*Trimmed), Out.explanation, 0, false);
				return true;
			}
			// taking a change back, or putting it back: the history here is the application's own
			if (Out.proposal.ok && Out.proposal.history.present)
			{
				FString Done;
				const bool Ok = Out.proposal.history.redo ? RedoInstruction(Done) : UndoInstruction(Done);
				RebuildProjection();
				OutReply = Done;
				return Ok;
			}
			if (!Out.proposal.ok)
			{
				// "Make me a wooden stool" reads as an instruction to change a part called "me a wooden stool", and
				// with a world already loaded the conversation claims it and fails on the missing target. A sentence
				// that names something not here is far more likely to be a request to make it, so try that before
				// refusing. The planner is the judge: if nothing can be made of the sentence, the original problem
				// stands, and an ordinary failed edit such as "make the seat wider" still reports the missing seat.
				if (Out.proposal.error_code == "TARGET_NOT_FOUND")
				{
					FString CreateReply; bool bStands = false;
					if (BeginCreation(Trimmed, CreateReply, &bStands)) { OutReply = CreateReply; return true; }
					if (bStands) { OutReply = CreateReply; History.record(TCHAR_TO_UTF8(*Trimmed), {TCHAR_TO_UTF8(*OutReply)}, 0, false, true); return false; }
				}
				OutReply = UTF8_TO_TCHAR(Out.problem.c_str());
				History.record(TCHAR_TO_UTF8(*Trimmed), {TCHAR_TO_UTF8(*OutReply)}, 0, false, true);
				return false;
			}
			if (Out.proposal.view.present)
			{
				if (Out.proposal.view.isolate) Isolate(Out.proposal.view.entity);
				else if (Out.proposal.view.hide) Hide(Out.proposal.view.entity);
				else ClearIsolation();
				OutReply = Reply.IsEmpty() ? TEXT("Done.") : Reply;
				History.record(TCHAR_TO_UTF8(*Trimmed), Out.explanation, 0, false);
				return true;
			}
			auto Applied = Kernel->submit(Out.proposal.changes);
			if (!Applied.ok())
			{
				OutReply = FString::Printf(TEXT("I could not make that change: %s"), UTF8_TO_TCHAR(Applied.error().detail.c_str()));
				History.record(TCHAR_TO_UTF8(*Trimmed), {TCHAR_TO_UTF8(*OutReply)}, 0, false, true);
				return false;
			}
			History.record(TCHAR_TO_UTF8(*Trimmed), Out.explanation, Applied.value().transaction_number, true);
			SaidKind = ESaidKind::Changed;
			OutReply = Reply.IsEmpty() ? TEXT("Done.") : Reply;
			return true;
		}
		// not a change: perhaps a request to make something new
		FString CreateReply; bool bStands = false;
		if (BeginCreation(Trimmed, CreateReply, &bStands)) { OutReply = CreateReply; return true; }
		OutReply = bStands ? CreateReply : UTF8_TO_TCHAR(Out.problem.c_str());   // the creation path's own answer stands when it is the honest one (2026-10-14)
		if (!OutReply.EndsWith(TEXT("."))) OutReply += TEXT(".");
		History.record(TCHAR_TO_UTF8(*Trimmed), {TCHAR_TO_UTF8(*OutReply)}, 0, false, true);
		return false;
	}
	if (BeginCreation(Trimmed, OutReply)) return true;
	History.record(TCHAR_TO_UTF8(*Trimmed), {TCHAR_TO_UTF8(*OutReply)}, 0, false, true);
	return false;
}

void UNexaProjectionSubsystem::Hide(uint64 Entity) { Hidden.Add(Entity); RefreshIsolation(); }

// ---------------- inside the home (2026-10-27): the see-inside view

void UNexaProjectionSubsystem::SetSeeInside(bool bOn)
{
	bSeeInside = bOn;
	if (bOn) UpdateViewPoint(true);   // the pieces know where the viewer is before they decide what is glass
	for (auto& Pair : Actors) if (Pair.Value) Pair.Value->SetSeeInside(bOn);
	NEXA_UE_LOG(Display, TEXT("NexaView: see inside %s over %d actors (%d glass, %d lifted away, %d services) from (%.0f, %.0f, %.0f) cm"), bOn ? TEXT("ON") : TEXT("OFF"), Actors.Num(), GlassPieces(), LiftedPieces(), ServicePieces(), LastViewPointCm.X, LastViewPointCm.Y, LastViewPointCm.Z);
}

// The viewer's place (the second pass, 2026-10-28): the camera's when there is one; else a fixed point above the
// south-west corner of everything on screen, so a world with no camera (the tests) still sees the rule at work and
// from a known side. Pushed to the pieces only when it has moved more than a centimetre: one dot product per
// envelope piece then, nothing otherwise.
void UNexaProjectionSubsystem::UpdateViewPoint(bool bForce)
{
	FVector P = LastViewPointCm;
	if (!bViewPointPinned)
	{
		bool FromCamera = false;
		if (UWorld* W = GetWorld())
			if (APlayerController* PC = W->GetFirstPlayerController())
				if (PC->PlayerCameraManager) { P = PC->PlayerCameraManager->GetCameraLocation(); FromCamera = true; }
		if (!FromCamera)
		{
			FBox All(ForceInit);
			for (const auto& Pair : Actors) if (Pair.Value) All += Pair.Value->GetActorLocation();
			const FVector C = All.IsValid ? All.GetCenter() : FVector::ZeroVector, E = All.IsValid ? All.GetExtent() : FVector(500.f);
			P = C + FVector(-E.X - 300.f, -E.Y - 300.f, E.Z + 300.f);
		}
	}
	if (!bForce && bViewPointKnown && FVector::DistSquared(P, LastViewPointCm) < 1.0) return;
	LastViewPointCm = P; bViewPointKnown = true;
	for (auto& Pair : Actors) if (Pair.Value) Pair.Value->SetViewPoint(P);
}

void UNexaProjectionSubsystem::SetViewPoint(const FVector& PointCm, bool bPin)
{
	bViewPointPinned = bPin; LastViewPointCm = PointCm; bViewPointKnown = true;
	for (auto& Pair : Actors) if (Pair.Value) Pair.Value->SetViewPoint(PointCm);
}

int32 UNexaProjectionSubsystem::GlassPieces() const
{
	int32 N = 0;
	for (const auto& Pair : Actors) if (Pair.Value && Pair.Value->UsingGlass()) ++N;
	return N;
}

int32 UNexaProjectionSubsystem::LiftedPieces() const
{
	int32 N = 0;
	for (const auto& Pair : Actors) if (Pair.Value && Pair.Value->LiftedByView()) ++N;
	return N;
}

int32 UNexaProjectionSubsystem::ServicePieces() const
{
	int32 N = 0;
	for (const auto& Pair : Actors) if (Pair.Value && Pair.Value->IsService()) ++N;
	return N;
}

// ---------------- Phase 10: explode, search, inspection, history, progress

void UNexaProjectionSubsystem::SetExplode(float Factor)
{
	Explode = FMath::Max(0.f, Factor);
	ActorsAtExplode = Actors.Num();
	if (!Kernel) return;
	const auto offsets = nexa::interaction::explodeOffsets(Kernel->view(), Explode);
	for (auto& Pair : Actors)
	{
		if (!Pair.Value) continue;
		FVector Offset = FVector::ZeroVector;
		auto found = offsets.find(Pair.Key);
		if (found != offsets.end())
			Offset = FVector(found->second.x * NexaRender::kMetresToCm, found->second.y * NexaRender::kMetresToCm, found->second.z * NexaRender::kMetresToCm);
		Pair.Value->SetExplodeOffset(Offset);
	}
}

TArray<UNexaProjectionSubsystem::FFound> UNexaProjectionSubsystem::Search(const FString& Query, int32 Limit) const
{
	TArray<FFound> Out;
	if (!Kernel) return Out;
	for (const auto& hit : nexa::interaction::search(Kernel->view(), TCHAR_TO_UTF8(*Query), static_cast<std::size_t>(FMath::Max(1, Limit))))
		Out.Add({hit.entity, UTF8_TO_TCHAR(hit.name.c_str()), UTF8_TO_TCHAR(hit.kind.c_str()), hit.score});
	return Out;
}

FString UNexaProjectionSubsystem::Inspect(uint64 Entity, bool bTechnical) const
{
	if (!Kernel) return FString();
	auto report = nexa::interaction::inspect(Kernel->view(), Entity,
		bTechnical ? nexa::interaction::Detail::Technical : nexa::interaction::Detail::Simple);
	if (!report.found) return FString();
	FString Out;
	for (const auto& line : report.lines) { Out += UTF8_TO_TCHAR(line.c_str()); Out += TEXT("\n"); }
	return Out;
}

TArray<UNexaProjectionSubsystem::FInventoryRow> UNexaProjectionSubsystem::Inventory() const
{
	TArray<FInventoryRow> Out;
	if (!Kernel) return Out;
	for (const auto& entry : nexa::interaction::inventory(Kernel->view()))
		Out.Add({UTF8_TO_TCHAR(entry.kind.c_str()), static_cast<int32>(entry.count), entry.examples.empty() ? 0 : entry.examples.front()});
	return Out;
}

int32 UNexaProjectionSubsystem::CreationStagesDone() const
{
	return Creation ? static_cast<int32>(Creation->State.next_stage) : -1;
}

int32 UNexaProjectionSubsystem::CreationStagesTotal() const
{
	return static_cast<int32>(nexa::creation::allStages().size());
}

FString UNexaProjectionSubsystem::ProgressLine() const
{
	if (!Kernel) return TEXT("Say what you would like made.");
	nexa::interaction::CreationProgress progress;
	progress.parts_so_far = Kernel->view().entities().size();
	progress.work_pending = Kernel->pendingJobs() + static_cast<std::size_t>(PendingSpawns() + PendingRefinements());
	if (Creation)
	{
		progress.stages_total = nexa::creation::allStages().size();
		progress.stages_done = Creation->State.next_stage;
		progress.stage = progress.stages_done < progress.stages_total ? nexa::creation::stageName(nexa::creation::allStages()[progress.stages_done]) : "detail";
		return UTF8_TO_TCHAR(progress.line().c_str());
	}
	if (progress.work_pending == 0) { progress.finished = true; return UTF8_TO_TCHAR(progress.line().c_str()); }
	progress.stage = PendingSpawns() > 0 ? "parts" : "detail";
	progress.stages_total = 9;
	progress.stages_done = PendingSpawns() > 0 ? 3 : 8;
	return UTF8_TO_TCHAR(progress.line().c_str());
}

bool UNexaProjectionSubsystem::ApplyInstruction(const FString& Words, FString& OutReply)
{
	if (!Kernel) { OutReply = TEXT("There is nothing loaded to change."); return false; }
	const FString Trimmed = Words.TrimStartAndEnd();
	if (Trimmed.IsEmpty()) { OutReply = TEXT("Type what you would like changed."); return false; }
	if (!Trimmed.StartsWith(TEXT("{"))) return Say(Trimmed, OutReply);
	nexa::interaction::ModificationRequest request;
	try {
		request = nexa::interaction::ModificationRequest::fromJson(nexa::foundation::Json::parse(TCHAR_TO_UTF8(*Trimmed)));
	} catch (const std::exception& e) {
		OutReply = FString::Printf(TEXT("I could not read that instruction: %s"), UTF8_TO_TCHAR(e.what()));
		History.record(TCHAR_TO_UTF8(*Trimmed), {TCHAR_TO_UTF8(*OutReply)}, 0, false, true);
		return false;
	}
	nexa::interaction::ModificationEngine engine(Kernel->view());
	auto proposal = engine.propose(request);
	FString Reply;
	for (const auto& line : proposal.explanation) { Reply += UTF8_TO_TCHAR(line.c_str()); Reply += TEXT(" "); }
	if (!proposal.ok)
	{
		OutReply = FString::Printf(TEXT("I did not do that: %s. %s"), UTF8_TO_TCHAR(proposal.error_code.c_str()), UTF8_TO_TCHAR(proposal.detail.c_str()));
		History.record(TCHAR_TO_UTF8(*Trimmed), {TCHAR_TO_UTF8(*OutReply)}, 0, false, true);
		return false;
	}
	if (proposal.view.present)
	{
		if (proposal.view.isolate) Isolate(proposal.view.entity); else ClearIsolation();
		OutReply = Reply.IsEmpty() ? TEXT("Done.") : Reply;
		History.record(TCHAR_TO_UTF8(*Trimmed), proposal.explanation, 0, false);
		return true;
	}
	auto applied = Kernel->submit(proposal.changes);
	if (!applied.ok())
	{
		OutReply = FString::Printf(TEXT("I could not make that change: %s"), UTF8_TO_TCHAR(applied.error().detail.c_str()));
		History.record(TCHAR_TO_UTF8(*Trimmed), {TCHAR_TO_UTF8(*OutReply)}, 0, false, true);
		return false;
	}
	History.record(TCHAR_TO_UTF8(*Trimmed), proposal.explanation, applied.value().transaction_number, true);
	OutReply = Reply.IsEmpty() ? TEXT("Done.") : Reply;
	return true;
}

bool UNexaProjectionSubsystem::UndoInstruction(FString& OutReply)
{
	// N8 step 3: a sentence NEXA applied to the understood thing is taken back whole - all the transactions of its change,
	// and what NEXA understood before it - when it is the newest thing changed. A change made on the world itself after
	// it (a colour) is newer, and goes first, as before. The move is the same function the CLI runs (2026-10-14).
	if (Kernel && !Revisions.empty())
	{
		FCreation::FSink World; World.Kernel = Kernel;
		const nexa::application::RevisionMove Moved = nexa::application::undoRevision(Revisions, World);
		if (Moved.moved())
		{
			AdoptCurrentRevision(); History.markUndone(); SaidKind = ESaidKind::TakenBack;
			OutReply = UTF8_TO_TCHAR(nexa::application::takenBackWords(Moved.sentence).c_str());
			NEXA_UE_LOG(Display, TEXT("NexaTakeBack: \"%s\" taken back - %d transactions undone as one; revision %d of %d"), UTF8_TO_TCHAR(Moved.sentence.c_str()), (int32)Moved.transactions, (int32)Revisions.cursor() + 1, (int32)Revisions.size());
			for (FAddSeen& Seen : AddsSeen) if (Seen.Sentence == UTF8_TO_TCHAR(Moved.sentence.c_str())) RecordAdd(Seen, nexa::application::Decision::Ask, TEXT("taken back"));
			NEXA_UE_LOG(Display, TEXT("NexaWorld: hash %llu, %d pieces, revision %d of %d, after taking back"), (unsigned long long)ContentHash(), EntityCount(), (int32)Revisions.cursor() + 1, (int32)Revisions.size());
			return true;
		}
		if (Moved.result == nexa::application::RevisionMove::Result::NothingToMove) { OutReply = TEXT("There is nothing to take back."); return false; }
		if (Moved.result == nexa::application::RevisionMove::Result::CouldNotMove)
		{
			NEXA_UE_LOG(Warning, TEXT("NexaTakeBack: the transactions of \"%s\" are not the newest on the log; nothing was taken back"), UTF8_TO_TCHAR(Moved.sentence.c_str()));
			OutReply = TEXT("NEXA could not take that back: something else was changed after it."); return false;
		}
		// NotNewest: something was changed on the world itself after the sentence; that goes first, below
	}
	if (!Kernel || !Kernel->undo()) { OutReply = TEXT("There is nothing to take back."); return false; }
	History.markUndone(); SaidKind = ESaidKind::TakenBack;
	OutReply = TEXT("Taken back.");
	return true;
}

bool UNexaProjectionSubsystem::RedoInstruction(FString& OutReply)
{
	// N8 step 3: the sentence taken back last is put back whole, when its transactions are the next to redo (the same
	// function the CLI runs, 2026-10-14); otherwise the world's own redo, as before
	if (Kernel && !Revisions.empty())
	{
		FCreation::FSink World; World.Kernel = Kernel;
		const nexa::application::RevisionMove Moved = nexa::application::redoRevision(Revisions, World);
		if (Moved.moved())
		{
			AdoptCurrentRevision(); History.markRedone(); SaidKind = ESaidKind::PutBack;
			OutReply = UTF8_TO_TCHAR(nexa::application::putBackWords(Moved.sentence).c_str());
			NEXA_UE_LOG(Display, TEXT("NexaPutBack: \"%s\" put back - %d transactions redone as one"), UTF8_TO_TCHAR(Moved.sentence.c_str()), (int32)Moved.transactions);
			NEXA_UE_LOG(Display, TEXT("NexaWorld: hash %llu, %d pieces, revision %d of %d, after putting back"), (unsigned long long)ContentHash(), EntityCount(), (int32)Revisions.cursor() + 1, (int32)Revisions.size());
			return true;
		}
	}
	if (!Kernel || !Kernel->redo()) { OutReply = TEXT("There is nothing to put back."); return false; }
	History.markRedone(); SaidKind = ESaidKind::PutBack;
	OutReply = TEXT("Put back.");
	return true;
}

TArray<FString> UNexaProjectionSubsystem::HistoryLines() const
{
	TArray<FString> Out;
	for (const auto& line : History.asLines()) Out.Add(UTF8_TO_TCHAR(line.c_str()));
	return Out;
}

TArray<FString> UNexaProjectionSubsystem::DoneLines() const
{
	TArray<FString> Out;
	for (const auto& line : History.doneLines()) Out.Add(UTF8_TO_TCHAR(line.c_str()));
	return Out;
}

int32 UNexaProjectionSubsystem::CoarseCount() const
{
	int32 N = 0; for (const auto& Pair : Actors) if (Pair.Value && Pair.Value->bCoarse) N++; return N;
}

ANexaEntityActor* UNexaProjectionSubsystem::ActorFor(uint64 Entity) const
{
	ANexaEntityActor* const* Found = Actors.Find(Entity); return Found ? *Found : nullptr;
}

uint64 UNexaProjectionSubsystem::EntityFor(const AActor* Actor) const
{
	const ANexaEntityActor* E = Cast<ANexaEntityActor>(Actor); return E ? E->EntityId : 0;
}

TArray<uint64> UNexaProjectionSubsystem::ProjectedEntities() const
{
	TArray<uint64> Out; Actors.GetKeys(Out); return Out;
}

// ---------------- time

void UNexaProjectionSubsystem::SetTime(double T) { if (Kernel) { Kernel->clock().seek(T); ApplyDynamicState(); } }

// N9: the construction stage the time is in, from the world's own named states (the whole thing's, not one part's)
FString UNexaProjectionSubsystem::StageNameAt(double T) const
{
	if (!Kernel) return FString();
	FString Name;
	for (const auto& S : nexa::behaviour::namedStates(Kernel->view())) if (S.t <= T + 1e-9 && S.target == nexa::foundation::kNoId) Name = UTF8_TO_TCHAR(S.name.c_str());
	return Name;
}

// N9: a thing built in stages stands whole once built or changed; the clock rests at the end, so what the person sees
// is the finished thing, and "show it being built" starts from the beginning
void UNexaProjectionSubsystem::RestAtTheEndOfTheBuild()
{
	if (!Kernel) return;
	bool bBuilt = false;
	for (const auto& K : Kernel->view().timeline().keys) if (K.var == "built") { bBuilt = true; break; }
	if (!bBuilt) return;
	const double D = Kernel->view().timeline().duration_s;
	Kernel->clock().setDuration(D);
	Kernel->clock().pause();
	Kernel->clock().seek(D);
	ApplyDynamicState();
}

// N9: "show the home being built from foundation to roof": the build plays from the start, and the reply says the
// stages and the span from the world's own named states - nothing of the thing is named in the code
bool UNexaProjectionSubsystem::PlayConstruction(FString& OutReply)
{
	// plain answers for the three ways there is nothing to play (owner's run of 2026-10-19: a sentence must say what it found)
	if (!Kernel || EntityCount() == 0)
	{
		OutReply = IsCreating() ? TEXT("It is still being built. Once it stands, say this again and the build plays from the start.")
		                        : TEXT("Nothing is built yet, so there is nothing to play. Say what to make first.");
		return false;
	}
	if (IsCreating())
	{
		OutReply = TEXT("It is still being built. Once it stands, say this again and the build plays from the start.");
		return false;
	}
	if (!nexa::creation::hasConstructionStory(Kernel->view()))
	{
		OutReply = TEXT("This has no story over time yet: nothing in it moves, and it is not built in stages.");
		return false;
	}
	FString Names; int32 Stages = 0;
	for (const auto& St : nexa::behaviour::namedStates(Kernel->view()))
	{
		if (St.target != nexa::foundation::kNoId || St.name == "site") continue;
		++Stages; if (!Names.IsEmpty()) Names += TEXT(", "); Names += UTF8_TO_TCHAR(St.name.c_str());
	}
	const FString Thing = HasUnderstanding() ? FString(UTF8_TO_TCHAR(Understanding->validated.graph.subject.c_str())) : FString(TEXT("thing"));
	Kernel->clock().setDuration(Kernel->view().timeline().duration_s);
	SetTime(0.0); Play();
	OutReply = Stages > 0 ? FString::Printf(TEXT("Playing: the %s built in %d stages over %s: %s. Move the timeline to look at any moment."), *Thing, Stages, *PlainDuration(GetDuration()), *Names)
	                      : FString::Printf(TEXT("Playing the %s over %s. Move the timeline to look at any moment."), *Thing, *PlainDuration(GetDuration()));
	NEXA_UE_LOG(Display, TEXT("NexaPlay: %s"), *OutReply);
	return true;
}
double UNexaProjectionSubsystem::GetTime() const { return Kernel ? Kernel->clock().time() : 0.0; }
double UNexaProjectionSubsystem::GetDuration() const { return Kernel ? Kernel->clock().duration() : 0.0; }
void UNexaProjectionSubsystem::Play() { if (Kernel) Kernel->clock().play(); }
void UNexaProjectionSubsystem::Pause() { if (Kernel) Kernel->clock().pause(); }
bool UNexaProjectionSubsystem::IsPlaying() const { return Kernel && Kernel->clock().playing(); }

// ---------------- selection / isolation

void UNexaProjectionSubsystem::Select(uint64 Entity)
{
	const double T0 = FPlatformTime::Seconds();
	KeptPart.Empty(); KeptName.Empty();   // a selection made now replaces one kept through a rebuild
	if (SelectedId && SelectedId != Entity) if (ANexaEntityActor* Old = ActorFor(SelectedId)) Old->SetHighlighted(false);
	SelectedId = Entity;
	if (ANexaEntityActor* A = ActorFor(Entity)) A->SetHighlighted(true);
	LastSelectMs = (FPlatformTime::Seconds() - T0) * 1000.0;   // the card's own refresh is added by the caller (NexaSelect)
}

void UNexaProjectionSubsystem::Isolate(uint64 Entity) { IsolatedId = Entity; RefreshIsolation(); }
void UNexaProjectionSubsystem::ClearIsolation() { IsolatedId = 0; Hidden.Empty(); RefreshIsolation(); }

void UNexaProjectionSubsystem::RefreshIsolation()
{
	if (!Kernel) return;
	TSet<uint64> Keep;
	if (IsolatedId) { Keep.Add(IsolatedId); for (uint64 D : Kernel->view().descendants(IsolatedId)) Keep.Add(D); }
	for (auto& Pair : Actors) if (Pair.Value) Pair.Value->SetIsolationVisible((IsolatedId == 0 || Keep.Contains(Pair.Key)) && !Hidden.Contains(Pair.Key));
}

FString UNexaProjectionSubsystem::DescribeEntity(uint64 Entity) const
{
	if (!Kernel || !Kernel->view().hasEntity(Entity)) return TEXT("");
	const nexa::world::Entity& E = Kernel->view().entity(Entity);
	FString S = FString::Printf(TEXT("%s  [%s]  id %llu\n"), UTF8_TO_TCHAR(E.name.c_str()), UTF8_TO_TCHAR(E.category.c_str()), Entity);
	for (uint64 C : Kernel->view().componentsOf(Entity))
	{
		const nexa::world::Component& Comp = Kernel->view().component(C);
		S += FString::Printf(TEXT("  %s:"), UTF8_TO_TCHAR(Comp.type.c_str()));
		for (const auto& [K, V] : Comp.props.items())
		{
			double N = 0.0;
			if (nexa::foundation::propertyNumber(V, N)) S += FString::Printf(TEXT(" %s=%.3f"), UTF8_TO_TCHAR(K.c_str()), N);
			else if (const auto* Str = std::get_if<std::string>(&V)) S += FString::Printf(TEXT(" %s=%s"), UTF8_TO_TCHAR(K.c_str()), UTF8_TO_TCHAR(Str->c_str()));
		}
		S += TEXT("\n");
	}
	for (const auto& [K, V] : E.state.items()) { double N = 0.0; if (nexa::foundation::propertyNumber(V, N)) S += FString::Printf(TEXT("  state %s=%.3f\n"), UTF8_TO_TCHAR(K.c_str()), N); }
	return S;
}


// ---------------------------------------------------------------------------------------------------------------
// Understanding: the local model, off the game thread
// ---------------------------------------------------------------------------------------------------------------

bool UNexaProjectionSubsystem::ModelConfigured() const
{
	return Composition ? Composition->ModelConfigured() : const_cast<UNexaProjectionSubsystem*>(this)->Compose().ModelConfigured();
}

FString UNexaProjectionSubsystem::ModelUnavailableReason() const
{
	return UTF8_TO_TCHAR(const_cast<UNexaProjectionSubsystem*>(this)->Compose().ModelUnavailableReason().c_str());
}

bool UNexaProjectionSubsystem::BeginUnderstanding(const FString& Words, FString& OutReply)
{
	{ const auto St = Compose().CacheStats(); CacheMissesAtStart = St.misses; CacheHitsAtStart = St.l1_hits + St.l2_hits; }
	if (UnderstandingFuture.IsValid()) { OutReply = TEXT("Still working out the last thing you asked for. Give it a moment."); return false; }
	if (ClosedFuture.IsValid()) { OutReply = TEXT("The local model is still reading your last sentence. Give it a moment."); return false; }
	FNexaComposition& C = Compose();
	if (!C.ModelConfigured())
	{
		OutReply = FString(TEXT("I do not know how to make that yet, and no local model is available to work it out. ")) + UTF8_TO_TCHAR(C.ModelUnavailableReason().c_str());
		return false;
	}
	{
		FScopeLock L(&ProgressLock);
		ProgressNote = C.ModelRunning() ? TEXT("Understanding the request") : TEXT("Starting the local model");
		ProgressStage = 0;
	}
	Understanding.Reset();
	bUnderstandingFinished = false;
	UnderstandingPrompt = Words;
	{ FScopeLock L(&ProgressLock); bMilestoneSeen = false; bPendingMilestoneBuild = false; }
	bMilestoneTried = false; bBuiltFromMilestone = false; bRefinedFromMilestone = false; PendingFinal.Reset();
	// While the model works the window has nothing new to show, yet at full rate it took over a third of this machine
	// and halved the model's speed (3.0 to 1.4 tokens a second, measured). Twenty frames a second kept the interface
	// alive and gave the rest to the work; N10 raises the cap to 32 (a cap of 30 measured 28-29 on 2026-10-19; the programme's floor is 30) and measures the
	// model's speed against the owner's run of 2026-10-19 (3.3-3.6 tokens/s); the rate is restored when the answer lands.
	if (GEngine) { FrameRateBefore = GEngine->GetMaxFPS(); GEngine->SetMaxFPS(32.f); }
	const std::string Prompt(TCHAR_TO_UTF8(*Words));
	// what the person actually typed, verbatim, before anything is done with it. Every run must be readable from the
	// log alone: the request, each pass as it lands, and what was built from it.
	if (!C.Transcripts().empty())
	{
		const std::filesystem::path RunFile = std::filesystem::path(C.Transcripts()).parent_path() / "nexa-run.txt";
		nexa::foundation::Logger::instance().beginRun(RunFile);
		NEXA_UE_LOG(Display, TEXT("NexaRun: this understanding's own log is %s"), UTF8_TO_TCHAR(RunFile.string().c_str()));
	}
	NEXA_UE_LOG(Display, TEXT("NexaPrompt: \"%s\""), *Words);
	FNexaComposition* Comp = Composition.Get();
	// one switch per request: the worker holds a copy, so cancelling this one can never stop a later request
	CancelToken = std::make_shared<nexa::foundation::CancellationToken>();
	nexa::foundation::CancellationTokenPtr Cancel = CancelToken;
	UnderstandingFuture = Async(EAsyncExecution::Thread, [this, Comp, Prompt, Cancel]()
	{
		nexa::application::UnderstandingResult R;
		// N10: the runtime is no longer started here. The answer cache starts it on the first question it cannot
		// answer from memory (NexaComposition, on_miss), so a request whose answers are all remembered never loads
		// the model. A runtime that could not start comes back as a failed first pass with its reason.
		if (Cancel->cancelled())
		{
			R.ok = false; R.cancelled = true; R.error_code = "CANCELLED"; R.detail = Cancel->reason();
			return R;
		}
		return Comp->Understand(Prompt, [this](const nexa::application::Progress& P)
		{
			// a milestone brings the graph as it stands; the game thread builds it as a preview on its next tick
			TSharedPtr<nexa::application::UnderstandingResult> Preview;
			if (P.snapshot)
			{
				Preview = MakeShared<nexa::application::UnderstandingResult>();
				Preview->ok = true; Preview->validated = *P.snapshot; Preview->seconds_total = P.seconds;
				Preview->narrative.push_back(P.note);
			}
			// each pass as it lands: the stage, how long it took, and what the answer holds so far
			if (P.snapshot)
			{
				const auto& G = P.snapshot->graph;
				FString Systems; for (const auto& Sys : G.systems) { if (!Systems.IsEmpty()) Systems += TEXT(", "); Systems += UTF8_TO_TCHAR(Sys.name.c_str()); }
				FString Parts; for (const auto& Prt : G.parts) { if (!Parts.IsEmpty()) Parts += TEXT(", "); Parts += UTF8_TO_TCHAR(Prt.name.c_str()); }
				NEXA_UE_LOG(Display, TEXT("NexaPass: %.1fs | %s | subject='%s' | %d systems [%s] | %d parts [%s] | %d relations"),
					P.seconds, UTF8_TO_TCHAR(P.note.c_str()), UTF8_TO_TCHAR(G.subject.c_str()),
					static_cast<int32>(G.systems.size()), *Systems, static_cast<int32>(G.parts.size()), *Parts,
					static_cast<int32>(G.relationships.size()));
			}
			else
			{
				NEXA_UE_LOG(Display, TEXT("NexaPass: %.1fs | %s"), P.seconds, UTF8_TO_TCHAR(P.note.c_str()));
			}
			FScopeLock L(&ProgressLock);
			ProgressNote = UTF8_TO_TCHAR(P.note.c_str());
			ProgressStage = static_cast<int32>(P.stage);
			if (Preview) PendingPreview = Preview;
			// N10 step 4: the first sizes milestone is the one to build for real (roles, sizes and derived relations are in)
			if (Preview && P.stage == nexa::application::Progress::Stage::SizesReady && !bMilestoneSeen) { bMilestoneSeen = true; bPendingMilestoneBuild = true; }
		}, Cancel);
	});
	// How long a new answer takes is said as it was measured on this machine, the range the Steps tab gives
	// (NexaStudioPanel.cpp, WorkingLine): "a few minutes" was said before the owner's new request of 2026-10-23 14:19
	// took 11 minutes.
	SaidKind = ESaidKind::Started;
	OutReply = C.ModelRunning()
		? TEXT("I have no ready-made way to build that, so I am working out what it is made of. The outline comes first; the rest fills in behind it.")
		: TEXT("I have no ready-made way to build that, so I am asking the local model what it is made of. An answer it gave before is kept on this machine and comes back at once; a new one has taken 5 to 13 minutes here for a home. The outline comes first.");
	return true;
}

void UNexaProjectionSubsystem::PollUnderstanding()
{
	// N10 step 4: a final answer that landed while the milestone build was still being drawn waits for the drawing
	if (PendingFinal.IsValid())
	{
		if (Creation.IsValid() || HasPendingProjectionWork()) return;
		FinishWithTheFinalAnswer();
		return;
	}
	// a milestone landed while the model still works: show what there is, built coarsely, so the person sees it grow
	if (UnderstandingFuture.IsValid() && !UnderstandingFuture.IsReady())
	{
		TSharedPtr<nexa::application::UnderstandingResult> Preview; bool bMilestone = false;
		{ FScopeLock L(&ProgressLock); Preview = PendingPreview; PendingPreview.Reset(); bMilestone = bPendingMilestoneBuild; bPendingMilestoneBuild = false; }
		// a snapshot that landed just as the stop was raised is still a snapshot of abandoned work
		if (Preview.IsValid() && nexa::foundation::stopRequested(CancelToken))
		{
			NEXA_UE_LOG(Display, TEXT("NexaCancel: a preview arrived after the stop and was discarded; the world is unchanged"));
			return;
		}
		if (Preview.IsValid() && bMilestone && !bMilestoneTried && !Creation.IsValid())
		{
			// N10 step 4: the sizes milestone is planned and admitted as a FINAL build is (completion from the knowledge
			// store, Build admission). Admitted, the home stands now and the card says so; the materials and the relation
			// question arrive later and are applied as a difference (RefineByDiff). Refused, today's preview path goes on
			// and nothing of the refusal stays on the card: the final answer decides.
			bMilestoneTried = true;
			Understanding = Preview;
			bUnderstandingFinished = false;
			const double T0 = FPlatformTime::Seconds();
			BuildFromUnderstanding(false);
			if (LastRefusal.IsEmpty() && Creation.IsValid())
			{
				bBuiltFromMilestone = true;
				LastMilestoneBuildMs = (FPlatformTime::Seconds() - T0) * 1000.0;
				NEXA_UE_LOG(Display, TEXT("NexaMilestone: built at the sizes milestone, %.1f s into the understanding (planned and admitted in %.0f ms); the model goes on with the materials"),
					Preview->seconds_total, LastMilestoneBuildMs);
			}
			else
			{
				NEXA_UE_LOG(Display, TEXT("NexaMilestone: not built at the sizes milestone (%s); the preview path continues and the final answer decides"), LastRefusal.IsEmpty() ? TEXT("no plan") : *LastRefusal);
				LastRefusal.Empty(); Questions.Reset();
				BuildFromUnderstanding(true);
			}
			return;
		}
		if (Preview.IsValid())
		{
			// a milestone after the home was built for real would redraw it as a preview: it is not (the final refines it)
			if (bBuiltFromMilestone) return;
			Understanding = Preview;
			bUnderstandingFinished = false;
			BuildFromUnderstanding(true);
		}
		return;
	}
	if (!UnderstandingFuture.IsValid() || !UnderstandingFuture.IsReady()) return;
	// what the world stands on now: the milestone's answer, when the home was built from it
	const TSharedPtr<nexa::application::UnderstandingResult> BuiltFrom = Understanding;
	Understanding = MakeShared<nexa::application::UnderstandingResult>(UnderstandingFuture.Get());
	UnderstandingFuture = TFuture<nexa::application::UnderstandingResult>();
	bUnderstandingFinished = true;
	if (GEngine) GEngine->SetMaxFPS(FrameRateBefore);
	{
		FScopeLock L(&ProgressLock);
		ProgressStage = -1;
		ProgressNote = Understanding->ok ? FString::Printf(TEXT("Understood: %d parts; %s"), (int32)Understanding->validated.graph.parts.size(), UTF8_TO_TCHAR(Understanding->validated.assessment.summary().c_str()))
		                                 : UTF8_TO_TCHAR(Understanding->detail.c_str());
	}
	NEXA_UE_LOG(Display, TEXT("NexaUnderstanding: ok=%d parts=%d relations=%d behaviours=%d assessment=[%s] repairs=%d outline=%.0fs total=%.0fs tokens=%d"),
		Understanding->ok ? 1 : 0, (int32)Understanding->validated.graph.parts.size(), (int32)Understanding->validated.graph.relationships.size(),
		(int32)Understanding->validated.graph.behaviours.size(), UTF8_TO_TCHAR(Understanding->validated.assessment.summary().c_str()),
		Understanding->repair_attempts, Understanding->seconds_to_outline, Understanding->seconds_total, Understanding->tokens_total);
	if (Composition.IsValid())   // N10: what the cache did for this request and holds now, in the run's own log
		NEXA_UE_LOG(Display, TEXT("NexaCacheSummary: %s; folder %s"), UTF8_TO_TCHAR(Composition->CacheStats().line().c_str()), UTF8_TO_TCHAR(Composition->AnswerCache().dir.string().c_str()));
	nexa::foundation::Logger::instance().endRun();   // the run file ends with the answer; what is built from it goes to the day file
	if (Understanding->cancelled)
	{
		// Not a failure of the model and not an answer. Say so plainly, keep the world as it was, and build nothing.
		NEXA_UE_LOG(Display, TEXT("NexaCancel: understanding stopped after %.1fs at %d parts - %s. Nothing was built; the world is unchanged."),
			Understanding->seconds_total, (int32)Understanding->validated.graph.parts.size(), UTF8_TO_TCHAR(Understanding->detail.c_str()));
		CancelToken.reset();
		return;
	}
	if (Understanding->ok)
	{
		// Kept beside the recovery file so a restart can bring it back; the world is untouched, because nothing was built.
		const FString Dir = FPaths::ProjectSavedDir() / TEXT("understandings");
		IFileManager::Get().MakeDirectory(*Dir, true);
		History.record(TCHAR_TO_UTF8(*UnderstandingPrompt), Understanding->narrative, 0, false);
		// N10 step 4: a home built at the sizes milestone takes the rest of the answer as a difference once its own
		// drawing is done (a warm run's answer can land while the milestone is still being drawn); otherwise, or when
		// the difference cannot be applied, the full build as before
		// While the final answer waits, what is on hand is what the world was built from: the reply the panel writes now,
		// and every card, say what stands (owner's run of 2026-10-23 11:28: all answers came from the cache, the final
		// one landed while the milestone build was drawn, and the reply was written from it before it was applied -
		// "could not build it yet" beside 128 pieces, with no list of what NEXA assumed). FinishWithTheFinalAnswer
		// takes the final one from PendingFinal and applies it.
		if (bBuiltFromMilestone && (Creation.IsValid() || HasPendingProjectionWork()))
		{
			PendingFinal = Understanding;
			if (BuiltFrom.IsValid() && BuiltFrom->ok) Understanding = BuiltFrom;
			return;
		}
		FinishWithTheFinalAnswer();
	}
}

void UNexaProjectionSubsystem::FinishWithTheFinalAnswer()
{
	TSharedPtr<nexa::application::UnderstandingResult> Final = PendingFinal.IsValid() ? PendingFinal : Understanding;
	PendingFinal.Reset();
	if (!Final.IsValid() || !Final->ok) return;
	Understanding = Final;
	const bool bRefined = bBuiltFromMilestone && Kernel && !Kernel->view().entities().empty() && !bWorldIsPreview && !Revisions.empty() && RefineByDiff(Final);
	if (!bRefined) BuildFromUnderstanding();   // asks the registry; records the selection and the coverage it settles into the understanding
	const FString Dir = FPaths::ProjectSavedDir() / TEXT("understandings");
	IFileManager::Get().MakeDirectory(*Dir, true);
	SaveUnderstanding(Dir / TEXT("last.json"));
}

// N10 step 4: the final understanding (materials, shapes, the answered relation question) applied to the home that
// stands since the sizes milestone, as the difference between the plan it was built from and the plan of the final
// answer - the one change path (nexa::revision). Surfaces change; what did not change keeps its identity. The
// refinement is NEXA finishing its own answer, not something the person said, so it is folded into the first revision:
// "take that back" afterwards has nothing to take back, exactly as after a full build.
bool UNexaProjectionSubsystem::RefineByDiff(const TSharedPtr<nexa::application::UnderstandingResult>& Final)
{
	if (!Final.IsValid() || !Final->ok || !Kernel || Creation.IsValid()) return false;
	const double T0 = FPlatformTime::Seconds();
	FCreation::FSink World; World.Kernel = Kernel;
	const nexa::revision::Planner Plan = [this](nexa::knowledge::ValidatedPhysicalGraph& G, int Revision) { return Compose().PlanWorldCompleting(G, G.graph.source_prompt, Revision); };
	const nexa::revision::ChangeOutcome Change = nexa::revision::changeByDiff("the rest of the answer", *Final, ++BuildRevision, Plan, Revisions, World, LastEdits, CancelToken);
	if (!Change.applied())
	{
		--BuildRevision;
		NEXA_UE_LOG(Warning, TEXT("NexaRefine: the rest of the answer could not be applied as a difference (%s)%s; the home is built again in full"),
			UTF8_TO_TCHAR(Change.message.c_str()), Change.rolled_back ? TEXT("; what it had started was undone as one") : TEXT(""));
		return false;
	}
	LastSelection = Change.outcome.construction;
	LastPlanApplied = Revisions.current().plan; LastState = Revisions.current().built;
	LastChangeTransactions = Change.regeneration.transactions; LastChangeDiff = Change.regeneration.diff;
	LastBuiltSizes = nexa::application::builtSizesOf(Change.outcome.plan);
	LastBuildEntities = (int32)Change.outcome.plan.entities.size();
	auto Base = Revisions.current();
	Base.sentence.clear(); Base.transactions.clear(); Base.log_top = Kernel->newestTransaction();
	Revisions.forget(); Revisions.start(Base);
	HashAtRevision.clear(); HashAtRevision[0] = ContentHash();
	RestAtTheEndOfTheBuild();
	const nexa::creation::PlanDiff& D = Change.regeneration.diff;
	const double Ms = (FPlatformTime::Seconds() - T0) * 1000.0;
	NEXA_UE_LOG(Display, TEXT("NexaRefine: the rest of the answer applied as a difference in %.0f ms - %d changed, %d added, %d removed, %d repositioned, %d unchanged; %d pieces in all"),
		Ms, (int32)D.changed.size(), (int32)D.added.size(), (int32)D.removed.size(), (int32)D.repositioned.size(), (int32)D.unchanged.size(), LastBuildEntities);
	NEXA_UE_LOG(Display, TEXT("NexaWorld: hash %llu, %d pieces, revision %d of %d, after the rest of the answer"), (unsigned long long)ContentHash(), EntityCount(), (int32)Revisions.cursor() + 1, (int32)Revisions.size());
	bRefinedFromMilestone = true;
	int32 Named = 0; for (const auto& P : Final->validated.graph.parts) if (!P.material.empty()) ++Named;
	// plain words (owner's run of 2026-10-19 13:01 read "0 of 10 parts given a material. Nothing that is built changed.")
	const FString Materials = Named == 0 ? TEXT("the model named no material for any part, so the surfaces stay as NEXA chose them")
	                        : FString::Printf(TEXT("%d of %d parts now have the material the model named"), Named, (int32)Final->validated.graph.parts.size());
	LateReplies.Add({FString::Printf(TEXT("The rest of the answer arrived: %s. %s"), *Materials, UTF8_TO_TCHAR(Change.words.c_str())), false, FString()});
	++Shown;
	return true;
}

// N8 step 2: the amended understanding, planned and admitted as a final build is, then applied to the standing world
// as the difference from the plan it was built from. True when it was applied (or nothing needed changing); false when
// a full build must run instead: nothing built yet, a sketch on screen, the new plan refused, or the diff not applied.
bool UNexaProjectionSubsystem::ChangeByDiff(const FString& Sentence)
{
	const double ChangeT0 = FPlatformTime::Seconds();   // N10: the change, measured (the programme's 2 s)
	// what a change before this one was refused for is never read as this one's (a change that never reached the plan)
	LastChangeRefusal.Empty(); LastChangeRefusalWords.Empty(); LastChangeOffer.Empty(); bLastChangePlanRefused = false;
	if (!Understanding.IsValid() || !Understanding->ok || !Kernel || Creation.IsValid() || bWorldIsPreview) return false;
	if (Revisions.empty() || LastPlanApplied.entities.empty() || LastState.ids.empty() || Kernel->view().entities().empty()) return false;
	// The one change path the CLI also runs (nexa::revision, 2026-10-14): planned, admitted, regenerated in place - a
	// failure part-way undone as one - said in words, kept as a revision. This subsystem hands over how it plans (the
	// composition root's knowledge lookup and completion) and keeps its own bookkeeping of what was built.
	FCreation::FSink World; World.Kernel = Kernel;
	const nexa::revision::Planner Plan = [this](nexa::knowledge::ValidatedPhysicalGraph& G, int Revision) { return Compose().PlanWorldCompleting(G, G.graph.source_prompt, Revision); };
	const nexa::revision::ChangeOutcome Change = nexa::revision::changeByDiff(std::string(TCHAR_TO_UTF8(*Sentence)), *Understanding, ++BuildRevision, Plan, Revisions, World, LastEdits, CancelToken);
	LastChange = Change; bHasChange = true;   // for the contract: the difference, its words, what fits, what was undone
	LastSelection = Change.outcome.construction;
	if (Change.result == nexa::revision::ChangeOutcome::Result::Refused)
	{
		LastChangeRefusal = UTF8_TO_TCHAR(Change.message.c_str());
		bLastChangePlanRefused = Change.planRefused();
		LastChangeRefusalWords = UTF8_TO_TCHAR(Change.refusal.c_str());
		LastChangeOffer = UTF8_TO_TCHAR(Change.fits.sentence.c_str());
		if (bLastChangePlanRefused) NEXA_UE_LOG(Display, TEXT("NexaChangeRefused: \"%s\" - %s"), *Sentence, *LastChangeRefusalWords);
		// refused: the caller says why and keeps the home (a plan refused, a part taken away); otherwise the N7 path
		// follows (sketch, questions), with the same outcome the gate and admission just gave
		--BuildRevision;
		return false;
	}
	if (!Change.applied())
	{
		NEXA_UE_LOG(Warning, TEXT("NexaChange: the difference could not be applied (%s)%s; the home is built again in full"),
			UTF8_TO_TCHAR(Change.message.c_str()), Change.rolled_back ? TEXT("; what it had started was undone as one") : TEXT(""));
		return false;
	}
	const nexa::application::PlanOutcome& Outcome = Change.outcome;
	LastChangeWords = UTF8_TO_TCHAR(Change.words.c_str());
	LastPlanApplied = Revisions.current().plan; LastState = Revisions.current().built;
	LastChangeTransactions = Change.regeneration.transactions;
	LastChangeDiff = Change.regeneration.diff;
	LastRefusal.Empty(); Questions.Reset();
	LastBuiltSizes = nexa::application::builtSizesOf(Outcome.plan);
	LastBuildEntities = (int32)Outcome.plan.entities.size();
	LastBuildAssumptions.Reset(); LastBuildLimitations.Reset(); LastBuildNotes.Reset(); LastBuildAdded.Reset();
	for (const auto& A : Outcome.plan.assumptions) LastBuildAssumptions.Add(UTF8_TO_TCHAR(A.c_str()));
	LastBuildAssumed = Outcome.plan.assumed;
	for (const auto& L : Outcome.plan.limitations) LastBuildLimitations.Add(UTF8_TO_TCHAR(L.c_str()));
	for (const auto& N : Change.admission.notes) LastBuildNotes.Add(UTF8_TO_TCHAR(N.c_str()));
	if (Outcome.completion.is_object() && Outcome.completion.contains("slots"))
		for (const auto& S : Outcome.completion.at("slots"))
			if (S.value("added", false) && S.value("provenance", std::string()) == "derived")
				if (const auto* P = Understanding->validated.graph.part(S.value("filled_with", std::string()))) LastBuildAdded.Add(UTF8_TO_TCHAR(P->name.c_str()));
	bCreationFinished = true;   // the game mode frames the thing as after a build: the same thing, the view kept
	const nexa::creation::PlanDiff& D = Change.regeneration.diff;
	LastChangeMs = (FPlatformTime::Seconds() - ChangeT0) * 1000.0;
	NEXA_UE_LOG(Display, TEXT("NexaChange: %.0f ms from the sentence to the changed world"), LastChangeMs);
	NEXA_UE_LOG(Display, TEXT("NexaChange: applied as a difference - %d changed, %d added, %d removed, %d repositioned, %d unchanged; %d transactions; %d pieces in all"),
		(int32)D.changed.size(), (int32)D.added.size(), (int32)D.removed.size(), (int32)D.repositioned.size(), (int32)D.unchanged.size(),
		(int32)Change.regeneration.transactions.size(), LastBuildEntities);
	RestAtTheEndOfTheBuild();   // N9: the changed home stands whole; its build can be played again
	// the world's content hash after every change, so a run's own log shows what "take that back" must give back (audit 2026-10-14)
	NEXA_UE_LOG(Display, TEXT("NexaWorld: hash %llu, %d pieces, revision %d of %d, after \"%s\""), (unsigned long long)ContentHash(), EntityCount(), (int32)Revisions.cursor() + 1, (int32)Revisions.size(), *Sentence);
	HashAtRevision[Revisions.cursor()] = ContentHash();   // what "take that back" must give back, checked by the contract
	++Shown;
	return true;
}

bool UNexaProjectionSubsystem::AnswerWhatWouldChange(const FString& Asked, FString& OutReply)
{
	// the same reading, planning and admission a change gets, on a copy of what NEXA knows - the one function the CLI
	// also runs (nexa::revision, 2026-10-14); the standing world is only compared with, never written. The sentence is
	// offered as the one-click suggestion, so the person can make it.
	const nexa::revision::Planner Plan = [this](nexa::knowledge::ValidatedPhysicalGraph& G, int Revision) { return Compose().PlanWorldCompleting(G, G.graph.source_prompt, Revision); };
	const nexa::revision::WhatWouldChange W = nexa::revision::whatWouldChange(std::string(TCHAR_TO_UTF8(*Asked)), *Understanding, LastPlanApplied, LastBuiltSizes, BuildRevision + 1, Plan, CancelToken);
	SaidKind = ESaidKind::Answered;
	OutReply = UTF8_TO_TCHAR(W.reply.c_str());
	if (W.wouldApply()) LastSuggestion = Asked;   // the panel offers it as a button: one click makes the change
	NEXA_UE_LOG(Display, TEXT("NexaWhatIf: \"%s\" -> %s"), *Asked, *OutReply);
	return true;
}

// The home on screen is a sketch, not a built thing: questions are open, the build was refused, a preview stands, or no
// revision exists to change. Nothing can be changed by a sentence then, and the model is not asked.
bool UNexaProjectionSubsystem::HomeIsASketch() const
{
	return Questions.Num() > 0 || !LastRefusal.IsEmpty() || bWorldIsPreview || Revisions.empty();
}

// Why a sentence the rules did not read could not be handed to the local model, in plain words: the person hears the
// state of the home and what to do, never the one word NEXA did not know (owner rule 2026-10-02).
FString UNexaProjectionSubsystem::WhyNoReading() const
{
	if (!NotForTheModel.IsEmpty() && !HomeIsASketch()) return NotForTheModel;   // it asks for nothing and names nothing of the home (2026-10-21)
	if (Questions.Num() > 0)
		return FString::Printf(TEXT("NEXA could not read that as a change, and the home is not built yet: %d question%s open above. Answer %s first."),
			Questions.Num(), Questions.Num() == 1 ? TEXT(" is") : TEXT("s are"), Questions.Num() == 1 ? TEXT("it") : TEXT("them"));
	if (!LastRefusal.IsEmpty()) return TEXT("NEXA could not read that as a change, and the home is not built yet: ") + LastRefusal;
	if (bWorldIsPreview || Revisions.empty()) return TEXT("NEXA could not read that as a change, and the home is not built yet, so there is nothing to change.");
	if (ClosedFuture.IsValid() || UnderstandingFuture.IsValid()) return TEXT("NEXA does not know those words, and the local model is still busy with your last sentence. Give it a moment and say it again.");
	return TEXT("NEXA does not know those words, and the local model is not available here to ask what they mean. You can change a part's size or shape, add a part, or say where a part is.");
}

bool UNexaProjectionSubsystem::StartClosedReading(const FString& Words, FString& OutReply)
{
	FNexaComposition& C = Compose();
	NotForTheModel.Empty();
	if (!Understanding.IsValid() || Revisions.empty()) return false;
	// a sentence that asks for nothing and names nothing of the home holds nothing the model could find: said plainly,
	// and the 7B model is not started for it (owner's run of 2026-10-21: "good i am checking that how you respond")
	if (!nexa::application::worthAskingTheModel(Understanding->validated.graph, std::string(TCHAR_TO_UTF8(*Words))))
	{
		NotForTheModel = UTF8_TO_TCHAR(nexa::application::nothingToAskAbout(Understanding->validated.graph, std::string(TCHAR_TO_UTF8(*Words))).c_str());
		NEXA_UE_LOG(Display, TEXT("NexaClosedReading: not asked - \"%s\" asks for nothing and names nothing of the home"), *Words);
		return false;
	}
	if (!bLocalModelAllowed || !C.ModelConfigured() || UnderstandingFuture.IsValid() || ClosedFuture.IsValid()) return false;
	const nexa::knowledge::PhysicalGraph G = Understanding->validated.graph;   // a copy: the worker reads nothing else of ours
	const std::string Sentence = TCHAR_TO_UTF8(*Words);
	FNexaComposition* Comp = &C;
	ClosedAskedWords = Words;
	ClosedAskedOnHash = ContentHash();
	ClosedFuture = Async(EAsyncExecution::Thread, [Comp, G, Sentence]()
	{
		nexa::application::ClosedReading R;
		const nexa::models::ModelError Started = Comp->StartModel();
		if (!Started.ok()) { R.why = "the local model could not be started (" + Started.code + ")"; return R; }
		return nexa::application::askClosed(Comp->Model(), G, Sentence);
	});
	// The same frame-rate cap as an understanding (BeginUnderstanding): at full rate the window takes over a third of
	// this machine and halves the model's speed. The owner's run of 2026-10-14 read one sentence in 65 s at 59 fps
	// against 29 s through the CLI; the rate is restored the moment the reading lands.
	if (GEngine) { FrameRateBefore = GEngine->GetMaxFPS(); GEngine->SetMaxFPS(32.f); }
	NEXA_UE_LOG(Display, TEXT("NexaClosedReading: asking the local model what \"%s\" means, in a closed form"), *Words);
	SaidKind = ESaidKind::Pending;
	OutReply = TEXT("NEXA does not know those words, so it is asking the local model what you meant. The answer comes here in a moment; nothing has changed.");
	return true;
}

void UNexaProjectionSubsystem::PollClosedReading()
{
	if (!ClosedFuture.IsValid() || !ClosedFuture.IsReady()) return;
	const nexa::application::ClosedReading R = ClosedFuture.Get();
	ClosedFuture = TFuture<nexa::application::ClosedReading>();
	if (GEngine) GEngine->SetMaxFPS(FrameRateBefore);
	NEXA_UE_LOG(Display, TEXT("NexaClosedReading: \"%s\" -> %s (%.1f s, %d tokens; answer %s)"), *ClosedAskedWords,
		R.ok ? UTF8_TO_TCHAR(R.sentence.c_str()) : UTF8_TO_TCHAR(("not read: " + R.why).c_str()), R.seconds, R.tokens, UTF8_TO_TCHAR(R.raw.c_str()));
	if (!Understanding.IsValid())
	{
		LateReplies.Add({FString::Printf(TEXT("The local model's reading of \"%s\" came after the thing was gone. Nothing has changed."), *ClosedAskedWords), true, FString()});
		return;
	}
	// a reading of a home that has changed since it was asked is not offered: "take that back" for "ground flor" arrived
	// after "make roof flat" and would have taken that back (owner's run 2026-10-19 21:48)
	// (a reading that found nothing is said as such, whatever changed meanwhile: owner's run of 2026-10-23 11:28 was told
	// a reading "came after the home had changed" when the model had found nothing to change at all)
	if (R.ok && ContentHash() != ClosedAskedOnHash)
	{
		LateReplies.Add({FString::Printf(TEXT("The local model's reading of \"%s\" came after the home had changed, so it is not offered. Say it again if you still want it."), *ClosedAskedWords), true, FString()});
		return;
	}
	// the reading goes through the same rules as anything typed, on a copy: only a sentence they apply is offered, never
	// applied - the one function the CLI also uses (2026-10-14)
	const nexa::application::ReadingOffer Offer = nexa::application::offerReading(std::string(TCHAR_TO_UTF8(*ClosedAskedWords)), R, Understanding->validated.graph, &LastBuiltSizes, "click it");
	const FString Meant = UTF8_TO_TCHAR(Offer.sentence.c_str());
	if (Offer.offered) LastSuggestion = Meant;
	LateReplies.Add({UTF8_TO_TCHAR(Offer.reply.c_str()), Offer.refusal, Offer.offered ? Meant : FString()});
}

bool UNexaProjectionSubsystem::TakeLateReply(FString& OutText, bool& bOutRefusal, FString& OutSuggestion)
{
	if (LateReplies.IsEmpty()) return false;
	const FLateReply L = LateReplies[0];
	LateReplies.RemoveAt(0);
	OutText = L.Text; bOutRefusal = L.bRefusal; OutSuggestion = L.Suggestion;
	return true;
}

void UNexaProjectionSubsystem::AdoptCurrentRevision()
{
	if (Revisions.empty()) return;
	const auto& Now = Revisions.current();
	if (Understanding.IsValid()) *Understanding = Now.understanding;
	LastPlanApplied = Now.plan; LastState = Now.built;
	LastChangeTransactions.clear(); LastChangeDiff = nexa::creation::PlanDiff();
	LastRefusal.Empty(); Questions.Reset(); LastBuildNotes.Reset(); LastBuildAdded.Reset();
	LastBuiltSizes = nexa::application::builtSizesOf(Now.plan);
	LastBuildEntities = (int32)Now.plan.entities.size();
	LastBuildAssumptions.Reset(); LastBuildLimitations.Reset();
	for (const auto& A : Now.plan.assumptions) LastBuildAssumptions.Add(UTF8_TO_TCHAR(A.c_str()));
	LastBuildAssumed = Now.plan.assumed;
	for (const auto& L : Now.plan.limitations) LastBuildLimitations.Add(UTF8_TO_TCHAR(L.c_str()));
	++Shown;
	// the home taken back to (or put back to) stands whole, as after any change: the clock rests at the end of its build
	// (2026-10-23: after "undo" of "remove the roof" the build was 10.5 s again and the clock stayed at 8.5 s, so the
	// windows and the door were drawn before their finish)
	RestAtTheEndOfTheBuild();
	const FString Dir = FPaths::ProjectSavedDir() / TEXT("understandings");
	IFileManager::Get().MakeDirectory(*Dir, true);
	SaveUnderstanding(Dir / TEXT("last.json"));   // what is on screen is what NEXA knows, on disk as well
}

void UNexaProjectionSubsystem::BuildFromUnderstanding(bool bPreview)
{
	if (!Understanding.IsValid() || !Understanding->ok) return;
	if (Understanding->cancelled || nexa::foundation::stopRequested(CancelToken))
	{
		NEXA_UE_LOG(Display, TEXT("NexaCancel: build refused for a stopped request (%s); the world is unchanged"),
			*FString(UTF8_TO_TCHAR(nexa::foundation::stopReason(CancelToken).c_str())));
		return;
	}
	// Planning and admission happen before any world mutation. An incomplete proposal cannot erase the current world.
	// the composition root's planning service chooses the construction and behaviour providers by what the plan
	// requires; nothing here names or constructs a provider
	// A PREVIEW is rebuilt again and again while the model is still working, so it plans only what is understood so
	// far: fast, and it asks the model nothing. The FINAL build runs grounded completion first (N7A.4 / N7R.2) - it
	// fills what the chosen capability says is missing from the knowledge store, and asks one bounded question for a
	// relation nobody stated. That is the same round the CLI runs, so both build the same thing.
	nexa::application::PlanOutcome Outcome = bPreview
		? Compose().PlanWorld(Understanding->validated, ++BuildRevision)
		: Compose().PlanWorldCompleting(Understanding->validated, Understanding->validated.graph.source_prompt, ++BuildRevision);   // each preview and the final build is a new revision (N3)
	LastSelection = Outcome.construction;
	const auto Admission = nexa::application::admitConstruction(Understanding->validated, Outcome, CancelToken, bPreview ? nexa::application::AdmissionFor::Sketch : nexa::application::AdmissionFor::Build);
	nexa::application::NexaApplication::recordSelection(*Understanding, Outcome);

	// NEXA builds only what it can actually make. When no capability covers the request, nothing is drawn: a screen
	// full of plain boxes reads as "here is your home" when it is not, and that is worse than an empty screen and an
	// honest sentence. The person is told what was understood, what is missing, and that nothing was built.
	if (!Admission.accepted)
	{
		// Intermediate snapshots remain semantic progress. They are not a final refusal and do not draw proxy cubes.
		if (bPreview)
		{
			// ...but they must not be silent. A preview was planned, refused, and nothing was written anywhere, so a
			// run that shows an empty viewport gave no way to tell whether it was refused, crashed or never tried.
			// Logged once per distinct reason: a preview is rebuilt on every pass and would otherwise fill the log.
			FString Why;
			for (const auto& Reason : Admission.reasons) { if (!Why.IsEmpty()) Why += TEXT("; "); Why += UTF8_TO_TCHAR(Reason.c_str()); }
			if (Why != LastPreviewRefusal)
			{
				LastPreviewRefusal = Why;
				NEXA_UE_LOG(Display, TEXT("NexaPreviewPending: %d parts so far; not admitted yet - %s"),
					(int32)Understanding->validated.graph.parts.size(), Why.IsEmpty() ? TEXT("no reason given") : *Why);
			}
			// Owner ruling 2026-09-27: a person watching must SEE the thing take shape while the model works. What is
			// understood so far is drawn as a coarse PREVIEW - named so on screen and in the log, never "built" - and
			// only where it replaces an empty world or an earlier preview of this same request, never a world a person
			// already has. Admission still decides the final build and the word "built" (the 19 Sep rule stands there).
			const bool bMayPreview = Outcome.ok && Kernel && (Kernel->view().entities().empty() || bWorldIsPreview);
			if (!bMayPreview)
			{
				NEXA_UE_LOG(Display, TEXT("NexaPreview: not drawn - %s"), Outcome.ok ? TEXT("the world on screen is not a preview and is kept") : TEXT("no plan could be made yet"));
				return;
			}
			NEXA_UE_LOG(Display, TEXT("NexaPreview: drawing what is understood so far (%d parts) as a coarse preview; admission has not passed and nothing is built"),
				(int32)Understanding->validated.graph.parts.size());
		}
		else
		{
		LastRefusal = UTF8_TO_TCHAR(Admission.message().c_str());
		LastBuildEntities = 0; LastBuildAssumptions.Empty(); LastBuildLimitations.Empty(); LastBuildAssumed = nexa::foundation::Json::array();
		NEXA_UE_LOG(Display, TEXT("NexaRefused: %s"), *LastRefusal);
		// what NEXA asks instead of the refusal text, recomputed from this very refusal (OPEN-QUESTIONS-INTERFACE-v2)
		Questions.Reset();
		for (const auto& Q : nexa::application::openQuestions(Understanding->validated, Outcome, Admission))
		{
			Questions.Add({UTF8_TO_TCHAR(Q.ask.c_str()), UTF8_TO_TCHAR(Q.example.c_str()), Q.answerable_now});
			NEXA_UE_LOG(Display, TEXT("NexaQuestion: %s%s"), UTF8_TO_TCHAR(Q.ask.c_str()), Q.example.empty() ? TEXT("") : *(FString(TEXT(" | example: ")) + UTF8_TO_TCHAR(Q.example.c_str())));
		}
		NEXA_UE_LOG(Display, TEXT("NexaRefused:   selection=%s reason=%s"),
			UTF8_TO_TCHAR(nexa::planning::ProviderSelection::name(Outcome.construction.kind)), UTF8_TO_TCHAR(Outcome.construction.reason.c_str()));
		if (bWorldIsPreview) NEXA_UE_LOG(Display, TEXT("NexaRefused:   the coarse preview stays on screen as a concept; it is not built"));
		return;
		}
	}
	LastRefusal.Empty();
	if (!bPreview) Questions.Reset();   // admitted: nothing is open, and the card shows no question
	// the final build, written out in full so a run can be judged from the log alone: what the gate found, what
	// grounded completion filled or assumed, and what is still missing
	if (!bPreview)
	{
		NEXA_UE_LOG(Display, TEXT("NexaGate: %s (%s)"),
			Outcome.gate.passed ? TEXT("PASSED") : TEXT("NOT PASSED"), UTF8_TO_TCHAR(Outcome.gate.scope.c_str()));
		for (const auto& Present : Outcome.gate.present) NEXA_UE_LOG(Display, TEXT("NexaGate:   present: %s"), UTF8_TO_TCHAR(Present.c_str()));
		for (const auto& Missing : Outcome.gate.missing) NEXA_UE_LOG(Display, TEXT("NexaGate:   MISSING: %s"), UTF8_TO_TCHAR(Missing.c_str()));
		if (Outcome.completion.is_object() && !Outcome.completion.empty())
		{
			NEXA_UE_LOG(Display, TEXT("NexaCompletion: %s"), UTF8_TO_TCHAR(Outcome.completion.dump().c_str()));
		}
		const auto& G = Understanding->validated.graph;
		for (const auto& U : G.uncertainties) NEXA_UE_LOG(Display, TEXT("NexaUncertain: %s"), UTF8_TO_TCHAR(U.c_str()));
		NEXA_UE_LOG(Display, TEXT("NexaUnderstood: subject='%s' | %d parts | %d relations | level=%s"),
			UTF8_TO_TCHAR(G.subject.c_str()), static_cast<int32>(G.parts.size()), static_cast<int32>(G.relationships.size()),
			UTF8_TO_TCHAR(nexa::knowledge::name(Understanding->validated.assessment.generation_status)));
	}
	if (!Outcome.ok)
	{
		NEXA_UE_LOG(Warning, TEXT("NexaBuild: nothing built - %s: %s"), UTF8_TO_TCHAR(Outcome.error_code.c_str()), UTF8_TO_TCHAR(Outcome.detail.c_str()));
		for (const auto& L : Outcome.explanation()) NEXA_UE_LOG(Display, TEXT("NexaSelection: %s"), UTF8_TO_TCHAR(L.c_str()));
		return;
	}
	for (const auto& L : Outcome.explanation()) NEXA_UE_LOG(Display, TEXT("NexaSelection: %s"), UTF8_TO_TCHAR(L.c_str()));
	NewWorld(bPreview ? TEXT("understanding so far") : TEXT("understood"));
	bWorldIsPreview = bPreview;
	if (bPreview) ++PreviewsBuilt;
	TSharedPtr<FCreation> C = MakeShared<FCreation>();
	C->Plan = Outcome.plan;
	C->bFromUnderstanding = true;
	C->Sink.Kernel = Kernel;
	C->Synthesiser = std::make_unique<nexa::creation::Synthesiser>(C->Plan, C->Sink, C->Edits);
	LastBuiltSizes = nexa::application::builtSizesOf(C->Plan);   // what is on screen now: the base of the next relative change
	FString Reply = bPreview ?TEXT("A rough sketch of what NEXA has understood so far, not built yet. The model is still working; the sketch is redrawn as each step lands. ")
	                         : TEXT("A rough first version of what was understood; nothing is measured. ");
	for (const auto& L : C->Plan.limitations) { Reply += TEXT("Not done: "); Reply += UTF8_TO_TCHAR(L.c_str()); Reply += TEXT(". "); }
	C->Explanation = Reply;
	Creation = C;
	StepCreation();
	if (!bPreview)
	{
		LastBuildEntities = (int32)C->Plan.entities.size(); LastBuildSeconds = Understanding->seconds_total;
		if (CacheMissesAtStart >= 0) { const auto St = Compose().CacheStats(); bLastBuildFromKeptAnswers = St.misses == CacheMissesAtStart && St.l1_hits + St.l2_hits > CacheHitsAtStart; }
		LastBuildAssumptions.Reset(); LastBuildLimitations.Reset(); LastBuildNotes.Reset(); LastBuildAdded.Reset();
		for (const auto& A : C->Plan.assumptions) LastBuildAssumptions.Add(UTF8_TO_TCHAR(A.c_str()));
		LastBuildAssumed = C->Plan.assumed;
		for (const auto& L : C->Plan.limitations) LastBuildLimitations.Add(UTF8_TO_TCHAR(L.c_str()));
		for (const auto& N : Admission.notes) LastBuildNotes.Add(UTF8_TO_TCHAR(N.c_str()));
		// what completion worked out and added for a need nobody named (a door, a window, a staircase): announced, so the
		// person can say otherwise (owner ruling 2026-10-03)
		if (Outcome.completion.is_object() && Outcome.completion.contains("slots"))
			for (const auto& S : Outcome.completion.at("slots"))
				if (S.value("added", false) && S.value("provenance", std::string()) == "derived")
					if (const auto* P = Understanding->validated.graph.part(S.value("filled_with", std::string()))) LastBuildAdded.Add(UTF8_TO_TCHAR(P->name.c_str()));
	}
	if (bPreview)
	{
		NEXA_UE_LOG(Display, TEXT("NexaPreview: %d planned entities after '%s' (%d parts, preview %d, provider %s)"), (int32)C->Plan.entities.size(),
		       UTF8_TO_TCHAR(Understanding->narrative.empty() ? "" : Understanding->narrative.back().c_str()), (int32)Understanding->validated.graph.parts.size(), PreviewsBuilt, UTF8_TO_TCHAR(C->Plan.provider_id.c_str()));
	}
	else
	{
		NEXA_UE_LOG(Display, TEXT("NexaBuild: %d planned entities from the understanding of '%s' (provider %s)"), (int32)C->Plan.entities.size(), UTF8_TO_TCHAR(Understanding->validated.graph.subject.c_str()), UTF8_TO_TCHAR(C->Plan.provider_id.c_str()));
	}
}

// What the machine is doing while the model works, in the log a person can read afterwards: process cpu, memory,
// threads, the window's frame rate, the pass and its note, and how long since the note last changed. Every 5 s while
// understanding, every 60 s otherwise; a warning when nothing has moved for two minutes.
void UNexaProjectionSubsystem::LogRuntimeDiagnostics(float DeltaTime)
{
	const double Now = FPlatformTime::Seconds();
	FrameSecondsAccum += DeltaTime; ++FramesAccum;
	FString Note; int32 Stage = -1;
	{ FScopeLock L(&ProgressLock); Note = ProgressNote; Stage = ProgressStage; }
	if (Note != LastProgressNoteSeen) { LastProgressNoteSeen = Note; LastProgressChangeSeconds = Now; }
	const bool bWorking = IsUnderstanding();
	const double Every = bWorking ? 5.0 : 60.0;
	if (Now - LastDiagnosticsSeconds < Every) return;
	const double Elapsed = Now - LastDiagnosticsSeconds; LastDiagnosticsSeconds = Now;
	const double Fps = FrameSecondsAccum > 0.0 ? FramesAccum / FrameSecondsAccum : 0.0; FrameSecondsAccum = 0.0; FramesAccum = 0;
	const FPlatformMemoryStats Mem = FPlatformMemory::GetStats();
	double CpuPercent = -1.0; int32 Threads = -1;
#if PLATFORM_WINDOWS
	{
		FILETIME CreatedAt, ExitedAt, KernelTime, UserTime;   // not 'Creation' or 'Kernel': those are members of this class
		if (GetProcessTimes(GetCurrentProcess(), &CreatedAt, &ExitedAt, &KernelTime, &UserTime))
		{
			const uint64 K = (uint64(KernelTime.dwHighDateTime) << 32) | KernelTime.dwLowDateTime, U = (uint64(UserTime.dwHighDateTime) << 32) | UserTime.dwLowDateTime;
			if (LastCpuSampleSeconds > 0.0 && Elapsed > 0.0) CpuPercent = 100.0 * double((K - LastKernelCpu100ns) + (U - LastUserCpu100ns)) / 1e7 / Elapsed / FPlatformMisc::NumberOfCoresIncludingHyperthreads();
			LastKernelCpu100ns = K; LastUserCpu100ns = U; LastCpuSampleSeconds = Now;
		}
		HANDLE Snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
		if (Snap != INVALID_HANDLE_VALUE)
		{
			THREADENTRY32 Te; Te.dwSize = sizeof(Te); Threads = 0; const DWORD Pid = GetCurrentProcessId();
			if (Thread32First(Snap, &Te)) { do { if (Te.th32OwnerProcessID == Pid) ++Threads; } while (Thread32Next(Snap, &Te)); }
			CloseHandle(Snap);
		}
	}
#endif
	const double SinceChange = Now - LastProgressChangeSeconds;
	// N10: the model runtime's own memory (its weights leave memory when it sleeps), the machine's free memory, what the
	// answer cache did so far, and the last pass's speed - so a run's log carries the whole picture, not this process alone
	int32 ModelMB = 0, CacheMem = 0, CacheDisk = 0, CacheMiss = 0; double LastPassTokPerS = 0.0;
	if (Composition.IsValid())
	{
		ModelMB = Composition->ModelMemoryMB();
		const nexa::application::AnswerCacheStats CS = Composition->CacheStats(); CacheMem = CS.l1_hits; CacheDisk = CS.l2_hits; CacheMiss = CS.misses;
		if (Composition->Model().lastSeconds() > 0.0) LastPassTokPerS = Composition->Model().lastTokens() / Composition->Model().lastSeconds();
	}
	NEXA_UE_LOG(Display, TEXT("NexaRuntime: cpu=%.0f%% (this process, all cores) mem=%d MB free=%d MB model_mem=%d MB cache=%d/%d/%d (memory/disk/model) last_pass=%.1f tok/s threads=%d fps=%.0f working=%d stage=%d since_last_progress=%.0fs note=\"%s\""),
	       CpuPercent, (int32)(Mem.UsedPhysical / (1024 * 1024)), (int32)(Mem.AvailablePhysical / (1024 * 1024)), ModelMB, CacheMem, CacheDisk, CacheMiss, LastPassTokPerS, Threads, Fps, bWorking ? 1 : 0, Stage, bWorking ? SinceChange : 0.0, *Note.Left(120));
	if (bWorking && SinceChange > 120.0)
		NEXA_UE_LOG(Warning, TEXT("NexaRuntime: nothing has moved for %.0f s while the model works (last note: \"%s\"). On this CPU one long answer can take that long; if this repeats without a new note the model call is stuck."), SinceChange, *Note.Left(120));
}

// The acknowledgement a person asked for: the thing is built, what it is made of, what was assumed, how long it took.
// Since 2026-10-28 these are the contract's DETAIL (the whole account, given on "explain"); the reply is the contract.
FString UNexaProjectionSubsystem::BuildAcknowledgementWords() const
{
	if (!Understanding.IsValid() || !Understanding->ok) return FString();
	// nothing was built: the reply asks NEXA's question in plain words (owner ruling 2026-10-02); the card lists them all.
	// Until then this said "Construction is incomplete: N things still open" and offered one fixed staircase sentence,
	// whatever was actually open.
	if (!LastRefusal.IsEmpty())
	{
		// what is on screen: a rough sketch of this very thing, or an earlier thing left exactly as it was (2026-10-02:
		// the owner's built home was called "a coarse preview" while a refused new request left it untouched)
		const FString OnScreen = bWorldIsPreview ? TEXT(" What you see is a rough sketch of it.")
		                       : (Kernel && !Kernel->view().entities().empty() ? TEXT(" What is on screen is unchanged.") : FString());
		if (Questions.Num() == 1) return TEXT("Not built yet. NEXA has a question for you:") + OnScreen;
		if (Questions.Num() > 1) return FString::Printf(TEXT("Not built yet. NEXA has %d questions for you:"), Questions.Num()) + OnScreen;
		return TEXT("Not built yet. NEXA could not put why into one question; here is the reason as it stands:") + OnScreen;
	}
	const FString Thing = UTF8_TO_TCHAR(Understanding->validated.graph.subject.c_str());
	// N7: "built" only when the construction gate passed; otherwise the coarse-concept wording, with what is missing.
	// The person is told the same honest facts as the backend's status line (coarse, unmeasured, not simulated, not
	// checked by an engineer) in plain words - never "GEOMETRY_GENERATED" or "construction gate" (owner ruling 2026-10-02).
	FString Line = Understanding->construction_gate.passed && LastBuildEntities > 0
		? TEXT("Your ") + Thing + TEXT(" is built as a rough first version. Sizes are guesses; nothing was measured or checked by an engineer.")
		: FString(UTF8_TO_TCHAR(nexa::application::NexaApplication::statusLine(*Understanding).c_str()));
	Line += FString::Printf(TEXT(" %d parts, %d pieces you can select and change."), (int32)Understanding->validated.graph.parts.size(), LastBuildEntities);
	// what was left out of the model's answer, so the person can correct it by talking (decision X5)
	for (const FString& N : LastBuildNotes) Line += TEXT(" ") + N;
	if (LastBuildLimitations.Num() > 0)
		Line += FString::Printf(TEXT(" %d thing%s %s not done yet; \"Show the parts\" lists %s."), LastBuildLimitations.Num(), LastBuildLimitations.Num() == 1 ? TEXT("") : TEXT("s"),
			LastBuildLimitations.Num() == 1 ? TEXT("is") : TEXT("are"), LastBuildLimitations.Num() == 1 ? TEXT("it") : TEXT("them"));
	// "Took 0 s" after the first reply's waiting time needs its reason (owner's run 2026-10-19 18:51): every answer was kept from before
	Line += TEXT(" Took ") + PlainDuration(LastBuildSeconds) + (bLastBuildFromKeptAnswers ? TEXT(": the local model had answered this before, and its answers were kept on this machine") : TEXT("")) + TEXT(".");
	// What NEXA assumed, point-wise: each with its reason and the sentence that changes it (owner's process of 2026-10-22:
	// NEXA never asks first; it assumes what nobody said, builds, then says what it assumed and why). The one account the
	// CLI prints too, read from the understanding and the plan's assumed layers. Until 2026-10-22 this searched the
	// provider's notes for set phrases ("door on the south face", "pitched roof was added", "nobody said how many").
	if (Understanding->construction_gate.passed && LastBuildEntities > 0)
	{
		const std::string Account = nexa::application::assumptionsAccount(Understanding->validated.graph, LastBuildAssumed, LastBuiltSizes);
		if (!Account.empty()) Line += TEXT("\n\n") + FString(UTF8_TO_TCHAR(Account.c_str())) + TEXT("\n\n");
		else Line += TEXT(" ");
	}
	else Line += TEXT(" ");
	Line += TEXT("Click any part, or tell me what to change.");
	return Line;
}

// The first build's contract (2026-10-28): Requested from the request itself, Assumed with levels, Verified on the
// built world and the checks the admission ran, Now from the parts and the pieces. The older account is its detail.
FString UNexaProjectionSubsystem::BuildAcknowledgement()
{
	const FString Old = BuildAcknowledgementWords();
	if (Old.IsEmpty() || !Understanding.IsValid() || !Understanding->ok) return Old;
	using R = nexa::revision::OutcomeContract::Result;
	nexa::revision::OutcomeInputs In;
	In.said = Understanding->validated.graph.source_prompt; In.old_reply = TCHAR_TO_UTF8(*Old);
	const bool bBuilt = LastRefusal.IsEmpty() && Understanding->construction_gate.passed && LastBuildEntities > 0;
	In.result = bBuilt ? R::Built : R::NotBuilt;
	In.graph = &Understanding->validated.graph; In.gate = &Understanding->construction_gate; In.assessment = &Understanding->validated.assessment;
	In.plan = Creation.IsValid() ? &Creation->Plan : &LastPlanApplied; In.plan_before = In.plan;
	for (const FString& L : LastBuildLimitations) In.limitations.push_back(TCHAR_TO_UTF8(*L));
	for (const FString& N : LastBuildNotes) In.notes.push_back(TCHAR_TO_UTF8(*N));
	for (const FOpenQuestion& Q : Questions) In.open_questions.push_back(TCHAR_TO_UTF8(*Q.Ask));
	In.world = Kernel ? &Kernel->view() : nullptr; In.built = Creation.IsValid() ? &Creation->State : &LastState;
	In.after = FingerprintsNow(); In.built_sizes = LastBuiltSizes; In.seconds = LastBuildSeconds; In.from_kept_answers = bLastBuildFromKeptAnswers; In.drawing = Creation.IsValid();
	LastContract = nexa::revision::composeOutcome(In); bHasOutcome = true;
	return UTF8_TO_TCHAR(LastContract.reply().c_str());
}

// The contract of a sentence, from what SayRead's path left behind and what the world shows now; the reply is its four blocks.
void UNexaProjectionSubsystem::ComposeOutcome(const FString& Said, const FString& ReadNote, const FString& Old, bool bOk, const nexa::planning::CreationPlan& PlanBefore, const TArray<FString>& AddedBefore,
                                              const nexa::revision::Fingerprints& Before, const std::vector<nexa::revision::StatedFact>& StatedBefore, double Seconds, FString& OutReply)
{
	using R = nexa::revision::OutcomeContract::Result;
	nexa::revision::OutcomeInputs In;
	In.said = TCHAR_TO_UTF8(*Said);
	FString Note = ReadNote; if (!LastCopiesNote.IsEmpty()) { if (!Note.IsEmpty()) Note += TEXT(" "); Note += LastCopiesNote.TrimStartAndEnd(); }
	In.read_note = TCHAR_TO_UTF8(*Note); In.old_reply = TCHAR_TO_UTF8(*Old);
	switch (SaidKind)
	{
		case ESaidKind::Started: In.result = R::Started; break;
		case ESaidKind::Built: In.result = R::Built; break;
		case ESaidKind::NotBuilt: In.result = R::NotBuilt; break;
		case ESaidKind::Changed: In.result = R::Changed; break;
		case ESaidKind::Rebuilt: In.result = R::Rebuilt; break;
		case ESaidKind::Refused: In.result = R::Refused; break;
		case ESaidKind::NotApplied: In.result = R::NotApplied; break;
		case ESaidKind::Answered: In.result = R::Answered; break;
		case ESaidKind::Pending: In.result = R::Pending; break;
		case ESaidKind::View: In.result = R::View; break;
		case ESaidKind::TakenBack: In.result = R::TakenBack; break;
		case ESaidKind::PutBack: In.result = R::PutBack; break;
		default: In.result = bOk ? R::Nothing : R::Refused; break;
	}
	if (Understanding.IsValid() && Understanding->ok) { In.graph = &Understanding->validated.graph; In.gate = &Understanding->construction_gate; In.assessment = &Understanding->validated.assessment; }
	In.plan_before = &PlanBefore; In.plan = Creation.IsValid() ? &Creation->Plan : &LastPlanApplied;
	if (bHasAmendment) In.amendment = &LastAmendment;
	if (bHasChange) In.change = &LastChange;
	if ((SaidKind == ESaidKind::Changed || SaidKind == ESaidKind::Rebuilt) && PendingAssumed.open()) In.chose = &PendingAssumed;
	if (PendingQuestion.open()) In.asked = &PendingQuestion;
	for (const FString& L : LastBuildLimitations) In.limitations.push_back(TCHAR_TO_UTF8(*L));
	for (const FString& N : LastBuildNotes) In.notes.push_back(TCHAR_TO_UTF8(*N));
	for (const FString& A : LastBuildAdded) if (!AddedBefore.Contains(A)) In.added_parts.push_back(TCHAR_TO_UTF8(*A));
	for (const FOpenQuestion& Q : Questions) In.open_questions.push_back(TCHAR_TO_UTF8(*Q.Ask));
	In.world = Kernel ? &Kernel->view() : nullptr; In.built = Creation.IsValid() ? &Creation->State : &LastState;
	In.before = Before; In.after = FingerprintsNow(); In.stated_before = StatedBefore; In.built_sizes = LastBuiltSizes;
	In.seconds = Seconds; In.drawing = Creation.IsValid();
	if ((In.result == R::TakenBack || In.result == R::PutBack) && !Revisions.empty()) { const auto It = HashAtRevision.find(Revisions.cursor()); if (It != HashAtRevision.end()) In.hash_expected = It->second; }
	LastContract = nexa::revision::composeOutcome(In); bHasOutcome = true;
	OutReply = UTF8_TO_TCHAR(LastContract.reply().c_str());
	LedgerRef().append(LastContract);
}

nexa::revision::Fingerprints UNexaProjectionSubsystem::FingerprintsNow() const
{
	if (!Kernel) return nexa::revision::Fingerprints{};
	return nexa::revision::fingerprintsOf(Kernel->view(), Creation.IsValid() ? Creation->State : LastState);
}

// one ledger per session, under logs/outcomes beside the other logs (log_paths.hpp); a test run is labelled as one
nexa::revision::OutcomeLedger& UNexaProjectionSubsystem::LedgerRef()
{
	if (!Ledger)
	{
		Ledger = MakeUnique<nexa::revision::OutcomeLedger>(GIsAutomationTesting ? "studio-test" : "studio", std::filesystem::path(), std::filesystem::path(TCHAR_TO_UTF8(*FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()))));
		NEXA_UE_LOG(Display, TEXT("NexaOutcome: the ledger of this session is %s"), UTF8_TO_TCHAR(Ledger->file().string().c_str()));
	}
	return *Ledger;
}

FString UNexaProjectionSubsystem::PlainDuration(double Seconds)
{
	// "9 min 14 s", "45 s": a person reads minutes, not "554 s" (2026-10-02)
	const int32 S = FMath::Max(0, FMath::RoundToInt(Seconds));
	return S < 60 ? FString::Printf(TEXT("%d s"), S) : FString::Printf(TEXT("%d min %d s"), S / 60, S % 60);
}

FString UNexaProjectionSubsystem::UnderstandingProgress() const { FScopeLock L(&ProgressLock); return ProgressNote; }
int32 UNexaProjectionSubsystem::UnderstandingStage() const { FScopeLock L(&ProgressLock); return ProgressStage; }
void UNexaProjectionSubsystem::UnderstandingNoteAndStage(FString& OutNote, int32& OutStage) const { FScopeLock L(&ProgressLock); OutNote = ProgressNote; OutStage = ProgressStage; }

bool UNexaProjectionSubsystem::UnderstandingJustFinished()
{
	const bool Was = bUnderstandingFinished;
	bUnderstandingFinished = false;
	return Was;
}

bool UNexaProjectionSubsystem::SaveUnderstanding(const FString& Path) const
{
	if (!Understanding.IsValid()) return false;
	return nexa::application::NexaApplication::save(*Understanding, std::string(TCHAR_TO_UTF8(*Path)));
}

bool UNexaProjectionSubsystem::LoadUnderstanding(const FString& Path, FString& OutReply)
{
	nexa::application::UnderstandingResult R;
	if (!Compose().Application().load(std::string(TCHAR_TO_UTF8(*Path)), R))
	{
		OutReply = TEXT("That is not an understanding NEXA can read: ") + Path;
		return false;
	}
	Understanding = MakeShared<nexa::application::UnderstandingResult>(MoveTemp(R));
	bUnderstandingFinished = true;
	OutReply = FString::Printf(TEXT("Brought back: %s, %d parts; %s."), UTF8_TO_TCHAR(Understanding->validated.graph.subject.c_str()),
		(int32)Understanding->validated.graph.parts.size(), UTF8_TO_TCHAR(Understanding->validated.assessment.summary().c_str()));
	NEXA_UE_LOG(Display, TEXT("NexaUnderstandingLoaded: %s"), *OutReply);
	BuildFromUnderstanding();
	return true;
}
