#include "NexaProjectionSubsystem.h"
#include "NexaLog.h"
#include "NexaComposition.h"
#include "nexa/application/planning_service.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/application/open_questions.hpp"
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
	struct FSink final : nexa::creation::IWorldSink
	{
		WorldKernel* Kernel = nullptr;
		nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& CS) override { return Kernel->submit(CS); }
	};
	nexa::planning::CreationPlan Plan;
	nexa::creation::UserEdits Edits;
	nexa::creation::SynthesisState State;
	FSink Sink;
	std::unique_ptr<nexa::creation::Synthesiser> Synthesiser;
	FString Explanation;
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

void UNexaProjectionSubsystem::Deinitialize()
{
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
	}
	catch (const std::exception& Ex) { OutError = FString::Printf(TEXT("PARSE_ERROR: %s"), UTF8_TO_TCHAR(Ex.what())); Kernel = nullptr; Compose().DropKernel(); return false; }
	for (auto& Pair : Actors) if (Pair.Value) Pair.Value->Destroy();
	Actors.Empty(); ClearQueues(); SelectedId = 0; IsolatedId = 0; LastAppliedGeneration = 0;
	ProjectAll();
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
	for (const DeltaEntry& E : D.entries)
	{
		switch (E.kind)
		{
			case DeltaEntry::Kind::Added: Enqueue(E.id); break;   // spawned by SpawnSome under the per-tick budget
			case DeltaEntry::Kind::Changed: Reconfigure(E.id); break;
			case DeltaEntry::Kind::Removed: Remove(E.id); break;
		}
	}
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
		if (Found && *Found) (*Found)->ApplyDynamic(NexaRender::DynamicOffset(Bag));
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
	if (Creation->State.done()) { Creation.Reset(); bCreationFinished = true; return; }
	const auto Outcome = Creation->Synthesiser->runNext(Creation->State);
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
 *  was answered 'I do not know the word "good" as something to do'). Every word must be one of these. */
