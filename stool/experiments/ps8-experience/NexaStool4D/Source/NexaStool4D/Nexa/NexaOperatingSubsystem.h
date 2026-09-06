// NEXA - the operating subsystem. CP2.
//
// SINGLETON, engine-scoped as a game instance subsystem, and the reason is
// not convenience: there must be exactly ONE accountable state per process.
// Two would allow two divergent histories of the same session, and then no
// replay could be trusted.
//
// What it owns:
//   - the append-only accountable state and its history file;
//   - the evidence catalogue for the current domain;
//   - the intent interpreter (a strategy, swappable at CP3);
//   - the human's typing buffer.
//
// Since CP4-CP6 it also owns the loop ENGINE - reasoning, authority, task
// dispatch, verification - but only as a shell: the engine itself is plain
// C++ in Nexa/Core and is tested headlessly. The subsystem forwards human
// input to it and pumps it once per frame. It still exposes nothing that
// would let a caller skip a stage or fake a result.
//
// THREADING: everything here is game thread. The only off-thread work is the
// executor call inside FTaskDispatcher, and it reaches this class as a
// completed record drained on the game thread - never as shared mutable
// state.

#pragma once

#include "CoreMinimal.h"
#include "Nexa/Core/NexaAccountableState.h"
#include "Nexa/Core/NexaIntentInterpreter.h"
#include "Nexa/Core/NexaLoopEngine.h"
#include "Nexa/Evidence/StoolAssessmentProvider.h"
#include "Nexa/Evidence/StoolEvidenceCatalog.h"
#include "Nexa/Evidence/StoolIndependentCheck.h"
#include "Nexa/Evidence/StoolSubjectCatalog.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"

#include "NexaOperatingSubsystem.generated.h"

// CHECKPOINT C: the one explicit operation state, visible at all times.
// A state change is COMMITTED (and paintable) before the work of that state
// begins: submission enqueues and returns; interpretation and reasoning run
// on LATER ticks than the state that announces them. RESOLVING_REFERENCE is
// declared for checkpoint D (spatial references) and is never entered until
// that capability exists - declared, not faked.
UENUM()
enum class ENexaOperationState : uint8
{
	Ready,
	Received,
	ResolvingReference,
	Understanding,
	WaitingForClarification,
	Reasoning,
	WaitingForAuthority,
	Executing,
	Verifying,
	WaitingForAcceptance,
	Completed,
	Held,
	Failed,
};

// What the human is currently being asked for. The conversation surface reads
// this to decide which controls make sense.
UENUM()
enum class ENexaConversationStage : uint8
{
	AwaitingExpression,     // NEXA is listening
	AwaitingJudgement,      // NEXA has stated its understanding
	AwaitingAnswer,         // NEXA asked a question that changes the outcome
	PurposeAccepted,        // a purpose is in force
	PurposeUnresolved,      // the human could not confirm; HOLD territory
};

