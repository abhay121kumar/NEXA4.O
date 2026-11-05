// Owns the world kernel for this Unreal world and projects it incrementally into actors.
// Kernel = truth. Actors = disposable projection. Deltas, not rescans. Refinement is budgeted per tick.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include <memory>
#include "nexa/interaction/experience.hpp"
#include "NexaRenderModel.h"
#include "Async/Future.h"
#include "HAL/CriticalSection.h"
#include "nexa/application/ask_decider.hpp"
#include "nexa/application/pending_ask.hpp"
#include "nexa/application/closed_reading.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/revision_history.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/application/sentence_reading.hpp"
#include "nexa/creation/change_impact.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/foundation/cancellation.hpp"
#include "nexa/revision/change_by_diff.hpp"
#include "nexa/revision/cost_estimate.hpp"
#include "nexa/revision/outcome_contract.hpp"
#include "nexa/revision/proposal.hpp"
#include "nexa/revision/what_would_change.hpp"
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

	// ---- Words make things and change them. One box: a sentence is tried as a change to what exists, then as a
	// request to make something. Creation is progressive: one synthesis stage per tick, so the thing appears coarse
	// first and refines while the person watches.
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

	/**
	 * Why NEXA understood the request but did not build it, in the plan's own generated words. Empty when there is
	 * nothing to explain. This existed and was written on every refusal, and until now nothing read it: the reasons
	 * went to the log and the person was shown a generic line instead.
	 */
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
	bool HasPendingQuestion() const { return PendingQuestion.open(); }   // ASK-NOT-GUESS: NEXA asked and waits
	bool HasPendingAssumption() const { return PendingAssumed.open(); }   // 2026-10-22: what NEXA assumed in the last change, open to the next words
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
	// Requested, Assumed, Verified, Now - composed from what the path produced and what the world shows; "explain" gives
	// the whole account (nexa/revision/outcome_contract.hpp). The older full wording stays inside the contract as its detail.
	FString BuildAcknowledgement();                             // the first build's contract, as the reply
	const nexa::revision::OutcomeContract& LastOutcome() const { return LastContract; }
	bool HasOutcome() const { return bHasOutcome; }
	FString LastOutcomeDetail() const { return bHasOutcome ? FString(UTF8_TO_TCHAR(LastContract.explain().c_str())) : FString(UTF8_TO_TCHAR(nexa::revision::nothingToExplain())); }
	// ---- Proposals (2026-10-30, the owner's budget-aware design): a sentence that would change the design that stands is
	// planned, checked and priced as a PROPOSAL on that design's version and drawn over it as glass (green what it would add,
	// red what it would take away or change); nothing is built until the person approves it ("approve", or "approve over
	// budget" past their budget), "reject" drops it, and words said meanwhile change the proposal. The design that stands
	// keeps its version until an approved proposal is built; an approval on a version that no longer stands builds nothing.
	// A test or a scripted run about the change path itself approves every proposal as it is made (the old immediate
	// change): SetApproveEveryProposal, or NEXA_APPROVE_EVERY_PROPOSAL=1 for a scripted run - never the person's app.
	bool HasOpenProposal() const { return OpenProposal.IsValid() && OpenProposal->open(); }
	const nexa::revision::Proposal* GetOpenProposal() const { return OpenProposal.Get(); }
	uint64 DesignVersion() const { return Revisions.empty() ? 0 : Revisions.current().version; }
	void SetApproveEveryProposal(bool bOn) { bApproveEveryProposal = bOn; }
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
	FString OutcomeLedgerFile() const { return Ledger ? FString(UTF8_TO_TCHAR(Ledger->file().string().c_str())) : FString(); }
	static FString PlainDuration(double Seconds);               // "9 min 14 s", "45 s"
	bool SaveUnderstanding(const FString& Path) const;
	bool LoadUnderstanding(const FString& Path, FString& OutReply);
	void ClearUnderstanding() { Understanding.Reset(); }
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
	int32 BuildRevision = 0;   // N3: the plan revision of the last understanding build; previews count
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
	int32 LastBuildEntities = 0; TArray<FString> LastBuildAssumptions, LastBuildLimitations; double LastBuildSeconds = 0.0;
	// what the provider chose that nobody said, as layers with their reasons (CreationPlan::assumed; 2026-10-22)
	nexa::foundation::Json LastBuildAssumed = nexa::foundation::Json::array();
	TArray<FString> LastBuildNotes;        // what the admission says the person must hear although it accepted (what was left out)
	TArray<FString> LastBuildAdded;        // the parts NEXA worked out and added for needs nobody named ("door", "window", "staircase")
	// N8: the plan the standing world was built from and its key-to-entity map, kept when a build finishes, so the next
	// sentence reaches the world as the DIFFERENCE between plans (unchanged pieces stay the same entities) and its
	// transactions are known, so the change can be taken back as one (step 3)
	nexa::planning::CreationPlan LastPlanApplied;
	nexa::creation::SynthesisState LastState;
	nexa::creation::UserEdits LastEdits;
	std::vector<std::uint64_t> LastChangeTransactions;
	nexa::creation::PlanDiff LastChangeDiff;
	bool ChangeByDiff(const FString& Sentence);   // the amended understanding, planned and applied to the standing world as a diff; false when a full build is needed instead
	// N8 step 3: every sentence applied to the understood thing is a revision - what was said, what was understood, the
	// plan, the world's key-to-entity map and the change's transactions - so "take that back" (and the Take back button)
	// undoes that change as one and brings back what NEXA understood before it. Started by a finished final build,
	// forgotten when the world is replaced; game thread only, like every other write to the world.
	nexa::application::RevisionHistory<nexa::creation::SynthesisState> Revisions;
	int32 Shown = 0;                       // see ShownStamp()
	void AdoptCurrentRevision();           // what NEXA knows and keeps about the standing world, set from the current revision
	// N8 step 4: what the last change applied as a difference did, in words ("This changed the Walls on the First Floor
	// (19 pieces) and the Roof (12 pieces). Nothing else."); and "what would change if ..." answered from a copy
	FString LastChangeWords;
	// The outcome contract (2026-10-28). Say() fingerprints what stands, SayRead() reads and does the sentence as before
	// and leaves what its path produced here (the kind of thing it did, the amendment, the change outcome), and
	// ComposeOutcome() turns that and the world into the reply. One record per sentence goes to the ledger.
	enum class ESaidKind : uint8 { Nothing, Started, Built, NotBuilt, Changed, Rebuilt, Refused, NotApplied, Answered, Pending, View, TakenBack, PutBack, Proposed, Dropped };
	// proposals (2026-10-30): the open one, the next id, the pieces drawn for it, and what the last proposing produced
	TSharedPtr<nexa::revision::Proposal> OpenProposal;
	uint64 NextProposalId = 1;
	bool bApproveEveryProposal = false;
	TArray<TWeakObjectPtr<ANexaEntityActor>> ProposalGhosts;   // what it would add: actors of their own, with no entity
	TArray<uint64> ProposalGhostTrialIds;                  // each ghost's entity in the proposal's trial world (0: none), for its build time
	TArray<uint64> ProposalMarked;                         // standing pieces it would take away or change
	// the draft's own history (2026-10-31, the owner's run of 09:15: "take back" on a draft was refused as "not built yet"):
	// the proposal each edit replaced, so "take back" undoes the edit and "put back" redoes it; with no edit, "take back"
	// withdraws the draft. Forgotten when the proposal is approved, rejected or replaced by a new design.
	TArray<TSharedPtr<nexa::revision::Proposal>> DraftHistory, DraftRedo;
	void ForgetDraftHistory() { DraftHistory.Reset(); DraftRedo.Reset(); }
	// the draft's own clock (2026-10-31): a whole design proposed while nothing stands has a build schedule in its trial world,
	// and the Timeline plays it over the ghosts; the world's clock is empty until approval
	double DraftTime = 0.0; bool bDraftPlaying = false;
	bool DraftTimelineActive() const;
	double DraftDuration() const;
	void ApplyDraftState();
	// an appearance said of the draft or the design that stands (2026-10-31): "make the house look real" names the finishes
	// NEXA drew it with and their sources; "paint the walls white" colours the draft's pieces; true when the words were that
	bool AnswerAppearance(const FString& Words, FString& OutReply, bool& bHandled);
	bool bProposalTurnedInsideOn = false;                  // the proposal turned the inside view on; it goes off with the proposal
	nexa::revision::Proposal LastProposalSeen; bool bHasProposalSeen = false;   // for the contract: the proposal this sentence made, changed, approved or dropped
	nexa::revision::EstimateContext EstimateContextNow();
	bool ProposeFromAmended(const FString& Sentence, const nexa::application::Amendment& Reading, const nexa::knowledge::PhysicalGraph& Amended, FString& OutReply);
	bool AnswerProposal(nexa::revision::ProposalWord Word, FString& OutReply);
	// where it is built (2026-10-30, checkpoint E): words that name a listed place and ask for no change. An open whole design
	// is planned and priced again for the place; the design that stands takes it into every version when the place's rules
	// size nothing differently, and is priced again (bPricedAnswer: this answer's reply carries the price)
	bool AnswerPlace(const FString& Sentence, const nexa::application::place::PlaceRead& Where, FString& OutReply);
	bool bPricedAnswer = false;
	void ShowProposalOverlay();
	void ClearProposalOverlay();
	// a whole design proposed (2026-10-30, the owner's ruling of 20:30, checkpoint C): the first brief - and a design asked
	// for anew - is a proposal too. While the model works its sketch is drawn as glass, never written into the world; its
	// final answer is planned and admitted as a build is, built apart from the world for its checks, priced, and drawn as
	// glass; nothing is built until the person approves it, and then it is built whole and becomes the active design
	TArray<TWeakObjectPtr<ANexaEntityActor>> SketchGhosts;   // the sketch of what the model has given so far
	nexa::revision::Fingerprints RequestStartPrint;          // what stood on screen when the request began (nothing, or the approved house)
	bool bBuildingApprovedDesign = false;                    // an approved whole design is being built: the approval's reply records it
	bool bProposalJustDrawn = false;                         // glass was just drawn: the game mode frames it when nothing stands
	void ProposeNewDesign(const nexa::application::PlanOutcome& Outcome, const nexa::application::ConstructionAdmission& Admission);
	bool ApproveNewDesign(nexa::revision::Proposal& P, FString& OutReply);
	void FillDesignInputs(nexa::revision::OutcomeInputs& In, const nexa::revision::Proposal& P);
	void ShowSketchOverlay(const nexa::planning::CreationPlan& Plan, bool bAsHouse);
	void ClearSketchOverlay();
	bool bSketchIsAHouse = false;
	int32 LastProposalGreen = 0;
	double UnderstandingStartedAt = 0.0;   // when the request now in flight began (FPlatformTime seconds)
	int32 AnswersAskedAgain = 0;           // under ProgressLock: the model's answers this request had to be asked for again
	ESaidKind SaidKind = ESaidKind::Nothing;
	nexa::application::Amendment LastAmendment; bool bHasAmendment = false;
	nexa::revision::ChangeOutcome LastChange; bool bHasChange = false;
	FString LastCopiesNote;                    // "All 8 windows are one part, so they all change together." for the contract's Requested block
	std::map<std::size_t, uint64> HashAtRevision;   // the world's content at each revision, so take back / put back are checked exact
	nexa::revision::OutcomeContract LastContract; bool bHasOutcome = false;   // not "Outcome": four functions here hold a local of that name (C4458, mistake 57)
	TUniquePtr<nexa::revision::OutcomeLedger> Ledger;
	nexa::revision::OutcomeLedger& LedgerRef();
	nexa::revision::Fingerprints FingerprintsNow() const;
	bool SayRead(const FString& Words, FString& OutReply, FString& OutReadNote);   // everything Say() did until 2026-10-28; the read note comes back apart
	void ComposeOutcome(const FString& Said, const FString& ReadNote, const FString& Old, bool bOk, const nexa::planning::CreationPlan& PlanBefore, const TArray<FString>& AddedBefore,
	                    const nexa::revision::Fingerprints& Before, const std::vector<nexa::revision::StatedFact>& StatedBefore, double Seconds, FString& OutReply);
	FString BuildAcknowledgementWords() const;   // the first build's account in its older words: the contract's detail
	// N8 step 5: the closed question to the local model, on a worker thread; its reading is offered on the game thread
	TFuture<nexa::application::ClosedReading> ClosedFuture;
	FString ClosedAskedWords;
	uint64 ClosedAskedOnHash = 0;   // the world when the model was asked: a reading of a home that has since changed is not offered
	struct FLateReply { FString Text; bool bRefusal = false; FString Suggestion; };
	TArray<FLateReply> LateReplies;
	bool bLocalModelAllowed = true;   // see AllowLocalModel()
	bool StartClosedReading(const FString& Words, FString& OutReply);
	void PollClosedReading();
	bool AnswerWhatWouldChange(const FString& Asked, FString& OutReply);
	// Set when NEXA understood the request but cannot build it. Nothing is drawn in that case: showing shapes that
	// are not what was asked reads as progress, and it is not. The words here are what the person is told instead.
	FString LastRefusal;
	FString LastSuggestion;            // see Suggestion()
	// the question NEXA asked last (which floor, which side) and is waiting on; the next words are read as its answer first
	nexa::application::PendingAsk PendingQuestion;
	nexa::application::PendingAsk PendingAssumed;   // what NEXA assumed instead of asking (owner's process of 2026-10-22)
	// ASK-NOT-GUESS 4b: every add this session, as numbers, with the decision taken; what follows (answered, dropped,
	// taken back, stood) is written as an example to the running record the decider learns from
	struct FAddSeen { FString Sentence; nexa::application::AddReading Reading; nexa::application::Decision Decided; bool bSettled = false; };
	TArray<FAddSeen> AddsSeen;
	void RecordAdd(FAddSeen& Seen, nexa::application::Decision Outcome, const TCHAR* Followed);
	FString LearningRecordPath;
	// Phrases the person taught ("take back means undo", 2026-10-19), kept on this machine; loaded on first use; a test run
	// neither reads nor writes them
	nexa::application::TaughtWords Taught;
	bool bTaughtLoaded = false;
	// the answer cache's counts when the understanding began: a build whose every answer was kept says so (2026-10-19)
	int32 CacheMissesAtStart = -1, CacheHitsAtStart = 0;
	bool bLastBuildFromKeptAnswers = false;
	FString LastChangeRefusal;   // why the last change by difference was refused, in words (2026-10-19)
	// 2026-10-21: the last change's PLAN was refused (it does not fit, it cannot stand): what the person hears, in plain
	// words, and the sentence that would fit ("add 2 windows ..."), offered; the understanding then goes back as it was
	bool bLastChangePlanRefused = false;
	FString LastChangeRefusalWords, LastChangeOffer;
	// 2026-10-21: why the last sentence the rules did not read was not handed to the model - it asks for nothing and names
	// nothing of the home ("good i am checking that how you respond"); empty when it was worth asking
	FString NotForTheModel;
	FString TaughtFilePath;
	nexa::application::BuiltSizes LastBuiltSizes;   // see LastBuilt()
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
	TArray<FOpenQuestion> Questions;   // the open questions for the last final build; empty when it was admitted
	// The last reason a PREVIEW was refused, kept only so the same reason is not written on every pass.
	FString LastPreviewRefusal;
	bool bWorldIsPreview = false;   // the world on screen is a coarse preview of an understanding still in progress: never "built", replaceable by the next preview
	bool bCreationFinished = false;
	TSet<uint64> Hidden;
	void StepCreation();
	// The understanding becomes a coarse world of primitives through the same synthesiser the stool uses.
	void BuildFromUnderstanding(bool bPreview = false);
	// runtime diagnostics into the log: cpu, memory, threads, frame rate, stage; a warning when nothing moves
	void LogRuntimeDiagnostics(float DeltaTime);
	// `bOutReplyStands`: the reply is the honest final answer (the model could not be asked); the caller keeps it
	bool BeginCreation(const FString& Words, FString& OutReply, bool* bOutReplyStands = nullptr);
	bool SayImpl(const FString& Words, FString& OutReply);    // everything Say reads, apart from "why?"
	FString LastRefusalReply;                                  // the last reply that was a refusal, for "why?"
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
	bool RefineByDiff(const TSharedPtr<nexa::application::UnderstandingResult>& Final);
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