static bool IsPleasantry(const FString& Words, bool& bGreeting, bool& bFarewell)
{
	static const TSet<FString> Kind = { TEXT("hello"), TEXT("hi"), TEXT("hey"), TEXT("thanks"), TEXT("thank"), TEXT("you"), TEXT("good"), TEXT("nice"), TEXT("great"),
	                                    TEXT("well"), TEXT("done"), TEXT("job"), TEXT("work"), TEXT("perfect"), TEXT("ok"), TEXT("okay"), TEXT("cool"), TEXT("awesome"),
	                                    TEXT("love"), TEXT("like"), TEXT("it"), TEXT("this"), TEXT("that"), TEXT("nexa"), TEXT("wow"), TEXT("super"), TEXT("fine"),
	                                    TEXT("excellent"), TEXT("amazing"), TEXT("brilliant"), TEXT("lovely"), TEXT("beautiful"), TEXT("impressive"), TEXT("correct"),
	                                    TEXT("right"), TEXT("exactly"), TEXT("very"), TEXT("so"), TEXT("really"), TEXT("much"), TEXT("a"), TEXT("lot"), TEXT("please"),
	                                    TEXT("bye"), TEXT("goodbye"), TEXT("i") };
	TArray<FString> Parts;
	Words.ToLower().Replace(TEXT("!"), TEXT(" ")).Replace(TEXT("."), TEXT(" ")).Replace(TEXT(","), TEXT(" ")).ParseIntoArrayWS(Parts);
	if (Parts.Num() == 0 || Parts.Num() > 7) return false;
	bGreeting = false; bFarewell = false;
	for (const FString& P : Parts)
	{
		if (!Kind.Contains(P)) return false;
		if (P == TEXT("hello") || P == TEXT("hi") || P == TEXT("hey")) bGreeting = true;
		if (P == TEXT("bye") || P == TEXT("goodbye")) bFarewell = true;
	}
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

bool UNexaProjectionSubsystem::BeginCreation(const FString& Words, FString& OutReply)
{
	// Everything that interprets or plans is owned by the composition root; this function only asks it.
	FNexaComposition& Root = Compose();
	auto Compiled = Root.Compile(std::string(TCHAR_TO_UTF8(*Words)));
	if (!Compiled.ok)
	{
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
	OutReply = Reply;
	History.record(TCHAR_TO_UTF8(*Words), {TCHAR_TO_UTF8(*Reply)}, Kernel ? Kernel->generation() : 0, true);
	return true;
}

bool UNexaProjectionSubsystem::Say(const FString& Words, FString& OutReply)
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
	if (IsPleasantry(Trimmed, bGreeting, bFarewell))
	{
		OutReply = bFarewell ? TEXT("Bye for now. Your work stays as it is.")
		         : bGreeting ? TEXT("Hello. Say what to make or change.")
		                     : TEXT("Thank you. Tell me what to change next, or click any part.");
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
	// Owner ruling 2026-09-27: a sentence about a part NEXA understood changes the UNDERSTANDING - a size or a shape,
	// stated by the person, with provenance - and the thing is planned and built again from it. Only a sentence that
	// is not about the understanding (a colour, a view, a part of a template world) goes to the world-level conversation.
	if (Understanding.IsValid() && Understanding->ok && !IsUnderstanding())
	{
		nexa::knowledge::PhysicalGraph Trial = Understanding->validated.graph;
		// the sizes on screen now are what a relative change starts from when the understanding holds none (2026-10-02)
		const nexa::application::Amendment A = nexa::application::amendUnderstanding(Trial, std::string(TCHAR_TO_UTF8(*Trimmed)), &LastBuiltSizes);
		// a question, or a part's name alone: answered from what NEXA knows; nothing changes, and the part asked about
		// is selected, so its card is beside the answer (2026-10-02: "there are six windows?" took a window away)
		if (!A.answer.empty())
		{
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
			// the amended thing is drawn at once as a preview, then judged as a final build: a refused final keeps the
			// preview on screen and says why, as every refusal does. What the person had selected stays selected.
			KeepSelectionThroughRebuild();
			bWorldIsPreview = true;
			BuildFromUnderstanding(true);
			const int32 RevisionBeforeFinal = BuildRevision;
			BuildFromUnderstanding(false);
			FString Reply;
			for (const auto& L : A.explanation) { Reply += UTF8_TO_TCHAR(L.c_str()); Reply += TEXT(" "); }
			if (!CopiesNote.IsEmpty()) { Reply += CopiesNote.TrimStart(); Reply += TEXT(" "); }
			// the person hears what happened to the thing, not only to what NEXA knows (2026-10-02, C1-W5-QA): built again,
			// with its pieces, or not built and where the open questions are
			if (!LastRefusal.IsEmpty())
				Reply += Questions.Num() == 1 ? TEXT("Still not built; one question is still open.")
				       : Questions.Num() > 1 ? FString::Printf(TEXT("Still not built; %d questions are still open."), Questions.Num())
				       : TEXT("Still not built; the reason stands.");
			else if (BuildRevision != RevisionBeforeFinal && LastBuildEntities > 0) Reply += FString::Printf(TEXT("Built again: %d pieces you can select and change."), LastBuildEntities);
			OutReply = Reply;
			History.record(TCHAR_TO_UTF8(*Trimmed), A.explanation, Kernel ? Kernel->generation() : 0, true);
			const FString Dir = FPaths::ProjectSavedDir() / TEXT("understandings");
			IFileManager::Get().MakeDirectory(*Dir, true);
			SaveUnderstanding(Dir / TEXT("last.json"));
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
			OutReply = UTF8_TO_TCHAR(A.problem.c_str());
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
				OutReply = Ok ? (Out.proposal.history.redo ? TEXT("Put back.") : TEXT("Taken back.")) : Done;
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
					FString CreateReply;
					if (BeginCreation(Trimmed, CreateReply)) { OutReply = CreateReply; return true; }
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
			OutReply = Reply.IsEmpty() ? TEXT("Done.") : Reply;
			return true;
		}
		// not a change: perhaps a request to make something new
		FString CreateReply;
		if (BeginCreation(Trimmed, CreateReply)) { OutReply = CreateReply; return true; }
		OutReply = UTF8_TO_TCHAR(Out.problem.c_str());
		if (!OutReply.EndsWith(TEXT("."))) OutReply += TEXT(".");
		History.record(TCHAR_TO_UTF8(*Trimmed), {TCHAR_TO_UTF8(*OutReply)}, 0, false, true);
		return false;
	}
	if (BeginCreation(Trimmed, OutReply)) return true;
	History.record(TCHAR_TO_UTF8(*Trimmed), {TCHAR_TO_UTF8(*OutReply)}, 0, false, true);
	return false;
}

void UNexaProjectionSubsystem::Hide(uint64 Entity) { Hidden.Add(Entity); RefreshIsolation(); }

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
	if (!Kernel || !Kernel->undo()) { OutReply = TEXT("There is nothing to take back."); return false; }
	History.markUndone();
	OutReply = TEXT("Taken back.");
	return true;
}

bool UNexaProjectionSubsystem::RedoInstruction(FString& OutReply)
{
	if (!Kernel || !Kernel->redo()) { OutReply = TEXT("There is nothing to put back."); return false; }
	History.markRedone();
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
double UNexaProjectionSubsystem::GetTime() const { return Kernel ? Kernel->clock().time() : 0.0; }
double UNexaProjectionSubsystem::GetDuration() const { return Kernel ? Kernel->clock().duration() : 0.0; }
void UNexaProjectionSubsystem::Play() { if (Kernel) Kernel->clock().play(); }
void UNexaProjectionSubsystem::Pause() { if (Kernel) Kernel->clock().pause(); }
bool UNexaProjectionSubsystem::IsPlaying() const { return Kernel && Kernel->clock().playing(); }

// ---------------- selection / isolation

void UNexaProjectionSubsystem::Select(uint64 Entity)
{
	KeptPart.Empty(); KeptName.Empty();   // a selection made now replaces one kept through a rebuild
	if (SelectedId && SelectedId != Entity) if (ANexaEntityActor* Old = ActorFor(SelectedId)) Old->SetHighlighted(false);
	SelectedId = Entity;
	if (ANexaEntityActor* A = ActorFor(Entity)) A->SetHighlighted(true);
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
	if (UnderstandingFuture.IsValid()) { OutReply = TEXT("Still working out the last thing you asked for. Give it a moment."); return false; }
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
	// While the model works the window has nothing new to show, yet at full rate it took over a third of this machine
	// and halved the model's speed (3.0 to 1.4 tokens a second, measured). Twenty frames a second keeps the interface
	// alive and gives the rest to the work; the rate is restored the moment the answer lands.
	if (GEngine) { FrameRateBefore = GEngine->GetMaxFPS(); GEngine->SetMaxFPS(20.f); }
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
		const nexa::models::ModelError Started = Comp->StartModel();
		if (!Started.ok()) { R.ok = false; R.error_code = Started.code; R.detail = Started.detail; return R; }
		// starting the runtime takes time of its own; if the window closed during it, do not go on to ask anything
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
		}, Cancel);
	});
	OutReply = C.ModelRunning()
		? TEXT("I have no ready-made way to build that, so I am working out what it is made of. The outline comes first; the rest fills in behind it.")
		: TEXT("I have no ready-made way to build that, so I am starting the local model to work out what it is made of. On this machine that takes a few minutes; the outline comes first.");
	return true;
}

