// Owns the world kernel for this Unreal world and projects it incrementally into actors.
// Kernel = truth. Actors = disposable projection. Deltas, not rescans. Refinement is budgeted per tick.
//
// The conversation about the thing on screen is NOT here (the owner's ruling of 2026-11-06, "brain should be one"): it is
// nexa::dialogue::Dialogue, the one class the CLI's `nexa converse` also uses. This subsystem is a consumer of it: it hands
// each sentence over in two halves, reads its own words between them (a kind word, a request to play the build or to look
// inside, the selected part's name for "it", a thing a template makes, a request to the local model), draws what the
// dialogue did (the world, a draft as glass), keeps the mirrors the panel and the tests read, and decides nothing about
// the conversation itself.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include <memory>
#include "nexa/interaction/experience.hpp"
#include "NexaRenderModel.h"
#include "Async/Future.h"
#include "HAL/CriticalSection.h"
#include "nexa/application/closed_reading.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/creation/change_impact.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/dialogue/dialogue.hpp"
#include "nexa/foundation/cancellation.hpp"
#include "nexa/revision/cost_estimate.hpp"
#include "nexa/revision/outcome_contract.hpp"
#include "nexa/revision/proposal.hpp"
#include <map>
#include <vector>
#include "nexa/behaviour/states.hpp"
#include "nexa/creation/construction_schedule.hpp"
#include "nexa/intent/play_request.hpp"
#include "nexa/runtime/projector.hpp"
#include "NexaComposition.h"
#include "NexaProjectionSubsystem.generated.h"

class ANexaEntityActor;

