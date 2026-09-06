// NEXA CORE - the accountable state store. CP2.
//
// One class owns every record and every invariant. Producers hand it a
// record and get back an id or a named refusal; they cannot reach in and
// edit, because there is no accessor that returns a mutable record.
//
// That is deliberate. In the earlier chain the equivalent guarantees were
// upheld by convention and were broken twice (a stale value survived a
// change; a conclusion was recorded with no dependencies and so could never
// be found stale). Here the store refuses both at the door.
//
// PERSISTENCE: one JSON object per line, appended, never rewritten. A session
// replays by reading the file forward. The file lives under
// nexa/workspace/history/ on the project's own drive - never C:.
//
// THREADING: the store is game-thread only. Executor work happens off-thread
// and reaches the store as a completed record through the operating
// subsystem's consumer, so the store itself needs no locks. Stated here
// rather than assumed.

#pragma once

#include "CoreMinimal.h"
#include "Nexa/Core/NexaRecords.h"
#include "Nexa/Core/NexaSpatialReference.h"

namespace NexaCore
{
	class FAccountableState
	{
	public:
		// ---- writing ------------------------------------------------
		// Each returns the new id, or empty with OutError set. A refusal
		// never partially writes.
		FId AddExpression(const FString& VerbatimWords,
		                  const FString& Author, FString& OutError);

		FId AddUnderstanding(const FUnderstandingRecord& Record,
		                     FString& OutError);

		// The human's judgement is itself a record event, so it appends a
		// NEW understanding that supersedes the old rather than editing it.
		FId JudgeUnderstanding(const FId& UnderstandingId,
		                       EUnderstandingJudgement Judgement,
		                       const FString& CorrectionText,
		                       FString& OutError);

		FId AddPurpose(const FPurposeRecord& Record, FString& OutError);
		FId AddGap(const FGapRecord& Record, FString& OutError);
		FId AddRoute(const FRouteRecord& Record, FString& OutError);
		FId AddDecision(const FDecisionRecord& Record, FString& OutError);
		FId AddTaskContract(const FTaskContractRecord& Record,
		                    FString& OutError);
		FId AddExecutorResult(const FExecutorResultRecord& Record,
		                      FString& OutError);
		FId AddVerification(const FVerificationRecord& Record,
		                    FString& OutError);
		FId AddAuthorityRequest(const FString& RequestedFor,
		                        const FString& Scope, FString& OutError);
		FId AnswerAuthority(const FId& AuthorityId, bool bGranted,
		                    const FString& GrantedBy, FString& OutError);
		// CHECKPOINT E: a read-only answer. Refused unless it names the
		// question it answers AND either some evidence it came from or an
		// explicit statement of what it could not answer - an answer from
		// nothing is not an answer.
		FId AddAnswer(const FAnswerRecord& Record, FString& OutError);

		// CHECKPOINT R2: a stroke the human drew in the view. Recorded
		// like everything else - normalised coordinates, the actor, the
		// time, and the FULL view it was drawn in - so a reference can
		// be replayed and a later camera move can be detected instead of
		// silently ignored. A stroke is a REFERENCE: adding one forms no
		// purpose, requests no authority and dispatches nothing.
		FId AddStroke(const FStrokeRecord& Record, FString& OutError);
		const TArray<FStrokeRecord>& Strokes() const { return StrokeList; }

		FId AddTranscript(ESpeaker Speaker, const FString& Text,
		                  const FId& RelatedRecordId);

		// Marks every decision that depended on a changed evidence id as
		// stale, transitively. Returns how many were marked. Nothing is
		// deleted; staleness is a flag on the record plus a transcript line.
		int32 MarkStaleByEvidence(const FId& EvidenceId);