void UNexaProjectionSubsystem::PollUnderstanding()
{
	// a milestone landed while the model still works: show what there is, built coarsely, so the person sees it grow
	if (UnderstandingFuture.IsValid() && !UnderstandingFuture.IsReady())
	{
		TSharedPtr<nexa::application::UnderstandingResult> Preview;
		{ FScopeLock L(&ProgressLock); Preview = PendingPreview; PendingPreview.Reset(); }
		// a snapshot that landed just as the stop was raised is still a snapshot of abandoned work
		if (Preview.IsValid() && nexa::foundation::stopRequested(CancelToken))
		{
			NEXA_UE_LOG(Display, TEXT("NexaCancel: a preview arrived after the stop and was discarded; the world is unchanged"));
			return;
		}
		if (Preview.IsValid())
		{
			Understanding = Preview;
			bUnderstandingFinished = false;
			BuildFromUnderstanding(true);
		}
		return;
	}
	if (!UnderstandingFuture.IsValid() || !UnderstandingFuture.IsReady()) return;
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
		BuildFromUnderstanding();   // asks the registry; records the selection and the coverage it settles into the understanding
		SaveUnderstanding(Dir / TEXT("last.json"));
	}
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
	const auto Admission = nexa::application::admitConstruction(Understanding->validated, Outcome, CancelToken);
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
		LastBuildEntities = 0; LastBuildAssumptions.Empty(); LastBuildLimitations.Empty();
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
		LastBuildAssumptions.Reset(); LastBuildLimitations.Reset();
		for (const auto& A : C->Plan.assumptions) LastBuildAssumptions.Add(UTF8_TO_TCHAR(A.c_str()));
		for (const auto& L : C->Plan.limitations) LastBuildLimitations.Add(UTF8_TO_TCHAR(L.c_str()));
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
	NEXA_UE_LOG(Display, TEXT("NexaRuntime: cpu=%.0f%% (this process, all cores) mem=%d MB threads=%d fps=%.0f working=%d stage=%d since_last_progress=%.0fs note=\"%s\""),
	       CpuPercent, (int32)(Mem.UsedPhysical / (1024 * 1024)), Threads, Fps, bWorking ? 1 : 0, Stage, bWorking ? SinceChange : 0.0, *Note.Left(120));
	if (bWorking && SinceChange > 120.0)
		NEXA_UE_LOG(Warning, TEXT("NexaRuntime: nothing has moved for %.0f s while the model works (last note: \"%s\"). On this CPU one long answer can take that long; if this repeats without a new note the model call is stuck."), SinceChange, *Note.Left(120));
}