UCLASS()
class NEXAPROJECTION_API UNexaProjectionSubsystem : public UTickableWorldSubsystem, public nexa::runtime::IWorldProjector
{
	GENERATED_BODY()
public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickable() const override { return true; }
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UNexaProjectionSubsystem, STATGROUP_Tickables); }

	// world lifecycle
	bool LoadWorldFile(const FString& Path, FString& OutError);
	bool SaveWorldFile(const FString& Path, FString& OutError) const;
	bool HasWorld() const { return Kernel != nullptr; }
	nexa::runtime::WorldKernel* GetKernel() { return Kernel; }
	const nexa::runtime::WorldKernel* GetKernel() const { return Kernel; }

	// ---- IWorldProjector (N1): the composition root owns the kernel and holds this projector; the kernel knows neither
	const char* projectorId() const override { return "unreal-actors"; }
	void projectAll(const nexa::runtime::WorldKernel& K) override;
	void projectDelta(const nexa::runtime::WorldKernel& K, const nexa::runtime::Delta& D) override;
	void clearProjection() override;
	/** How the last understanding's construction was chosen (Supported / Partial / Unsupported, and why). */
	const nexa::planning::ProviderSelection& LastConstructionSelection() const { return LastSelection; }
	uint64 ContentHash() const;
	int32 EntityCount() const;

	// projection
	void ProjectAll();                 // full projection (coarse), used at load and on renderer restart
	void RebuildProjection();          // destroy every actor and project again from the kernel: the kernel is untouched
	void ApplyDeltas();                // incremental, from deltaSince(last generation); additions are queued, not spawned inline
	int32 SpawnSome(int32 MinCount, double BudgetMs);            // queued additions -> coarse actors: at least MinCount, then until the budget is spent
	int32 RefineSome(int32 MaxCount, double BudgetMs = 0.0);   // coarse -> final, bounded per call (BudgetMs 0 = count only)
	int32 PendingSpawns() const { return SpawnQueue.Num(); }
	int32 PendingRefinements() const { return RefineQueue.Num() - RefineHead; }
	bool HasPendingProjectionWork() const { return PendingSpawns() > 0 || PendingRefinements() > 0; }
	void ApplyDynamicState();          // time-driven offsets
	int32 ActorCount() const { return Actors.Num(); }
	int32 CoarseCount() const;
	int32 SpawnedTotal() const { return SpawnedTotalCount; }
	ANexaEntityActor* ActorFor(uint64 Entity) const;
	uint64 EntityFor(const AActor* Actor) const;
	TArray<uint64> ProjectedEntities() const;

	// time
	void SetTime(double T);
	double GetTime() const;
	double GetDuration() const;
	void Play(); void Pause(); bool IsPlaying() const;
	FString StageNameAt(double T) const;         // N9: the construction stage the time is in ("Ground Floor structure"); empty when none
	// N10: the last measured times, for the Steps tab and the tests (ms): the acknowledgement, a selection, a change
	double LastAckMs = 0.0, LastSelectMs = 0.0, LastChangeMs = 0.0;
	bool PlayConstruction(FString& OutReply);    // N9: play the build from the start and say its stages
	void RestAtTheEndOfTheBuild();               // N9: after a build or a change the whole thing stands - the clock rests at the end

	// ---- Words make things and change them. One box: a sentence goes to the dialogue in two halves, with this subsystem's
	// own readings between them; a thing a template makes is created progressively, one synthesis stage per tick.
	bool NewWorld(const FString& Name);                       // an empty world to make things in
	bool Say(const FString& Words, FString& OutReply);          // ordinary words, or a structured instruction; "why?" answered from the last refusal
	bool IsCreating() const { return Creation.IsValid(); }
	// Read-only progress for the interface: which synthesis stage is being worked on, and how many there are.
	// -1 when nothing is being created. These report state; they do not drive or alter creation.
	int32 CreationStagesDone() const;
	int32 CreationStagesTotal() const;
	bool CreationJustFinished();                                // true once, the tick after a creation completes
	void Hide(uint64 Entity);                                   // hide one part (view only)

	// ---- Understanding. What NEXA does with a request it has no template for: ask the local model what the thing is
	// made of, check every reference, repair what can be repaired, and show the result as a concept structure -
	// honestly labelled, never drawn as boxes. Runs on a worker thread; the model takes minutes on this machine.
	bool BeginUnderstanding(const FString& Words, FString& OutReply);
	/**
	 * Stop the request in flight. Safe to call when there is none, and safe to call twice. The worker stops at its
	 * next pass boundary; nothing half-understood may then reach the world.
	 */
	void CancelUnderstanding(const FString& Reason);

	/** Why NEXA understood the request but did not build it, in the plan's own generated words. Empty when there is nothing to explain. */
	const FString& RefusalText() const { return LastRefusal; }
	/** What stands in the world when it was not built from the current understanding (2026-10-30, checkpoint 6 of the owner's
	 *  review): a new request was refused, and the earlier thing is kept as it was. Its name; empty when the world is this
	 *  understanding's, a sketch of it, or empty. */
	FString EarlierThingStanding() const;
	/**
	 * A sentence NEXA offers after a refused one, when what was said came close to a part it has ("make the Roof flat"
	 * for "make the roop flat"); already tried on a copy of the understanding. Empty when there is nothing to offer.
	 * Cleared by every Say().
	 */
	const FString& Suggestion() const { return LastSuggestion; }
	bool HasPendingQuestion() const { return Talk.IsValid() && Talk->pendingQuestion(); }   // ASK-NOT-GUESS: NEXA asked and waits
	bool HasPendingAssumption() const { return Talk.IsValid() && Talk->pendingAssumption(); }   // 2026-10-22: what NEXA assumed in the last change, open to the next words
	/**
	 * How big each understood part was built on screen now (the last plan drawn, a sketch or a build): what a relative
	 * change starts from when the understanding holds no size, and what the part card calls NEXA's guess (2026-10-02).
	 */
	const nexa::application::BuiltSizes& LastBuilt() const { return LastBuiltSizes; }
	/** The understood part an entity is or belongs to, as the understanding's own part (a counted copy is that part). */
	const nexa::knowledge::PhysicalPart* UnderstoodPartRecordOf(uint64 Entity) const;
	/** The entity that is an understood part, for a part id ("chimney"): the first copy of it. 0 when none is built. */
	uint64 EntityOfPart(const FString& PartId) const;
	/**
	 * What NEXA asks after a refused final build (board cells C1-W3-BE / C1-W3-FE, OPEN-QUESTIONS-INTERFACE-v2.md): one
	 * plain question per open reason, each with a sentence that settles it when there is one. Recomputed after every
	 * final build and empty once the build is admitted, so the card always redraws from the backend's latest list.
	 */
	struct FOpenQuestion { FString Ask; FString Example; bool bAnswerable = false; };
	const TArray<FOpenQuestion>& OpenQuestions() const { return Questions; }
	bool IsUnderstanding() const { return UnderstandingFuture.IsValid(); }
	// the sentence being understood, as the person said it (the panel writes it first in the conversation: 2026-11-07)
	const FString& GetUnderstandingPrompt() const { return UnderstandingPrompt; }
	// the worker's answer has landed and waits for the next tick to take it (tests that time a warm run: P10_32)
	bool UnderstandingAnswerReady() const { return UnderstandingFuture.IsValid() && UnderstandingFuture.IsReady(); }
	// N10: for the tests and the harness - the composition root (its answer cache, its runtime) and whether the home stood at the sizes milestone
	FNexaComposition& GetComposition() { return Compose(); }
	/** L1: what the layout model proposed for each band of the plan standing now, and what became of it (JSON; "[]" when none). */
	FString LayoutProposalsJson() const { return UTF8_TO_TCHAR(LastPlanApplied.layout_proposals.dump().c_str()); }
	bool BuiltFromMilestone() const { return bBuiltFromMilestone; }
	bool FinalAnswerWaiting() const { return PendingFinal.IsValid(); }   // the final answer landed while the milestone build was drawn
	bool RefinedFromMilestone() const { return bRefinedFromMilestone; }
	bool HasUnderstanding() const { return Understanding.IsValid() && Understanding->ok; }
	/** Whether a sentence the rules do not read may be asked of the local model (N8 step 5). Off for a scripted run or
	 *  a test that must never start the model (-NexaNoModel); NEXA then says so instead of asking. */
	void AllowLocalModel(bool bAllowed) { bLocalModelAllowed = bAllowed; }
	bool LocalModelAllowed() const { return bLocalModelAllowed; }
	// N8 step 5: a reply that arrives after the sentence was answered (the local model's reading of words the rules did
	// not know). The panel takes them in order, on the game thread, into the conversation.
	bool TakeLateReply(FString& OutText, bool& bOutRefusal, FString& OutSuggestion);
	bool IsReadingWithModel() const { return ClosedFuture.IsValid(); }
	// Moves whenever what stands on screen changes: a build finished, a change applied as a difference, a change taken
	// back or put back (N8). A view of the built thing (the card's sizes) reads itself again when it moves.
	int32 ShownStamp() const { return Shown; }
	const nexa::application::UnderstandingResult* GetUnderstanding() const { return Understanding.Get(); }
	FString UnderstandingProgress() const;                      // the last progress note, for the interface
	int32 UnderstandingStage() const;                           // nexa::application::Progress::Stage as an int, -1 when idle
	void UnderstandingNoteAndStage(FString& OutNote, int32& OutStage) const;   // both at once, under one lock, so they always belong together
	bool UnderstandingJustFinished();                           // true once, the tick after a result lands
	// The outcome contract (2026-10-28): after the final build, and after every sentence, the reply is the four blocks -
	// Requested, Assumed, Verified, Now - composed by the dialogue from what the path produced and what the world shows;
	// "explain" gives the whole account (nexa/revision/outcome_contract.hpp).
	FString BuildAcknowledgement();                             // the first build's contract, as the reply
	const nexa::revision::OutcomeContract& LastOutcome() const { static const nexa::revision::OutcomeContract None; return Talk.IsValid() ? Talk->last() : None; }
	bool HasOutcome() const { return Talk.IsValid() && Talk->hasOutcome(); }
	FString LastOutcomeDetail() const { return HasOutcome() ? FString(UTF8_TO_TCHAR(Talk->last().explain().c_str())) : FString(UTF8_TO_TCHAR(nexa::revision::nothingToExplain())); }
	// the account (Requested / Assumed / Verified / Now) the first reply was until the price list replaced it (2026-11-08);
	// composed as before, for the tests that check what it holds
	FString LastOutcomeAccount() const { return HasOutcome() ? FString(UTF8_TO_TCHAR(Talk->last().reply().c_str())) : FString(); }
	// the look a brief that names none is built in (2026-11-08: the owner's reference by default), set here for a test of a
	// mechanism written for another look; in this module, because a header's static is one per Unreal DLL
	void SetDefaultLookForTests(const FString& StyleId);
	FString DefaultLook() const;
	// ---- Proposals (2026-10-30, the owner's budget-aware design): a sentence that would change the design that stands is
	// planned, checked and priced as a PROPOSAL on that design's version and drawn over it as glass (green what it would add,
	// red what it would take away or change); nothing is built until the person approves it ("approve", or "approve over
	// budget" past their budget), "reject" drops it, and words said meanwhile change the proposal. The design that stands
	// keeps its version until an approved proposal is built; an approval on a version that no longer stands builds nothing.
	// A test or a scripted run about the change path itself approves every proposal as it is made (the old immediate
	// change): SetApproveEveryProposal, or NEXA_APPROVE_EVERY_PROPOSAL=1 for a scripted run - never the person's app.
	bool HasOpenProposal() const { return Talk.IsValid() && Talk->proposalOpen(); }
	const nexa::revision::Proposal* GetOpenProposal() const { return Talk.IsValid() ? Talk->openProposal() : nullptr; }   // the last proposal made, open or not
	uint64 DesignVersion() const { return Talk.IsValid() ? Talk->designVersion() : 0; }
	void SetApproveEveryProposal(bool bOn) { bApproveEveryProposal = bOn; if (Talk.IsValid()) Talk->setApproveEvery(bOn); }
	bool ApprovesEveryProposal() const { return bApproveEveryProposal; }
	int32 ProposalGhostCount() const { return ProposalGhosts.Num(); }
	// the draft's own pieces, read only (2026-11-05: the rooms' lights at night shine in a draft as in a built house)
	const TArray<TWeakObjectPtr<ANexaEntityActor>>& DraftPieces() const { return ProposalGhosts; }
	int32 ProposalMarkedCount() const { return ProposalMarked.Num(); }
	int32 ProposalGreenCount() const { return LastProposalGreen; }   // new pieces of the last change drawn green: nothing of the house stood where they would
	int32 SketchGhostCount() const { return SketchGhosts.Num(); }   // a sketch drawn while the model works (checkpoint C)
	bool SketchIsAHouse() const { return bSketchIsAHouse; }          // the sketch is the house it would be, solid (2026-11-04), not the parts as glass
	/** While the model works (2026-11-04, the owner's run of 2026-10-31: "why it is taking much time?" was refused in red):
	 *  what it is doing, how long it has taken, and why it is taking longer than usual when that is known - the model's
	 *  speed now against what it reaches on this machine, and the answers it had to be asked again. Empty reasons: "". */
	FString ProgressAnswer() const;
	FString WhyItTakesThisLong() const;
	/** A proposal or a sketch was just drawn as glass (checkpoint C); read once. The game mode frames it when nothing stands
	 *  yet, as it frames a build that finished: there is no built thing to frame. */
	bool ProposalJustDrawn() { const bool bWas = bProposalJustDrawn; bProposalJustDrawn = false; return bWas; }
	FBox OverlayBounds() const;   // what is drawn as glass, proposal and sketch
	nexa::revision::CostEstimate EstimateOfStandingDesign();   // the design on screen, priced with the rates NEXA has
	FString OutcomeLedgerFile() const { return Talk.IsValid() ? FString(UTF8_TO_TCHAR(Talk->ledgerFile().c_str())) : FString(); }
	static FString PlainDuration(double Seconds);               // "9 min 14 s", "45 s"
	bool SaveUnderstanding(const FString& Path) const;
	bool LoadUnderstanding(const FString& Path, FString& OutReply);
	void ClearUnderstanding() { Understanding.Reset(); if (Talk.IsValid()) Talk->forgetDesign(); }
	bool ModelConfigured() const;
	FString ModelUnavailableReason() const;

	// ---- Recovery. What a person is working on is written aside every few seconds, so killing the application
	// (or losing power) costs at most those few seconds. A clean exit leaves nothing behind to recover.
	void SetRecoveryFile(const FString& Path);
	const FString& RecoveryFile() const { return RecoveryPath; }
	bool HasRecovery() const;
	bool RecoverIfPresent(FString& OutReply);
	void ClearRecovery();
	bool AutosaveNow();                       // used by the periodic save and by the tests
	void SetAutosaveSeconds(float S) { AutosaveEverySeconds = S; }

	// ---- Phase 10 product experience. All of it is answered by the core (nexa::interaction) and only drawn here.
	// Explode is a view: offsets are applied to actors and never written into the world.
	void SetExplode(float Factor);
	float ExplodeFactor() const { return Explode; }
	// Inside the home (2026-10-27). A view, never a change: the shell is drawn as glass, everything inside stays solid,
	// the water, drains and wiring pulse from their source along their routes, the fans turn. Applied to every piece on
	// screen and to every piece that arrives later; "Real View" turns it off. Nothing reaches the world and no revision
	// is recorded. Fans turn in every view.
	void SetSeeInside(bool bOn);
	bool SeeInside() const { return bSeeInside; }
	int32 GlassPieces() const;    // how many pieces are drawn as glass now (the tests and the pictures read it)
	int32 LiftedPieces() const;   // how many pieces the inside view has lifted away (a slab, the roof from above)
	int32 ServicePieces() const;  // how many service pieces (pipes, cables) are on screen
	// the second pass (2026-10-28): where the viewer is, which decides which envelope pieces are glass (a wall between
	// the viewer and the rooms, the roof seen from above, every slab) and which stay solid (a wall behind the rooms, a
	// partition). Read from the camera each frame while inside; a test pins it, so the rule is proven from two sides
	// without a camera. View only, like everything else here.
	void SetViewPoint(const FVector& PointCm, bool bPin = true);
	const FVector& ViewPoint() const { return LastViewPointCm; }
	// ---- The look of a building (2026-11-04, the owner's request, copied from the owner's NEXA-3 web viewer). All view
	// only: nothing here reaches the world, no revision is recorded, the content hash never moves.
	//   room tags         every room drawn now - standing or in the draft - with its own name (said back as a sentence, as
	//                     NEXA-3's labels are), its size in feet, the storey it is on and how much it matters to the reader
	//   a floor at a time NEXA-3's dollhouse: one storey alone, its walls cut low, the storeys above and the roof lifted away
	//   the time of day   which light the person chose; the game mode, which owns the lights, lights the world by it
	struct FRoomTag { uint64 Entity = 0; FString Name, Purpose; int32 WidthFeet = 0, DepthFeet = 0; FVector CentreCm = FVector::ZeroVector; FVector2D ExtentCm = FVector2D::ZeroVector; int32 Storey = -1; int32 Tier = 3; bool bSelected = false; };
	TArray<FRoomTag> RoomTags() const;
	TArray<FString> StoreyNames() const;          // the storeys drawn now, from the ground up, in their own names
	void SetShownStorey(int32 Index);              // -1: the whole house; N: storey N alone (and looking inside)
	int32 ShownStorey() const { return ShownStoreyIndex; }
	int32 StoreyIndexOf(const ANexaEntityActor* Piece) const { const int32* S = StoreyOfPiece.Find(Piece); return S ? *S : -1; }   // -1: on no storey
	bool IsABuilding() const { return !Storeys.IsEmpty(); }   // what is drawn has storeys
	float GroundLevelCm() const;                   // the bottom of the lowest slab drawn (the foundation): where the ground is
	FBox BuildingFootprintCm() const;              // the storeys' pieces, in plan
	bool BriefPlotCm(FVector2D& OutSizeCm) const;  // the plot the brief gave, when it gave one
	bool BriefRoadSide(FString& OutSide) const;    // a road the brief said (the side in the person's word; empty when not said)
	void SetTimesOfDay(const TArray<FString>& Ids, const TArray<FString>& Words, const FString& Default);
	const TArray<FString>& TimesOfDay() const { return TodIds; }
	const TArray<FString>& TimesOfDayWords() const { return TodWords; }
	void SetTimeOfDay(const FString& Id, bool bByThePassingDay = false);   // a time chosen stops the day passing; the passing day keeps it going
	const FString& TimeOfDay() const { return TodNow; }
	void SetDayPassing(bool bOn);
	bool DayPassing() const { return bDayPassing; }
	void SetNight(bool bOn);                       // the lamps lit in every view; the game mode says when the light is night
	bool IsNight() const { return bNight; }
	void SetSunShadows(bool bOn);                  // the house's envelope casts the sun's shadow (the outdoor look)
	void SetLookOutdoors(bool bOn) { bLookOutdoors = bOn; }   // the game mode says which look the world is drawn in
	bool LookOutdoors() const { return bLookOutdoors; }
	struct FFound { uint64 Entity = 0; FString Name, Kind; double Score = 0.0; };
	TArray<FFound> Search(const FString& Query, int32 Limit = 20) const;
	FString Inspect(uint64 Entity, bool bTechnical) const;
	FString EntityName(uint64 Entity) const;   // the entity's own name, "" when there is none
	FString UnderstoodPartOf(uint64 Entity) const;   // the understood part an entity is or belongs to, "" when none
	struct FInventoryRow { FString Kind; int32 Count = 0; uint64 Example = 0; };
	TArray<FInventoryRow> Inventory() const;
	FString ProgressLine() const;                    // what is being built, for the progressive indicator
	// A typed instruction. It needs a language model to interpret ordinary words; with none configured this says so
	// plainly and changes nothing, rather than pretending to understand. Structured instructions are accepted.
	bool ApplyInstruction(const FString& Words, FString& OutReply);
	bool UndoInstruction(FString& OutReply);
	bool RedoInstruction(FString& OutReply);
	TArray<FString> HistoryLines() const;
	TArray<FString> DoneLines() const;   // what was asked for and done: no refused sentence (2026-10-02, the parts drawer)

	// selection / isolation
	void Select(uint64 Entity);
	uint64 SelectedEntity() const { return SelectedId; }
	void Isolate(uint64 Entity);
	void ClearIsolation();
	bool IsIsolating() const { return IsolatedId != 0; }
	FString DescribeEntity(uint64 Entity) const;

	// tuning / telemetry
	double TickBudgetMs = 4.0;          // kernel integration budget per tick
	int32 MinSpawnPerTick = 100;        // a small interactive edit always lands in the very next frame
	double SpawnBudgetMs = 6.0;         // then keep spawning queued additions only while this budget lasts
	int32 RefinePerTick = 200;          // hard cap of refinements per tick ...
	double RefineBudgetMs = 4.0;        // ... and a time budget for them
	double LastTickMs = 0.0;
	double MaxTickMs = 0.0;
	uint64 LastAppliedGeneration = 0;

