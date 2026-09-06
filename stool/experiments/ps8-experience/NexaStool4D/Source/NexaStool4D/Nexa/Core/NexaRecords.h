// NEXA CORE - the append-only record set. CP2.
//
// These eleven types ARE the accountable state. The frozen contract
// (nexa/contract/NEXA-LOOP-CONTRACT-v1.0.json) names them and their fields;
// this header is the code side of that contract.
//
// Four invariants, and they are structural rather than matters of discipline:
//
//   1. APPEND ONLY. Nothing is edited or deleted. A change of mind is a NEW
//      record that supersedes an old one, and the old one stays.
//   2. VerbatimWords is never overwritten, summarised over or replaced. The
//      human's own sentence survives every later interpretation of it.
//   3. Every derived record names the ids it came from, so any conclusion can
//      be walked back to the expression that caused it.
//   4. The dependency graph over records stays acyclic - a conclusion may
//      never, through any chain, rest on itself.
//
// Each record carries only its own data and no behaviour, so the store can
// enforce the invariants in one place instead of trusting every producer.

#pragma once

#include "CoreMinimal.h"
#include "Nexa/Core/NexaCoreTypes.h"

namespace NexaCore
{
	// What the human actually said. This record is sacred: nothing may
	// rewrite VerbatimWords.
	struct FExpressionRecord
	{
		FId ExpressionId;
		FString Utc;
		FString VerbatimWords;
		FString Author;          // "owner"
	};

	// What NEXA believes the human wants, stated back for judgement BEFORE
	// anything is proposed.
	struct FUnderstandingRecord
	{
		FId UnderstandingId;
		FId ExpressionId;
		FString RestatedOutcome;         // in NEXA's words, for confirmation
		TArray<FString> Assumptions;     // what it had to assume to get here
		TArray<FString> OpenQuestions;   // only questions that change the answer
		TArray<FString> UnmappedPhrases; // parts it could NOT interpret
		EUnderstandingJudgement Judgement = EUnderstandingJudgement::Pending;
		FString CorrectionText;          // the human's correction, if any
		FString Utc;
	};

	// The accepted intent. Constraints are things the human asked to protect;
	// StandingGoals persist across later instructions.
	struct FPurposeRecord
	{
		FId PurposeId;
		FId UnderstandingId;
		FString OutcomeStatement;
		TArray<FString> Constraints;
		TArray<FString> StandingGoals;
		// DOMAIN evidence references (catalogue handles) that the human's
		// own words - goal AND constraints - actually matched. This is what
		// makes reasoning purpose-driven: only assessments concerning these
		// ids are examined. Empty means the purpose could not be connected
		// to anything NEXA can look up, and reasoning must ask, not guess.
		// Data, not DAG parents (there is no evidence record kind).
		TArray<FId> RelevantEvidenceIds;
		EPurposeStatus Status = EPurposeStatus::Forming;
		FId SupersedesPurposeId;   // set when a correction revised an earlier one
		// CAPABILITY F.2: a DIRECTED purpose carries the human's own value
		// for an adjustable quantity. The reasoner builds the directed
		// route from these instead of only deriving its own.
		FId DirectedTargetId;
		bool bDirectedValueSet = false;
		double DirectedValueM = 0.0;
		FString DirectedNote;      // e.g. "undo: restoring the value of v1"
		FString Utc;
	};

	// Whether the reported problem is actually established by evidence.
	struct FGapRecord
	{
		FId GapId;
		FId PurposeId;
		bool bEstablished = false;
		FString Statement;            // what the gap is, or why there is none
		TArray<FId> EvidenceIds;      // DOMAIN references (catalogue
		                              // handles like EV-SEAT-HEIGHT),
		                              // NOT store records: recorded as
		                              // data, never linked as parents
		TArray<FString> MissingFacts; // what would have to be known
		FString Utc;
	};

