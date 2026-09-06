#include "Nexa/Core/NexaAccountableState.h"

#include "Custody/NexaJson.h"
#include "Custody/NexaSha256.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/Archive.h"

namespace NexaCore
{

namespace
{
	FString JoinQuoted(const TArray<FString>& Items)
	{
		FString Out = TEXT("[");
		for (int32 Index = 0; Index < Items.Num(); ++Index)
		{
			if (Index > 0)
			{
				Out += TEXT(",");
			}
			Out += FString::Printf(TEXT("\"%s\""), *EscapeJson(Items[Index]));
		}
		Out += TEXT("]");
		return Out;
	}
}

FId FAccountableState::Allocate(const FString& Prefix)
{
	return MakeId(Prefix, NextOrdinal++);
}

bool FAccountableState::KnownId(const FId& Id) const
{
	if (Id.IsEmpty())
	{
		return false;
	}
	// Dependencies holds an entry for every record the store has issued,
	// including those with no parents, so it doubles as the id registry.
	return Dependencies.Contains(Id);
}

bool FAccountableState::Reaches(const FId& From, const FId& Target,
                                TSet<FId>& Visiting) const
{
	if (From == Target)
	{
		return true;
	}
	if (Visiting.Contains(From))
	{
		return false;
	}
	Visiting.Add(From);
	if (const TArray<FId>* Parents = Dependencies.Find(From))
	{
		for (const FId& Parent : *Parents)
		{
			if (Reaches(Parent, Target, Visiting))
			{
				return true;
			}
		}
	}
	return false;
}

bool FAccountableState::Link(const FId& Child, const TArray<FId>& Parents,
                             FString& OutError)
{
	for (const FId& Parent : Parents)
	{
		if (!KnownId(Parent))
		{
			OutError = FString::Printf(
				TEXT("record '%s' names source '%s', which does not exist"),
				*Child, *Parent);
			return false;
		}
		if (Parent == Child)
		{
			OutError = FString::Printf(
				TEXT("record '%s' names itself as a source"), *Child);
			return false;
		}
		TSet<FId> Visiting;
		if (Reaches(Parent, Child, Visiting))
		{
			OutError = FString::Printf(
				TEXT("record '%s' would depend on itself through '%s'"),
				*Child, *Parent);
			return false;
		}
	}
	Dependencies.Add(Child, Parents);
	return true;
}

void FAccountableState::Append(const FString& JsonLine)
{
	if (bReplaying || !HistoryArchive)
	{
		return;
	}
	const FString Line = JsonLine + TEXT("\n");
	FTCHARToUTF8 Utf8(*Line);
	HistoryArchive->Serialize(const_cast<ANSICHAR*>(Utf8.Get()),
	                          Utf8.Length());
	HistoryArchive->Flush();   // a crash must still leave a replayable file
}

// ---- expression ----------------------------------------------------

FId FAccountableState::AddExpression(const FString& VerbatimWords,
                                     const FString& Author,
                                     FString& OutError)
{
	if (VerbatimWords.TrimStartAndEnd().IsEmpty())
	{
		OutError = TEXT("an expression cannot be empty");
		return FId();
	}
	FExpressionRecord Record;
	Record.ExpressionId = Allocate(TEXT("EXP"));
	Record.Utc = UtcNow();
	Record.VerbatimWords = VerbatimWords;   // stored exactly as typed
	Record.Author = Author;
	Dependencies.Add(Record.ExpressionId, {});   // a root
	ExpressionList.Add(Record);
	Append(FString::Printf(
		TEXT("{\"record\":\"expression\",\"id\":\"%s\",\"utc\":\"%s\","
		     "\"author\":\"%s\",\"verbatim_words\":\"%s\"}"),
		*Record.ExpressionId, *Record.Utc, *EscapeJson(Record.Author),
		*EscapeJson(Record.VerbatimWords)));
	return Record.ExpressionId;
}

// ---- understanding -------------------------------------------------

FId FAccountableState::AddUnderstanding(const FUnderstandingRecord& InRecord,
                                        FString& OutError)
{
	if (!KnownId(InRecord.ExpressionId))
	{
		OutError = TEXT("an understanding must name the expression it "
		                "interprets");
		return FId();
	}
	if (InRecord.RestatedOutcome.TrimStartAndEnd().IsEmpty())
	{
		OutError = TEXT("an understanding must restate the outcome, so the "
		                "human can judge it");
		return FId();
	}
	FUnderstandingRecord Record = InRecord;
	Record.UnderstandingId = Allocate(TEXT("UND"));
	Record.Utc = UtcNow();
	if (!Link(Record.UnderstandingId, { Record.ExpressionId }, OutError))
	{
		return FId();
	}
	UnderstandingList.Add(Record);
	Append(FString::Printf(
		TEXT("{\"record\":\"understanding\",\"id\":\"%s\",\"utc\":\"%s\","
		     "\"expression_id\":\"%s\",\"restated_outcome\":\"%s\","
		     "\"assumptions\":%s,\"open_questions\":%s,"
		     "\"unmapped_phrases\":%s,\"judgement\":\"%s\"}"),
		*Record.UnderstandingId, *Record.Utc, *Record.ExpressionId,
		*EscapeJson(Record.RestatedOutcome), *JoinQuoted(Record.Assumptions),
		*JoinQuoted(Record.OpenQuestions),
		*JoinQuoted(Record.UnmappedPhrases),
		JudgementName(Record.Judgement)));
	return Record.UnderstandingId;
}

FId FAccountableState::JudgeUnderstanding(const FId& UnderstandingId,
                                          EUnderstandingJudgement Judgement,
                                          const FString& CorrectionText,
                                          FString& OutError)
{
	const FUnderstandingRecord* Existing = FindUnderstanding(UnderstandingId);
	if (!Existing)
	{
		OutError = FString::Printf(TEXT("no understanding '%s'"),
		                           *UnderstandingId);
		return FId();
	}
	if (Existing->Judgement != EUnderstandingJudgement::Pending
		|| AnsweredUnderstandings.Contains(UnderstandingId))
	{
		OutError = TEXT("that understanding has already been answered; "
		                "a further change is a new understanding");
		return FId();
	}
	if (Judgement == EUnderstandingJudgement::Corrected
		&& CorrectionText.TrimStartAndEnd().IsEmpty())
	{
		OutError = TEXT("a correction must say what is wrong");
		return FId();
	}
	// APPEND, never edit: a judged copy is added and the pending one is left
	// exactly as it was stated.
	FUnderstandingRecord Judged = *Existing;
	Judged.UnderstandingId = Allocate(TEXT("UND"));
	Judged.Judgement = Judgement;
	Judged.CorrectionText = CorrectionText;
	Judged.Utc = UtcNow();
	if (!Link(Judged.UnderstandingId, { UnderstandingId }, OutError))
	{
		return FId();
	}
	AnsweredUnderstandings.Add(UnderstandingId);
	UnderstandingList.Add(Judged);
	Append(FString::Printf(
		TEXT("{\"record\":\"understanding_judged\",\"id\":\"%s\","
		     "\"utc\":\"%s\",\"supersedes\":\"%s\",\"judgement\":\"%s\","
		     "\"correction\":\"%s\"}"),
		*Judged.UnderstandingId, *Judged.Utc, *UnderstandingId,
		JudgementName(Judgement), *EscapeJson(CorrectionText)));
	return Judged.UnderstandingId;
}

// ---- purpose -------------------------------------------------------

FId FAccountableState::AddPurpose(const FPurposeRecord& InRecord,
                                  FString& OutError)
{
	if (!KnownId(InRecord.UnderstandingId))
	{
		OutError = TEXT("a purpose must name the understanding it rests on");
		return FId();
	}
	if (InRecord.OutcomeStatement.TrimStartAndEnd().IsEmpty())
	{
		OutError = TEXT("a purpose must state an outcome");
		return FId();
	}
	FPurposeRecord Record = InRecord;
	Record.PurposeId = Allocate(TEXT("PUR"));
	Record.Utc = UtcNow();
	TArray<FId> Parents = { Record.UnderstandingId };
	if (!Record.SupersedesPurposeId.IsEmpty())
	{
		if (!KnownId(Record.SupersedesPurposeId))
		{
			OutError = TEXT("the superseded purpose does not exist");
			return FId();
		}
		Parents.Add(Record.SupersedesPurposeId);
	}
	if (!Link(Record.PurposeId, Parents, OutError))
	{
		return FId();
	}
	// mark the superseded one revised - by appending its new status, and by
	// flagging the in-memory copy so CurrentPurpose skips it
	if (!Record.SupersedesPurposeId.IsEmpty())
	{
		for (FPurposeRecord& Old : PurposeList)
		{
			if (Old.PurposeId == Record.SupersedesPurposeId)
			{
				Old.Status = EPurposeStatus::Revised;
			}
		}
	}
	PurposeList.Add(Record);
	Append(FString::Printf(
		TEXT("{\"record\":\"purpose\",\"id\":\"%s\",\"utc\":\"%s\","
		     "\"understanding_id\":\"%s\",\"outcome\":\"%s\","
		     "\"constraints\":%s,\"standing_goals\":%s,"
		     "\"relevant_evidence_ids\":%s,\"status\":\"%s\","
		     "\"supersedes\":\"%s\",\"directed_target\":\"%s\","
		     "\"directed_value_set\":%s,\"directed_value_m\":%.9f,"
		     "\"directed_note\":\"%s\"}"),
		*Record.PurposeId, *Record.Utc, *Record.UnderstandingId,
		*EscapeJson(Record.OutcomeStatement), *JoinQuoted(Record.Constraints),
		*JoinQuoted(Record.StandingGoals),
		*JoinQuoted(Record.RelevantEvidenceIds),
		PurposeStatusName(Record.Status), *Record.SupersedesPurposeId,
		*Record.DirectedTargetId,
		Record.bDirectedValueSet ? TEXT("true") : TEXT("false"),
		Record.DirectedValueM, *EscapeJson(Record.DirectedNote)));
	return Record.PurposeId;
}

// ---- gap, route, decision -----------------------------------------

FId FAccountableState::AddGap(const FGapRecord& InRecord, FString& OutError)
{
	if (!KnownId(InRecord.PurposeId))
	{
		OutError = TEXT("a gap must name the purpose it serves");
		return FId();
	}
	FGapRecord Record = InRecord;
	Record.GapId = Allocate(TEXT("GAP"));
	Record.Utc = UtcNow();
	// The gap's EvidenceIds are DOMAIN references (catalogue handles like
	// EV-SEAT-HEIGHT), not store records - there is no evidence record kind
	// in the store, so they can never be DAG parents. They are preserved as
	// data below; only the purpose is a store-graph parent.
	if (!Link(Record.GapId, { Record.PurposeId }, OutError))
	{
		return FId();
	}
	GapList.Add(Record);
	Append(FString::Printf(
		TEXT("{\"record\":\"gap\",\"id\":\"%s\",\"utc\":\"%s\","
		     "\"purpose_id\":\"%s\",\"established\":%s,\"statement\":\"%s\","
		     "\"missing_facts\":%s,\"evidence_ids\":%s}"),
		*Record.GapId, *Record.Utc, *Record.PurposeId,
		Record.bEstablished ? TEXT("true") : TEXT("false"),
		*EscapeJson(Record.Statement), *JoinQuoted(Record.MissingFacts),
		*JoinQuoted(Record.EvidenceIds)));
	return Record.GapId;
}

FId FAccountableState::AddRoute(const FRouteRecord& InRecord,
                                FString& OutError)
{
	if (!KnownId(InRecord.PurposeId))
	{
		OutError = TEXT("a route must name the purpose it serves");
		return FId();
	}
	if (InRecord.Description.TrimStartAndEnd().IsEmpty())
	{
		OutError = TEXT("a route must describe itself");
		return FId();
	}
	if (InRecord.DerivedFrom.Num() == 0)
	{
		OutError = TEXT("a route must record how it was derived; a route "
		                "with no derivation cannot be audited or found "
		                "stale");
		return FId();
	}
	FRouteRecord Record = InRecord;
	Record.RouteId = Allocate(TEXT("ROU"));
	Record.Utc = UtcNow();
	TArray<FId> Parents = { Record.PurposeId };
	Parents.Append(Record.EvidenceIds);
	if (!Link(Record.RouteId, Parents, OutError))
	{
		return FId();
	}
	RouteList.Add(Record);
	Append(FString::Printf(
		TEXT("{\"record\":\"route\",\"id\":\"%s\",\"utc\":\"%s\","
		     "\"purpose_id\":\"%s\",\"kind\":\"%s\",\"description\":\"%s\","
		     "\"derived_from\":%s,\"consequences\":%s,\"standing\":\"%s\","
		     "\"standing_reason\":\"%s\"}"),
		*Record.RouteId, *Record.Utc, *Record.PurposeId,
		RouteKindName(Record.Kind), *EscapeJson(Record.Description),
		*JoinQuoted(Record.DerivedFrom), *JoinQuoted(Record.Consequences),
		RouteStandingName(Record.Standing),
		*EscapeJson(Record.StandingReason)));
	return Record.RouteId;
}

FId FAccountableState::AddDecision(const FDecisionRecord& InRecord,
                                   FString& OutError)
{
	if (!KnownId(InRecord.PurposeId))
	{
		OutError = TEXT("a decision must name the purpose it serves");
		return FId();
	}
	// The frozen contract requires at least two materially different routes
	// to have been considered. A single-route "decision" is a template.
	if (InRecord.ConsideredRouteIds.Num() < 2)
	{
		OutError = TEXT("a decision must record at least two routes "
		                "considered; one route is not a choice");
		return FId();
	}
	if (InRecord.Verdict == EDecisionVerdict::Chosen)
	{
		if (!KnownId(InRecord.ChosenRouteId))
		{
			OutError = TEXT("a chosen decision must name an existing route");
			return FId();
		}
		if (InRecord.HoldCondition != EHoldCondition::None)
		{
			OutError = TEXT("a chosen decision cannot also name a hold "
			                "condition");
			return FId();
		}
	}
	else
	{
		if (InRecord.HoldCondition == EHoldCondition::None)
		{
			OutError = TEXT("a HOLD must name exactly which condition fired");
			return FId();
		}
		if (!InRecord.ChosenRouteId.IsEmpty())
		{
			OutError = TEXT("a HOLD cannot also choose a route");
			return FId();
		}
	}
	FDecisionRecord Record = InRecord;
	Record.DecisionId = Allocate(TEXT("DEC"));
	Record.Utc = UtcNow();
	TArray<FId> Parents = { Record.PurposeId };
	Parents.Append(Record.ConsideredRouteIds);
	if (!Link(Record.DecisionId, Parents, OutError))
	{
		return FId();
	}
	DecisionList.Add(Record);
	Append(FString::Printf(
		TEXT("{\"record\":\"decision\",\"id\":\"%s\",\"utc\":\"%s\","
		     "\"purpose_id\":\"%s\",\"verdict\":\"%s\",\"chosen_route\":\"%s\","
		     "\"hold_condition\":\"%s\",\"reason\":\"%s\","
		     "\"considered\":%s,\"authority_required\":%s}"),
		*Record.DecisionId, *Record.Utc, *Record.PurposeId,
		Record.Verdict == EDecisionVerdict::Chosen ? TEXT("CHOSEN")
		                                          : TEXT("HELD"),
		*Record.ChosenRouteId, HoldConditionName(Record.HoldCondition),
		*EscapeJson(Record.Reason), *JoinQuoted(Record.ConsideredRouteIds),
		Record.bAuthorityRequired ? TEXT("true") : TEXT("false")));
	return Record.DecisionId;
}

// ---- task, result, verification -----------------------------------

FId FAccountableState::AddTaskContract(const FTaskContractRecord& InRecord,
                                       FString& OutError)
{
	if (!KnownId(InRecord.DecisionId))
	{
		OutError = TEXT("a task must name the decision that authorised it");
		return FId();
	}
	if (InRecord.AllowedPaths.Num() == 0)
	{
		OutError = TEXT("a task with no allowed paths would be unbounded");
		return FId();
	}
	if (InRecord.AcceptanceConditions.Num() == 0)
	{
		OutError = TEXT("a task must state how its result will be judged, "
		                "before it runs");
		return FId();
	}
	FTaskContractRecord Record = InRecord;
	Record.TaskId = Allocate(TEXT("TSK"));
	Record.Utc = UtcNow();
	TArray<FId> Parents = { Record.DecisionId };
	Parents.Append(Record.SuppliedEvidenceIds);
	if (!Record.AuthorityId.IsEmpty())
	{
		Parents.Add(Record.AuthorityId);
	}
	if (!Link(Record.TaskId, Parents, OutError))
	{
		return FId();
	}
	TaskList.Add(Record);
	Append(FString::Printf(
		TEXT("{\"record\":\"task\",\"id\":\"%s\",\"utc\":\"%s\","
		     "\"decision_id\":\"%s\",\"objective\":\"%s\","
		     "\"allowed_paths\":%s,\"allowed_operations\":%s,"
		     "\"acceptance\":%s,\"timeout_s\":%.1f,\"authority_id\":\"%s\"}"),
		*Record.TaskId, *Record.Utc, *Record.DecisionId,
		*EscapeJson(Record.Objective), *JoinQuoted(Record.AllowedPaths),
		*JoinQuoted(Record.AllowedOperations),
		*JoinQuoted(Record.AcceptanceConditions), Record.TimeoutSeconds,
		*Record.AuthorityId));
	return Record.TaskId;
}

FId FAccountableState::AddExecutorResult(
	const FExecutorResultRecord& InRecord, FString& OutError)
{
	if (!KnownId(InRecord.TaskId))
	{
		OutError = TEXT("a result must name the task it answers");
		return FId();
	}
	FExecutorResultRecord Record = InRecord;
	Record.ResultId = Allocate(TEXT("RES"));
	Record.Utc = UtcNow();
	if (Record.ReturnedPayloadSha256.IsEmpty())
	{
		// hash it here so what gets verified is provably what came back
		const FTCHARToUTF8 Utf8(*Record.RawPayload);
		TArray<uint8> Bytes;
		Bytes.Append(reinterpret_cast<const uint8*>(Utf8.Get()),
		             Utf8.Length());
		Record.ReturnedPayloadSha256 = NexaCustody::Sha256Hex(Bytes);
	}
	if (!Link(Record.ResultId, { Record.TaskId }, OutError))
	{
		return FId();
	}
	ResultList.Add(Record);
	Append(FString::Printf(
		TEXT("{\"record\":\"executor_result\",\"id\":\"%s\",\"utc\":\"%s\","
		     "\"task_id\":\"%s\",\"provider\":\"%s\",\"payload_sha256\":\"%s\","
		     "\"claimed_changes\":%s,\"refused\":%s,\"refusal\":\"%s\"}"),
		*Record.ResultId, *Record.Utc, *Record.TaskId,
		*EscapeJson(Record.ProviderId), *Record.ReturnedPayloadSha256,
		*JoinQuoted(Record.ClaimedChanges),
		Record.bRefused ? TEXT("true") : TEXT("false"),
		*EscapeJson(Record.RefusalReason)));
	return Record.ResultId;
}

FId FAccountableState::AddVerification(const FVerificationRecord& InRecord,
                                        FString& OutError)
{
	if (!KnownId(InRecord.ResultId))
	{
		OutError = TEXT("a verification must name the result it checked");
		return FId();
	}
	if (InRecord.Verdict == EVerificationVerdict::NotRun)
	{
		OutError = TEXT("a verification record must carry a verdict");
		return FId();
	}
	if (InRecord.ChecksRun.Num() == 0)
	{
		OutError = TEXT("a verification must name the checks it ran");
		return FId();
	}
	if (InRecord.Verdict != EVerificationVerdict::Accepted
		&& InRecord.FailureDetail.TrimStartAndEnd().IsEmpty())
	{
		OutError = TEXT("a rejection must say exactly what failed");
		return FId();
	}
	FVerificationRecord Record = InRecord;
	Record.VerificationId = Allocate(TEXT("VER"));
	Record.Utc = UtcNow();
	if (!Link(Record.VerificationId, { Record.ResultId }, OutError))
	{
		return FId();
	}
	VerificationList.Add(Record);
	Append(FString::Printf(
		TEXT("{\"record\":\"verification\",\"id\":\"%s\",\"utc\":\"%s\","
		     "\"result_id\":\"%s\",\"verdict\":\"%s\",\"checks\":%s,"
		     "\"recomputation\":%s,\"failure\":\"%s\"}"),
		*Record.VerificationId, *Record.Utc, *Record.ResultId,
		VerificationVerdictName(Record.Verdict), *JoinQuoted(Record.ChecksRun),
		*JoinQuoted(Record.IndependentRecomputation),
		*EscapeJson(Record.FailureDetail)));
	return Record.VerificationId;
}

// ---- authority -----------------------------------------------------

FId FAccountableState::AddAuthorityRequest(const FString& RequestedFor,
                                            const FString& Scope,
                                            FString& OutError)
{
	if (RequestedFor.TrimStartAndEnd().IsEmpty()
		|| Scope.TrimStartAndEnd().IsEmpty())
	{
		OutError = TEXT("an authority request must say what for, and how far "
		                "it extends");
		return FId();
	}
	FAuthorityRecord Record;
	Record.AuthorityId = Allocate(TEXT("AUT"));
	Record.RequestedFor = RequestedFor;
	Record.Scope = Scope;
	Record.State = EAuthorityState::Requested;
	Record.Utc = UtcNow();
	Dependencies.Add(Record.AuthorityId, {});
	AuthorityList.Add(Record);
	Append(FString::Printf(
		TEXT("{\"record\":\"authority_request\",\"id\":\"%s\",\"utc\":\"%s\","
		     "\"requested_for\":\"%s\",\"scope\":\"%s\"}"),
		*Record.AuthorityId, *Record.Utc, *EscapeJson(RequestedFor),
		*EscapeJson(Scope)));
	return Record.AuthorityId;
}

FId FAccountableState::AnswerAuthority(const FId& AuthorityId, bool bGranted,
                                        const FString& GrantedBy,
                                        FString& OutError)
{
	FAuthorityRecord* Found = nullptr;
	for (FAuthorityRecord& Record : AuthorityList)
	{
		if (Record.AuthorityId == AuthorityId)
		{
			Found = &Record;
		}
	}
	if (!Found)
	{
		OutError = FString::Printf(TEXT("no authority request '%s'"),
		                           *AuthorityId);
		return FId();
	}
	if (Found->State != EAuthorityState::Requested)
	{
		OutError = TEXT("that authority request has already been answered");
		return FId();
	}
	// The ANSWER is the one place a record's own state advances in place,
	// because an authority record is a single question with a single answer.
	// The answer is still appended to the history, so the file records both.
	Found->State = bGranted ? EAuthorityState::Granted
	                        : EAuthorityState::Refused;
	Found->GrantedBy = GrantedBy;
	Append(FString::Printf(
		TEXT("{\"record\":\"authority_answer\",\"id\":\"%s\",\"utc\":\"%s\","
		     "\"state\":\"%s\",\"granted_by\":\"%s\"}"),
		*AuthorityId, *UtcNow(), AuthorityStateName(Found->State),
		*EscapeJson(GrantedBy)));
	return AuthorityId;
}

// ---- transcript ----------------------------------------------------

FId FAccountableState::AddAnswer(const FAnswerRecord& InRecord,
                                 FString& OutError)
{
	if (!KnownId(InRecord.ExpressionId))
	{
		OutError = TEXT("an answer must name the question it answers");
		return FId();
	}
	if (InRecord.Statement.TrimStartAndEnd().IsEmpty())
	{
		OutError = TEXT("an answer must say something");
		return FId();
	}
	// an answer resting on nothing at all is not an answer: it must either
	// come from evidence or state explicitly what it could not answer
	if (InRecord.FromEvidenceIds.Num() == 0
		&& InRecord.NotAnswered.Num() == 0)
	{
		OutError = TEXT("an answer must name the evidence it came from, or "
		                "say what it could not answer");
		return FId();
	}
	FAnswerRecord Record = InRecord;
	Record.AnswerId = Allocate(TEXT("ANS"));
	Record.Utc = UtcNow();
	// the expression is the only STORE parent; evidence ids are domain
	// references recorded as data (there is no evidence record kind)
	if (!Link(Record.AnswerId, { Record.ExpressionId }, OutError))
	{
		return FId();
	}
	AnswerList.Add(Record);
	Append(FString::Printf(
		TEXT("{\"record\":\"answer\",\"id\":\"%s\",\"utc\":\"%s\","
		     "\"expression_id\":\"%s\",\"statement\":\"%s\","
		     "\"from_evidence_ids\":%s,\"not_answered\":%s,"
		     "\"weakest_standing\":\"%s\"}"),
		*Record.AnswerId, *Record.Utc, *Record.ExpressionId,
		*EscapeJson(Record.Statement),
		*JoinQuoted(Record.FromEvidenceIds),
		*JoinQuoted(Record.NotAnswered), *Record.WeakestStanding));
	return Record.AnswerId;
}

FId FAccountableState::AddStroke(const FStrokeRecord& InRecord,
                                 FString& OutError)
{
	// An anonymous stroke is refused for the same reason an anonymous
	// expression is: a reference nobody owns cannot be accounted for.
	if (InRecord.Actor.TrimStartAndEnd().IsEmpty())
	{
		OutError = TEXT("a stroke must say who drew it");
		return FId();
	}
	if (!Actors::IsKnown(InRecord.Actor))
	{
		OutError = FString::Printf(
			TEXT("'%s' is not an actor I know"), *InRecord.Actor);
		return FId();
	}
	if (InRecord.Points.Num() == 0)
	{
		OutError = TEXT("a stroke with no points is not a stroke");
		return FId();
	}
	// Normalised means normalised. A coordinate outside the screen is a
	// bug in the caller, and storing it would put a reference somewhere
	// the human cannot have pointed.
	for (const FStrokePoint& Point : InRecord.Points)
	{
		if (Point.X < 0.0 || Point.X > 1.0
			|| Point.Y < 0.0 || Point.Y > 1.0)
		{
			OutError = FString::Printf(
				TEXT("stroke point (%.4f, %.4f) is outside the screen; "
				     "coordinates must be normalised 0..1"),
				Point.X, Point.Y);
			return FId();
		}
	}
	if (InRecord.View.ViewportWidth <= 0
		|| InRecord.View.ViewportHeight <= 0)
	{
		OutError = TEXT("a stroke must record the view it was drawn in");
		return FId();
	}
	FStrokeRecord Record = InRecord;
	Record.StrokeId = Allocate(TEXT("STK"));
	Record.Utc = UtcNow();
	StrokeList.Add(Record);

	FString Points;
	for (int32 Index = 0; Index < Record.Points.Num(); ++Index)
	{
		if (Index > 0)
		{
			Points += TEXT(",");
		}
		Points += FString::Printf(TEXT("[%.6f,%.6f]"),
		                          Record.Points[Index].X,
		                          Record.Points[Index].Y);
	}
	Append(FString::Printf(
		TEXT("{\"record\":\"stroke\",\"id\":\"%s\",\"utc\":\"%s\","
		     "\"actor\":\"%s\",\"kind\":\"%s\",\"points\":[%s],"
		     "\"view\":{\"yaw_deg\":%.4f,\"pitch_deg\":%.4f,"
		     "\"distance_uu\":%.4f,\"aim_uu\":[%.4f,%.4f,%.4f],"
		     "\"fov_deg\":%.4f,\"viewport\":[%d,%d]},"
		     "\"resolved_subject_id\":\"%s\","
		     "\"resolved_confidence\":%.4f,\"ambiguous\":%s,"
		     "\"note\":\"%s\"}"),
		*Record.StrokeId, *Record.Utc, *Record.Actor,
		StrokeKindName(Record.Kind), *Points,
		Record.View.YawDeg, Record.View.PitchDeg, Record.View.DistanceUu,
		Record.View.TargetXUu, Record.View.TargetYUu,
		Record.View.TargetZUu, Record.View.FovDeg,
		Record.View.ViewportWidth, Record.View.ViewportHeight,
		*Record.ResolvedSubjectId, Record.ResolvedConfidence,
		Record.bAmbiguous ? TEXT("true") : TEXT("false"),
		*EscapeJson(Record.Note)));
	return Record.StrokeId;
}

FId FAccountableState::AddTranscript(ESpeaker Speaker, const FString& Text,
                                     const FId& RelatedRecordId)
{
	FTranscriptRecord Record;
	Record.TranscriptId = Allocate(TEXT("TRN"));
	Record.Speaker = Speaker;
	Record.Text = Text;
	Record.RelatedRecordId = RelatedRecordId;
	Record.Utc = UtcNow();
	Dependencies.Add(Record.TranscriptId, {});
	TranscriptList.Add(Record);
	Append(FString::Printf(
		TEXT("{\"record\":\"transcript\",\"id\":\"%s\",\"utc\":\"%s\","
		     "\"speaker\":\"%s\",\"text\":\"%s\",\"related\":\"%s\"}"),
		*Record.TranscriptId, *Record.Utc, SpeakerName(Speaker),
		*EscapeJson(Text), *RelatedRecordId));
	return Record.TranscriptId;
}

// ---- staleness -----------------------------------------------------

void FAccountableState::CollectDependents(const FId& Id,
                                          TSet<FId>& OutDependents) const
{
	bool bAdded = true;
	while (bAdded)
	{
		bAdded = false;
		for (const TPair<FId, TArray<FId>>& Entry : Dependencies)
		{
			if (OutDependents.Contains(Entry.Key))
			{
				continue;
			}
			for (const FId& Parent : Entry.Value)
			{
				if (Parent == Id || OutDependents.Contains(Parent))
				{
					OutDependents.Add(Entry.Key);
					bAdded = true;
					break;
				}
			}
		}
	}
}

int32 FAccountableState::MarkStaleByEvidence(const FId& EvidenceId)
{
	TSet<FId> Dependents;
	CollectDependents(EvidenceId, Dependents);
	int32 Marked = 0;
	for (FDecisionRecord& Decision : DecisionList)
	{
		if (Decision.bStale || !Dependents.Contains(Decision.DecisionId))
		{
			continue;
		}
		Decision.bStale = true;
		++Marked;
		Append(FString::Printf(
			TEXT("{\"record\":\"decision_stale\",\"id\":\"%s\","
			     "\"utc\":\"%s\",\"because_changed\":\"%s\"}"),
			*Decision.DecisionId, *UtcNow(), *EvidenceId));
	}
	return Marked;
}

// ---- lookups -------------------------------------------------------

const FUnderstandingRecord* FAccountableState::FindUnderstanding(
	const FId& Id) const
{
	for (const FUnderstandingRecord& Record : UnderstandingList)
	{
		if (Record.UnderstandingId == Id)
		{
			return &Record;
		}
	}
	return nullptr;
}

const FPurposeRecord* FAccountableState::FindPurpose(const FId& Id) const
{
	for (const FPurposeRecord& Record : PurposeList)
	{
		if (Record.PurposeId == Id)
		{
			return &Record;
		}
	}
	return nullptr;
}

const FRouteRecord* FAccountableState::FindRoute(const FId& Id) const
{
	for (const FRouteRecord& Record : RouteList)
	{
		if (Record.RouteId == Id)
		{
			return &Record;
		}
	}
	return nullptr;
}

const FDecisionRecord* FAccountableState::FindDecision(const FId& Id) const
{
	for (const FDecisionRecord& Record : DecisionList)
	{
		if (Record.DecisionId == Id)
		{
			return &Record;
		}
	}
	return nullptr;
}

const FTaskContractRecord* FAccountableState::FindTask(const FId& Id) const
{
	for (const FTaskContractRecord& Record : TaskList)
	{
		if (Record.TaskId == Id)
		{
			return &Record;
		}
	}
	return nullptr;
}

const FAuthorityRecord* FAccountableState::FindAuthority(const FId& Id) const
{
	for (const FAuthorityRecord& Record : AuthorityList)
	{
		if (Record.AuthorityId == Id)
		{
			return &Record;
		}
	}
	return nullptr;
}

const FPurposeRecord* FAccountableState::CurrentPurpose() const
{
	for (int32 Index = PurposeList.Num() - 1; Index >= 0; --Index)
	{
		if (PurposeList[Index].Status != EPurposeStatus::Revised)
		{
			return &PurposeList[Index];
		}
	}
	return nullptr;
}

const FUnderstandingRecord* FAccountableState::PendingUnderstanding() const
{
	for (int32 Index = UnderstandingList.Num() - 1; Index >= 0; --Index)
	{
		if (UnderstandingList[Index].Judgement
			== EUnderstandingJudgement::Pending)
		{
			return &UnderstandingList[Index];
		}
	}
	return nullptr;
}

// ---- invariants ----------------------------------------------------

bool FAccountableState::IsAcyclic() const
{
	for (const TPair<FId, TArray<FId>>& Entry : Dependencies)
	{
		for (const FId& Parent : Entry.Value)
		{
			TSet<FId> Visiting;
			if (Reaches(Parent, Entry.Key, Visiting))
			{
				return false;
			}
		}
	}
	return true;
}

bool FAccountableState::EveryDerivedRecordHasProvenance(
	FString& OutOffender) const
{
	auto Check = [this, &OutOffender](const FId& Id) -> bool
	{
		const TArray<FId>* Parents = Dependencies.Find(Id);
		if (!Parents || Parents->Num() == 0)
		{
			OutOffender = Id;
			return false;
		}
		return true;
	};
	for (const FUnderstandingRecord& R : UnderstandingList)
	{
		if (!Check(R.UnderstandingId)) { return false; }
	}
	for (const FPurposeRecord& R : PurposeList)
	{
		if (!Check(R.PurposeId)) { return false; }
	}
	for (const FGapRecord& R : GapList)
	{
		if (!Check(R.GapId)) { return false; }
	}
	for (const FRouteRecord& R : RouteList)
	{
		if (!Check(R.RouteId)) { return false; }
	}
	for (const FDecisionRecord& R : DecisionList)
	{
		if (!Check(R.DecisionId)) { return false; }
	}
	for (const FTaskContractRecord& R : TaskList)
	{
		if (!Check(R.TaskId)) { return false; }
	}
	for (const FExecutorResultRecord& R : ResultList)
	{
		if (!Check(R.ResultId)) { return false; }
	}
	for (const FVerificationRecord& R : VerificationList)
	{
		if (!Check(R.VerificationId)) { return false; }
	}
	return true;
}

int32 FAccountableState::TotalRecords() const
{
	return ExpressionList.Num() + UnderstandingList.Num() + PurposeList.Num()
		+ GapList.Num() + RouteList.Num() + DecisionList.Num()
		+ TaskList.Num() + ResultList.Num() + VerificationList.Num()
		+ AuthorityList.Num() + TranscriptList.Num()
		+ StrokeList.Num();
}

// ---- persistence ---------------------------------------------------

bool FAccountableState::OpenHistory(const FString& FilePath,
                                    FString& OutError)
{
	CloseHistory();
	const FString Directory = FPaths::GetPath(FilePath);
	IFileManager::Get().MakeDirectory(*Directory, true);
	HistoryArchive = IFileManager::Get().CreateFileWriter(
		*FilePath, FILEWRITE_Append | FILEWRITE_AllowRead);
	if (!HistoryArchive)
	{
		OutError = FString::Printf(TEXT("cannot open history file %s"),
		                           *FilePath);
		return false;
	}
	HistoryFilePath = FilePath;
	return true;
}

void FAccountableState::CloseHistory()
{
	if (HistoryArchive)
	{
		HistoryArchive->Flush();
		HistoryArchive->Close();
		delete HistoryArchive;
		HistoryArchive = nullptr;
	}
}

bool FAccountableState::ReplayFrom(const FString& FilePath,
                                   FString& OutError)
{
	TArray<FString> Lines;
	if (!FFileHelper::LoadFileToStringArray(Lines, *FilePath))
	{
		OutError = FString::Printf(TEXT("cannot read history file %s"),
		                           *FilePath);
		return false;
	}
	// Replay writes nothing back to the file: it rebuilds state from it.
	bReplaying = true;
	int32 LineNumber = 0;
	bool bOk = true;
	for (const FString& Line : Lines)
	{
		++LineNumber;
		if (Line.TrimStartAndEnd().IsEmpty())
		{
			continue;
		}
		const FTCHARToUTF8 Utf8(*Line);
		TArray<uint8> Bytes;
		Bytes.Append(reinterpret_cast<const uint8*>(Utf8.Get()),
		             Utf8.Length());
		FString ParseError;
		const TSharedPtr<NexaCustody::FNexaJsonValue> Root =
			NexaCustody::ParseStrictJson(Bytes, ParseError);
		if (!Root.IsValid()
			|| Root->Type != NexaCustody::ENexaJsonType::Object)
		{
			// A partially replayed session is a DIFFERENT session, so a bad
			// line is a refusal, never a skip.
			OutError = FString::Printf(
				TEXT("history line %d is not readable: %s"), LineNumber,
				*ParseError);
			bOk = false;
			break;
		}
		FString Kind;
		Root->TryGetString(TEXT("record"), Kind);
		if (Kind == TEXT("expression"))
		{
			FExpressionRecord Record;
			Root->TryGetString(TEXT("id"), Record.ExpressionId);
			Root->TryGetString(TEXT("utc"), Record.Utc);
			Root->TryGetString(TEXT("author"), Record.Author);
			Root->TryGetString(TEXT("verbatim_words"), Record.VerbatimWords);
			Dependencies.Add(Record.ExpressionId, {});
			ExpressionList.Add(Record);
		}
		else if (Kind == TEXT("transcript"))
		{
			FTranscriptRecord Record;
			FString Speaker;
			Root->TryGetString(TEXT("id"), Record.TranscriptId);
			Root->TryGetString(TEXT("utc"), Record.Utc);
			Root->TryGetString(TEXT("speaker"), Speaker);
			Root->TryGetString(TEXT("text"), Record.Text);
			Root->TryGetString(TEXT("related"), Record.RelatedRecordId);
			Record.Speaker = Speaker == TEXT("HUMAN") ? ESpeaker::Human
			                                          : ESpeaker::Nexa;
			Dependencies.Add(Record.TranscriptId, {});
			TranscriptList.Add(Record);
		}
		// Reasoning records are replayed as transcript context in CP2; CP4
		// adds their full reconstruction once their producers exist. The
		// verbatim expressions and the conversation - what CP2 must prove
		// replays - are reconstructed exactly.
	}
	bReplaying = false;
	return bOk;
}

} // namespace NexaCore