private:
	ANexaEntityActor* Spawn(uint64 Entity);
	void Enqueue(uint64 Entity);
	void ClearQueues();
	void Reconfigure(uint64 Entity);
	void Remove(uint64 Entity);
	void RefreshIsolation();

	nexa::runtime::WorldKernel* Kernel = nullptr;   // owned by the composition root (FNexaComposition); this is the projector's view of it
	nexa::planning::ProviderSelection LastSelection;
	int32 BuildRevision = 0;   // N3: the plan revision of a PREVIEW drawn while the model works (the dialogue counts the builds)
	FString RecoveryPath;
	float AutosaveEverySeconds = 3.f, SinceAutosave = 0.f;
	uint64 HashAtAutosave = 0;
	void AutosaveTick(float DeltaSeconds);
	TMap<uint64, ANexaEntityActor*> Actors;   // actors are owned by the level; this map is the projection index
	TArray<uint64> SpawnQueue;                // entities added by deltas and not yet projected (FIFO)
	TSet<uint64> SpawnPending;                // membership index for SpawnQueue
	TArray<uint64> RefineQueue;
	int32 RefineHead = 0;                     // FIFO head; the array is compacted when the head passes half
	uint64 SelectedId = 0;
	// The selection through a rebuild of the same thing (a sentence the understanding took): every entity is made anew,
	// so what is kept is what the selection IS - its understood part and its own name - found again as the pieces land
	void KeepSelectionThroughRebuild();
	void RestoreKeptSelection();
	FString KeptPart, KeptName;
	uint64 IsolatedId = 0;
	int32 SpawnedTotalCount = 0;
	float Explode = 0.f;
	nexa::interaction::EditHistory History;
	struct FCreation;
	TSharedPtr<FCreation> Creation;
	// ---- the one conversation (nexa::dialogue), built on first use with the world it writes and what this process provides
	struct FDialogueWorld;
	TSharedPtr<FDialogueWorld> TalkWorld;
	TSharedPtr<nexa::dialogue::Dialogue> Talk;
	nexa::dialogue::Dialogue& TalkRef();
	// a design handed to the dialogue (the final answer of a request, a loaded understanding, the sizes milestone): proposed,
	// or built when every proposal is approved as made; the mirrors below follow
	bool OpenDesign();
	// the mirrors the panel, the views and the tests read, set from the dialogue after every turn
	void AdoptFromDialogue();
	// what the front end does with a turn: the world moved (views, the clock, the saved understanding), the draft's drawing,
	// the selection, the history, the clocks
	void ApplyTurn(const nexa::dialogue::Turn& T, const FString& Said, double T0);
	// the second half of a sentence: this subsystem's own readings, then the dialogue's change(), then the readers of a thing
	// with no design (a template world) and the local model; composes the turn
	bool SayImpl(const FString& Words, const std::string& ReadNote, FString& OutReply);
	nexa::dialogue::Turn LastTurn;             // the turn Say() is composing: ApplyTurn reads it
	bool bTurnComposed = false;                // SayImpl's path composed the turn itself (the dialogue did)
	FString LastRefusal;                       // mirror of the dialogue's refusal (RefusalText returns a reference)
	FString LastSuggestion;                    // mirror of the dialogue's offered sentence (Suggestion returns a reference)
	TArray<FOpenQuestion> Questions;           // mirror of the dialogue's open questions
	nexa::planning::CreationPlan LastPlanApplied;   // the plan the standing world was built from (a design's, or a template's)
	nexa::creation::SynthesisState LastState;
	nexa::creation::UserEdits LastEdits;
	nexa::application::BuiltSizes LastBuiltSizes;   // see LastBuilt()
	int32 Shown = 0;                       // see ShownStamp()
	// the kind of turn a reading of this subsystem's own produced (a view, a kind word, a request started, a thing made)
	enum class ESaidKind : uint8 { Nothing, Started, Built, Changed, Refused, Answered, Pending, View };
	ESaidKind SaidKind = ESaidKind::Nothing;
	bool bApproveEveryProposal = false;
	TArray<TWeakObjectPtr<ANexaEntityActor>> ProposalGhosts;   // what it would add: actors of their own, with no entity
	TArray<uint64> ProposalGhostTrialIds;                  // each ghost's entity in the proposal's trial world (0: none), for its build time
	TArray<uint64> ProposalMarked;                         // standing pieces it would take away or change
	// the draft's own clock (2026-10-31): a whole design proposed while nothing stands has a build schedule in its trial world,
	// and the Timeline plays it over the ghosts; the world's clock is empty until approval
	double DraftTime = 0.0; bool bDraftPlaying = false;
	bool DraftTimelineActive() const;
	double DraftDuration() const;
	void ApplyDraftState();
	bool bProposalTurnedInsideOn = false;                  // the proposal turned the inside view on; it goes off with the proposal
	void ShowProposalOverlay();
	void ClearProposalOverlay();
	// a whole design proposed (2026-10-30, the owner's ruling of 20:30, checkpoint C): while the model works its sketch is
	// drawn as glass, never written into the world
	TArray<TWeakObjectPtr<ANexaEntityActor>> SketchGhosts;   // the sketch of what the model has given so far
	bool bProposalJustDrawn = false;                         // glass was just drawn: the game mode frames it when nothing stands
	void ShowSketchOverlay(const nexa::planning::CreationPlan& Plan, bool bAsHouse);
	void ClearSketchOverlay();
	bool bSketchIsAHouse = false;
	int32 LastProposalGreen = 0;
	double UnderstandingStartedAt = 0.0;   // when the request now in flight began (FPlatformTime seconds)
	int32 AnswersAskedAgain = 0;           // under ProgressLock: the model's answers this request had to be asked for again
	// N8 step 5: the closed question to the local model, on a worker thread; its reading is offered by the dialogue on the game thread
	TFuture<nexa::application::ClosedReading> ClosedFuture;
	FString ClosedAskedWords;
	struct FLateReply { FString Text; bool bRefusal = false; FString Suggestion; };
	TArray<FLateReply> LateReplies;
	bool bLocalModelAllowed = true;   // see AllowLocalModel()
	bool StartClosedReading(const FString& Words, FString& OutReply);
	void PollClosedReading();
	// the answer cache's counts when the understanding began: a build whose every answer was kept says so (2026-10-19)
	int32 CacheMissesAtStart = -1, CacheHitsAtStart = 0;
	int32 ActorsAtExplode = -1;        // how many actors the explode view was last applied to: a rebuild brings new ones
	bool bSeeInside = false;           // inside the home (2026-10-27): the shell as glass, the flow shown
	double ViewSeconds = 0.0;          // the view's own clock for the flow and the turning: never the world's time
	FVector LastViewPointCm = FVector::ZeroVector;   // the second pass (2026-10-28): the viewer's place last pushed to the pieces
	bool bViewPointPinned = false, bViewPointKnown = false;
	void UpdateViewPoint(bool bForce);   // from the camera (or the fixed point of a world without one); pushed when it moved
	// the look of a building (2026-11-04): the storeys drawn now and which piece stands on which, kept until what is drawn
	// changes; the floor shown; the time of day; the night; the sun's shadows
	struct FStorey { FString Id, Name; float BaseCm = 0.f; };
	TArray<FStorey> Storeys;
	TMap<const ANexaEntityActor*, int32> StoreyOfPiece;
	uint32 StoreySignature = 0;
	double StoreysReadAt = 0.0;
	void RefreshStoreys();               // read again when what is drawn changed (cheap otherwise)
	void ApplyFloorView();               // the shown storey's cut, to every piece drawn
	int32 ShownStoreyIndex = -1;
	TArray<FString> ProposalGhostKeys;   // each draft piece's key in its plan (beside ProposalGhosts)
	TArray<FString> TodIds, TodWords;
	FString TodNow;
	bool bDayPassing = false, bNight = false, bSunShadows = false, bLookOutdoors = false;
	// The last reason a PREVIEW was refused, kept only so the same reason is not written on every pass.
	FString LastPreviewRefusal;
	bool bWorldIsPreview = false;   // the world on screen is a coarse preview of an understanding still in progress: never "built", replaceable by the next preview
	bool bCreationFinished = false;
	TSet<uint64> Hidden;
	void StepCreation();
	// A PREVIEW of the understanding so far, while the model works: drawn as a sketch of glass (the person's app) or built as
	// a coarse world (a test that approves every proposal). The final answer goes to the dialogue (OpenDesign).
	void BuildPreview();
	// runtime diagnostics into the log: cpu, memory, threads, frame rate, stage; a warning when nothing moves
	void LogRuntimeDiagnostics(float DeltaTime);
	// `bOutReplyStands`: the reply is the honest final answer (the model could not be asked); the caller keeps it
	bool BeginCreation(const FString& Words, FString& OutReply, bool* bOutReplyStands = nullptr);
	bool HomeIsASketch() const;                                // questions open, build refused, a preview, or nothing to change yet
	FString WhyNoReading() const;                              // why a sentence the rules did not read was not handed to the model

	// The composition root. Everything that plans, interprets or talks to a model is built there, not here.
	TUniquePtr<FNexaComposition> Composition;
	FNexaComposition& Compose();
	TFuture<nexa::application::UnderstandingResult> UnderstandingFuture;
	// The stop switch for the request now in flight. Raised when the window closes or the person cancels; the worker
	// then stops at its next pass boundary and nothing it had half-built may reach the world.
	nexa::foundation::CancellationTokenPtr CancelToken;
	TSharedPtr<nexa::application::UnderstandingResult> Understanding;
	mutable FCriticalSection ProgressLock;
	FString ProgressNote;
	int32 ProgressStage = -1;
	bool bUnderstandingFinished = false;
	FString UnderstandingPrompt;
	float FrameRateBefore = 0.f;
	TSharedPtr<nexa::application::UnderstandingResult> PendingPreview;   // a milestone snapshot the game thread has not built yet
	// N10 step 4: the sizes milestone (roles, sizes, derived relations) is built for real when it is admitted; the rest
	// of the answer (materials, the relation question) is applied to the standing home as a difference when it lands
	bool bMilestoneSeen = false;            // worker: the first sizes milestone of this request has been raised
	bool bPendingMilestoneBuild = false;    // worker -> game thread, under ProgressLock: the pending preview is that milestone
	bool bMilestoneTried = false;           // game thread: the milestone build was attempted once
	bool bBuiltFromMilestone = false;       // game thread: the standing home was built at the milestone; the final refines it
	void FinishWithTheFinalAnswer();        // the final answer applied (as a difference, else a full build) and saved
	TSharedPtr<nexa::application::UnderstandingResult> PendingFinal;   // a final answer that landed while the milestone build was still being drawn
	bool bRefinedFromMilestone = false;     // the final answer reached the standing home as a difference
	double LastMilestoneBuildMs = 0.0;
	int32 PreviewsBuilt = 0;
	double LastProgressChangeSeconds = 0.0, LastDiagnosticsSeconds = 0.0, FrameSecondsAccum = 0.0;
	int32 FramesAccum = 0;
	FString LastProgressNoteSeen;
	uint64 LastKernelCpu100ns = 0, LastUserCpu100ns = 0; double LastCpuSampleSeconds = 0.0;
	void PollUnderstanding();
};