		// ---- reading (const only; no mutable access exists) ---------
		const TArray<FExpressionRecord>& Expressions() const
		{
			return ExpressionList;
		}
		const TArray<FUnderstandingRecord>& Understandings() const
		{
			return UnderstandingList;
		}
		const TArray<FPurposeRecord>& Purposes() const { return PurposeList; }
		const TArray<FGapRecord>& Gaps() const { return GapList; }
		const TArray<FRouteRecord>& Routes() const { return RouteList; }
		const TArray<FDecisionRecord>& Decisions() const
		{
			return DecisionList;
		}
		const TArray<FTaskContractRecord>& Tasks() const { return TaskList; }
		const TArray<FExecutorResultRecord>& Results() const
		{
			return ResultList;
		}
		const TArray<FVerificationRecord>& Verifications() const
		{
			return VerificationList;
		}
		const TArray<FAuthorityRecord>& Authorities() const
		{
			return AuthorityList;
		}
		const TArray<FAnswerRecord>& Answers() const { return AnswerList; }
		const TArray<FTranscriptRecord>& Transcript() const
		{
			return TranscriptList;
		}

		const FUnderstandingRecord* FindUnderstanding(const FId& Id) const;
		const FPurposeRecord* FindPurpose(const FId& Id) const;
		const FRouteRecord* FindRoute(const FId& Id) const;
		const FDecisionRecord* FindDecision(const FId& Id) const;
		const FTaskContractRecord* FindTask(const FId& Id) const;
		const FAuthorityRecord* FindAuthority(const FId& Id) const;

		// The purpose currently in force: the latest one not superseded.
		const FPurposeRecord* CurrentPurpose() const;
		// The understanding awaiting the human's judgement, if any.
		const FUnderstandingRecord* PendingUnderstanding() const;

		// ---- invariants ---------------------------------------------
		// True when no record transitively depends on itself. Checked by the
		// store on every dependent write, and by a test over whole sessions.
		bool IsAcyclic() const;

		// Every derived record must name at least one id it came from.
		bool EveryDerivedRecordHasProvenance(FString& OutOffender) const;

		int32 TotalRecords() const;

		// ---- persistence --------------------------------------------
		// Opens the append-only history file. Every subsequent write is
		// flushed immediately, so a crash still leaves a replayable session.
		bool OpenHistory(const FString& FilePath, FString& OutError);
		void CloseHistory();
		const FString& HistoryPath() const { return HistoryFilePath; }

		// Reads a history file forward and rebuilds the state. Refuses on a
		// malformed line rather than skipping it: a partially replayed
		// session would be a different session.
		bool ReplayFrom(const FString& FilePath, FString& OutError);

	private:
		TArray<FExpressionRecord> ExpressionList;
		TArray<FUnderstandingRecord> UnderstandingList;
		TArray<FPurposeRecord> PurposeList;
		TArray<FGapRecord> GapList;
		TArray<FRouteRecord> RouteList;
		TArray<FDecisionRecord> DecisionList;
		TArray<FTaskContractRecord> TaskList;
		TArray<FExecutorResultRecord> ResultList;
		TArray<FVerificationRecord> VerificationList;
		TArray<FAuthorityRecord> AuthorityList;
		TArray<FAnswerRecord> AnswerList;
		TArray<FTranscriptRecord> TranscriptList;
		TArray<FStrokeRecord> StrokeList;

		// id -> the ids it declares as sources. One graph for every record
		// type, so the acyclicity check is uniform.
		TMap<FId, TArray<FId>> Dependencies;

		// Which understandings have already been answered.
		//
		// Needed because judging APPENDS a judged copy rather than
		// editing the original, so the original correctly stays Pending
		// forever. Without this set the same statement could be answered
		// twice and the history would hold two contradictory judgements
		// of one statement. A test caught exactly that.
		TSet<FId> AnsweredUnderstandings;

		int32 NextOrdinal = 1;
		FString HistoryFilePath;
		class FArchive* HistoryArchive = nullptr;
		bool bReplaying = false;

		FId Allocate(const FString& Prefix);
		bool KnownId(const FId& Id) const;
		// Registers dependencies after checking they exist and introduce no
		// cycle. False + OutError means nothing was registered.
		bool Link(const FId& Child, const TArray<FId>& Parents,
		          FString& OutError);
		bool Reaches(const FId& From, const FId& Target,
		             TSet<FId>& Visiting) const;
		void Append(const FString& JsonLine);
		void CollectDependents(const FId& Id, TSet<FId>& OutDependents) const;
	};
}
