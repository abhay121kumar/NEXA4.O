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
#include "nexa/behaviour/evaluate.hpp"
#include "nexa/creation/construction_schedule.hpp"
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
	bool bFromUnderstanding = false;   // a coarse preview of what NEXA understood so far (a test that approves every proposal), not a template
};

// The world the dialogue writes: this subsystem's kernel, whichever one stands now (NewWorld replaces it; the pointer is
// read at every call, never kept). The same contract the CLI meets with its log (nexa::revision::IRevisionWorld).
struct UNexaProjectionSubsystem::FDialogueWorld final : nexa::revision::IRevisionWorld
{
	UNexaProjectionSubsystem* Owner = nullptr;
	nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& CS) override { return Owner->Kernel->submit(CS); }
	const nexa::world::World* view() const override { return Owner->Kernel ? &Owner->Kernel->view() : nullptr; }
	bool undoGroup(const std::vector<std::uint64_t>& Numbers) override { return Owner->Kernel && Owner->Kernel->undoGroup(Numbers); }
	bool redoGroup(const std::vector<std::uint64_t>& Numbers) override { return Owner->Kernel && Owner->Kernel->redoGroup(Numbers); }
	bool canRedoGroup(const std::vector<std::uint64_t>& Numbers) const override { return Owner->Kernel && Owner->Kernel->canRedoGroup(Numbers); }
	std::uint64_t newestTransaction() const override { return Owner->Kernel ? Owner->Kernel->newestTransaction() : 0; }
};

// The one conversation (the owner's ruling of 2026-11-06), built on first use with what this process provides: how it plans
// (the composition root's knowledge lookup and completion), the rates and the words a brief is read with, whether the local
// model may be asked, where this machine keeps what NEXA learns, and the world it writes.
nexa::dialogue::Dialogue& UNexaProjectionSubsystem::TalkRef()
{
	if (Talk.IsValid()) return *Talk;
	FNexaComposition& C = Compose();
	TalkWorld = MakeShared<FDialogueWorld>();
	TalkWorld->Owner = this;
	nexa::dialogue::Services S;
	S.planner_for = [this](const nexa::application::UnderstandingResult&)
	{
		return nexa::revision::Planner([this](nexa::knowledge::ValidatedPhysicalGraph& G, int Revision) { return Compose().PlanWorldCompleting(G, G.graph.source_prompt, Revision); });
	};
	S.rates = &C.GetRates(); S.prices = &C.GetPrices(); S.vocabulary = &C.GetBriefVocabulary(); S.learned_words = &C.GetBriefWords();
	S.model_available = [this]() { return bLocalModelAllowed && Compose().ModelConfigured(); };
	S.exe_dir = std::filesystem::path(std::string(TCHAR_TO_UTF8(*FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()))));
	S.ledger_label = GIsAutomationTesting ? "studio-test" : "studio";
	S.learning_source = [] { return "studio " + nexa::foundation::runStamp(); };
	S.learning_off = GIsAutomationTesting;   // a test's adds and taught phrases are not a person's
	S.offer_how = "click it";
	// a whole build replaces what stands: a new kernel and no actors; the selection is found again by name as the pieces land
	S.clear_world = [this](const std::string& Reason) { KeepSelectionThroughRebuild(); NewWorld(UTF8_TO_TCHAR(Reason.c_str())); };
	S.world_snapshot = [this]() { return Kernel && !Kernel->view().entities().empty() ? Kernel->view().dump() : std::string(); };
	S.world_restore = [this](const std::string& Saved)
	{
		Kernel = Compose().ResetKernel(nexa::world::World::fromString(Saved));
		for (auto& Pair : Actors) if (Pair.Value) Pair.Value->Destroy();
		Actors.Empty(); ClearQueues(); SelectedId = 0; IsolatedId = 0; LastAppliedGeneration = 0;
		ProjectAll();
		RestAtTheEndOfTheBuild();
	};
	S.world_undo = [this]() { return Kernel && Kernel->undo(); };
	S.world_redo = [this]() { return Kernel && Kernel->redo(); };
	S.cancel = [this]() { return CancelToken; };
	Talk = MakeShared<nexa::dialogue::Dialogue>(*TalkWorld, MoveTemp(S), bApproveEveryProposal);
	NEXA_UE_LOG(Display, TEXT("NexaDialogue: the conversation is the backend's (nexa::dialogue), %s"), bApproveEveryProposal ? TEXT("every proposal approved as made") : TEXT("proposals approved by the person"));
	return *Talk;
}

// A design handed to the dialogue: the final answer of a request, a loaded understanding, the sizes milestone. Proposed
// (nothing built; the panel draws the draft), or built at once when every proposal is approved as made; not admitted:
// nothing is drawn, the refusal and NEXA's questions stand (RefusalText, OpenQuestions). True when proposed or built.
bool UNexaProjectionSubsystem::OpenDesign()
{
	if (!Understanding.IsValid() || !Understanding->ok) return false;
	if (Understanding->cancelled || nexa::foundation::stopRequested(CancelToken))
	{
		NEXA_UE_LOG(Display, TEXT("NexaCancel: build refused for a stopped request (%s); the world is unchanged"), *FString(UTF8_TO_TCHAR(nexa::foundation::stopReason(CancelToken).c_str())));
		return false;
	}
	bool bFromKept = false;
	if (CacheMissesAtStart >= 0) { const auto St = Compose().CacheStats(); bFromKept = St.misses == CacheMissesAtStart && St.l1_hits + St.l2_hits > CacheHitsAtStart; }
	using R = nexa::revision::OutcomeContract::Result;
	const nexa::dialogue::Turn T = TalkRef().open(*Understanding, bFromKept);
	if (T.result == R::Proposed) ClearSketchOverlay();   // the sketch of the passes gives way to the draft
	AdoptFromDialogue();
	if (T.overlay == nexa::dialogue::Overlay::Redraw) { ClearProposalOverlay(); ShowProposalOverlay(); }
	else if (T.overlay == nexa::dialogue::Overlay::Clear) ClearProposalOverlay();
	if (T.world_changed)
	{
		// the pieces are queued for drawing now, in this very call (as the stepped creation's first stage landed in its own
		// frame): whoever waits for the drawing to settle sees the work pending at once
		bWorldIsPreview = false; ApplyDeltas(); ++Shown; RestAtTheEndOfTheBuild(); bCreationFinished = true;
		NEXA_UE_LOG(Display, TEXT("NexaBuild: %d pieces from the understanding of '%s' (hash %llu, revision 1 of 1)"), EntityCount(), UTF8_TO_TCHAR(Understanding->validated.graph.subject.c_str()), (unsigned long long)ContentHash());
	}
	if (!LastRefusal.IsEmpty())
	{
		NEXA_UE_LOG(Display, TEXT("NexaRefused: %s"), *LastRefusal);
		for (const FOpenQuestion& Q : Questions) NEXA_UE_LOG(Display, TEXT("NexaQuestion: %s%s"), *Q.Ask, Q.Example.IsEmpty() ? TEXT("") : *(FString(TEXT(" | example: ")) + Q.Example));
		if (bWorldIsPreview) NEXA_UE_LOG(Display, TEXT("NexaRefused:   the coarse preview stays on screen as a concept; it is not built"));
	}
	return T.result == R::Built || T.result == R::Proposed;
}

// The mirrors the panel, the views and the tests read, set from the dialogue after every turn. What NEXA understands is
// mirrored only when no request is in flight: while the model works, `Understanding` is the sketch of the answer so far.
void UNexaProjectionSubsystem::AdoptFromDialogue()
{
	if (!Talk.IsValid()) return;
	const nexa::dialogue::Dialogue& T = *Talk;
	if (T.hasDesign() && !IsUnderstanding())
	{
		if (!Understanding.IsValid()) Understanding = MakeShared<nexa::application::UnderstandingResult>();
		*Understanding = T.understanding();
	}
	LastRefusal = UTF8_TO_TCHAR(T.refusal().c_str());
	LastSuggestion = UTF8_TO_TCHAR(T.offered().c_str());
	Questions.Reset();
	for (const auto& Q : T.openQuestions()) Questions.Add({UTF8_TO_TCHAR(Q.ask.c_str()), UTF8_TO_TCHAR(Q.example.c_str()), Q.answerable});
	if (T.designStands()) { LastPlanApplied = T.planApplied(); LastState = T.stateApplied(); LastBuiltSizes = T.builtSizes(); }
	LastSelection = T.lastSelection();
}

// What this subsystem does with a turn: the draft's drawing, the selection the answer is about, the world that moved (the
// views, the clock, the saved understanding, the clocks the tests read), and the history the panel shows.
void UNexaProjectionSubsystem::ApplyTurn(const nexa::dialogue::Turn& T, const FString& Said, double T0)
{
	using R = nexa::revision::OutcomeContract::Result;
	for (const auto& N : T.notes) NEXA_UE_LOG(Display, TEXT("NexaRead: %s"), UTF8_TO_TCHAR(N.c_str()));
	AdoptFromDialogue();
	if (T.overlay == nexa::dialogue::Overlay::Clear) ClearProposalOverlay();
	else if (T.overlay == nexa::dialogue::Overlay::Redraw) { ClearProposalOverlay(); ShowProposalOverlay(); }
	if (!T.select_part.empty()) if (const uint64 Asked = EntityOfPart(UTF8_TO_TCHAR(T.select_part.c_str()))) Select(Asked);
	if (T.world_changed)
	{
		bWorldIsPreview = false; ApplyDeltas(); ++Shown; RestAtTheEndOfTheBuild(); bCreationFinished = true;   // the pieces queued for drawing now; the game mode frames the thing as after a build
		if (T.result == R::Changed || T.result == R::Rebuilt) { LastChangeMs = (FPlatformTime::Seconds() - T0) * 1000.0; NEXA_UE_LOG(Display, TEXT("NexaChange: %.0f ms from the sentence to the changed world"), LastChangeMs); }
		NEXA_UE_LOG(Display, TEXT("NexaWorld: hash %llu, %d pieces, version %llu, after \"%s\""), (unsigned long long)ContentHash(), EntityCount(), (unsigned long long)DesignVersion(), *Said);
		const FString Dir = FPaths::ProjectSavedDir() / TEXT("understandings");
		IFileManager::Get().MakeDirectory(*Dir, true);
		SaveUnderstanding(Dir / TEXT("last.json"));   // what is on screen is what NEXA knows, on disk as well
	}
	if (!bTurnComposed) return;   // a reading of this subsystem's own recorded its history itself
	const std::string SaidUtf8(TCHAR_TO_UTF8(*Said));
	if (T.result == R::TakenBack) { if (T.overlay == nexa::dialogue::Overlay::Keep) History.markUndone(); else { History.record(SaidUtf8, {T.reply.substr(0, 200)}, 0, false); History.markUndone(); } }
	else if (T.result == R::PutBack) History.markRedone();
	else if (T.applied || T.result == R::Built || T.result == R::Proposed)
		History.record(SaidUtf8, T.explanation.empty() ? std::vector<std::string>{T.reply.substr(0, 200)} : T.explanation, Kernel ? Kernel->generation() : 0, T.applied);
	else if (T.result != R::Explained && T.result != R::Pending) History.record(SaidUtf8, {T.reply.substr(0, 200)}, 0, false, !T.ok);
}

bool UNexaProjectionSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* W = Cast<UWorld>(Outer);
	return W && (W->WorldType == EWorldType::Game || W->WorldType == EWorldType::PIE);
}

void UNexaProjectionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	// A change is a priced proposal the person approves (2026-10-30). The in-engine tests written before that are about the
	// change path itself, and a scripted run may say so (NEXA_APPROVE_EVERY_PROPOSAL=1): those approve every proposal as it
	// is made, which is the old immediate change. The person's app never sets either; a test of proposals turns it off.
	const FString Every = FPlatformMisc::GetEnvironmentVariable(TEXT("NEXA_APPROVE_EVERY_PROPOSAL"));
	bApproveEveryProposal = GIsAutomationTesting || Every == TEXT("1");
	if (bApproveEveryProposal) NEXA_UE_LOG(Display, TEXT("NexaProposal: every proposal is approved as it is made in this run (%s)"), GIsAutomationTesting ? TEXT("an in-engine test") : TEXT("NEXA_APPROVE_EVERY_PROPOSAL=1"));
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
	if (Talk.IsValid()) Talk->close();   // ASK-NOT-GUESS 4b: an add that stood to the end is an example of acting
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
	Talk.Reset(); TalkWorld.Reset();   // before the composition root: the dialogue reads its rates and vocabulary
	Kernel = nullptr;          // owned by the composition root, which goes next
	Composition.Reset();
	Super::Deinitialize();
}