UCLASS()
class UNexaOperatingSubsystem : public UGameInstanceSubsystem,
                                public FTickableGameObject
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// ---- the conversation ------------------------------------------
	// Every entry point takes the ACTOR doing it (NexaCore::Actors), and
	// the session kind polices it: a machine-driven session can never write
	// the owner's name, and an interactive session never a machine's. There
	// is no default - the caller must say who is acting.
	bool SubmitExpression(const FString& Words, const FString& Actor,
	                      FString& OutError);

	// The actor's verdict on what NEXA said back.
	bool AcceptUnderstanding(const FString& Actor, FString& OutError);
	bool CorrectUnderstanding(const FString& Correction,
	                          const FString& Actor, FString& OutError);
	bool MarkUnresolved(const FString& Actor, FString& OutError);

	// An answer to a question NEXA asked. Recorded as a new expression bound
	// to the same conversation, so the trail stays complete.
	bool AnswerQuestion(const FString& Answer, const FString& Actor,
	                    FString& OutError);

	// ---- state for the surface -------------------------------------
	ENexaConversationStage Stage() const { return CurrentStage; }
	const NexaCore::FAccountableState& State() const { return AccountableState; }
	const NexaEvidence::FStoolEvidenceCatalog& Catalog() const
	{
		return EvidenceCatalog;
	}
	int32 Revision() const { return StateRevision; }

	// ---- typing ----------------------------------------------------
	// The conversation panel is open for typing. While it is, character input
	// goes to the buffer instead of the camera controls.
	bool IsTypingActive() const { return bTypingActive; }
	void SetTypingActive(bool bActive);
	void AppendCharacter(TCHAR Character);
	void Backspace();
	void ClearBuffer();
	const FString& Buffer() const { return TypingBuffer; }

	// Commits the buffer as whatever the current stage expects.
	bool CommitBuffer(const FString& Actor, FString& OutError);

	// ---- pointing at the view (walls 2 and 3) ------------------------
	// The scene tells NEXA what the human clicked. Read-only: nothing acts
	// on it, it only makes the word "this" mean something. Recorded, so a
	// replay can show what was being pointed at when a question was asked.
	// ---- CHECKPOINT R2: a reference drawn in the view ----------------
	// The human circled something. NEXA records the stroke, says which
	// thing it understood and how sure it is, ASKS when the stroke
	// covers more than one thing, and says plainly when it covers
	// nothing it holds evidence about.
	//
	// A stroke is a REFERENCE. It sets what "this" means and nothing
	// else: no purpose is formed, no authority is requested, no task is
	// dispatched. That separation is the whole reason a person can point
	// at something here without fearing what will happen to it.
	void ReceiveSpatialReference(
		const NexaCore::FStrokeRecord& Stroke,
		const NexaCore::FSpatialResolution& Resolution);

	void SetPointedSubject(const FString& SubjectId,
	                       const FString& HowResolved);
	void ClearPointedSubject();
	const FString& PointedSubjectId() const { return PointedSubject; }
	// the human name of whatever is pointed at, for the panel's own line
	FString PointedSubjectName() const;
	const NexaEvidence::FStoolSubjectCatalog& SubjectCatalog() const
	{
		return SubjectsCatalog;
	}

	// ---- the product surface (owner correction 2) --------------------
	// The Slate panel's entry point: text from the always-visible input box,
	// routed by the current stage exactly as CommitBuffer routes typed text.
	bool SubmitFromUi(const FString& Text, const FString& Actor,
	                  FString& OutError);
	// ---- checkpoint C: the visible operation state -------------------
	ENexaOperationState OperationState() const { return CurrentOperation; }
	// plain language for the status bar: what is happening, who is being
	// waited on, elapsed time in this state, and whether work is running
	void DescribeOperationState(FString& OutState, FString& OutDetail,
	                            bool& bOutWorking) const;

	// what the loop last verified - the panel shows it before acceptance
	const NexaCore::FVerifierFinding& LastVerification() const
	{
		return Engine.LastVerification();
	}
	const NexaCore::FId& ActiveAuthorityId() const
	{
		return Engine.ActiveAuthorityId();
	}
	const NexaCore::FId& ActiveTaskId() const
	{
		return Engine.ActiveTaskId();
	}
	// which executor would do the work, for the authority preview
	FString ExecutorProviderId() const;

	// ---- the governed loop (CP4-CP6) ---------------------------------
	// One pair of keys, because at any moment exactly one question is open:
	// PROCEED = grant the requested authority / accept the verified result /
	// order the correction; DECLINE = refuse / reject it.
	bool Proceed(const FString& Actor, FString& OutError);
	bool Decline(const FString& Actor, FString& OutError);
	NexaCore::ELoopStage LoopStage() const { return Engine.Stage(); }

	// CAPABILITY F.2: the accepted version history, oldest first - the
	// human's record of every value ever accepted; undo and redo read
	// it, nothing ever deletes from it
	const TArray<double>& AcceptedVersions() const
	{
		return Engine.AcceptedVersions();
	}

	// FTickableGameObject: drains completed executor work on the game
	// thread - the only thread the accountable state may touch. The class
	// default object must never tick: it has no game instance and no bound
	// engine, only live subsystem instances do.
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickableInEditor() const override { return false; }
	virtual ETickableTickType GetTickableTickType() const override
	{
		return IsTemplate() ? ETickableTickType::Never
		                    : ETickableTickType::Always;
	}

	// ---- domain wiring ---------------------------------------------
	// Rebuilds the catalogue from whatever the application has verified.
	// Safe to call again; the catalogue is rebuilt, the state is not touched.
	void RebuildCatalog();

