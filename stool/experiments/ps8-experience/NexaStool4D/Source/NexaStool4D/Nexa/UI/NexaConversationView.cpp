#include "Nexa/UI/NexaConversationView.h"

namespace NexaUI
{
	FString BuildAccountablePathSummary(
		const NexaCore::FAccountableState& State,
		const NexaCore::IEvidenceCatalog& Catalog,
		int32 LoopStageAsInt)
	{
		const NexaCore::FPurposeRecord* Purpose = State.CurrentPurpose();
		const FString PurposeState = Purpose ? TEXT("recorded") : TEXT("waiting");
		int32 HeldFacts = 0;
		int32 MissingFacts = 0;
		for (const NexaCore::FEvidenceHandle& Handle : Catalog.Handles())
		{
			Handle.IsUsable() ? ++HeldFacts : ++MissingFacts;
		}
		const FString RealityState = FString::Printf(
			TEXT("%d held, %d missing"), HeldFacts, MissingFacts);
		FString GapState = TEXT("waiting");
		if (State.Gaps().Num() > 0)
		{
			GapState = State.Gaps().Last().bEstablished
				? TEXT("established") : TEXT("not established");
		}
		const FString RouteState = State.Routes().Num() > 0
			? FString::Printf(TEXT("%d compared"), State.Routes().Num())
			: TEXT("waiting");
		FString AuthorityState = TEXT("not requested");
		if (State.Authorities().Num() > 0)
		{
			switch (State.Authorities().Last().State)
			{
			case NexaCore::EAuthorityState::Granted: AuthorityState = TEXT("granted"); break;
			case NexaCore::EAuthorityState::Refused: AuthorityState = TEXT("refused"); break;
			default: AuthorityState = TEXT("waiting"); break;
			}
		}
		const FString ActionState = State.Results().Num() > 0
			? TEXT("candidate returned")
			: State.Tasks().Num() > 0 ? TEXT("task recorded") : TEXT("not started");
		FString VerifyState = TEXT("not run");
		if (State.Verifications().Num() > 0)
		{
			switch (State.Verifications().Last().Verdict)
			{
			case NexaCore::EVerificationVerdict::Accepted: VerifyState = TEXT("accepted"); break;
			case NexaCore::EVerificationVerdict::CorrectionRequested: VerifyState = TEXT("correction needed"); break;
			case NexaCore::EVerificationVerdict::Rejected: VerifyState = TEXT("rejected"); break;
			default: VerifyState = TEXT("not run"); break;
			}
		}
		FString ReconcileState = TEXT("waiting");
		if (State.Decisions().Num() > 0
			&& State.Decisions().Last().Verdict == NexaCore::EDecisionVerdict::Held)
		{
			ReconcileState = TEXT("HOLD");
		}
		else if (State.Verifications().Num() > 0
			&& State.Verifications().Last().Verdict == NexaCore::EVerificationVerdict::Accepted)
		{
			ReconcileState = TEXT("awaiting human acceptance");
		}
		// ELoopStage values are passed as an int to keep this view model
		// independent of the loop engine header. Concluded (7) currently has
		// no append-only reconciliation record kind. Say that gap instead of
		// making the transient stage look like accountable history.
		if (LoopStageAsInt == 7)
		{
			ReconcileState =
				TEXT("proposal written; reconciliation record missing");
		}
		else if (LoopStageAsInt == 8)
		{
			ReconcileState = TEXT("HOLD");
		}

		return FString::Printf(
			TEXT("PURPOSE %s  →  REALITY %s  →  GAP %s  →  ROUTES %s\n"
			     "AUTHORITY %s  →  ACTION %s  →  VERIFY %s  →  RECONCILE %s"),
			*PurposeState, *RealityState, *GapState, *RouteState,
			*AuthorityState, *ActionState, *VerifyState, *ReconcileState);
	}


namespace
{
	void Add(TArray<FConversationLine>& Lines, ELineRole Role,
	         const FString& Text)
	{
		FConversationLine Line;
		Line.Role = Role;
		Line.Text = Text;
		Lines.Add(Line);
	}
}

TArray<FConversationLine> BuildPurposePanel(
	const NexaCore::FAccountableState& State)
{
	TArray<FConversationLine> Lines;
	Add(Lines, ELineRole::Header, TEXT("WHAT NEXA HOLDS AS YOUR PURPOSE"));

	const NexaCore::FPurposeRecord* Purpose = State.CurrentPurpose();
	if (!Purpose)
	{
		Add(Lines, ELineRole::PurposeLabel,
		    TEXT("  nothing yet - I have not been told what you want"));
		return Lines;
	}
	Add(Lines, ELineRole::PurposeLabel,
	    FString::Printf(TEXT("  %s"), *Purpose->OutcomeStatement));
	Add(Lines, ELineRole::AssumedLabel,
	    FString::Printf(TEXT("  status: %s"),
	                    NexaCore::PurposeStatusName(Purpose->Status)));

	for (const FString& Constraint : Purpose->Constraints)
	{
		Add(Lines, ELineRole::AssumedLabel,
		    FString::Printf(TEXT("  constraint I must not break: %s"),
		                    *Constraint));
	}
	// Standing goals are shown because the contract requires that a later
	// instruction cannot silently drop an earlier one. If one disappears
	// from this list, that is a visible failure.
	for (const FString& Goal : Purpose->StandingGoals)
	{
		Add(Lines, ELineRole::AssumedLabel,
		    FString::Printf(TEXT("  standing goal: %s"), *Goal));
	}

	// The human's own words, never replaced by NEXA's paraphrase of them.
	if (State.Expressions().Num() > 0)
	{
		Add(Lines, ELineRole::Divider, TEXT(""));
		Add(Lines, ELineRole::Header, TEXT("YOUR OWN WORDS, KEPT AS TYPED"));
		for (const NexaCore::FExpressionRecord& Expression
		     : State.Expressions())
		{
			Add(Lines, ELineRole::HumanSpeech,
			    FString::Printf(TEXT("  [%s] \"%s\""),
			                    *Expression.ExpressionId,
			                    *Expression.VerbatimWords));
		}
	}
	return Lines;
}

TArray<FConversationLine> BuildEvidencePanel(
	const NexaCore::IEvidenceCatalog& Catalog)
{
	TArray<FConversationLine> Lines;
	Add(Lines, ELineRole::Header, TEXT("WHAT I CAN AND CANNOT LOOK UP"));
	Add(Lines, ELineRole::AssumedLabel,
	    FString::Printf(TEXT("  %s"), *Catalog.DomainDescription()));

	for (const NexaCore::FEvidenceHandle& Handle : Catalog.Handles())
	{
		if (Handle.Standing == NexaCore::EEvidenceStanding::Absent)
		{
			// Named absences are the most useful thing on this panel: they
			// are what makes an honest information request or HOLD possible.
			Add(Lines, ELineRole::OpenQuestion,
			    FString::Printf(TEXT("  MISSING  %s - %s"),
			                    *Handle.HumanName, *Handle.SourceNote));
		}
		else if (Handle.bNumeric)
		{
			Add(Lines, ELineRole::AssumedLabel,
			    FString::Printf(TEXT("  %-8s %s = %.3f %s"),
			                    NexaCore::EvidenceStandingName(
				                    Handle.Standing),
			                    *Handle.HumanName, Handle.Value,
			                    *Handle.Unit));
		}
	}
	return Lines;
}

FConversationViewModel BuildConversationView(
	const NexaCore::FAccountableState& State,
	const NexaCore::IEvidenceCatalog& Catalog, const FString& TypingBuffer,
	bool bTypingActive, int32 StageAsInt, int32 LoopStageAsInt,
	int32 TranscriptTail)
{
	FConversationViewModel Model;
	Model.bTyping = bTypingActive;
	Model.TypedText = bTypingActive
		? FString::Printf(TEXT("> %s_"), *TypingBuffer)
		: FString();

	Add(Model.Lines, ELineRole::Header,
	    TEXT("NEXA - CONVERSATION (proposals only; the baseline is never "
	         "modified)"));

	// the conversation itself, most recent TranscriptTail lines
	const TArray<NexaCore::FTranscriptRecord>& Transcript =
		State.Transcript();
	const int32 First = FMath::Max(0, Transcript.Num() - TranscriptTail);
	for (int32 Index = First; Index < Transcript.Num(); ++Index)
	{
		const NexaCore::FTranscriptRecord& Record = Transcript[Index];
		const bool bHuman = Record.Speaker == NexaCore::ESpeaker::Human;
		Add(Model.Lines,
		    bHuman ? ELineRole::HumanSpeech : ELineRole::NexaSpeech,
		    FString::Printf(TEXT("%s %s"),
		                    bHuman ? TEXT("YOU :") : TEXT("NEXA:"),
		                    *Record.Text));
	}

	Add(Model.Lines, ELineRole::Divider, TEXT(""));
	Model.Lines.Append(BuildPurposePanel(State));
	Add(Model.Lines, ELineRole::Divider, TEXT(""));
	Model.Lines.Append(BuildEvidencePanel(Catalog));

	// The loop stages where the HUMAN holds the open question outrank the
	// conversation hint. The int values mirror NexaCore::ELoopStage.
	switch (LoopStageAsInt)
	{
	case 2: // AwaitingAuthority
		Model.StageHint = TEXT("F7 grant permission  ·  F8 refuse it. "
		                       "Nothing is written until you decide.");
		return Model;
	case 3: // InFlight
		Model.StageHint = TEXT("The executor is working inside its bounded "
		                       "workspace. I will check the result before "
		                       "you see it.");
		return Model;
	case 4: // Verifying
		Model.StageHint = TEXT("The executor finished. NEXA is verifying "
		                       "the result independently.");
		return Model;
	case 5: // AwaitingAcceptance
		Model.StageHint = TEXT("F7 accept the verified result into proposal "
		                       "state  ·  F8 reject it.");
		return Model;
	case 6: // AwaitingCorrection
		Model.StageHint = TEXT("The result failed my checks. F7 order a "
		                       "corrected attempt  ·  F8 reject and stop.");
		return Model;
	default:
		break;
	}

	// what the human can do now. Stage is passed as an int so this file need
	// not include the subsystem header and stay UObject-free.
	switch (StageAsInt)
	{
	case 0:
		Model.StageHint = TEXT("N to talk to me, then type and press Enter.");
		break;
	case 1:
		Model.StageHint = TEXT("F5 accept  ·  F6 cannot tell yet  ·  "
		                       "N to type a correction");
		break;
	case 2:
		Model.StageHint = TEXT("N to type your answer, then Enter.  "
		                       "F6 if you cannot tell yet.");
		break;
	case 3:
		Model.StageHint = TEXT("Purpose is recorded. N to tell me something "
		                       "further.");
		break;
	case 4:
		Model.StageHint = TEXT("Recorded as UNRESOLVED - I will propose "
		                       "nothing. N to tell me more.");
		break;
	default:
		Model.StageHint = TEXT("N to talk to me.");
		break;
	}
	return Model;
}

} // namespace NexaUI