bool UNexaProjectionSubsystem::NewWorld(const FString& Name)
{
	Creation.Reset();
	bWorldIsPreview = false;   // whatever replaces the world is not a preview until a preview says so
	// a new world has a new log: nothing before it can be taken back through it (N8 step 3), and a proposal priced on the
	// design that is going (2026-10-30) can no longer be approved - the dialogue's to know; nothing is drawn for it
	if (Talk.IsValid()) Talk->worldReplaced();
	ClearProposalOverlay(); ClearSketchOverlay();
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
		if (Talk.IsValid()) Talk->worldReplaced();   // a world read from a file has no log of how it came to be (N8 step 3)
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
	// the draft's own clock (2026-10-31): its build plays over the ghosts while the world is empty - before the kernel's
	// turn, since a draft before any build may stand with no kernel at all (P10_39)
	if (bDraftPlaying)
	{
		if (!DraftTimelineActive()) bDraftPlaying = false;
		else
		{
			DraftTime += FMath::Clamp(static_cast<double>(DeltaTime), 0.0, 0.1);
			if (DraftTime >= DraftDuration()) { DraftTime = DraftDuration(); bDraftPlaying = false; }
			ApplyDraftState();
		}
	}
	// the storeys drawn now and the floor shown (2026-11-04): before the kernel's turn, since a draft before any build may
	// stand with no kernel at all (P10_39, mistake 132)
	RefreshStoreys();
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
		for (const TWeakObjectPtr<ANexaEntityActor>& G : ProposalGhosts) if (G.IsValid()) { G->ApplyFlow(ViewSeconds); G->ApplyTurning(ViewSeconds); }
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
	A->SetNight(bNight); A->SetSunShadows(bSunShadows);   // and the time of day's light (2026-11-04); the floor view follows in Tick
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
	if (bWorldIsPreview) Item.PictureWord.Reset();   // a sketch keeps its flat colours (see RefineSome)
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
			// a rough sketch of an answer still coming (the preview world) keeps its flat colours (2026-11-15): it is redrawn
			// after every step of the model, and a surface picture on each of its pieces made that drawing long enough for the
			// next step to land before it was over - the sizes milestone was then not built (the Friday chain's P10_32). The
			// home that is built, and the draft a person is shown, have their pictures.
			if (bWorldIsPreview) Item.PictureWord.Reset();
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
		// what the standing world was built from (a template's thing, or a preview of an answer still coming - never something
		// to return to: a design's own builds are the dialogue's, which keeps their revisions)
		LastPlanApplied = Creation->Plan; LastState = Creation->State; LastEdits = Creation->Edits;
		RestAtTheEndOfTheBuild();
		++Shown;
		Creation.Reset(); bCreationFinished = true;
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

/** The kind of thing a request names, by its head word as the request's own reader takes it ("house" for "I want a 3 BHK
 *  duplex house facing east ..."); empty when it names none. */
static std::string HeadOfRequest(const FString& Words)
{
	const std::string Subject = nexa::application::anchorFor(std::string(TCHAR_TO_UTF8(*Words))).requested_subject;
	std::string Cleaned;
	for (const char Ch : nexa::application::anchor_detail::lower(Subject)) Cleaned += std::isalnum(static_cast<unsigned char>(Ch)) || Ch == '-' ? Ch : ' ';
	return nexa::application::anchor_detail::headOf(Cleaned);
}

/** The words name their thing as one already there - "the" before its head word ("frobnicate the piston") - rather than
 *  one to make ("House for 4 people, budget 30 lakh, ..."). 2026-10-31: the brief that opens with its thing started the
 *  model for "frobnicate the piston" on the engine on screen (in-engine test P10_5, the Studio's run of 03:07). */
static bool NamesItsThingAsOneThere(const FString& Words, const std::string& Head)
{
	std::string Padded = " ";
	for (const char Ch : nexa::application::anchor_detail::lower(std::string(TCHAR_TO_UTF8(*Words)))) Padded += std::isalnum(static_cast<unsigned char>(Ch)) || Ch == '-' ? Ch : ' ';
	Padded += " ";
	const std::size_t At = Padded.find(" " + Head + " ");
	return At != std::string::npos && Padded.substr(0, At + 1).find(" the ") != std::string::npos;
}

/** The words ask for a NEW one of the thing, not for the one on screen (the owner's requirement of 2026-10-30: "Do not start
 *  a new house unless I explicitly ask for one"): "new", "another", "start over", "start again", "from scratch", "instead". */
static bool AsksExplicitlyForANewOne(const FString& Words)
{
	const FString Padded = TEXT(" ") + Words.TrimStartAndEnd().ToLower().Replace(TEXT(","), TEXT(" ")).Replace(TEXT(":"), TEXT(" ")) + TEXT(" ");
	return Padded.Contains(TEXT(" new ")) || Padded.Contains(TEXT(" another ")) || Padded.Contains(TEXT(" start over ")) || Padded.Contains(TEXT(" start again "))
	    || Padded.Contains(TEXT(" from scratch ")) || Padded.Contains(TEXT(" instead "));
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
		// with nothing understood yet, a sentence that names a thing asks for it to be made, whatever its first word (the
		// owner's example of 2026-10-30, "House for 4 people, budget 30 lakh, plot 60 by 30 feet, ...", opens with the thing)
		// - and names it as one to make, not as "the" one there ("frobnicate the piston" is about the thing on screen)
		const std::string NamedHead = HasUnderstanding() ? std::string() : HeadOfRequest(Words);
		const bool bNamesAThingToMake = !NamedHead.empty() && !NamesItsThingAsOneThere(Words, NamedHead);
		if ((LooksLikeARequestToMake(Words) || bNamesAThingToMake) && (!HasUnderstanding() || AsksForAnotherThing(Words)))
		{
			// the design on screen is the active one (the owner's requirement of 2026-10-30): a request for the same kind of
			// thing is not started as another one unless the words ask for a new one; NEXA says how to do either
			if (HasUnderstanding() && !HomeIsASketch() && !AsksExplicitlyForANewOne(Words))
			{
				const std::string Active = nexa::application::amendment_detail::thingWord(Understanding->validated.graph);
				const std::string AskedFor = HeadOfRequest(Words);
				if (!AskedFor.empty() && nexa::planning::vocabulary::sameWord(Active, AskedFor))
				{
					const FString ActiveWord = UTF8_TO_TCHAR(Active.c_str());
					SaidKind = ESaidKind::Answered;
					if (bOutReplyStands) *bOutReplyStands = true;
					OutReply = FString::Printf(TEXT("The %s on screen is the design you are working on, so this was not started as another %s: NEXA changes it by your words, and starts a new one only when you ask for one. To start one, say \"new %s: \" and then your words. To change this one, say what to change in it."),
						*ActiveWord, *ActiveWord, *ActiveWord);
					NEXA_UE_LOG(Display, TEXT("NexaActiveDesign: \"%s\" names another %s; not started (the words do not ask for a new one)"), *Words.Left(80), *ActiveWord);
					return false;
				}
			}
			return BeginUnderstanding(Words, OutReply);
		}
		if (HasUnderstanding())
		{
			// N8 step 5: the rules do not read it; the local model is asked what it means, in a closed form
			if (StartClosedReading(Words, OutReply)) return true;
			// not built yet (a sketch, open questions): that is the answer, not the word NEXA did not know (2026-10-15)
			if (HomeIsASketch()) { if (bOutReplyStands) *bOutReplyStands = true; OutReply = WhyNoReading(); return false; }
			if (Talk.IsValid() && !Talk->notForTheModel().empty()) { if (bOutReplyStands) *bOutReplyStands = true; OutReply = UTF8_TO_TCHAR(Talk->notForTheModel().c_str()); return false; }
			const auto& G = Understanding->validated.graph;
			OutReply = TEXT("I did not understand that. You can add a part, say where a part is, what it is, or how big it is.");
			if (!G.parts.empty()) OutReply += FString::Printf(TEXT(" For example: make the %s 2 m long."), UTF8_TO_TCHAR(G.parts.front().name.c_str()));
			return false;
		}
		OutReply = UTF8_TO_TCHAR(Planned.detail.c_str()); OutReply += TEXT(".");
		return false;
	}
	// the approved design is the active one (the owner's ruling of 2026-10-30): a request for another thing never replaces it
	// unless the words ask for a new one (checkpoint A, finding A3: "make me a stool" replaced the approved house at once)
	if (!bApproveEveryProposal && TalkRef().designStands() && !AsksExplicitlyForANewOne(Words))
	{
		const FString ActiveWord = UTF8_TO_TCHAR(nexa::application::amendment_detail::thingWord(TalkRef().understanding().validated.graph).c_str());
		SaidKind = ESaidKind::Answered;
		if (bOutReplyStands) *bOutReplyStands = true;
		OutReply = FString::Printf(TEXT("The %s on screen is the design you are working on, so NEXA did not start something else in its place. To start a new one, say \"new: \" and then your words. To change this one, say what to change in it."), *ActiveWord);
		NEXA_UE_LOG(Display, TEXT("NexaActiveDesign: \"%s\" asks for another thing; the approved %s is not replaced (the words do not ask for a new one)"), *Words.Left(80), *ActiveWord);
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

// ---------------- the conversation (the owner's ruling of 2026-11-06, one brain): the dialogue's, in two halves
//
// The dialogue (nexa::dialogue, the class `nexa converse` also uses) reads the first half: "explain" and its kin give the
// whole account of the last reply; a bare "why?" the last refusal; "approve", "reject", a "yes" to what NEXA offered or
// assumed; a phrase taught, a phrase taught before, or the instruction inside a longer sentence. What it did not settle
// comes back as the sentence to go on with, and this subsystem reads its own words (SayImpl) before the dialogue's second
// half. The reply is the outcome contract the dialogue composes for every turn (2026-10-28: Requested, Assumed, Verified,
// Now - never from the words alone).
bool UNexaProjectionSubsystem::Say(const FString& Words, FString& OutReply)
{
	const double T0 = FPlatformTime::Seconds();
	SaidKind = ESaidKind::Nothing; bTurnComposed = false; LastTurn = nexa::dialogue::Turn();
	nexa::dialogue::Dialogue& T = TalkRef();
	FString Asked = Words.TrimStartAndEnd();
	while (!Asked.IsEmpty() && (Asked[0] == TEXT('"') || Asked[0] == TEXT('\''))) Asked.RemoveAt(0);
	const FString Unaddressed = UTF8_TO_TCHAR(nexa::application::withoutAddress(std::string(TCHAR_TO_UTF8(*Asked))).c_str());
	using R = nexa::revision::OutcomeContract::Result;
	const nexa::dialogue::Turn First = T.read(std::string(TCHAR_TO_UTF8(*Asked)), IsUnderstanding());
	for (const auto& N : First.notes) NEXA_UE_LOG(Display, TEXT("NexaRead: %s"), UTF8_TO_TCHAR(N.c_str()));
	if (First.result == R::Explained)
	{
		OutReply = UTF8_TO_TCHAR(First.reply.c_str());
		History.record(TCHAR_TO_UTF8(*Unaddressed), {std::string(TCHAR_TO_UTF8(*OutReply.Left(200)))}, 0, false);
		NEXA_UE_LOG(Display, TEXT("NexaExplain: \"%s\" -> the whole account of the last reply (%d characters)"), *Unaddressed, OutReply.Len());
		AdoptFromDialogue();
		return First.ok;
	}
	bool bOk = false;
	if (First.handled) { LastTurn = First; bTurnComposed = true; bOk = First.ok; OutReply = UTF8_TO_TCHAR(First.reply.c_str()); }
	else
	{
		const FString ToRead = UTF8_TO_TCHAR(First.continue_from.c_str());
		if (ToRead != Asked) NEXA_UE_LOG(Display, TEXT("NexaRead: \"%s\" read as \"%s\""), *Asked, *ToRead);
		bOk = SayImpl(ToRead, First.read_note, OutReply);
	}
	// N10: the acknowledgement, measured - from the sentence arriving to the reply standing (the programme's 200 ms)
	LastAckMs = (FPlatformTime::Seconds() - T0) * 1000.0;
	NEXA_UE_LOG(Display, TEXT("NexaAck: %.1f ms from \"%s\" to the reply%s"), LastAckMs, *Words.Left(60), bOk ? TEXT("") : TEXT(" (a refusal)"));
	ApplyTurn(LastTurn, Unaddressed, T0);
	return bOk;
}

// The second half of a sentence: this subsystem's own readings first (a sentence while the model works, a kind word, a
// request to play the build or to look inside, the selected part's name for "it"), then the dialogue's change(), then - for
// words the dialogue did not read - the world-level conversation of a thing with no design (a template world), a thing to
// make, and the local model. Every path ends in one composed turn.
bool UNexaProjectionSubsystem::SayImpl(const FString& Words, const std::string& ReadNote, FString& OutReply)
{
	nexa::dialogue::Dialogue& T = TalkRef();
	using R = nexa::revision::OutcomeContract::Result;
	// the turn this reading produced, composed by the dialogue as every other turn is (the outcome contract)
	auto Composed = [&](bool bOk) -> bool
	{
		if (!bTurnComposed)
		{
			R Kind = R::Nothing;
			switch (SaidKind)
			{
				case ESaidKind::Started: Kind = R::Started; break;
				case ESaidKind::Built: Kind = R::Built; break;
				case ESaidKind::Changed: Kind = R::Changed; break;
				case ESaidKind::Refused: Kind = R::Refused; break;
				case ESaidKind::Answered: Kind = R::Answered; break;
				case ESaidKind::Pending: Kind = R::Pending; break;
				case ESaidKind::View: Kind = R::View; break;
				default: break;
			}
			LastTurn = T.frontEnd(std::string(), Kind, std::string(TCHAR_TO_UTF8(*OutReply)), bOk, ReadNote);
			bTurnComposed = false;   // this subsystem's readings record their own history
		}
		OutReply = UTF8_TO_TCHAR(LastTurn.reply.c_str());
		return bOk;
	};
	FString Trimmed = Words.TrimStartAndEnd();
	// quotation marks around a sentence are not part of it (2026-10-02: a sentence pasted in curly quotes was refused)
	auto IsQuote = [](TCHAR C) { return C == TEXT('"') || C == TEXT('\'') || C == 0x201C || C == 0x201D || C == 0x2018 || C == 0x2019; };
	while (Trimmed.Len() > 0 && IsQuote(Trimmed[0])) Trimmed.RemoveAt(0);
	while (Trimmed.Len() > 0 && IsQuote(Trimmed[Trimmed.Len() - 1])) Trimmed.RemoveAt(Trimmed.Len() - 1);
	Trimmed.TrimStartAndEndInline();
	if (Trimmed.IsEmpty()) { OutReply = TEXT("Say what you would like made or changed."); return Composed(false); }
	if (Trimmed.StartsWith(TEXT("{"))) return Composed(ApplyInstruction(Trimmed, OutReply));
	T.clearOffered();
	// While the model is still working, a sentence is not read as a change (2026-10-02: "make the walls bigger", typed
	// during a run, went past the understanding and scaled the pieces on screen). It is answered plainly, and "stop"
	// stops the run.
	if (IsUnderstanding())
	{
		if (Trimmed.Equals(TEXT("stop"), ESearchCase::IgnoreCase) || Trimmed.Equals(TEXT("stop."), ESearchCase::IgnoreCase))
		{
			CancelUnderstanding(TEXT("the person said stop"));
			OutReply = TEXT("Stopping. Nothing half-made reaches the world; what was understood so far stays on the card.");
			return Composed(true);
		}
		// a question while it works is answered from what NEXA knows of the work (2026-11-04, the owner's run of 2026-10-31
		// 17:31: "why it is taking much time?" was refused in red with "Wait for it to finish")
		{
			TArray<FString> Asks; FString Plain = Trimmed.ToLower(); for (TCHAR& Ch : Plain) if (!FChar::IsAlnum(Ch)) Ch = TEXT(' ');
			Plain.ParseIntoArray(Asks, TEXT(" "), true);
			static const TCHAR* const QuestionWords[] = { TEXT("why"), TEXT("how"), TEXT("what"), TEXT("when"), TEXT("where"), TEXT("is"), TEXT("are"), TEXT("will"), TEXT("can"),
			                                              TEXT("whats"), TEXT("status"), TEXT("progress"), TEXT("still") };
			bool bAsks = Trimmed.EndsWith(TEXT("?"));
			if (!bAsks && Asks.Num() > 0) for (const TCHAR* Q : QuestionWords) if (Asks[0] == Q) { bAsks = true; break; }
			if (bAsks)
			{
				SaidKind = ESaidKind::Answered;
				OutReply = ProgressAnswer();
				NEXA_UE_LOG(Display, TEXT("NexaProgressAnswer: \"%s\" -> %s"), *Trimmed, *OutReply);
				return Composed(true);
			}
		}
		OutReply = FString::Printf(TEXT("I am still working on your last sentence, \"%s\". Wait for it to finish, or say stop. Ask \"why is it taking long?\" to hear where it is."), *UnderstandingPrompt);
		return Composed(false);
	}
	// a kind word is answered in kind, not refused
	bool bGreeting = false, bFarewell = false;
	if (IsPleasantry(Trimmed, bGreeting, bFarewell, Understanding.IsValid() && Understanding->ok ? &Understanding->validated.graph : nullptr))
	{
		OutReply = bFarewell ? TEXT("Bye for now. Your work stays as it is.")
		         : bGreeting ? TEXT("Hello. Say what to make or change.")
		                     : TEXT("Thank you. Tell me what to change next, or click any part.");
		return Composed(true);
	}
	// N9: a request to SEE the thing over time ("show the home being built from foundation to roof") plays its build;
	// read before the readers of changes, so no part word in it is taken as a change
	if (nexa::intent::playRequest(std::string(TCHAR_TO_UTF8(*Trimmed)))) { SaidKind = ESaidKind::View; return Composed(PlayConstruction(OutReply)); }
	// inside the home (2026-10-27): a request to see INSIDE ("show inside", "see through the walls") or the outside again
	// ("real view") is a view, never a change; read before the readers of changes, so no part word in it is taken as one
	if (const int View = nexa::intent::insideViewRequest(std::string(TCHAR_TO_UTF8(*Trimmed))); View != 0)
	{
		if (!Kernel || Kernel->view().entities().empty()) { OutReply = TEXT("There is nothing on screen to look inside yet. Say what to make first."); return Composed(false); }
		SaidKind = ESaidKind::View;
		bProposalTurnedInsideOn = false;   // the person chose the view: an open proposal no longer turns it back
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
		return Composed(true);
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
	// the dialogue's second half: take back / put back, an appearance, "what would change if", what NEXA assumed last, the
	// question it asked last, the amendment (proposed, or applied as a difference), where it is built, a question answered
	{
		const nexa::dialogue::Turn Second = T.change(std::string(TCHAR_TO_UTF8(*Trimmed)), ReadNote, std::string(TCHAR_TO_UTF8(*CopiesNote)));
		for (const auto& N : Second.notes) NEXA_UE_LOG(Display, TEXT("NexaRead: %s"), UTF8_TO_TCHAR(N.c_str()));
		if (!Second.unread) { LastTurn = Second; bTurnComposed = true; OutReply = UTF8_TO_TCHAR(Second.reply.c_str()); return Second.ok; }
		Trimmed = UTF8_TO_TCHAR(Second.continue_from.c_str());   // the sentence as the dialogue read it (an answer folded in)
	}
	// then: is this a change to what exists? (the world-level conversation of a thing with no design, a template world)
	if (Kernel && !Kernel->view().entities().empty())
	{
		nexa::interaction::Conversation Talking(Kernel->view());
		auto Out = Talking.say(std::string(TCHAR_TO_UTF8(*Trimmed)));
		if (Out.understood)
		{
			FString Reply;
			for (const auto& L : Out.explanation) { Reply += UTF8_TO_TCHAR(L.c_str()); Reply += TEXT(" "); }
			// a question about what is here: answered, nothing changes
			if (Out.answer)
			{
				OutReply = Reply.IsEmpty() ? TEXT("I have no answer to that.") : Reply;
				History.record(TCHAR_TO_UTF8(*Trimmed), Out.explanation, 0, false);
				return Composed(true);
			}
			// taking a change back, or putting it back: the history here is the application's own
			if (Out.proposal.ok && Out.proposal.history.present)
			{
				FString Done;
				const bool Ok = Out.proposal.history.redo ? RedoInstruction(Done) : UndoInstruction(Done);
				RebuildProjection();
				OutReply = Done;
				return Composed(Ok);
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
					if (BeginCreation(Trimmed, CreateReply, &bStands)) { OutReply = CreateReply; return Composed(true); }
					if (bStands) { OutReply = CreateReply; History.record(TCHAR_TO_UTF8(*Trimmed), {TCHAR_TO_UTF8(*OutReply)}, 0, false, true); return Composed(false); }
				}
				OutReply = UTF8_TO_TCHAR(Out.problem.c_str());
				History.record(TCHAR_TO_UTF8(*Trimmed), {TCHAR_TO_UTF8(*OutReply)}, 0, false, true);
				return Composed(false);
			}
			if (Out.proposal.view.present)
			{
				if (Out.proposal.view.isolate) Isolate(Out.proposal.view.entity);
				else if (Out.proposal.view.hide) Hide(Out.proposal.view.entity);
				else ClearIsolation();
				OutReply = Reply.IsEmpty() ? TEXT("Done.") : Reply;
				History.record(TCHAR_TO_UTF8(*Trimmed), Out.explanation, 0, false);
				return Composed(true);
			}
			auto Applied = Kernel->submit(Out.proposal.changes);
			if (!Applied.ok())
			{
				OutReply = FString::Printf(TEXT("I could not make that change: %s"), UTF8_TO_TCHAR(Applied.error().detail.c_str()));
				History.record(TCHAR_TO_UTF8(*Trimmed), {TCHAR_TO_UTF8(*OutReply)}, 0, false, true);
				return Composed(false);
			}
			History.record(TCHAR_TO_UTF8(*Trimmed), Out.explanation, Applied.value().transaction_number, true);
			SaidKind = ESaidKind::Changed;
			OutReply = Reply.IsEmpty() ? TEXT("Done.") : Reply;
			return Composed(true);
		}
		// not a change: perhaps a request to make something new
		FString CreateReply; bool bStands = false;
		if (BeginCreation(Trimmed, CreateReply, &bStands)) { OutReply = CreateReply; return Composed(true); }
		OutReply = bStands ? CreateReply : UTF8_TO_TCHAR(Out.problem.c_str());   // the creation path's own answer stands when it is the honest one (2026-10-14)
		if (!OutReply.EndsWith(TEXT("."))) OutReply += TEXT(".");
		History.record(TCHAR_TO_UTF8(*Trimmed), {TCHAR_TO_UTF8(*OutReply)}, 0, false, true);
		return Composed(false);
	}
	if (BeginCreation(Trimmed, OutReply)) return Composed(true);
	History.record(TCHAR_TO_UTF8(*Trimmed), {TCHAR_TO_UTF8(*OutReply)}, 0, false, true);
	return Composed(false);
}

// The Take back and Put back buttons: the dialogue's move for a thing it understands (the last sentence's whole change, or
// a draft's last edit, N8 step 3 and 2026-10-31); the world's own undo for a thing with no design (a template world).
bool UNexaProjectionSubsystem::UndoInstruction(FString& OutReply)
{
	if (Talk.IsValid() && Talk->hasDesign() && (Talk->designStands() || Talk->proposalOpen()))
	{
		const double T0 = FPlatformTime::Seconds();
		const nexa::dialogue::Turn T = Talk->takeBack();
		LastTurn = T; bTurnComposed = true;
		ApplyTurn(T, TEXT("take back"), T0);
		OutReply = UTF8_TO_TCHAR(T.reply.c_str());
		return T.ok;
	}
	if (!Kernel || !Kernel->undo()) { OutReply = TEXT("There is nothing to take back."); return false; }
	History.markUndone();
	OutReply = TEXT("Taken back.");
	return true;
}

bool UNexaProjectionSubsystem::RedoInstruction(FString& OutReply)
{
	if (Talk.IsValid() && Talk->hasDesign() && (Talk->designStands() || Talk->proposalOpen()))
	{
		const double T0 = FPlatformTime::Seconds();
		const nexa::dialogue::Turn T = Talk->putBack();
		LastTurn = T; bTurnComposed = true;
		ApplyTurn(T, TEXT("put back"), T0);
		OutReply = UTF8_TO_TCHAR(T.reply.c_str());
		return T.ok;
	}
	if (!Kernel || !Kernel->redo()) { OutReply = TEXT("There is nothing to put back."); return false; }
	History.markRedone();
	OutReply = TEXT("Put back.");
	return true;
}

// The home on screen is a sketch, not a built thing: questions are open, the build was refused, a preview stands, or no
// revision exists to change. Nothing can be changed by a sentence then, and the model is not asked.
bool UNexaProjectionSubsystem::HomeIsASketch() const
{
	return !Talk.IsValid() || Talk->homeIsASketch(bWorldIsPreview);
}

// Why a sentence the rules did not read was not handed to the model: the state of the home and what to do, never the one
// word NEXA did not know (owner rule 2026-10-02).
FString UNexaProjectionSubsystem::WhyNoReading() const
{
	if (!Talk.IsValid()) return TEXT("NEXA could not read that as a change, and the home is not built yet, so there is nothing to change.");
	return UTF8_TO_TCHAR(Talk->whyNoReading(ClosedFuture.IsValid() || UnderstandingFuture.IsValid(), bWorldIsPreview).c_str());
}

// N8 step 5: the closed question to the local model, on a worker thread; the dialogue decides whether the sentence is worth
// asking about, remembers the world it was asked on, and offers the reading when it lands (PollClosedReading).
bool UNexaProjectionSubsystem::StartClosedReading(const FString& Words, FString& OutReply)
{
	FNexaComposition& C = Compose();
	nexa::dialogue::Dialogue& T = TalkRef();
	if (!T.hasDesign() || !T.designStands()) return false;
	// a sentence that asks for nothing and names nothing of the home holds nothing the model could find: said plainly,
	// and the 7B model is not started for it (owner's run of 2026-10-21: "good i am checking that how you respond")
	if (!T.worthAskingTheModel(std::string(TCHAR_TO_UTF8(*Words))))
	{
		NEXA_UE_LOG(Display, TEXT("NexaClosedReading: not asked - \"%s\" asks for nothing and names nothing of the home"), *Words);
		return false;
	}
	if (!bLocalModelAllowed || !C.ModelConfigured() || UnderstandingFuture.IsValid() || ClosedFuture.IsValid()) return false;
	const nexa::knowledge::PhysicalGraph G = T.understanding().validated.graph;   // a copy: the worker reads nothing else of ours
	const std::string Sentence = TCHAR_TO_UTF8(*Words);
	FNexaComposition* Comp = &C;
	ClosedAskedWords = Words;
	T.modelAsked(Sentence);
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
	// the reading goes through the same rules as anything typed, on a copy: only a sentence they apply is offered, never
	// applied; a reading of a home that has changed since it was asked is not offered (the dialogue's rules, 2026-10-19)
	const nexa::dialogue::Turn T = TalkRef().modelAnswered(R);
	AdoptFromDialogue();
	LateReplies.Add({UTF8_TO_TCHAR(T.reply.c_str()), !T.ok, UTF8_TO_TCHAR(T.offered.c_str())});
}

// A PREVIEW of the understanding so far, while the model works (owner's ruling of 2026-09-27: a person watching must SEE the
// thing take shape). Planned as the final build is, on a copy of what is understood so far (2026-11-04: completion asks the
// model nothing). In the person's app it is drawn as a sketch of glass beside the world, never into it (checkpoint C); a test
// that approves every proposal builds it as a coarse world, named a preview on screen and in the log, never "built". The
// final answer goes to the dialogue (OpenDesign), which plans, admits, proposes or builds it.
void UNexaProjectionSubsystem::BuildPreview()
{
	if (!Understanding.IsValid() || !Understanding->ok) return;
	if (Understanding->cancelled || nexa::foundation::stopRequested(CancelToken))
	{
		NEXA_UE_LOG(Display, TEXT("NexaCancel: preview refused for a stopped request (%s); the world is unchanged"),
			*FString(UTF8_TO_TCHAR(nexa::foundation::stopReason(CancelToken).c_str())));
		return;
	}
	nexa::knowledge::ValidatedPhysicalGraph Sofar = Understanding->validated;
	const nexa::knowledge::ValidatedPhysicalGraph* Judged = &Understanding->validated;
	// before the model has said what each part is (its sizes pass, minutes in), what a part is called says it for the
	// sketch alone - "Kitchen" is a room, "Exterior Walls" are walls, "Windows" are openings - so the sketch can be a house
	// from the parts pass on; the understanding keeps the model's own roles, and the final answer is judged on them
	for (auto& Part : Sofar.graph.parts)
		if (Part.role == nexa::knowledge::PartRole::Unknown)
			if (const auto Named = nexa::knowledge::roleFrom(nexa::planning::vocabulary::roleOfWord(nexa::planning::vocabulary::headWord(Part.name)))) Part.role = *Named;
	nexa::application::PlanOutcome Outcome = Compose().PlanWorldCompleting(Sofar, Understanding->validated.graph.source_prompt, ++BuildRevision);   // each preview is a new revision (N3)
	if (Outcome.ok) Judged = &Sofar;
	else Outcome = Compose().PlanWorld(Understanding->validated, BuildRevision);
	LastSelection = Outcome.construction;
	const auto Admission = nexa::application::admitConstruction(*Judged, Outcome, CancelToken, nexa::application::AdmissionFor::Sketch);
	nexa::application::NexaApplication::recordSelection(*Understanding, Outcome);
	if (!Admission.accepted)
	{
		// Intermediate snapshots remain semantic progress. They are not a final refusal and do not draw proxy cubes - but
		// they must not be silent: logged once per distinct reason (a preview is rebuilt on every pass)
		FString Why;
		for (const auto& Reason : Admission.reasons) { if (!Why.IsEmpty()) Why += TEXT("; "); Why += UTF8_TO_TCHAR(Reason.c_str()); }
		if (Why != LastPreviewRefusal)
		{
			LastPreviewRefusal = Why;
			NEXA_UE_LOG(Display, TEXT("NexaPreviewPending: %d parts so far; not admitted yet - %s"),
				(int32)Understanding->validated.graph.parts.size(), Why.IsEmpty() ? TEXT("no reason given") : *Why);
		}
		// What is understood so far is drawn as a coarse PREVIEW - named so on screen and in the log, never "built" - and
		// only where it replaces an empty world or an earlier preview of this same request, never a world a person
		// already has. Admission still decides the final build and the word "built".
		const bool bMayPreview = Outcome.ok && Kernel && (Kernel->view().entities().empty() || bWorldIsPreview);
		if (!bMayPreview)
		{
			NEXA_UE_LOG(Display, TEXT("NexaPreview: not drawn - %s"), Outcome.ok ? TEXT("the world on screen is not a preview and is kept") : TEXT("no plan could be made yet"));
			return;
		}
		NEXA_UE_LOG(Display, TEXT("NexaPreview: drawing what is understood so far (%d parts) as a coarse preview; admission has not passed and nothing is built"),
			(int32)Understanding->validated.graph.parts.size());
	}
	if (!Outcome.ok)
	{
		NEXA_UE_LOG(Warning, TEXT("NexaPreview: nothing drawn - %s: %s"), UTF8_TO_TCHAR(Outcome.error_code.c_str()), UTF8_TO_TCHAR(Outcome.detail.c_str()));
		return;
	}
	for (const auto& L : Outcome.explanation()) NEXA_UE_LOG(Display, TEXT("NexaSelection: %s"), UTF8_TO_TCHAR(L.c_str()));
	if (!bApproveEveryProposal)
	{
		// a sketch only where nothing approved stands: an approved house is not drawn over while a new one is worked on;
		// a house its checks admit as a sketch is drawn as one, else the parts so far as glass. "A house" for a sketch: the
		// completed plan has walls and a roof to draw, as the layers the drawing itself reads
		bool bWalls = false, bRoof = false;
		for (const auto& E : Outcome.plan.entities)
			if (E.components.is_object() && E.components.contains("detail") && E.components.at("detail").is_object())
			{ const std::string L = E.components.at("detail").value("layer", std::string()); if (L == "wall") bWalls = true; if (L == "roof") bRoof = true; }
		const bool bAsHouse = Judged == &Sofar && bWalls && bRoof;
		// once a pass gave a house, a later pass that cannot be completed into one keeps that house on screen instead of
		// falling back to the parts as glass (the owner's run of 2026-11-07, 17:33: a pass that listed the parts again before
		// their sizes turned a 406-piece house sketch into 18 loose boxes for minutes); the next pass that makes a house
		// replaces it, and the draft replaces it when the model is done
		if (!bAsHouse && bSketchIsAHouse && SketchGhosts.Num() > 0)
		{
			NEXA_UE_LOG(Display, TEXT("NexaSketch: kept the house sketch of the pass before (%d pieces); this pass's parts (%d) do not make a house yet - %s"),
				SketchGhosts.Num(), (int32)Understanding->validated.graph.parts.size(), Judged == &Sofar ? TEXT("no walls and roof to draw") : TEXT("NEXA could not complete them into a plan"));
			return;
		}
		if (!Talk.IsValid() || !Talk->designStands()) ShowSketchOverlay(Outcome.plan, bAsHouse);
		return;
	}
	NewWorld(TEXT("understanding so far"));
	bWorldIsPreview = true;
	++PreviewsBuilt;
	TSharedPtr<FCreation> C = MakeShared<FCreation>();
	C->Plan = Outcome.plan;
	C->bFromUnderstanding = true;
	C->Sink.Kernel = Kernel;
	C->Synthesiser = std::make_unique<nexa::creation::Synthesiser>(C->Plan, C->Sink, C->Edits);
	LastBuiltSizes = nexa::application::builtSizesOf(C->Plan);   // what is on screen now: the base of the next relative change
	FString Reply = TEXT("A rough sketch of what NEXA has understood so far, not built yet. The model is still working; the sketch is redrawn as each step lands. ");
	for (const auto& L : C->Plan.limitations) { Reply += TEXT("Not done: "); Reply += UTF8_TO_TCHAR(L.c_str()); Reply += TEXT(". "); }
	C->Explanation = Reply;
	Creation = C;
	StepCreation();
	NEXA_UE_LOG(Display, TEXT("NexaPreview: %d planned entities after '%s' (%d parts, preview %d, provider %s)"), (int32)C->Plan.entities.size(),
	       UTF8_TO_TCHAR(Understanding->narrative.empty() ? "" : Understanding->narrative.back().c_str()), (int32)Understanding->validated.graph.parts.size(), PreviewsBuilt, UTF8_TO_TCHAR(C->Plan.provider_id.c_str()));
}

// The look a brief that names none is built in, for a test of a mechanism written for another look (2026-11-08): the
// catalogue's default lives in this module's copy of the planning header's static, so it is set here.
// Empty gives the catalogue's own default back. Kept over every later reading of the styles file (styles.hpp).
void UNexaProjectionSubsystem::SetDefaultLookForTests(const FString& StyleId)
{
	nexa::planning::defaultStyleForcedForTests() = TCHAR_TO_UTF8(*StyleId);
	nexa::planning::defaultStyleId() = StyleId.IsEmpty() ? nexa::planning::catalogueDefaultStyle() : std::string(TCHAR_TO_UTF8(*StyleId));
}
FString UNexaProjectionSubsystem::DefaultLook() const { return UTF8_TO_TCHAR(nexa::planning::defaultStyleId().c_str()); }

// The first build's reply (2026-10-28; since 2026-11-08 the price list of everything bought when the house is done, the
// account on "explain"), composed anew by the dialogue from what stands.
FString UNexaProjectionSubsystem::BuildAcknowledgement()
{
	return UTF8_TO_TCHAR(TalkRef().acknowledgement().c_str());
}

nexa::revision::CostEstimate UNexaProjectionSubsystem::EstimateOfStandingDesign()
{
	return TalkRef().estimateOfStandingDesign();
}

// N10 step 4: a home built at the sizes milestone takes the rest of the answer as a difference (the dialogue's refine); when
// that cannot be applied, the final answer is handed to the dialogue as a design of its own (a full build).
void UNexaProjectionSubsystem::FinishWithTheFinalAnswer()
{
	TSharedPtr<nexa::application::UnderstandingResult> Final = PendingFinal.IsValid() ? PendingFinal : Understanding;
	PendingFinal.Reset();
	if (!Final.IsValid() || !Final->ok) return;
	Understanding = Final;
	bool bRefined = false;
	if (bBuiltFromMilestone && Kernel && !Kernel->view().entities().empty() && !bWorldIsPreview && Talk.IsValid() && Talk->designStands())
	{
		const double T0 = FPlatformTime::Seconds();
		const nexa::dialogue::Turn T = Talk->refine(*Final);
		if (T.ok)
		{
			bRefined = true; bRefinedFromMilestone = true;
			AdoptFromDialogue();
			ApplyDeltas(); ++Shown; RestAtTheEndOfTheBuild();
			NEXA_UE_LOG(Display, TEXT("NexaRefine: the rest of the answer applied as a difference in %.0f ms; hash %llu, %d pieces"), (FPlatformTime::Seconds() - T0) * 1000.0, (unsigned long long)ContentHash(), EntityCount());
			LateReplies.Add({UTF8_TO_TCHAR(T.reply.c_str()), false, FString()});
		}
	}
	if (!bRefined) OpenDesign();
	const FString Dir = FPaths::ProjectSavedDir() / TEXT("understandings");
	IFileManager::Get().MakeDirectory(*Dir, true);
	SaveUnderstanding(Dir / TEXT("last.json"));
}

void UNexaProjectionSubsystem::Hide(uint64 Entity) { Hidden.Add(Entity); RefreshIsolation(); }

// ---------------- inside the home (2026-10-27): the see-inside view

void UNexaProjectionSubsystem::SetSeeInside(bool bOn)
{
	// a floor at a time is a way of looking inside: it ends with it (2026-11-04)
	if (!bOn && ShownStoreyIndex >= 0) { ShownStoreyIndex = -1; ApplyFloorView(); }
	bSeeInside = bOn;
	if (bOn) UpdateViewPoint(true);   // the pieces know where the viewer is before they decide what is glass
	for (auto& Pair : Actors) if (Pair.Value) Pair.Value->SetSeeInside(bOn);
	for (const TWeakObjectPtr<ANexaEntityActor>& G : ProposalGhosts) if (G.IsValid()) G->SetSeeInside(bOn);   // a draft's pieces follow the view too (2026-10-31)
	NEXA_UE_LOG(Display, TEXT("NexaView: see inside %s over %d actors and %d draft pieces (%d glass, %d lifted away, %d services) from (%.0f, %.0f, %.0f) cm"), bOn ? TEXT("ON") : TEXT("OFF"), Actors.Num(), ProposalGhosts.Num(), GlassPieces(), LiftedPieces(), ServicePieces(), LastViewPointCm.X, LastViewPointCm.Y, LastViewPointCm.Z);
	if (!bOn) return;
	// what decides the walls (2026-11-04, the live run of the owner's words: no wall was glass on a flat-roofed draft): how
	// many outer-wall pieces there are, how many face the viewer, how many are glass, and the first few as the view sees them
	int32 Walls = 0, Facing = 0, Glassy = 0, Described = 0, Named = 0;
	auto Look = [&](const ANexaEntityActor* A)
	{
		if (!A) return;
		if (A->LayerName() != TEXT("wall"))
		{
			// a piece called a wall that the view does not hold as one
			if (Named < 3 && A->EntityName.Contains(TEXT(" wall")) && A->LayerName() != TEXT("partition") && A->LayerName() != TEXT("service")) { ++Named; NEXA_UE_LOG(Display, TEXT("NexaView:   named a wall, not in the wall layer - %s"), *A->DescribeView()); }
			return;
		}
		++Walls; if (A->FacesViewPoint()) ++Facing; if (A->UsingGlass()) ++Glassy;
		if (Described < 3 && A->FacesViewPoint() != A->UsingGlass()) { ++Described; NEXA_UE_LOG(Display, TEXT("NexaView:   a wall facing the viewer but not glass, or glass not facing it - %s"), *A->DescribeView()); }
	};
	for (const auto& Pair : Actors) Look(Pair.Value);
	for (const TWeakObjectPtr<ANexaEntityActor>& G : ProposalGhosts) Look(G.Get());
	NEXA_UE_LOG(Display, TEXT("NexaView:   outer walls: %d pieces, %d facing the viewer, %d glass"), Walls, Facing, Glassy);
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
			for (const TWeakObjectPtr<ANexaEntityActor>& G : ProposalGhosts) if (G.IsValid()) All += G->GetActorLocation();
			const FVector C = All.IsValid ? All.GetCenter() : FVector::ZeroVector, E = All.IsValid ? All.GetExtent() : FVector(500.f);
			P = C + FVector(-E.X - 300.f, -E.Y - 300.f, E.Z + 300.f);
		}
	}
	if (!bForce && bViewPointKnown && FVector::DistSquared(P, LastViewPointCm) < 1.0) return;
	LastViewPointCm = P; bViewPointKnown = true;
	for (auto& Pair : Actors) if (Pair.Value) Pair.Value->SetViewPoint(P);
	for (const TWeakObjectPtr<ANexaEntityActor>& G : ProposalGhosts) if (G.IsValid()) G->SetViewPoint(P);
}