	// One materially different way the purpose could be served.
	struct FRouteRecord
	{
		FId RouteId;
		FId PurposeId;
		ERouteKind Kind = ERouteKind::Hold;
		FString Description;
		TArray<FString> DerivedFrom;    // the reasoning steps, in words
		TArray<FString> Consequences;   // including ones not asked about
		// STORE record ids (typically the gap) - linked as DAG parents,
		// so every id here must already exist in the store
		TArray<FId> EvidenceIds;
		ERouteStanding Standing = ERouteStanding::Underdetermined;
		FString StandingReason;
		FString Utc;
	};

	// The chosen direction, or an exact HOLD.
	struct FDecisionRecord
	{
		FId DecisionId;
		FId PurposeId;
		FId ChosenRouteId;              // empty when Held
		EDecisionVerdict Verdict = EDecisionVerdict::Held;
		FString Reason;
		TArray<FId> ConsideredRouteIds; // the contract requires at least two
		EHoldCondition HoldCondition = EHoldCondition::None;
		bool bAuthorityRequired = false;
		bool bStale = false;            // set when its evidence later changed
		FString Utc;
	};

	// The bounded work NEXA composes for an executor. NEXA owns every field;
	// no executor may alter one.
	struct FTaskContractRecord
	{
		FId TaskId;
		FId DecisionId;
		FString Objective;
		TArray<FString> AllowedPaths;       // relative, inside the workspace
		TArray<FString> AllowedOperations;  // e.g. "create", "modify"
		// STORE record ids - linked as DAG parents (domain evidence
		// reaches the executor as rendered text on the request instead)
		TArray<FId> SuppliedEvidenceIds;
		TArray<FString> AcceptanceConditions;
		double TimeoutSeconds = 0.0;
		FId AuthorityId;
		FString Utc;
	};

	// What came back. The payload hash is recorded so the thing verified is
	// provably the thing returned.
	struct FExecutorResultRecord
	{
		FId ResultId;
		FId TaskId;
		FString ProviderId;              // "mock", or a real provider's id
		FString ReturnedPayloadSha256;
		TArray<FString> ClaimedChanges;
		FString RawPayload;              // kept for replay
		bool bRefused = false;
		FString RefusalReason;
		FString Utc;
	};

	// NEXA's own check. Must be produced by code sharing no result-producing
	// logic with the executor.
	struct FVerificationRecord
	{
		FId VerificationId;
		FId ResultId;
		TArray<FString> ChecksRun;
		TArray<FString> IndependentRecomputation;
		EVerificationVerdict Verdict = EVerificationVerdict::NotRun;
		FString FailureDetail;
		FString Utc;
	};

	// Permission, requested and answered by the human only.
	struct FAuthorityRecord
	{
		FId AuthorityId;
		FString RequestedFor;
		FString Scope;
		FString GrantedBy;
		EAuthorityState State = EAuthorityState::NotRequested;
		FString Utc;
	};

	// CHECKPOINT E: an ANSWER NEXA gave to a question, as an accountable
	// record. A claim without a record is forbidden, so every answer names
	// the evidence it came from and the weakest standing among those - and
	// what it could NOT answer, by name.
	struct FAnswerRecord
	{
		FId AnswerId;
		FId ExpressionId;              // the question, verbatim, upstream
		FString Statement;             // what NEXA said, in words
		TArray<FId> FromEvidenceIds;   // DOMAIN references (data, not DAG)
		TArray<FString> NotAnswered;   // named gaps, never silence
		FString WeakestStanding;       // VERIFIED / DECLARED / ABSENT
		FString Utc;
	};

	// A line NEXA said to the human, or the human said to NEXA. This is the
	// conversation transcript, distinct from the reasoning records above.
	enum class ESpeaker : uint8 { Human, Nexa };

	struct FTranscriptRecord
	{
		FId TranscriptId;
		ESpeaker Speaker = ESpeaker::Nexa;
		FString Text;
		FId RelatedRecordId;   // the record this line reports, if any
		FString Utc;
	};

	const TCHAR* SpeakerName(ESpeaker Speaker);
}