// The acknowledgement a person asked for: the thing is built, what it is made of, what was assumed, how long it took.
FString UNexaProjectionSubsystem::BuildAcknowledgement() const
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
	TArray<FString> Assumed;
	for (const FString& A : LastBuildAssumptions)
	{
		// Only what NEXA chose for the thing itself, said as the person would say it. How NEXA read a part's name ("roof is
		// taken as the roof by its name") is its reasoning, on the parts card, not a choice to announce (2026-10-02: the
		// reply read "NEXA chose foundation is taken as the foundation; ... above the top storey").
		if (A.Contains(TEXT("door on the south face"))) Assumed.Add(TEXT("a door and windows"));
		else if (A.Contains(TEXT("pitched roof was added"))) Assumed.Add(TEXT("a roof"));
		// how many windows when nobody said: the planner's own line, "8 of 'window', one on each side of each storey: ..."
		else if (A.Contains(TEXT("nobody said how many")))
		{
			const int32 Q1 = A.Find(TEXT("'"));
			const int32 Q2 = Q1 >= 0 ? A.Find(TEXT("'"), ESearchCase::CaseSensitive, ESearchDir::FromStart, Q1 + 1) : INDEX_NONE;
			const FString Name = Q1 >= 0 && Q2 > Q1 ? A.Mid(Q1 + 1, Q2 - Q1 - 1) : FString(TEXT("window"));
			Assumed.Add(FString::Printf(TEXT("%d "), FCString::Atoi(*A)) + FString(UTF8_TO_TCHAR(nexa::application::amendment_detail::plural(std::string(TCHAR_TO_UTF8(*Name))).c_str()))
			            + TEXT(", one on each side of each floor"));
		}
	}
	// short, so it does not cover the thing it announces; the parts list carries the detail. Only what is there is said:
	// "0 not done" told the owner nothing (2026-10-02)
	if (Assumed.Num() > 0) Line += TEXT(" NEXA chose ") + FString::Join(Assumed, TEXT("; ")) + TEXT(". Say otherwise and NEXA changes it.");
	if (LastBuildLimitations.Num() > 0)
		Line += FString::Printf(TEXT(" %d thing%s %s not done yet; \"Show the parts\" lists %s."), LastBuildLimitations.Num(), LastBuildLimitations.Num() == 1 ? TEXT("") : TEXT("s"),
			LastBuildLimitations.Num() == 1 ? TEXT("is") : TEXT("are"), LastBuildLimitations.Num() == 1 ? TEXT("it") : TEXT("them"));
	Line += TEXT(" Took ") + PlainDuration(LastBuildSeconds) + TEXT(". Click any part, or tell me what to change.");
	return Line;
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