void UNexaProjectionSubsystem::SetViewPoint(const FVector& PointCm, bool bPin)
{
	bViewPointPinned = bPin; LastViewPointCm = PointCm; bViewPointKnown = true;
	for (auto& Pair : Actors) if (Pair.Value) Pair.Value->SetViewPoint(PointCm);
	for (const TWeakObjectPtr<ANexaEntityActor>& G : ProposalGhosts) if (G.IsValid()) G->SetViewPoint(PointCm);
}

int32 UNexaProjectionSubsystem::GlassPieces() const
{
	int32 N = 0;
	for (const auto& Pair : Actors) if (Pair.Value && Pair.Value->UsingGlass()) ++N;
	for (const TWeakObjectPtr<ANexaEntityActor>& G : ProposalGhosts) if (G.IsValid() && G->UsingGlass()) ++N;
	return N;
}

int32 UNexaProjectionSubsystem::LiftedPieces() const
{
	int32 N = 0;
	for (const auto& Pair : Actors) if (Pair.Value && Pair.Value->LiftedByView()) ++N;
	for (const TWeakObjectPtr<ANexaEntityActor>& G : ProposalGhosts) if (G.IsValid() && G->LiftedByView()) ++N;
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

void UNexaProjectionSubsystem::SetTime(double T)
{
	if (DraftTimelineActive()) { DraftTime = FMath::Clamp(T, 0.0, DraftDuration()); ApplyDraftState(); return; }
	if (Kernel) { Kernel->clock().seek(T); ApplyDynamicState(); }
}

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
double UNexaProjectionSubsystem::GetTime() const { return DraftTimelineActive() ? DraftTime : Kernel ? Kernel->clock().time() : 0.0; }
double UNexaProjectionSubsystem::GetDuration() const { return DraftTimelineActive() ? DraftDuration() : Kernel ? Kernel->clock().duration() : 0.0; }
void UNexaProjectionSubsystem::Play()
{
	// the draft's build: from the start when the clock rests at the end, as "show it being built" does
	if (DraftTimelineActive()) { if (DraftTime >= DraftDuration() - 1e-9) DraftTime = 0.0; bDraftPlaying = true; ApplyDraftState(); return; }
	if (Kernel) Kernel->clock().play();
}
void UNexaProjectionSubsystem::Pause() { if (DraftTimelineActive()) { bDraftPlaying = false; return; } if (Kernel) Kernel->clock().pause(); }
bool UNexaProjectionSubsystem::IsPlaying() const { return DraftTimelineActive() ? bDraftPlaying : Kernel && Kernel->clock().playing(); }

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
	// a proposal on the design on screen cannot be approved once a new thing is being made (2026-10-30)
	if (Talk.IsValid()) Talk->requestBegan();
	ClearProposalOverlay(); ClearSketchOverlay();
	Understanding.Reset();
	bUnderstandingFinished = false;
	UnderstandingPrompt = Words;
	{ FScopeLock L(&ProgressLock); bMilestoneSeen = false; bPendingMilestoneBuild = false; AnswersAskedAgain = 0; }
	UnderstandingStartedAt = FPlatformTime::Seconds();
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
			// an answer asked for again - cut off, or repaired - is the commonest reason a step runs long (2026-11-04)
			if (P.note.rfind("Asking again", 0) == 0 || P.note.find("cut off") != std::string::npos) ++AnswersAskedAgain;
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
		// with proposals (2026-10-30, checkpoint C) nothing is built before approval: the milestone is a sketch like any
		// other pass (below), and the final answer is proposed; only a test that approves every proposal builds here
		if (Preview.IsValid() && bMilestone && !bMilestoneTried && !Creation.IsValid() && bApproveEveryProposal)
		{
			// N10 step 4: the sizes milestone is planned and admitted as a FINAL build is (completion from the knowledge
			// store, Build admission). Admitted, the home stands now and the card says so; the materials and the relation
			// question arrive later and are applied as a difference (RefineByDiff). Refused, today's preview path goes on
			// and nothing of the refusal stays on the card: the final answer decides.
			bMilestoneTried = true;
			Understanding = Preview;
			bUnderstandingFinished = false;
			const double T0 = FPlatformTime::Seconds();
			const bool bBuilt = OpenDesign();
			if (bBuilt && LastRefusal.IsEmpty())
			{
				bBuiltFromMilestone = true;
				LastMilestoneBuildMs = (FPlatformTime::Seconds() - T0) * 1000.0;
				NEXA_UE_LOG(Display, TEXT("NexaMilestone: built at the sizes milestone, %.1f s into the understanding (planned, admitted and built in %.0f ms); the model goes on with the materials"),
					Preview->seconds_total, LastMilestoneBuildMs);
			}
			else
			{
				NEXA_UE_LOG(Display, TEXT("NexaMilestone: not built at the sizes milestone (%s); the preview path continues and the final answer decides"), LastRefusal.IsEmpty() ? TEXT("no plan") : *LastRefusal);
				if (Talk.IsValid()) Talk->forgetRefusal();
				LastRefusal.Empty(); Questions.Reset();
				BuildPreview();
			}
			return;
		}
		// the sizes milestone landed and is not built for real: said once, with which of its conditions kept it a sketch
		// (2026-11-15: a test that waits for this build failed, and the log did not say why the build was not tried)
		if (Preview.IsValid() && bMilestone)
			NEXA_UE_LOG(Display, TEXT("NexaMilestone: the sizes milestone is drawn as a sketch, not built (tried before %d, a creation under way %d, every proposal approved %d)"),
				bMilestoneTried ? 1 : 0, Creation.IsValid() ? 1 : 0, bApproveEveryProposal ? 1 : 0);
		if (Preview.IsValid())
		{
			// a milestone after the home was built for real would redraw it as a preview: it is not (the final refines it)
			if (bBuiltFromMilestone) return;
			Understanding = Preview;
			bUnderstandingFinished = false;
			BuildPreview();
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

// ---------------- proposals (2026-10-30, the owner's budget-aware design: the house on screen is the active design; a change
// is priced and drawn over it, and built only when the person approves it)

void UNexaProjectionSubsystem::ShowProposalOverlay()
{
	ClearProposalOverlay();
	UWorld* W = GetWorld();
	if (!W || !HasOpenProposal()) return;
	const nexa::revision::Proposal& P = *GetOpenProposal();
	// a whole design (2026-10-31, the owner's run of 09:15): nothing stands to tell it from, so it is drawn as the house it
	// would become - solid, in its own materials, looked inside like a built one - and the card says "draft, not built";
	// green and red marks are for a CHANGE to a standing house.
	const bool bWhole = P.new_design;
	std::map<std::string, const nexa::planning::PlannedEntity*> ByKey;
	for (const auto& E : P.plan.entities) ByKey[E.key] = &E;
	// what it would add, and the new form of what it would change: pieces of the PLAN, no entity
	struct FNew { ANexaEntityActor* Actor; FBox Box; bool bChanged; FString Key; };
	TArray<FNew> New;
	auto Ghost = [&](const std::string& Key, bool bChanged)
	{
		const auto It = ByKey.find(Key);
		if (It == ByKey.end()) return;
		const NexaRender::FRenderItem Item = NexaRender::BuildPlanItem(*It->second, nexa::creation::plan_diff_detail::worldOf(ByKey, Key));
		if (!Item.bHasGeometry) return;
		FActorSpawnParameters Spawning; Spawning.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ANexaEntityActor* G = W->SpawnActor<ANexaEntityActor>(ANexaEntityActor::StaticClass(), Item.Transform, Spawning);
		if (!G) return;
		G->Configure(Item, false);
		G->SetSeeInside(bSeeInside);
		if (bViewPointKnown) G->SetViewPoint(LastViewPointCm);
		G->SetNight(bNight); G->SetSunShadows(bSunShadows);   // the time of day's light (2026-11-04)
		ProposalGhosts.Add(G);
		ProposalGhostKeys.Add(UTF8_TO_TCHAR(Key.c_str()));   // which storey it stands on is read from its plan by this key
		uint64 TrialId = 0;
		if (P.trial) { const auto T = P.trial->state.ids.find(Key); if (T != P.trial->state.ids.end()) TrialId = static_cast<uint64>(T->second); }
		ProposalGhostTrialIds.Add(TrialId);
		New.Add({G, G->GetComponentsBoundingBox(true), bChanged, UTF8_TO_TCHAR(Key.c_str())});
	};
	for (const auto& Key : P.diff.added) Ghost(Key, false);
	for (const auto& C : P.diff.changed) Ghost(C.key, true);
	// the standing pieces it would take away or change, with where they stand
	struct FOld { ANexaEntityActor* Actor; uint64 Id; FBox Box; bool bChanged; FString Key; };
	TArray<FOld> Old;
	auto Standing = [&](const std::string& Key, bool bChanged)
	{
		const auto It = LastState.ids.find(Key);
		if (It == LastState.ids.end()) return;
		if (ANexaEntityActor* A = ActorFor(It->second)) Old.Add({A, (uint64)It->second, A->GetComponentsBoundingBox(true), bChanged, UTF8_TO_TCHAR(Key.c_str())});
	};
	for (const auto& Key : P.diff.removed) Standing(Key, false);
	for (const auto& C : P.diff.changed) Standing(C.key, true);
	int32 Green = 0, Red = 0, Replaced = 0;
	bool bInsideMatters = false;
	if (!bWhole)
	{
		// A change to a standing house (2026-11-04, the owner's run of 2026-10-31 17:49: "add 2 windows" rebuilt the wall around
		// them, and the old wall in red and the new one in green were drawn in one place - the house looked blurred). A new
		// piece standing where a standing piece of the change stands takes its place: the old one is not drawn while the
		// proposal is, and the new one is drawn as it is, unmarked. Green is only what has nothing of the house where it would
		// stand (the two windows), red only what is taken away with nothing in its place; a changed piece that moved or
		// changed size is green in its new form. Two pieces "stand in one place" when they are pieces of one part and what
		// they share is more than half of the smaller: a window set into the old wall shares its whole volume with that
		// wall, and is still a new window, not the wall's new form (replay of the owner's words, 2026-11-04 01:00).
		auto PartOf = [](const FString& Key) { int32 Slash = INDEX_NONE, Hash = INDEX_NONE; Key.FindChar(TEXT('/'), Slash); Key.FindChar(TEXT('#'), Hash);
		                                     const int32 Cut = Slash == INDEX_NONE ? Hash : Hash == INDEX_NONE ? Slash : FMath::Min(Slash, Hash); return Cut == INDEX_NONE ? Key : Key.Left(Cut); };
		auto Shared = [&](const FBox& X, const FString& XKey, const FBox& Y, const FString& YKey)
		{
			if (PartOf(XKey) != PartOf(YKey) || !X.IsValid || !Y.IsValid || !X.Intersect(Y)) return false;
			const double VX = X.GetVolume(), VY = Y.GetVolume(), VI = X.Overlap(Y).GetVolume();
			return VI > 0.5 * FMath::Min(VX, VY);
		};
		// a room, what is in it, the inner walls, the stairs and the services are seen from inside; the outer walls (and the
		// doors and windows in them), the roof and the floors from outside, so a change of those alone keeps the view
		auto SeenFromInside = [](const ANexaEntityActor* A) { const FString& L = A->LayerName(); return L != TEXT("wall") && L != TEXT("roof") && L != TEXT("slab") && L != TEXT("shell"); };
		// ...but where it stands decides too (the live run of the owner's words, 2026-11-04 02:35: a third floor and "a balcony on
		// the Roof" turned the view Inside - the roof was lifted away, and the floor and the block on it were seen through the
		// house instead of on top of it). The plan says which storey each piece stands on: a new piece on a storey that stands
		// is within the house; one on a new storey, or on none (the roof, what stands on it, a stair between floors) is seen from
		// outside. The view looks inside only when more of what is new stands within the house than outside it. (Not the
		// house's bounding box: under a pitched roof a block on the roof and a whole new floor lie inside it - P10_40, 04:19.)
		std::set<std::string> StandingStoreys;
		for (const auto& E : LastPlanApplied.entities) { const std::string S = nexa::creation::impact_detail::storeyOf(E); if (!S.empty()) StandingStoreys.insert(S); }
		auto StandsOutside = [&](const FString& Key)
		{
			const auto It = ByKey.find(std::string(TCHAR_TO_UTF8(*Key)));
			if (It == ByKey.end()) return false;
			const std::string S = nexa::creation::impact_detail::storeyOf(*It->second);
			return S.empty() || !StandingStoreys.count(S);
		};
		int32 SeenInside = 0, SeenOutside = 0;   // what is new (and what is taken away) inside the house, and above or beside it
		TArray<bool> TakesAPlace; TakesAPlace.Init(false, New.Num());
		for (const FOld& O : Old)
		{
			bool bTaken = false;
			for (int32 k = 0; k < New.Num(); ++k)
				if ((O.bChanged && New[k].bChanged && New[k].Key == O.Key) || Shared(O.Box, O.Key, New[k].Box, New[k].Key)) { bTaken = true; TakesAPlace[k] = true; }
			O.Actor->SetProposalMark(bTaken ? ENexaProposalMark::Replaced : ENexaProposalMark::Removed);
			ProposalMarked.Add(O.Id);
			if (bTaken) ++Replaced; else { ++Red; if (SeenFromInside(O.Actor)) ++SeenInside; }
		}
		for (int32 k = 0; k < New.Num(); ++k)
		{
			bool bMarked = !TakesAPlace[k];
			if (New[k].bChanged)
				for (const FOld& O : Old)
					if (O.bChanged && O.Key == New[k].Key) bMarked = !O.Box.GetCenter().Equals(New[k].Box.GetCenter(), 2.f) || !O.Box.GetSize().Equals(New[k].Box.GetSize(), 2.f);
			if (!bMarked) continue;
			New[k].Actor->SetProposalMark(ENexaProposalMark::Added);
			++Green;
			// what is new on the outer walls, the roof or a floor counts as seen from outside too (2026-11-05: "add 2 windows"
			// moved the front door, the furniture kept clear of its new swing, and those few pieces inside outweighed the new
			// windows, which counted as nothing, so the view turned inside - P10_40)
			if (StandsOutside(New[k].Key) || !SeenFromInside(New[k].Actor)) ++SeenOutside;
			else ++SeenInside;
		}
		// the view goes where most of what is new stands (the live run of 2026-11-04 03:53: "make another bedroom" said on the
		// open "add a balcony" draft held 75 new pieces of a bedroom inside and the one block on the roof; the block kept the
		// outside view, and the bedroom could not be seen)
		bInsideMatters = SeenInside > SeenOutside;
		if (SeenInside > 0 && !bInsideMatters)
			NEXA_UE_LOG(Display, TEXT("NexaProposalDrawn: #%llu - %d new pieces are seen from outside (the outer walls and their openings, the roof, a new floor, what stands on it), %d within the house, so it is seen from outside; the view is kept"), (unsigned long long)P.id, SeenOutside, SeenInside);
		// A change within the walls cannot be seen from outside (the owner's journey of 2026-10-30: "add a bedroom" drew nothing
		// a person could see): while such a proposal is drawn the view looks inside, and the view the person had comes back
		// with it; Real View afterwards shows it solid, tinted
		if (bInsideMatters && !bSeeInside) { SetSeeInside(true); bProposalTurnedInsideOn = true; }
	}
	// the draft's clock rests at the end of its build, where the whole thing stands (as a built one's does)
	DraftTime = DraftDuration(); bDraftPlaying = false; ApplyDraftState();
	if (bWhole)
		NEXA_UE_LOG(Display, TEXT("NexaProposalDrawn: #%llu over version %llu - %d pieces of a draft drawn solid in their own materials (not built); build schedule %.1f s"),
			(unsigned long long)P.id, (unsigned long long)P.base_version, ProposalGhosts.Num(), DraftDuration());
	else
		NEXA_UE_LOG(Display, TEXT("NexaProposalDrawn: #%llu over version %llu - %d new pieces drawn: %d green (nothing stands where they would), %d in the place of a standing piece; %d standing pieces taken away (red), %d not drawn while their new form is; inside %s"),
			(unsigned long long)P.id, (unsigned long long)P.base_version, ProposalGhosts.Num(), Green, ProposalGhosts.Num() - Green, Red, Replaced, bSeeInside ? TEXT("on") : TEXT("off"));
	bProposalJustDrawn = ProposalGhosts.Num() > 0;
	LastProposalGreen = Green;
}

// The draft's own clock (2026-10-31): a whole design proposed while nothing stands has a build schedule in its trial
// world; the Timeline plays it over the ghosts. A change to a standing house keeps the world's clock.
bool UNexaProjectionSubsystem::DraftTimelineActive() const
{
	const nexa::revision::Proposal* P = GetOpenProposal();
	return HasOpenProposal() && P->new_design && P->trial && (!Kernel || Kernel->view().entities().empty())
	    && nexa::creation::hasConstructionStory(P->trial->world);
}

double UNexaProjectionSubsystem::DraftDuration() const
{
	return DraftTimelineActive() ? GetOpenProposal()->trial->world.timeline().duration_s : 0.0;
}

void UNexaProjectionSubsystem::ApplyDraftState()
{
	if (!DraftTimelineActive()) return;
	const nexa::behaviour::StateSnapshot Snap = nexa::behaviour::stateAt(GetOpenProposal()->trial->world, DraftTime);
	for (int32 i = 0; i < ProposalGhosts.Num() && i < ProposalGhostTrialIds.Num(); ++i)
	{
		if (!ProposalGhosts[i].IsValid() || ProposalGhostTrialIds[i] == 0) continue;
		const auto It = Snap.states.find(static_cast<nexa::foundation::Id>(ProposalGhostTrialIds[i]));
		ProposalGhosts[i]->SetBuilt(It == Snap.states.end() ? 1.0 : NexaRender::DynamicBuilt(It->second));
	}
}

FBox UNexaProjectionSubsystem::OverlayBounds() const
{
	FBox All(ForceInit);
	for (const TWeakObjectPtr<ANexaEntityActor>& G : ProposalGhosts) if (G.IsValid()) All += G->GetComponentsBoundingBox(true);
	for (const TWeakObjectPtr<ANexaEntityActor>& G : SketchGhosts) if (G.IsValid()) All += G->GetComponentsBoundingBox(true);
	return All;
}

void UNexaProjectionSubsystem::ClearProposalOverlay()
{
	for (const TWeakObjectPtr<ANexaEntityActor>& G : ProposalGhosts) if (G.IsValid()) G->Destroy();
	ProposalGhosts.Reset(); ProposalGhostTrialIds.Reset(); ProposalGhostKeys.Reset(); bDraftPlaying = false;
	for (const uint64 E : ProposalMarked) if (ANexaEntityActor* Standing = ActorFor(E)) Standing->SetProposalMark(ENexaProposalMark::None);
	ProposalMarked.Reset();
	if (bProposalTurnedInsideOn) { bProposalTurnedInsideOn = false; SetSeeInside(false); }
}

// What the model has given so far, while it works (owner's ruling of 2026-09-27 and 2026-10-19: a person sees the thing
// take shape), drawn beside the world and never written into it (checkpoint C: the world stays empty until a design is
// approved). Each pass replaces the sketch before it. `bAsHouse`: the sketch was completed and passed the checks a sketch
// gets, so it is drawn as the house it would be - solid, in its finishes - and the card says it is a sketch; otherwise
// the parts given so far are drawn as green glass, as before (2026-11-04: until then every sketch was green glass boxes).
void UNexaProjectionSubsystem::ShowSketchOverlay(const nexa::planning::CreationPlan& Plan, bool bAsHouse)
{
	ClearSketchOverlay();
	UWorld* W = GetWorld();
	if (!W) return;
	std::map<std::string, const nexa::planning::PlannedEntity*> ByKey;
	for (const auto& E : Plan.entities) ByKey[E.key] = &E;
	for (const auto& E : Plan.entities)
	{
		const NexaRender::FRenderItem Item = NexaRender::BuildPlanItem(E, nexa::creation::plan_diff_detail::worldOf(ByKey, E.key));
		if (!Item.bHasGeometry) continue;
		FActorSpawnParameters Spawning; Spawning.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ANexaEntityActor* G = W->SpawnActor<ANexaEntityActor>(ANexaEntityActor::StaticClass(), Item.Transform, Spawning);
		if (!G) continue;
		G->Configure(Item, false);
		if (!bAsHouse) G->SetProposalMark(ENexaProposalMark::Added);
		G->SetNight(bNight); G->SetSunShadows(bSunShadows);   // the light of the time of day, as on every piece (2026-11-04)
		SketchGhosts.Add(G);
	}
	bSketchIsAHouse = bAsHouse && SketchGhosts.Num() > 0;
	NEXA_UE_LOG(Display, TEXT("NexaSketch: what the model has given so far, %d pieces drawn %s beside the world; nothing is built (world hash %llu)"), SketchGhosts.Num(),
		bAsHouse ? TEXT("solid, as the house it would be (completed by NEXA, checked as a sketch)") : TEXT("as glass (the parts so far; no house can be planned from them yet)"), (unsigned long long)ContentHash());
	bProposalJustDrawn = SketchGhosts.Num() > 0;
}

void UNexaProjectionSubsystem::ClearSketchOverlay()
{
	for (const TWeakObjectPtr<ANexaEntityActor>& G : SketchGhosts) if (G.IsValid()) G->Destroy();
	SketchGhosts.Reset(); bSketchIsAHouse = false;
}

bool UNexaProjectionSubsystem::TakeLateReply(FString& OutText, bool& bOutRefusal, FString& OutSuggestion)
{
	if (LateReplies.IsEmpty()) return false;
	const FLateReply L = LateReplies[0];
	LateReplies.RemoveAt(0);
	OutText = L.Text; bOutRefusal = L.bRefusal; OutSuggestion = L.Suggestion;
	return true;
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

FString UNexaProjectionSubsystem::EarlierThingStanding() const
{
	if (LastRefusal.IsEmpty() || !Kernel || Kernel->view().entities().empty()) return FString();
	std::string Earlier;
	for (const auto& E : LastPlanApplied.entities) if (E.key == "root") Earlier = E.name;
	const std::string Now = Understanding.IsValid() ? Understanding->validated.graph.subject : std::string();
	if (Earlier.empty() || Earlier == Now) return FString();
	return UTF8_TO_TCHAR(Earlier.c_str());
}

FString UNexaProjectionSubsystem::PlainDuration(double Seconds)
{
	// "9 min 14 s", "45 s": a person reads minutes, not "554 s" (2026-10-02)
	const int32 S = FMath::Max(0, FMath::RoundToInt(Seconds));
	return S < 60 ? FString::Printf(TEXT("%d s"), S) : FString::Printf(TEXT("%d min %d s"), S / 60, S % 60);
}

FString UNexaProjectionSubsystem::UnderstandingProgress() const { FScopeLock L(&ProgressLock); return ProgressNote; }

// Why a run is taking longer than usual, from what was measured in it (2026-11-04): the model's speed on its last answer
// against what it reaches on this machine with nothing else running - 3.0 to 3.6 tokens a second (the owner's run of
// 2026-10-19, BeginUnderstanding above), and the owner's run of 2026-10-31 17:24 ran at 1.4 with 1.0 to 1.5 GB free - and
// the answers that had to be asked for again. "" when neither is known to have slowed it.
FString UNexaProjectionSubsystem::WhyItTakesThisLong() const
{
	TArray<FString> Why;
	int32 Again = 0; { FScopeLock L(&ProgressLock); Again = AnswersAskedAgain; }
	double TokPerS = 0.0;
	if (Composition.IsValid() && Composition->Model().lastSeconds() > 0.0) TokPerS = Composition->Model().lastTokens() / Composition->Model().lastSeconds();
	const int32 FreeMB = static_cast<int32>(FPlatformMemory::GetStats().AvailablePhysical / (1024 * 1024));
	if (TokPerS > 0.0 && TokPerS < 2.5)
		Why.Add(FString::Printf(TEXT("the local model is answering at %.1f tokens a second now, where it reaches 3 to 3.6 on this computer with nothing else running (%d MB of memory is free now; other programs open take its memory and slow it)"), TokPerS, FreeMB));
	if (Again > 0)
		Why.Add(FString::Printf(TEXT("%d of its answers had to be asked for again - cut off, or with mistakes NEXA found in them - and each one asked again takes as long as the first"), Again));
	return FString::Join(Why, TEXT("; and "));
}

FString UNexaProjectionSubsystem::ProgressAnswer() const
{
	const double Elapsed = UnderstandingStartedAt > 0.0 ? FPlatformTime::Seconds() - UnderstandingStartedAt : 0.0;
	FString Note; { FScopeLock L(&ProgressLock); Note = ProgressNote; }
	FString Out = FString::Printf(TEXT("Still working on \"%s\": %s so far; now %s."), *UnderstandingPrompt, *PlainDuration(Elapsed), *Note.ToLower());
	Out += TEXT(" Each step is one long answer from the local model on this computer; a new house has taken 5 to 13 minutes here.");
	const FString Why = WhyItTakesThisLong();
	if (!Why.IsEmpty()) Out += TEXT(" This one is taking longer because ") + Why + TEXT(".");
	Out += SketchGhosts.Num() > 0 ? (bSketchIsAHouse ? TEXT(" The house on screen is a sketch of what it has given so far; nothing is built.") : TEXT(" What is on screen are the parts it has given so far; nothing is built."))
	                              : TEXT(" A sketch is drawn as soon as the parts are listed; nothing is built until you approve.");
	Out += TEXT(" Say stop to stop it.");
	return Out;
}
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
	CacheMissesAtStart = -1;   // nothing was asked of the model for a loaded understanding
	OpenDesign();
	return true;
}

// ---------------- the look of a building (2026-11-04, the owner's request, copied from the owner's NEXA-3 web viewer)
//
// Room tags, a floor at a time, and the light of the time of day. The storeys are the plan's own: every piece the storey
// envelope builds carries the storey it stands on (`on_storey`, its level's part id); the standing house's pieces are found
// by the keys it was built from, a draft's by the keys of its own plan. A storey's floor is where its rooms' floors lie (else
// where its walls stand). Nothing here reaches the world.

void UNexaProjectionSubsystem::RefreshStoreys()
{
	uint32 Sig = HashCombine(GetTypeHash(Shown), GetTypeHash(Actors.Num()));
	Sig = HashCombine(Sig, GetTypeHash(ProposalGhosts.Num()));
	Sig = HashCombine(Sig, GetTypeHash(GetOpenProposal() ? GetOpenProposal()->id : 0ull));
	Sig = HashCombine(Sig, GetTypeHash(PendingRefinements()));
	// the plan the standing world was built from, and its key-to-entity map, are kept when a build has landed - after its last
	// piece is drawn (P10_42, 2026-11-04: read before them, the approved house had no storeys until something else moved)
	Sig = HashCombine(Sig, HashCombine(GetTypeHash(static_cast<int32>(LastState.ids.size())), GetTypeHash(static_cast<int32>(LastPlanApplied.entities.size()))));
	Sig = HashCombine(Sig, GetTypeHash(DesignVersion()));
	// a draft drawn again holds new pieces (new actors), even when as many as before
	if (ProposalGhosts.Num()) Sig = HashCombine(Sig, HashCombine(GetTypeHash(ProposalGhosts[0].Get()), GetTypeHash(ProposalGhosts.Last().Get())));
	if (Sig == StoreySignature) return;
	// while pieces are still landing every frame, read four times a second, not every frame (thousands of pieces)
	const double Now = FPlatformTime::Seconds();
	if (HasPendingProjectionWork() && StoreySignature != 0 && Now - StoreysReadAt < 0.25) return;
	StoreysReadAt = Now;
	StoreySignature = Sig;
	Storeys.Reset(); StoreyOfPiece.Reset();
	std::map<std::string, std::string> StoreyOfKey, NameOfKey;
	auto ReadPlan = [&StoreyOfKey, &NameOfKey](const nexa::planning::CreationPlan& Plan)
	{
		for (const auto& E : Plan.entities)
		{
			const std::string On = nexa::creation::impact_detail::storeyOf(E);
			if (!On.empty()) StoreyOfKey[E.key] = On;
			NameOfKey[E.key] = E.name;
		}
	};
	ReadPlan(LastPlanApplied);
	if (const nexa::revision::Proposal* P = GetOpenProposal()) ReadPlan(P->plan);
	const float Big = TNumericLimits<float>::Max();
	struct FSeen { float RoomMin, WallMin, AnyMin; };
	TMap<FString, FSeen> Seen;
	TArray<TPair<const ANexaEntityActor*, FString>> Pieces;
	const FString RoomLayer = UTF8_TO_TCHAR(nexa::planning::vocabulary::plainRoleNoun("space", false).c_str());
	auto Note = [&](const ANexaEntityActor* A, const std::string& Key)
	{
		if (!A) return;
		const auto It = StoreyOfKey.find(Key);
		if (It == StoreyOfKey.end()) return;
		const FString On = UTF8_TO_TCHAR(It->second.c_str());
		const FBox B = A->BaseBoundsCm();
		if (!B.IsValid) return;
		FSeen& Got = Seen.FindOrAdd(On, FSeen{Big, Big, Big});
		const float Bottom = static_cast<float>(B.Min.Z);
		if (A->LayerName() == RoomLayer) Got.RoomMin = FMath::Min(Got.RoomMin, Bottom);
		else if (A->LayerName() == TEXT("wall") || A->LayerName() == TEXT("partition")) Got.WallMin = FMath::Min(Got.WallMin, Bottom);
		Got.AnyMin = FMath::Min(Got.AnyMin, Bottom);
		Pieces.Add(TPair<const ANexaEntityActor*, FString>(A, On));
	};
	for (const auto& Built : LastState.ids) Note(ActorFor(static_cast<uint64>(Built.second)), Built.first);
	for (int32 i = 0; i < ProposalGhosts.Num() && i < ProposalGhostKeys.Num(); ++i)
		if (ProposalGhosts[i].IsValid()) Note(ProposalGhosts[i].Get(), std::string(TCHAR_TO_UTF8(*ProposalGhostKeys[i])));
	for (const auto& Each : Seen)
	{
		FStorey St; St.Id = Each.Key;
		St.BaseCm = Each.Value.RoomMin < Big ? Each.Value.RoomMin : Each.Value.WallMin < Big ? Each.Value.WallMin : Each.Value.AnyMin;
		const auto Named = NameOfKey.find(std::string(TCHAR_TO_UTF8(*Each.Key)));
		St.Name = Named != NameOfKey.end() && !Named->second.empty() ? FString(UTF8_TO_TCHAR(Named->second.c_str())) : Each.Key;
		Storeys.Add(St);
	}
	Storeys.Sort([](const FStorey& L, const FStorey& R) { return L.BaseCm < R.BaseCm; });
	TMap<FString, int32> IndexOf;
	for (int32 i = 0; i < Storeys.Num(); ++i) IndexOf.Add(Storeys[i].Id, i);
	for (const auto& Piece : Pieces) StoreyOfPiece.Add(Piece.Key, IndexOf.FindRef(Piece.Value));
	if (ShownStoreyIndex >= Storeys.Num()) ShownStoreyIndex = Storeys.Num() - 1;
	ApplyFloorView();   // pieces that arrived or were drawn again take the floor shown
}

// NEXA-3's dollhouse cuts: web/renderer.js, `DOLL_EXT = 1400, DOLL_INT = 1150` (mm above the storey's floor): the outer walls
// cut higher than the walls between rooms, so every room reads from above
static constexpr float GNexaFloorCutOuterCm = 140.f, GNexaFloorCutInnerCm = 115.f;

void UNexaProjectionSubsystem::ApplyFloorView()
{
	const bool bOn = ShownStoreyIndex >= 0 && Storeys.IsValidIndex(ShownStoreyIndex);
	const float FloorCm = bOn ? Storeys[ShownStoreyIndex].BaseCm : 0.f;
	auto Cut = [bOn, FloorCm](ANexaEntityActor* A) { if (A) A->SetFloorCut(bOn, FloorCm + GNexaFloorCutOuterCm, FloorCm + GNexaFloorCutInnerCm); };
	for (auto& Pair : Actors) Cut(Pair.Value);
	for (const TWeakObjectPtr<ANexaEntityActor>& G : ProposalGhosts) if (G.IsValid()) Cut(G.Get());
}

void UNexaProjectionSubsystem::SetShownStorey(int32 Index)
{
	StoreySignature = 0; RefreshStoreys();   // read now, not on the next tick
	const int32 Want = Storeys.IsValidIndex(Index) ? Index : -1;
	if (Want >= 0 && !bSeeInside) SetSeeInside(true);   // a floor at a time is a way of looking inside
	ShownStoreyIndex = Want;
	ApplyFloorView();
	int32 Away = 0;
	for (const auto& Pair : Actors) if (Pair.Value && Pair.Value->CutAwayByFloor()) ++Away;
	for (const TWeakObjectPtr<ANexaEntityActor>& G : ProposalGhosts) if (G.IsValid() && G->CutAwayByFloor()) ++Away;
	if (Want < 0) NEXA_UE_LOG(Display, TEXT("NexaView: the whole house (%d storeys drawn)"), Storeys.Num());
	else NEXA_UE_LOG(Display, TEXT("NexaView: a floor at a time - %s alone, its outer walls cut at %.0f cm above its floor and the walls between rooms at %.0f cm; %d pieces above it lifted away; %d storeys drawn"),
		*Storeys[Want].Name, GNexaFloorCutOuterCm, GNexaFloorCutInnerCm, Away, Storeys.Num());
}

TArray<FString> UNexaProjectionSubsystem::StoreyNames() const
{
	TArray<FString> Out;
	for (const FStorey& St : Storeys) Out.Add(St.Name);
	return Out;
}

TArray<UNexaProjectionSubsystem::FRoomTag> UNexaProjectionSubsystem::RoomTags() const
{
	TArray<FRoomTag> Out;
	const FString RoomLayer = UTF8_TO_TCHAR(nexa::planning::vocabulary::plainRoleNoun("space", false).c_str());
	auto Take = [&](const ANexaEntityActor* A, uint64 Entity)
	{
		if (!A || A->LayerName() != RoomLayer) return;
		if (A->IsHidden() || A->LiftedByView() || A->CutAwayByFloor() || A->ProposalMark() == ENexaProposalMark::Replaced) return;
		const FBox B = A->BaseBoundsCm();
		if (!B.IsValid) return;
		FRoomTag T; T.Entity = Entity; T.Name = A->EntityName;
		// the name a person says back: NEXA's note in brackets ("Kitchen (assumed)") stays in the reply's Assumed block, not on the tag
		int32 Note = INDEX_NONE;
		if (T.Name.EndsWith(TEXT(")")) && T.Name.FindLastChar(TEXT('('), Note) && Note > 0) T.Name = T.Name.Left(Note).TrimEnd();
		T.CentreCm = FVector(B.GetCenter().X, B.GetCenter().Y, B.Max.Z);
		T.ExtentCm = FVector2D(B.GetSize().X, B.GetSize().Y);
		// in feet, as NEXA-3 names a room ("hall 18'x13'"): the plot of the brief is in feet, and so is a person's room
		T.WidthFeet = FMath::RoundToInt(static_cast<float>(B.GetSize().X) / 30.48f);
		T.DepthFeet = FMath::RoundToInt(static_cast<float>(B.GetSize().Y) / 30.48f);
		const int32* On = StoreyOfPiece.Find(A);
		T.Storey = On ? *On : -1;
		T.Purpose = UTF8_TO_TCHAR(nexa::planning::vocabulary::roomPurposeOf(std::string(TCHAR_TO_UTF8(*A->EntityName))).c_str());
		T.bSelected = Entity != 0 && Entity == SelectedId;
		Out.Add(T);
	};
	for (const auto& Pair : Actors) Take(Pair.Value, Pair.Key);
	for (const TWeakObjectPtr<ANexaEntityActor>& G : ProposalGhosts) if (G.IsValid()) Take(G.Get(), 0);
	// how much a tag matters to the reader, as NEXA-3's labelTier: where people live and cook, and the biggest room they
	// sleep in on each storey, always speak; the other rooms they sleep or work in when there is room; the rest (washing,
	// storing, passing) when the view gives them room
	TMap<int32, int32> Biggest;
	for (int32 i = 0; i < Out.Num(); ++i)
		if (Out[i].Purpose == TEXT("sleep"))
		{
			const int32* Was = Biggest.Find(Out[i].Storey);
			if (!Was || Out[*Was].ExtentCm.X * Out[*Was].ExtentCm.Y < Out[i].ExtentCm.X * Out[i].ExtentCm.Y) Biggest.Add(Out[i].Storey, i);
		}
	for (int32 i = 0; i < Out.Num(); ++i)
	{
		const FString& Pu = Out[i].Purpose;
		const int32* Big = Biggest.Find(Out[i].Storey);
		Out[i].Tier = Pu == TEXT("live") || Pu == TEXT("cook") || (Pu == TEXT("sleep") && Big && *Big == i) ? 1 : Pu == TEXT("sleep") || Pu == TEXT("work") ? 2 : 3;
	}
	return Out;
}

float UNexaProjectionSubsystem::GroundLevelCm() const
{
	// the backend's own rule (construction_schedule.hpp): a piece below the first storey's elevation lies in the ground - so
	// the ground is at the lowest storey's elevation, and the foundation under it is buried (2026-11-04: the ground first
	// stood at the foot of the foundation, and the house stood on a block 1.5 m tall)
	{
		double Elevation = TNumericLimits<double>::Max();
		auto Levels = [&Elevation](const nexa::planning::CreationPlan& Plan)
		{
			for (const auto& E : Plan.entities)
				if (E.components.is_object() && E.components.contains("state") && E.components.at("state").is_object() && E.components.at("state").contains("storey_height_m"))
				{
					const auto& St = E.components.at("state");
					Elevation = FMath::Min(Elevation, St.contains("elevation_m") && St.at("elevation_m").is_number() ? St.at("elevation_m").get<double>() : 0.0);
				}
		};
		Levels(LastPlanApplied);
		if (const nexa::revision::Proposal* P = GetOpenProposal()) Levels(P->plan);
		if (Elevation < TNumericLimits<double>::Max() && !Storeys.IsEmpty()) return static_cast<float>(Elevation * NexaRender::kMetresToCm);
	}
	// no storeys (a sketch, a thing that is not a building): the bottom of the lowest slab drawn, so nothing of it is buried
	const float Big = TNumericLimits<float>::Max();
	float Lowest = Big, AnyLowest = Big;
	auto Look = [&](const ANexaEntityActor* A)
	{
		if (!A) return;
		const FBox B = A->BaseBoundsCm();
		if (!B.IsValid) return;
		const float Bottom = static_cast<float>(B.Min.Z);
		if (A->LayerName() == TEXT("slab")) Lowest = FMath::Min(Lowest, Bottom);
		else if (A->LayerName() != TEXT("service")) AnyLowest = FMath::Min(AnyLowest, Bottom);
	};
	for (const auto& Pair : Actors) Look(Pair.Value);
	for (const TWeakObjectPtr<ANexaEntityActor>& G : ProposalGhosts) if (G.IsValid()) Look(G.Get());
	for (const TWeakObjectPtr<ANexaEntityActor>& G : SketchGhosts) if (G.IsValid()) Look(G.Get());
	return Lowest < Big ? Lowest : AnyLowest < Big ? AnyLowest : 0.f;
}

FBox UNexaProjectionSubsystem::BuildingFootprintCm() const
{
	FBox Out(ForceInit);
	for (const auto& Pair : StoreyOfPiece) if (Pair.Key) Out += Pair.Key->BaseBoundsCm();
	if (!Out.IsValid) for (const TWeakObjectPtr<ANexaEntityActor>& G : SketchGhosts) if (G.IsValid() && G->LayerName() != TEXT("service")) Out += G->BaseBoundsCm();
	return Out;
}

bool UNexaProjectionSubsystem::BriefPlotCm(FVector2D& OutSizeCm) const
{
	const nexa::knowledge::BriefRead* Brief = Understanding.IsValid() && Understanding->ok ? &Understanding->validated.graph.brief
	                                         : Talk.IsValid() && Talk->designStands() ? &Talk->understanding().validated.graph.brief : nullptr;
	if (!Brief || Brief->site_m.size() != 2 || Brief->site_m[0] <= 0.0 || Brief->site_m[1] <= 0.0) return false;
	OutSizeCm = FVector2D(Brief->site_m[0] * 100.0, Brief->site_m[1] * 100.0);
	return true;
}

bool UNexaProjectionSubsystem::BriefRoadSide(FString& OutSide) const
{
	const nexa::knowledge::BriefRead* Brief = Understanding.IsValid() && Understanding->ok ? &Understanding->validated.graph.brief
	                                         : Talk.IsValid() && Talk->designStands() ? &Talk->understanding().validated.graph.brief : nullptr;
	if (!Brief) return false;
	// a fact that places the thing by a side is the brief's road beside it (the brief's facts: "side", a road's side)
	for (const auto& F : Brief->facts)
		if (F.measure == "side") { OutSide = UTF8_TO_TCHAR(F.side.c_str()); return true; }
	return false;
}

void UNexaProjectionSubsystem::SetTimesOfDay(const TArray<FString>& Ids, const TArray<FString>& Words, const FString& Default)
{
	TodIds = Ids; TodWords = Words;
	if (TodNow.IsEmpty() || !TodIds.Contains(TodNow)) TodNow = TodIds.Contains(Default) ? Default : (TodIds.Num() ? TodIds[0] : FString());
}

void UNexaProjectionSubsystem::SetTimeOfDay(const FString& Id, bool bByThePassingDay)
{
	if (!TodIds.Contains(Id)) return;
	TodNow = Id;
	if (!bByThePassingDay) bDayPassing = false;   // a time chosen stops the day passing, as NEXA-3's buttons do
	NEXA_UE_LOG(Display, TEXT("NexaLight: the time of day is %s%s"), *Id, bByThePassingDay ? TEXT(" (the day passing)") : TEXT(""));
}

void UNexaProjectionSubsystem::SetDayPassing(bool bOn)
{
	bDayPassing = bOn;
	NEXA_UE_LOG(Display, TEXT("NexaLight: the day %s"), bOn ? TEXT("passes on its own") : TEXT("stands still"));
}

void UNexaProjectionSubsystem::SetNight(bool bOn)
{
	if (bNight == bOn) return;
	bNight = bOn;
	for (auto& Pair : Actors) if (Pair.Value) Pair.Value->SetNight(bOn);
	for (const TWeakObjectPtr<ANexaEntityActor>& G : ProposalGhosts) if (G.IsValid()) G->SetNight(bOn);
	for (const TWeakObjectPtr<ANexaEntityActor>& G : SketchGhosts) if (G.IsValid()) G->SetNight(bOn);
}

void UNexaProjectionSubsystem::SetSunShadows(bool bOn)
{
	if (bSunShadows == bOn) return;
	bSunShadows = bOn;
	for (auto& Pair : Actors) if (Pair.Value) Pair.Value->SetSunShadows(bOn);
	for (const TWeakObjectPtr<ANexaEntityActor>& G : ProposalGhosts) if (G.IsValid()) G->SetSunShadows(bOn);
	for (const TWeakObjectPtr<ANexaEntityActor>& G : SketchGhosts) if (G.IsValid()) G->SetSunShadows(bOn);
}