private:
	NexaCore::FAccountableState AccountableState;
	NexaEvidence::FStoolEvidenceCatalog EvidenceCatalog;
	NexaEvidence::FStoolSubjectCatalog SubjectsCatalog;
	FString PointedSubject;
	NexaEvidence::FStoolAssessmentProvider AssessmentProvider;
	NexaEvidence::FStoolIndependentCheck IndependentCheck;
	// ---- CAPABILITY F.2: lettered choices ---------------------------
	// When an instruction cannot be carried out as given (out of range) or
	// carries no amount, NEXA offers a SHORT list of concrete options the
	// human picks by letter. Owner live failure 2026-09-04: the reply was
	// a wall of prose and the human could not tell what to do next.
	// Every option is a real value from the catalogue or an assessment -
	// nothing here is invented, and picking one runs the ordinary loop.
	struct FOfferedChoice
	{
		FString Letter;
		FString Label;
		double ValueM = 0.0;
		bool bNoChange = false;
		// CHECKPOINT R2: the same pick machinery answers "which thing did
		// you mean?" as well as "which value?". When this is set, picking
		// the option names a SUBJECT rather than setting a number - so
		// the answer to an ambiguous circle is a reference, never a
		// change.
		FString SubjectId;
	};
	TArray<FOfferedChoice> PendingChoices;
	NexaCore::FId PendingChoiceTarget;
	// the pick being carried through this turn's interpretation
	NexaCore::FId PickedChoiceTarget;
	FString PickedChoiceNote;

	// the concrete options for an adjustable: the derived requirement,
	// the reachable ends, and leaving it alone
	TArray<FOfferedChoice> BuildChoicesFor(const NexaCore::FId& TargetId);
	// says the block and waits for a pick; empty list = says nothing
	void OfferChoices(const NexaCore::FId& TargetId,
	                  const TArray<FOfferedChoice>& Choices,
	                  const FString& ExpressionId);
	// true when the words are a pick ("b", "option b", "the second one")
	bool ResolveChoicePick(const FString& Words,
	                       FOfferedChoice& OutChoice) const;

	NexaCore::FLoopEngine Engine;
	TSharedPtr<NexaCore::IExecutorAdapter> ExecutorAdapter;
	int32 LastPumpRecords = 0;
	TUniquePtr<NexaCore::IIntentInterpreter> Interpreter;

	ENexaConversationStage CurrentStage =
		ENexaConversationStage::AwaitingExpression;
	NexaCore::FId PendingUnderstandingId;
	NexaCore::FId ActivePurposeId;
	FString TypingBuffer;
	bool bTypingActive = false;
	int32 StateRevision = 0;
	// true when this process was launched as a machine-driven session
	// (-NexaQualifySession): the owner's name is then refused as an actor
	bool bMachineSession = false;
	// this session's launch epoch: names the history file AND the session's
	// proposal workspace, so two sessions can never collide on a task id
	int64 SessionEpoch = 0;

	// ---- capability F.2: the directed request in flight ---------------
	// Parsed from the newest expression; consumed when the purpose forms.
	bool bPendingDirected = false;
	NexaCore::FId PendingDirectedTarget;
	double PendingDirectedValueM = 0.0;
	FString PendingDirectedNote;
	// undo/redo bookkeeping: what an undo replaced (for redo), and whether
	// the acceptance in flight came from an undo or a redo
	bool bUndoRunActive = false;
	bool bRedoRunActive = false;
	bool bRedoAvailable = false;
	double RedoValueM = 0.0;

	// The one gate every actor-taking entry point passes through. Refuses
	// a human actor in a machine session and a machine actor in a human
	// session, so a recorded name can never be a lie about the session.
	// During automation testing only the automation fixture is accepted -
	// a unit test can never write the owner's name either.
	bool ActorAllowed(const FString& Actor, FString& OutError) const;

	// ---- checkpoint C internals --------------------------------------
	ENexaOperationState CurrentOperation = ENexaOperationState::Ready;
	double OperationEnteredSeconds = 0.0;
	// text waiting to be processed: RECEIVED is a real state; the work of
	// understanding happens two ticks later so both states can paint
	struct FPendingText
	{
		FString Text;
		FString Actor;
	};
	TOptional<FPendingText> PendingSubmission;
	bool bSubmissionAnnounced = false;   // Understanding state painted?
	bool bPendingReasoning = false;      // purpose accepted, reason next tick
	bool bReasoningAnnounced = false;

	// commits + logs the state; the caller does the state's work LATER
	void SetOperationState(ENexaOperationState NewState);
	// keeps the operation state in step with the loop engine's stage
	void SyncOperationToEngine();
	// performs a queued submission (the work of the UNDERSTANDING state)
	void ProcessPendingSubmission();

	// Runs the interpreter over an expression, records the understanding, and
	// says it back to the human. One path, so a purpose can never appear
	// without a stated understanding first.
	void InterpretAndState(const NexaCore::FExpressionRecord& Expression);

	// CHECKPOINT E routing. A question is READ-ONLY: it produces an answer
	// record and a spoken answer, and needs no purpose, no authority and
	// no executor. An unsupported change is understood and then HELD with
	// the exact sentence the contract fixes - never a silent success and
	// never "your words meant nothing to me".
	void AnswerFromEvidence(const NexaCore::FExpressionRecord& Expression,
	                        const NexaCore::FInterpretation& Interpretation);
	// "what is this": explains the pointed-at or named thing, read-only
	void ExplainSubject(const NexaCore::FExpressionRecord& Expression,
	                    const NexaCore::FInterpretation& Interpretation);
	void HoldUnsupported(const NexaCore::FExpressionRecord& Expression,
	                     const NexaCore::FInterpretation& Interpretation);

	// Forms the purpose once the human has accepted an understanding.
	void FormPurposeFromAccepted(
		const NexaCore::FUnderstandingRecord& Accepted);

	void Say(const FString& Text, const NexaCore::FId& Related);
	void Touch() { ++StateRevision; }
	FString HistoryDirectory() const;

	// Picks the executor from the command line: -NexaExecutor=process|mock,
	// with an optional -NexaExecBehaviour= for the qualification attacks.
	// Defaults to the real external process when it is available, else the
	// mock - and never substitutes silently when one was named.
	void ChooseExecutor();
	// Binds the engine to the CURRENT domain pointers and workspace root.
	void BindEngine();
	FString WorkspaceRoot() const;
};
