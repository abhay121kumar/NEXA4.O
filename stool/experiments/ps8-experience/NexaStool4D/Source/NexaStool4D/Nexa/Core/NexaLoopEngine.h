// NEXA CORE - the operating loop engine. CP5 + CP6.
//
// Plain C++, deliberately outside the subsystem, so the ENTIRE governed
// flow is headlessly testable: reason -> authority -> task -> dispatch ->
// evaluate -> verify -> human acceptance -> proposal state. The subsystem
// is a thin shell that owns one of these and forwards human input to it.
//
// THE ACTION BOUNDARY (CP5), enforced here:
//   - action means: files inside <WorkspaceRoot>/<task_id>/ only;
//   - nothing is dispatched before the authority for THIS task is Granted;
//   - a rejection leaves everything outside the workspace untouched;
//   - accepting a verified result into proposal state is a HUMAN act,
//     recorded with who granted it;
//   - the baseline is never written, by construction: no code path in this
//     class composes a path outside the task workspace.
//
// THE CORRECTION LOOP (CP6): a failed verification lets the human order a
// retry; the retry is a NEW task contract whose objective carries the exact
// failure, dispatched and verified fresh. Nothing is edited; the failed
// attempt stays on the record.
//
// Everything the engine wants to say goes through the accountable state's
// transcript - one channel, one record, no second copy to drift.

#pragma once

#include "CoreMinimal.h"
#include "Nexa/Core/NexaAccountableState.h"
#include "Nexa/Core/NexaAssessment.h"
#include "Nexa/Core/NexaProposalBroker.h"
#include "Nexa/Core/NexaReasoner.h"
#include "Nexa/Core/NexaResultEvaluator.h"
#include "Nexa/Core/NexaTaskDispatcher.h"
#include "Nexa/Core/NexaVerifier.h"

namespace NexaCore
{
	enum class ELoopStage : uint8
	{
		Idle,                 // no accepted purpose yet
		Reasoned,             // decision or HOLD exists, nothing to act on
		AwaitingAuthority,    // a chosen route needs permission
		InFlight,             // executor working
		Verifying,            // result drained; checks run NEXT pump, so
		                      // the state is paintable before the verdict
		AwaitingAcceptance,   // verification ACCEPTED; human decides
		AwaitingCorrection,   // verification failed; human may order retry
		Concluded,            // accepted into proposal state, or closed
		Held,                 // an exact HOLD stands
	};

	const TCHAR* LoopStageName(ELoopStage Stage);

	class FLoopEngine
	{
	public:
		// The engine borrows these; it owns none of them. WorkspaceRoot is
		// the absolute directory under which per-task workspaces are made.
		// Independent: the disjoint-code-path recomputation (CP6). Null is
		// legal but every verification then rejects as unverifiable.
		void Bind(FAccountableState* InState,
		          const IEvidenceCatalog* InCatalog,
		          const IAssessmentProvider* InAssessor,
		          const IIndependentCheck* InIndependent,
		          const TSharedPtr<IExecutorAdapter>& InAdapter,
		          const FString& InWorkspaceRoot);

		ELoopStage Stage() const { return CurrentStage; }

		// After the purpose is accepted. Produces gap/routes/decision and,
		// if the chosen route acts on the world, an authority request.
		// REFUSED while a question is open or a task is in flight: a new
		// purpose does not silently abandon a loop the human is inside.
		FReasoningOutcome RunReasoning();

		// Human acts. Each refuses when the stage does not allow it.
		bool GrantAuthority(const FString& GrantedBy, FString& OutError);
		bool RefuseAuthority(const FString& RefusedBy, FString& OutError);
		bool AcceptResult(const FString& AcceptedBy, FString& OutError);
		bool RejectResult(const FString& RejectedBy, FString& OutError);
		bool OrderCorrection(FString& OutError);   // retry after a failure

		// Cancels the task in flight (checkpoint C): the flag is recorded
		// with WHO cancelled; whatever the executor returns afterwards is
		// recorded and then discarded UNEVALUATED - a cancelled result can
		// never become an acceptance. Refused when nothing is in flight.
		bool CancelInFlight(const FString& CancelledBy, FString& OutError);

		// Called every frame by the owner: drains completed dispatches,
		// evaluates, verifies, advances the stage, narrates.
		void Pump();

		// exposed for the record and the tests
		const TArray<double>& AcceptedVersions() const
		{
			return AcceptedVersionValues;
		}
		const FId& ActiveTaskId() const { return ActiveTask; }
		const FId& ActiveAuthorityId() const { return ActiveAuthority; }
		const FVerifierFinding& LastVerification() const
		{
			return LastFinding;
		}

	private:
		FAccountableState* State = nullptr;
		const IEvidenceCatalog* Catalog = nullptr;
		const IAssessmentProvider* Assessor = nullptr;
		const IIndependentCheck* Independent = nullptr;
		TSharedPtr<IExecutorAdapter> Adapter;
		FString WorkspaceRoot;

		FTaskDispatcher Dispatcher;
		FResultEvaluator Evaluator;
		FProposalBroker Broker;
		FVerifier Verifier;

		ELoopStage CurrentStage = ELoopStage::Idle;
		FId ActiveDecision;
		FId ActiveAuthority;
		FId ActiveTask;
		FId RepairsAssessmentId;
		FId AdjustableTargetId;
		FExecutorRequest ActiveRequest;
		FVerifierFinding LastFinding;
		int32 CorrectionCount = 0;
		// the drained-but-not-yet-verified result (stage Verifying)
		TOptional<FCompletedDispatch> PendingVerification;
		// non-empty while a cancellation is pending: the actor who ordered it
		FString CancelledBy;
		// versioned proposal state: v1, v2, ... per accepted result in this
		// session; the file is the state, the count is just the next number
		int32 AcceptedProposalCount = 0;
		// CAPABILITY F.2: the directed instruction in flight, and the
		// accepted version history this session (for undo/redo and the
		// panel). Values are in the target's unit.
		bool bDirectedActive = false;
		double DirectedValueM = 0.0;
		FString DirectedUnit;
		double DirectedMin = 0.0;
		double DirectedMax = 0.0;
		FString DirectedNote;
		TArray<double> AcceptedVersionValues;

		// speaks through the one transcript, never a second channel
		void Say(const FString& Text, const FId& Related = FId());
		// records an exact HOLD decision against the active decision's
		// considered routes and moves the engine to Held. One path for
		// every hold the engine itself raises, so none can be vague.
		void HoldNow(EHoldCondition Condition, const FString& Reason);
		// composes the bounded task for the chosen route and dispatches it
		bool ComposeAndDispatch(FString& OutError,
		                        const FString& CorrectionNote);
		// renders the evidence lines the executor will receive, standing
		// first, so a declared number can never read as a verified one
		TArray<FString> RenderEvidence(double RequiredValue,
		                               const FString& Unit,
		                               const FString& Derivation) const;
	};
}
