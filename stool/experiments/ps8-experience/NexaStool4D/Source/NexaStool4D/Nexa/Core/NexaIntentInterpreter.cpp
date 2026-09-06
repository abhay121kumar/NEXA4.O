#include "Nexa/Core/NexaIntentInterpreter.h"

namespace NexaCore
{

namespace
{
	// Language-level cue words. These are about the SHAPE of a request and
	// carry no domain meaning - no stool, seat, bench or person appears here.
	struct FCue
	{
		const TCHAR* Word;
		EIntentClass Class;
	};

	const FCue Cues[] = {
		{ TEXT("does not work"),  EIntentClass::Improve },
		{ TEXT("doesn't work"),   EIntentClass::Improve },
		{ TEXT("not work"),       EIntentClass::Improve },
		{ TEXT("too "),           EIntentClass::Improve },
		{ TEXT("fix"),            EIntentClass::Improve },
		{ TEXT("improve"),        EIntentClass::Improve },
		{ TEXT("better"),         EIntentClass::Improve },
		{ TEXT("correct"),        EIntentClass::Improve },
		{ TEXT("uncomfortable"),  EIntentClass::Improve },
		{ TEXT("problem"),        EIntentClass::Improve },
		{ TEXT("is it ok"),       EIntentClass::Evaluate },
		{ TEXT("does it work"),   EIntentClass::Evaluate },
		{ TEXT("will it work"),   EIntentClass::Evaluate },
		{ TEXT("check if"),       EIntentClass::Evaluate },
		{ TEXT("suitable"),       EIntentClass::Evaluate },
		{ TEXT("why"),            EIntentClass::Explain },
		{ TEXT("explain"),        EIntentClass::Explain },
		{ TEXT("show me"),        EIntentClass::Explain },
		{ TEXT("how does"),       EIntentClass::Explain },
		{ TEXT("find out"),       EIntentClass::Investigate },
		{ TEXT("investigate"),    EIntentClass::Investigate },
		{ TEXT("look into"),      EIntentClass::Investigate },
		{ TEXT("find the best"),  EIntentClass::Improve },
		{ TEXT("too high"),       EIntentClass::Improve },
		{ TEXT("too low"),        EIntentClass::Improve },
		{ TEXT("too short"),      EIntentClass::Improve },
		{ TEXT("too tall"),       EIntentClass::Improve },
		// "right for", "work for", "ok for": a live run showed the cue list
		// missed the most ordinary way of asking whether something suits
		// somebody, and the interpreter honestly reported UNCLEAR rather
		// than guessing. Reporting it was correct; staying that narrow was
		// not.
		{ TEXT("right for"),      EIntentClass::Evaluate },
		{ TEXT("work for"),       EIntentClass::Evaluate },
		{ TEXT("ok for"),         EIntentClass::Evaluate },
		{ TEXT("okay for"),       EIntentClass::Evaluate },
		{ TEXT("suitable for"),   EIntentClass::Evaluate },
		{ TEXT("comfortable for"),EIntentClass::Evaluate },
	};

	// CHECKPOINT E cue sets. These are LANGUAGE shapes, not domain words:
	// asking for a fact, asking what exists, and asking for a change.
	//
	// Question cues come FIRST in classification, because "what is the
	// length of the stool" is a question about a held fact, not a request
	// to change anything - the owner's live failure was this whole class
	// falling through to UNCLEAR.
	const TCHAR* QuestionCues[] = {
		TEXT("what is"), TEXT("what's"), TEXT("what are"), TEXT("whats"),
		TEXT("how high"), TEXT("how tall"), TEXT("how long"),
		TEXT("how wide"), TEXT("how big"), TEXT("how much"),
		TEXT("how many"), TEXT("how heavy"), TEXT("how far"),
		TEXT("want to know"), TEXT("tell me"), TEXT("do you know"),
		TEXT("can you tell"), TEXT("which is"), TEXT("value of"),
		TEXT("give me the"), TEXT("i need to know"),
	};

	// "This / that / it": the human is pointing rather than naming. A
	// demonstrative plus a question is an EXPLAIN request about whatever is
	// selected in the view.
	const TCHAR* DemonstrativeCues[] = {
		TEXT("this"), TEXT("that"), TEXT("these"), TEXT("those"),
		TEXT("it"), TEXT("here"), TEXT("selected"), TEXT("pointing"),
		TEXT("highlighted"), TEXT("clicked"),
	};

	// Asking for the identity or meaning of a thing.
	const TCHAR* ExplainCues[] = {
		TEXT("what is"), TEXT("what's"), TEXT("whats"), TEXT("what are"),
		TEXT("explain"), TEXT("tell me about"), TEXT("what am i looking"),
		TEXT("what does"), TEXT("who is"), TEXT("what part"),
		TEXT("which part"), TEXT("name of"), TEXT("called"),
	};

	// Asking what exists at all - answered with an inventory.
	const TCHAR* InventoryCues[] = {
		TEXT("what can you"), TEXT("what do you know"),
		TEXT("what do you have"), TEXT("what is there"),
		TEXT("what parts"), TEXT("which parts"), TEXT("list"),
		TEXT("what are the parts"), TEXT("what else"),
		TEXT("everything you"), TEXT("what data"),
	};

	// Size/dimension words: a question carrying one of these is asking
	// about a MEASUREMENT even when it does not name which.
	const TCHAR* DimensionCues[] = {
		TEXT("length"), TEXT("size"), TEXT("height"), TEXT("width"),
		TEXT("depth"), TEXT("radius"), TEXT("diameter"), TEXT("tall"),
		TEXT("long"), TEXT("wide"), TEXT("dimension"), TEXT("measure"),
		TEXT("measurement"), TEXT("big"), TEXT("how high"),
	};

	// Changes this application has NO verified capability for. Naming them
	// explicitly is what lets NEXA say "I understood, and I am holding"
	// instead of "your words meant nothing to me".
	struct FUnsupported
	{
		const TCHAR* Word;
		const TCHAR* Capability;
	};
	const FUnsupported UnsupportedCues[] = {
		{ TEXT("colour"),  TEXT("changing the colour of anything") },
		{ TEXT("color"),   TEXT("changing the colour of anything") },
		{ TEXT("paint"),   TEXT("changing the colour of anything") },
		{ TEXT("blue"),    TEXT("changing the colour of anything") },
		{ TEXT("red"),     TEXT("changing the colour of anything") },
		{ TEXT("green"),   TEXT("changing the colour of anything") },
		{ TEXT("bigger"),  TEXT("changing the size of geometry") },
		{ TEXT("smaller"), TEXT("changing the size of geometry") },
		{ TEXT("scale"),   TEXT("changing the size of geometry") },
		{ TEXT("resize"),  TEXT("changing the size of geometry") },
		{ TEXT("move"),    TEXT("moving anything in the scene") },
		{ TEXT("rotate"),  TEXT("rotating anything in the scene") },
		{ TEXT("font"),    TEXT("changing text size or styling") },
		{ TEXT("text bigger"), TEXT("changing text size or styling") },
		{ TEXT("delete"),  TEXT("deleting anything") },
		{ TEXT("remove"),  TEXT("removing parts of the article") },
	};

	// CAPABILITY F.2 cue sets: directing a change, and undoing one.
	const TCHAR* DirectedVerbs[] = {
		TEXT("set"), TEXT("raise"), TEXT("lower"), TEXT("change"),
		TEXT("put"), TEXT("adjust"), TEXT("increase"), TEXT("decrease"),
		TEXT("make it"), TEXT("bring it"), TEXT("drop it"),
		TEXT("lift it"), TEXT("move it to"),
		// live failure: "make the footring a bit higher" - the verb was
		// "make <thing> higher", not "make it"; the comparatives are
		// change-words too
		TEXT("make"), TEXT("higher"), TEXT("taller"), TEXT("shorter"),
	};
	const TCHAR* UndoCues[] = {
		TEXT("undo"), TEXT("revert"), TEXT("go back"),
		TEXT("take it back"), TEXT("previous value"),
	};
	const TCHAR* RedoCues[] = {
		TEXT("redo"), TEXT("do it again"), TEXT("restore that"),
	};
	const TCHAR* VagueAmountCues[] = {
		TEXT("a bit"), TEXT("a little"), TEXT("slightly"),
		TEXT("somewhat"), TEXT("little bit"), TEXT("a touch"),
	};

	// Parses "<number> [unit]". Units are physics, not domain: mm, cm, m.
	// A number WITHOUT a unit takes the fallback unit the caller supplies
	// (the target's own), and the caller says that assumption aloud.
	bool ParseAmount(const TArray<FString>& Words, int32 StartIndex,
	                 const FString& FallbackUnit, double& OutMetres,
	                 bool& bOutHadUnit)
	{
		for (int32 Index = StartIndex; Index < Words.Num(); ++Index)
		{
			const FString& Word = Words[Index];
			if (Word.IsEmpty()
				|| !(FChar::IsDigit(Word[0]) || Word[0] == TEXT('.')))
			{
				continue;
			}
			const double Value = FCString::Atod(*Word);
			FString Unit = FallbackUnit;
			bOutHadUnit = false;
			// the unit may be glued ("310mm") or the next word
			FString Tail;
			for (const TCHAR Character : Word)
			{
				if (FChar::IsAlpha(Character))
				{
					Tail.AppendChar(Character);
				}
			}
			if (!Tail.IsEmpty())
			{
				Unit = Tail;
				bOutHadUnit = true;
			}
			else if (Index + 1 < Words.Num())
			{
				const FString& Next = Words[Index + 1];
				if (Next == TEXT("mm") || Next == TEXT("millimetres")
					|| Next == TEXT("millimeters") || Next == TEXT("cm")
					|| Next == TEXT("centimetres")
					|| Next == TEXT("centimeters") || Next == TEXT("m")
					|| Next == TEXT("metres") || Next == TEXT("meters")
					|| Next == TEXT("meter") || Next == TEXT("metre"))
				{
					Unit = Next;
					bOutHadUnit = true;
				}
			}
			if (Unit == TEXT("mm") || Unit.StartsWith(TEXT("milli")))
			{
				OutMetres = Value / 1000.0;
			}
			else if (Unit == TEXT("cm") || Unit.StartsWith(TEXT("centi")))
			{
				OutMetres = Value / 100.0;
			}
			else
			{
				OutMetres = Value;   // metres, or the target's own unit
			}
			return true;
		}
		return false;
	}

	// Cues that introduce something the human wants PROTECTED. Everything
	// after one of these is a constraint, not part of the goal.
	const TCHAR* ProtectCues[] = {
		TEXT("without making"), TEXT("without worsening"),
		TEXT("without breaking"), TEXT("but keep"), TEXT("but do not"),
		TEXT("but don't"), TEXT("as long as"), TEXT("provided that"),
		TEXT("while keeping"), TEXT("without losing"),
	};

	// Words carrying no interpretive weight; not reported as unmapped.
	const TCHAR* Stopwords[] = {
		TEXT("the"), TEXT("a"), TEXT("an"), TEXT("this"), TEXT("that"),
		TEXT("is"), TEXT("are"), TEXT("was"), TEXT("be"), TEXT("for"),
		TEXT("to"), TEXT("of"), TEXT("at"), TEXT("in"), TEXT("on"),
		TEXT("it"), TEXT("and"), TEXT("or"), TEXT("with"), TEXT("i"),
		TEXT("we"), TEXT("you"), TEXT("my"), TEXT("our"), TEXT("me"),
		TEXT("do"), TEXT("does"), TEXT("not"), TEXT("no"), TEXT("but"),
		TEXT("if"), TEXT("can"), TEXT("could"), TEXT("should"),
		TEXT("would"), TEXT("please"), TEXT("make"), TEXT("find"),
		TEXT("best"), TEXT("without"), TEXT("worse"), TEXT("any"),
		TEXT("some"), TEXT("more"), TEXT("less"), TEXT("very"),
		TEXT("too"), TEXT("so"), TEXT("then"), TEXT("when"), TEXT("what"),
	};

	bool IsStopword(const FString& Word)
	{
		for (const TCHAR* Stop : Stopwords)
		{
			if (Word.Equals(Stop, ESearchCase::IgnoreCase))
			{
				return true;
			}
		}
		return false;
	}

	FString StripPunctuation(const FString& Word)
	{
		FString Out;
		for (const TCHAR Character : Word)
		{
			if (FChar::IsAlnum(Character) || Character == TEXT('-'))
			{
				Out.AppendChar(FChar::ToLower(Character));
			}
		}
		return Out;
	}
}

const TCHAR* IntentClassName(EIntentClass Class)
{
	switch (Class)
	{
	case EIntentClass::Question:   return TEXT("QUESTION");
	case EIntentClass::ExplainSubject:
		return TEXT("EXPLAIN_SUBJECT");
	case EIntentClass::DirectedChange:
		return TEXT("DIRECTED_CHANGE");
	case EIntentClass::UndoChange:  return TEXT("UNDO");
	case EIntentClass::RedoChange:  return TEXT("REDO");
	case EIntentClass::Inventory:  return TEXT("INVENTORY");
	case EIntentClass::UnsupportedChange:
		return TEXT("UNSUPPORTED_CAPABILITY");
	case EIntentClass::Unclear:     return TEXT("UNCLEAR");
	case EIntentClass::Evaluate:    return TEXT("EVALUATE");
	case EIntentClass::Improve:     return TEXT("IMPROVE");
	case EIntentClass::Protect:     return TEXT("PROTECT");
	case EIntentClass::Explain:     return TEXT("EXPLAIN");
	case EIntentClass::Investigate: return TEXT("INVESTIGATE");
	default:                        return TEXT("UNKNOWN");
	}
}

bool ExtractProtectClause(const FString& Words, FString& OutClause)
{
	const FString Lower = Words.ToLower();
	int32 Best = INDEX_NONE;
	for (const TCHAR* Cue : ProtectCues)
	{
		const int32 Index = Lower.Find(Cue, ESearchCase::IgnoreCase);
		if (Index != INDEX_NONE && (Best == INDEX_NONE || Index < Best))
		{
			Best = Index;
		}
	}
	if (Best == INDEX_NONE)
	{
		return false;
	}
	// The human's OWN words are returned, not a lower-cased copy, and the
	// clause STOPS at the end of its sentence. Running to the end of the
	// whole conversation swallowed the next utterance into the constraint,
	// which a live run showed producing a constraint containing an unrelated
	// later sentence.
	FString Clause = Words.Mid(Best);
	int32 End = INDEX_NONE;
	const TCHAR Terminators[] = { TEXT('.'), TEXT('!'), TEXT('?') };
	for (const TCHAR Terminator : Terminators)
	{
		int32 At = INDEX_NONE;
		if (Clause.FindChar(Terminator, At)
			&& (End == INDEX_NONE || At < End))
		{
			End = At;
		}
	}
	if (End != INDEX_NONE)
	{
		Clause = Clause.Left(End + 1);
	}
	OutClause = Clause.TrimStartAndEnd();
	return true;
}

const TCHAR* InterpretationStandingName(EInterpretationStanding Standing)
{
	switch (Standing)
	{
	case EInterpretationStanding::Confident: return TEXT("CONFIDENT");
	case EInterpretationStanding::Tentative: return TEXT("TENTATIVE");
	case EInterpretationStanding::Refused:   return TEXT("REFUSED");
	default:                                 return TEXT("UNKNOWN");
	}
}

FInterpretation FStructuralInterpreter::Interpret(
	const FInterpretationRequest& Request,
	const IEvidenceCatalog& Catalog) const
{
	const FExpressionRecord& Expression = Request.Expression;
	const TArray<FString>& EarlierWords = Request.EarlierWords;
	FInterpretation Result;

	// The whole conversation is read, earliest first, with the newest
	// utterance last. The intent usually lives in what was said FIRST and
	// the clarifying detail in what came later, so both have to be present
	// or the reading collapses to whichever sentence happened to be last.
	FString Conversation;
	for (const FString& Earlier : EarlierWords)
	{
		Conversation += Earlier + TEXT(" ");
	}
	Conversation += Expression.VerbatimWords;

	const FString Lower = Conversation.ToLower();
	// THE NEWEST UTTERANCE, on its own. A live failure made this necessary:
	// an earlier sentence in the conversation contained a size word, so a
	// later "what is this?" was classed as a size question and answered
	// with four numbers instead of explaining the thing. Old words must not
	// outvote new ones.
	//
	// The rule, and it keeps BOTH earlier fixes intact:
	//   - classify and resolve targets from the NEWEST words;
	//   - fall back to the whole conversation only when the newest words
	//     alone say nothing (which is what rescued the case where the human
	//     answers a follow-up question and the original request would
	//     otherwise be lost).
	const FString NewestLower = Expression.VerbatimWords.ToLower();

	// ---- 1. the protect clause, before anything else ----------------
	// Taken first so the words inside it are not mistaken for the goal.
	// Scanned over the WHOLE conversation on purpose: a constraint stated
	// once stands until the human withdraws it.
	FString GoalText = NewestLower;
	FString Clause;
	if (ExtractProtectClause(Conversation, Clause))
	{
		Result.bHasProtectClause = true;
		Result.ProtectClause = Clause;
		const int32 Index = GoalText.Find(Clause.ToLower(),
		                                  ESearchCase::IgnoreCase);
		if (Index != INDEX_NONE)
		{
			GoalText = GoalText.Left(Index);
		}
	}

	// ---- 2. intent class from cue words ----------------------------
	// ORDER MATTERS, and this is the routing rule of checkpoint E:
	//   an UNSUPPORTED change is named first (understood, then held);
	//   then an INVENTORY request;
	//   then a QUESTION about a held fact;
	//   only then the evaluate/improve cues that drive the purpose loop.
	// The owner's live sentence ("i want to know what is the length of
	// stool") is a question, and used to fall through everything to
	// UNCLEAR.
	// WORD-BOUNDARY cue matching, through the one shared rule. A live run
	// proved why: "treat the bench as declared" contains the letters of
	// "red", and a substring test turned a clarification into a request to
	// repaint something.
	const FString PaddedGoal = NormaliseForWordMatch(GoalText);
	auto ContainsAny = [&PaddedGoal](const TCHAR* const* Table, int32 Count)
	{
		for (int32 Index = 0; Index < Count; ++Index)
		{
			if (ContainsWholeTerm(PaddedGoal, Table[Index]))
			{
				return true;
			}
		}
		return false;
	};

	// undo/redo outrank everything: "undo" alone is the whole sentence
	if (ContainsAny(UndoCues, UE_ARRAY_COUNT(UndoCues)))
	{
		Result.Primary = EIntentClass::UndoChange;
	}
	else if (ContainsAny(RedoCues, UE_ARRAY_COUNT(RedoCues)))
	{
		Result.Primary = EIntentClass::RedoChange;
	}

	if (Result.Primary == EIntentClass::Unclear)
	{
		// A change VERB with an explicit AMOUNT is a QUANTITY instruction;
		// a colour or size word in the same sentence is then a DESCRIPTOR
		// of the part, not the request. Live failure (owner, 2026-09-03):
		// "increase the stool height means the black part in color that
		// inc. by 1mm" was answered as a colour-change hold because the
		// word "color" claimed the sentence. Only when no amount is given
		// can an unsupported cue claim it.
		bool bQuantityInstruction = false;
		if (ContainsAny(DirectedVerbs, UE_ARRAY_COUNT(DirectedVerbs)))
		{
			TArray<FString> AmountWords;
			FString Cleaned;
			for (const TCHAR Character : GoalText)
			{
				Cleaned.AppendChar(
					FChar::IsAlnum(Character) || Character == TEXT('.')
						? Character : TEXT(' '));
			}
			Cleaned.ParseIntoArrayWS(AmountWords);
			double Metres = 0.0;
			bool bHadUnit = false;
			bQuantityInstruction = ParseAmount(AmountWords, 0, TEXT("m"),
			                                   Metres, bHadUnit);
		}
		// ... and it must not be a QUESTION. Owner live failure
		// 2026-09-05: "i have circle with blue what is this specific
		// name ?" was answered as a colour-change hold, because the cue
		// scan runs before the question classification and that
		// classification is skipped once UnsupportedChange is set. The
		// owner said "blue" to describe the stroke THEY had drawn.
		//
		// This is the same class as the 2026-09-03 failure ("the black
		// part in color"); that fix only protected sentences with a
		// change verb AND an amount, so a question was still exposed.
		// The rule the first fix should have stated: a colour or size
		// word only makes a sentence a colour-or-size REQUEST if the
		// sentence is asking for a change at all. In a question it is a
		// descriptor.
		//
		// The test is an explicit ASKING CUE, not a question mark: "can
		// you make the seat blue?" ends in '?' and is still a colour
		// request, and it must still be held honestly.
		const bool bAsksSomething =
			ContainsAny(QuestionCues, UE_ARRAY_COUNT(QuestionCues))
			|| ContainsAny(ExplainCues, UE_ARRAY_COUNT(ExplainCues))
			|| ContainsAny(InventoryCues, UE_ARRAY_COUNT(InventoryCues));
		if (!bQuantityInstruction && !bAsksSomething)
		{
			for (const FUnsupported& Cue : UnsupportedCues)
			{
				if (ContainsWholeTerm(PaddedGoal, Cue.Word))
				{
					Result.Primary = EIntentClass::UnsupportedChange;
					Result.UnsupportedCapability = Cue.Capability;
					break;
				}
			}
		}
	}

	// DIRECTED CHANGE (capability F.2): a change verb aimed at an
	// adjustable quantity, with the human's own amount. Newest words only.
	if (Result.Primary == EIntentClass::Unclear
		&& ContainsAny(DirectedVerbs, UE_ARRAY_COUNT(DirectedVerbs)))
	{
		// the verb is the INSTRUCTION, never the target: "raise it" must
		// not match a handle whose vocabulary happens to contain "raise"
		// (live failure: "raise it by 2 cm" landed on the seat-travel
		// absence). Target resolution sees the words minus the verbs.
		FString TargetText =
			FString(TEXT(" ")) + NormaliseForWordMatch(NewestLower)
			+ TEXT(" ");
		for (const TCHAR* Verb : DirectedVerbs)
		{
			TargetText.ReplaceInline(
				*(FString(TEXT(" ")) + Verb + TEXT(" ")), TEXT(" "));
		}
		const FEvidenceHandle* Adjustable = nullptr;
		const FEvidenceHandle* NonAdjustable = nullptr;
		for (const FEvidenceHandle* Handle
		     : Catalog.MatchByText(TargetText))
		{
			if (Handle->bAdjustable && !Adjustable)
			{
				Adjustable = Handle;
			}
			else if (!Handle->bAdjustable && !NonAdjustable)
			{
				NonAdjustable = Handle;
			}
		}
		// "make it 0.31": with exactly ONE adjustable in the whole domain,
		// "it" can only mean that one - said aloud as an assumption
		bool bAssumedOnlyAdjustable = false;
		if (!Adjustable && !NonAdjustable)
		{
			const FEvidenceHandle* Only = nullptr;
			int32 AdjustableCount = 0;
			for (const FEvidenceHandle& Handle : Catalog.Handles())
			{
				if (Handle.bAdjustable)
				{
					++AdjustableCount;
					Only = &Handle;
				}
			}
			if (AdjustableCount == 1)
			{
				Adjustable = Only;
				bAssumedOnlyAdjustable = true;
			}
		}

		if (NonAdjustable && !Adjustable)
		{
			// a change directed at something that cannot be adjusted:
			// answered honestly with the reason, never attempted
			Result.Primary = EIntentClass::DirectedChange;
			Result.DirectedTargetId = NonAdjustable->EvidenceId;
			Result.DirectedTargetName = NonAdjustable->HumanName;
			Result.NotAdjustableReason = FString::Printf(
				TEXT("%s is not an adjustable quantity here%s"),
				*NonAdjustable->HumanName,
				NonAdjustable->Standing == EEvidenceStanding::Absent
					? *FString::Printf(TEXT(" - %s"),
					                   *NonAdjustable->SourceNote)
					: TEXT(""));
		}
		else if (Adjustable)
		{
			Result.Primary = EIntentClass::DirectedChange;
			Result.DirectedTargetId = Adjustable->EvidenceId;
			Result.DirectedTargetName = Adjustable->HumanName;
			if (bAssumedOnlyAdjustable)
			{
				Result.Assumptions.Add(FString::Printf(
					TEXT("you did not name the quantity; %s is the only "
					     "adjustable one here, so I take you to mean it"),
					*Adjustable->HumanName));
			}
			if (ContainsAny(VagueAmountCues,
			                UE_ARRAY_COUNT(VagueAmountCues)))
			{
				Result.bVagueAmount = true;
			}
			else
			{
				TArray<FString> GoalWords;
				FString CleanedGoal;
				for (const TCHAR Character : GoalText)
				{
					CleanedGoal.AppendChar(
						FChar::IsAlnum(Character)
							|| Character == TEXT('.')
						? Character : TEXT(' '));
				}
				CleanedGoal.ParseIntoArrayWS(GoalWords);
				double Metres = 0.0;
				bool bHadUnit = false;
				if (ParseAmount(GoalWords, 0, Adjustable->Unit, Metres,
				                bHadUnit))
				{
					const bool bDelta =
						ContainsWholeTerm(PaddedGoal, TEXT("by"))
						|| ContainsWholeTerm(PaddedGoal, TEXT("more"))
						|| ContainsWholeTerm(PaddedGoal, TEXT("less"));
					const bool bDown =
						ContainsWholeTerm(PaddedGoal, TEXT("lower"))
						|| ContainsWholeTerm(PaddedGoal, TEXT("down"))
						|| ContainsWholeTerm(PaddedGoal, TEXT("decrease"))
						|| ContainsWholeTerm(PaddedGoal, TEXT("drop"));
					if (bDelta)
					{
						Result.bDirectedDelta = true;
						Result.DirectedDeltaM = bDown ? -Metres : Metres;
					}
					else
					{
						Result.bDirectedValueSet = true;
						Result.DirectedValueM = Metres;
					}
					if (!bHadUnit)
					{
						Result.Assumptions.Add(FString::Printf(
							TEXT("no unit was given; I take %s, because "
							     "that is the unit %s is measured in"),
							*Adjustable->Unit, *Adjustable->HumanName));
					}
				}
				else
				{
					// a direction with no amount is vague too
					Result.bVagueAmount = true;
				}
			}
		}
	}
	Result.bAsksDimension =
		ContainsAny(DimensionCues, UE_ARRAY_COUNT(DimensionCues));
	// WHICH dimension, in the human's own word. Live failure 2026-09-05:
	// the owner asked to "increase the width of seat by 1.0mm" and NEXA
	// answered about seat HEIGHT, because word matching maps "seat" to
	// the one seat quantity it holds and the dimension word was thrown
	// away. Answering about a different dimension than the one asked
	// about is not a small imprecision - it is answering a different
	// question while appearing to answer this one.
	{
		const TCHAR* GeometryDimensions[] = {
			TEXT("width"), TEXT("depth"), TEXT("radius"),
			TEXT("diameter"), TEXT("length"), TEXT("size"),
			TEXT("thickness"), TEXT("wide"), TEXT("deep") };
		for (const TCHAR* Word : GeometryDimensions)
		{
			if (ContainsWholeTerm(PaddedGoal, Word))
			{
				Result.RequestedDimensionWord = Word;
				break;
			}
		}
	}

	// which visible things the words name - whole-word matched, so
	// "seating" can never resolve to the term "seat"
	if (Request.Subjects)
	{
		// the newest words only: "what is this" must not inherit a thing
		// named three sentences ago
		Result.ReferencedSubjects =
			Request.Subjects->MatchSubjectsByText(NewestLower);
	}
	// "wrong / no / I meant": the human is correcting NEXA's last reading.
	// A live failure repeated the same wrong answer twice because the old
	// sentence still matched; a correction has to be able to win.
	const TCHAR* CorrectionCues[] = {
		TEXT("wrong"), TEXT("not that"), TEXT("no i"), TEXT("i meant"),
		TEXT("i asked"), TEXT("i said"), TEXT("instead"),
		TEXT("that is not"), TEXT("thats not"),
	};
	Result.bCorrectsPreviousReading =
		ContainsAny(CorrectionCues, UE_ARRAY_COUNT(CorrectionCues));

	const bool bDemonstrative =
		ContainsAny(DemonstrativeCues, UE_ARRAY_COUNT(DemonstrativeCues));
	const bool bAsksIdentity =
		ContainsAny(ExplainCues, UE_ARRAY_COUNT(ExplainCues));

	if (Result.Primary != EIntentClass::UnsupportedChange)
	{
		// EXPLAIN comes before the value question, and ONLY when no size
		// word is present: "what is this" explains a thing, while "how tall
		// is the seat" is still a request for a number. That guard is what
		// keeps the two capabilities from stealing each other's sentences.
		const bool bWantsIdentity =
			bAsksIdentity && !Result.bAsksDimension
			&& (bDemonstrative || Result.ReferencedSubjects.Num() > 0);
		if (bWantsIdentity)
		{
			Result.Primary = EIntentClass::ExplainSubject;
			const FSubjectHandle* Named =
				Result.ReferencedSubjects.Num() > 0
					? Result.ReferencedSubjects[0] : nullptr;
			const FSubjectHandle* Pointed =
				Request.Subjects && !Request.PointedSubjectId.IsEmpty()
					? Request.Subjects->FindSubject(Request.PointedSubjectId)
					: nullptr;
			const TCHAR* TentativeIdentityCues[] = {
				TEXT("maybe"), TEXT("may be"), TEXT("may it"),
				TEXT("is it"), TEXT("could it"), TEXT("might be")
			};
			const bool bTentativeNamedSuggestion = ContainsAny(
				TentativeIdentityCues, UE_ARRAY_COUNT(TentativeIdentityCues));
			const bool bConflictsWithPointing = Named && Pointed
				&& Named->SubjectId != Pointed->SubjectId
				&& (bTentativeNamedSuggestion || bDemonstrative);
			if (bConflictsWithPointing)
			{
				Result.bSubjectReferenceConflict = true;
				Result.SpatialSubjectId = Pointed->SubjectId;
				Result.SpatialSubjectName = Pointed->HumanName;
				Result.SubjectId.Reset();
				Result.SubjectName = Named->HumanName;
				Result.Standing = EInterpretationStanding::Tentative;
				Result.Ambiguities.Add(FString::Printf(
					TEXT("your spatial reference indicates %s, while your "
					     "words tentatively suggest %s"),
					*Pointed->HumanName, *Named->HumanName));
			}
			else
			{
				// A direct named request may replace an unrelated stale click.
				// Only tentative/demonstrative conflicts are gated above.
				Result.SubjectId = Named ? Named->SubjectId
				                         : Request.PointedSubjectId;
			}
			// carry the human name too, so nothing NEXA says has to fall
			// back on an id
			if (!Result.bSubjectReferenceConflict && Named)
			{
				Result.SubjectName = Named->HumanName;
			}
			else if (!Result.bSubjectReferenceConflict && Request.Subjects
			         && !Result.SubjectId.IsEmpty())
			{
				if (const FSubjectHandle* Handle =
					    Request.Subjects->FindSubject(Result.SubjectId))
				{
					Result.SubjectName = Handle->HumanName;
				}
			}
		}
		else if (ContainsAny(InventoryCues, UE_ARRAY_COUNT(InventoryCues)))
		{
			Result.Primary = EIntentClass::Inventory;
		}
		else if (ContainsAny(QuestionCues, UE_ARRAY_COUNT(QuestionCues)))
		{
			Result.Primary = EIntentClass::Question;
		}
		else
		{
			for (const FCue& Cue : Cues)
			{
				if (ContainsWholeTerm(PaddedGoal, Cue.Word))
				{
					Result.Primary = Cue.Class;
					break;
				}
			}
			// a bare dimension word with no verb at all ("the seat height?")
			// is still a question, not an unreadable sentence
			if (Result.Primary == EIntentClass::Unclear
				&& Result.bAsksDimension)
			{
				Result.Primary = EIntentClass::Question;
			}
			// ONLY when the newest words say nothing on their own does the
			// whole conversation get a vote. This is what keeps an answer
			// to a follow-up question ("treat the bench as declared") from
			// losing the request that prompted it.
			if (Result.Primary == EIntentClass::Unclear
				&& EarlierWords.Num() > 0)
			{
				const FString PaddedAll = NormaliseForWordMatch(Lower);
				for (const FCue& Cue : Cues)
				{
					if (ContainsWholeTerm(PaddedAll, Cue.Word))
					{
						Result.Primary = Cue.Class;
						break;
					}
				}
			}
		}
	}

	// ---- 3. which evidence the words point at -----------------------
	// The catalogue supplies the vocabulary; this code supplies no domain
	// words of its own. Newest words first; the whole conversation only if
	// the newest names nothing at all.
	Result.ReferencedEvidence = Catalog.MatchByText(NewestLower);
	if (Result.ReferencedEvidence.Num() == 0
		&& Result.Primary != EIntentClass::ExplainSubject
		&& Result.Primary != EIntentClass::Inventory)
	{
		Result.ReferencedEvidence = Catalog.MatchByText(Lower);
	}

	// ---- 4. what could NOT be accounted for ------------------------
	// This is the honesty step. Every content word that is neither a cue,
	// nor a stopword, nor a term the catalogue recognises, is reported.
	// only the NEWEST utterance is scanned for unmapped words: re-reporting
	// what was already raised and answered would be noise, not honesty
	TArray<FString> Words;
	Expression.VerbatimWords.ToLower().ParseIntoArrayWS(Words);
	for (const FString& Raw : Words)
	{
		const FString Word = StripPunctuation(Raw);
		if (Word.Len() < 3 || IsStopword(Word))
		{
			continue;
		}
		bool bAccounted = false;
		for (const FCue& Cue : Cues)
		{
			if (FString(Cue.Word).Contains(Word))
			{
				bAccounted = true;
				break;
			}
		}
		// The F.2 cue sets count as accounted for too. Live failure
		// (owner, 2026-09-03): NEXA acted on "increase" and in the same
		// breath said "these words meant nothing to me: increase" - and
		// that false question pushed the whole turn into clarification,
		// so the value never reached its range check. A word NEXA acts
		// on is never a word it did not understand.
		if (!bAccounted)
		{
			const TCHAR* const* CueSets[] = {
				DirectedVerbs, UndoCues, RedoCues, VagueAmountCues };
			const int32 CueCounts[] = {
				UE_ARRAY_COUNT(DirectedVerbs), UE_ARRAY_COUNT(UndoCues),
				UE_ARRAY_COUNT(RedoCues), UE_ARRAY_COUNT(VagueAmountCues) };
			for (int32 Set = 0; Set < UE_ARRAY_COUNT(CueSets)
			     && !bAccounted; ++Set)
			{
				for (int32 Index = 0; Index < CueCounts[Set]; ++Index)
				{
					if (FString(CueSets[Set][Index]).Contains(Word))
					{
						bAccounted = true;
						break;
					}
				}
			}
		}
		// units and the amount words that go with them are physics, not
		// domain vocabulary: they are understood by ParseAmount itself
		if (!bAccounted)
		{
			const TCHAR* AmountWords[] = {
				TEXT("mm"), TEXT("cm"), TEXT("millimetre"),
				TEXT("millimeter"), TEXT("centimetre"), TEXT("centimeter"),
				TEXT("metre"), TEXT("meter"), TEXT("inc"), TEXT("dec") };
			for (const TCHAR* Amount : AmountWords)
			{
				if (Word == Amount)
				{
					bAccounted = true;
					break;
				}
			}
		}
		if (!bAccounted)
		{
			for (const FEvidenceHandle* Handle : Result.ReferencedEvidence)
			{
				for (const FString& Term : Handle->HumanTerms)
				{
					if (Term.Contains(Word) || Word.Contains(Term))
					{
						bAccounted = true;
						break;
					}
				}
				if (bAccounted)
				{
					break;
				}
			}
		}
		if (!bAccounted)
		{
			Result.UnmappedPhrases.AddUnique(Word);
		}
	}

	// ---- 5. restate the outcome, for the human to judge ------------
	FString EvidenceList;
	for (int32 Index = 0; Index < Result.ReferencedEvidence.Num(); ++Index)
	{
		if (Index > 0)
		{
			EvidenceList += (Index == Result.ReferencedEvidence.Num() - 1)
				? TEXT(" and ") : TEXT(", ");
		}
		EvidenceList += Result.ReferencedEvidence[Index]->HumanName;
	}

	switch (Result.Primary)
	{
	case EIntentClass::Improve:
		Result.RestatedOutcome = EvidenceList.IsEmpty()
			? TEXT("You want something corrected, but I have not worked out "
			       "what it concerns.")
			: FString::Printf(
				TEXT("You want the situation corrected, and it concerns %s."),
				*EvidenceList);
		break;
	case EIntentClass::Evaluate:
		Result.RestatedOutcome = EvidenceList.IsEmpty()
			? TEXT("You want a judgement on whether something is adequate, "
			       "but I have not worked out what.")
			: FString::Printf(
				TEXT("You want a judgement on whether %s is adequate, not a "
				     "change."), *EvidenceList);
		break;
	case EIntentClass::Explain:
		Result.RestatedOutcome = EvidenceList.IsEmpty()
			? TEXT("You want an explanation, but I have not worked out of "
			       "what.")
			: FString::Printf(TEXT("You want an explanation of %s."),
			                  *EvidenceList);
		break;
	case EIntentClass::Investigate:
		Result.RestatedOutcome = EvidenceList.IsEmpty()
			? TEXT("You want something looked into, but I have not worked "
			       "out what.")
			: FString::Printf(TEXT("You want %s looked into further."),
			                  *EvidenceList);
		break;
	case EIntentClass::Question:
		Result.RestatedOutcome = EvidenceList.IsEmpty()
			? FString(TEXT("You are asking me for a fact. I will answer "
			               "from what I hold, and name anything I do not "
			               "have."))
			: FString::Printf(
				  TEXT("You are asking me about %s. I will answer from "
				       "what I hold."), *EvidenceList);
		break;
	case EIntentClass::DirectedChange:
		if (!Result.NotAdjustableReason.IsEmpty())
		{
			// When the human named a DIMENSION, the restatement says
			// that dimension. Saying "seat height is not adjustable" to
			// someone who asked about the seat's WIDTH answers a
			// different question while looking like an answer to theirs
			// (owner live failure, 2026-09-05).
			Result.RestatedOutcome =
				Result.RequestedDimensionWord.IsEmpty()
				? FString::Printf(
					  TEXT("You want to change something I cannot "
					       "adjust: %s."),
					  *Result.NotAdjustableReason)
				: FString::Printf(
					  TEXT("You want to change the %s of %s. That is not "
					       "something I can change here."),
					  *Result.RequestedDimensionWord,
					  // the THING, not the quantity: "the width of seat
					  // height" is not English, and the quantity name is
					  // the wrong vocabulary once a dimension is named
					  Result.ReferencedSubjects.Num() > 0
						  ? *Result.ReferencedSubjects[0]->HumanName
						  : (Result.DirectedTargetName.IsEmpty()
							     ? TEXT("that")
							     : *Result.DirectedTargetName));
		}
		else if (Result.bVagueAmount)
		{
			Result.RestatedOutcome =
				TEXT("You want a change, but not by a stated amount. I "
				     "will not guess a number.");
		}
		else if (Result.bDirectedDelta)
		{
			Result.RestatedOutcome = FString::Printf(
				TEXT("You want the %s moved by %+.3f m from where it "
				     "stands."),
				*Result.DirectedTargetName, Result.DirectedDeltaM);
		}
		else
		{
			Result.RestatedOutcome = FString::Printf(
				TEXT("You want the %s set to %.3f m."),
				*Result.DirectedTargetName, Result.DirectedValueM);
		}
		break;
	case EIntentClass::UndoChange:
		Result.RestatedOutcome =
			TEXT("You want the last accepted change undone - the previous "
			     "value restored, with the history kept.");
		break;
	case EIntentClass::RedoChange:
		Result.RestatedOutcome =
			TEXT("You want the undone change restored.");
		break;
	case EIntentClass::ExplainSubject:
		if (Result.bSubjectReferenceConflict)
		{
			Result.RestatedOutcome = FString::Printf(
				TEXT("You are asking what the circled thing is, but I have "
				     "conflicting references: the circle indicates %s and your "
				     "words tentatively suggest %s. I will not silently choose."),
				*Result.SpatialSubjectName, *Result.SubjectName);
			break;
		}
		// The subject's own HUMAN NAME, never its id. An id is
		// bookkeeping; saying "you are asking me what
		// 'declared.footring' is" to a person is jargon, and it was
		// still doing it after the same class of leak was fixed for
		// evidence ids (owner live failure, 2026-09-05).
		Result.RestatedOutcome = Result.SubjectId.IsEmpty()
			? FString(TEXT("You are asking me what something in the view "
			               "is, but I cannot tell which thing yet."))
			: FString::Printf(
				  TEXT("You are asking me what %s is. I will say what it "
				       "is and how much it may be trusted."),
				  Result.SubjectName.IsEmpty()
					  ? *Result.SubjectId
					  : *Result.SubjectName);
		break;
	case EIntentClass::Inventory:
		Result.RestatedOutcome =
			TEXT("You are asking what I hold. I will list it, with how "
			     "solid each piece is.");
		break;
	case EIntentClass::UnsupportedChange:
		Result.RestatedOutcome = FString::Printf(
			TEXT("You are asking for %s.%s"), *Result.UnsupportedCapability,
			EvidenceList.IsEmpty()
				? TEXT("")
				// name the THING when there is one. "changing the
				// colour ... On: seat height" reads as nonsense,
				// because a colour is not a height: the human pointed
				// at a thing, and the quantity list is the wrong
				// vocabulary for this refusal (owner live failure,
				// 2026-09-05).
				: (Result.ReferencedSubjects.Num() > 0
					   ? *FString::Printf(
						     TEXT(" On: %s."),
						     *Result.ReferencedSubjects[0]->HumanName)
					   : *FString::Printf(TEXT(" On: %s."),
					                      *EvidenceList)));
		break;
	default:
		Result.RestatedOutcome =
			TEXT("I have not understood what you want yet.");
		break;
	}

	if (Result.bHasProtectClause)
	{
		Result.RestatedOutcome += FString::Printf(
			TEXT(" You also asked me to protect this: \"%s\"."),
			*Result.ProtectClause);
	}

	// ---- 6. assumptions and open questions -------------------------
	// A question is only asked when the answer would change the outcome.
	// Nothing is asked to look thorough.
	Result.Assumptions.Add(FString::Printf(
		TEXT("I read your words with %s - word matching against what I can "
		     "look up (%s), not language understanding."),
		*InterpreterId(), *Catalog.DomainDescription()));
	for (const FString& Constraint : Request.StandingConstraints)
	{
		Result.Assumptions.Add(FString::Printf(
			TEXT("still in force from earlier: %s"), *Constraint));
	}

	const bool bReadOnly = Result.Primary == EIntentClass::Question
		|| Result.Primary == EIntentClass::Inventory
		|| Result.Primary == EIntentClass::ExplainSubject;
	if (Result.Primary == EIntentClass::Unclear)
	{
		Result.OpenQuestions.Add(
			TEXT("Do you want me to judge whether the current situation is "
			     "adequate, or to correct it?"));
	}
	// A read-only question needs no such question back: the ANSWER carries
	// the candidates and asks which, in one message (checkpoint E rule 2).
	if (Result.ReferencedEvidence.Num() == 0 && !bReadOnly
		&& Result.Primary != EIntentClass::UnsupportedChange)
	{
		Result.OpenQuestions.Add(
			TEXT("Which part of the situation do you mean? I could not tie "
			     "your words to anything I can look up."));
	}
	for (const FEvidenceHandle* Handle : Result.ReferencedEvidence)
	{
		if (Handle->Standing == EEvidenceStanding::Absent)
		{
			Result.OpenQuestions.Add(FString::Printf(
				TEXT("What is the %s? You referred to it and I have no "
				     "value for it."), *Handle->HumanName));
		}
		else if (Handle->Standing == EEvidenceStanding::Declared)
		{
			Result.Assumptions.Add(FString::Printf(
				TEXT("I am taking %s as stated, not measured: %s."),
				*Handle->HumanName, *Handle->SourceNote));
		}
	}
	if (Result.UnmappedPhrases.Num() > 0 && !bReadOnly)
	{
		FString Joined;
		for (int32 Index = 0; Index < Result.UnmappedPhrases.Num(); ++Index)
		{
			if (Index > 0)
			{
				Joined += TEXT(", ");
			}
			Joined += Result.UnmappedPhrases[Index];
		}
		Result.OpenQuestions.Add(FString::Printf(
			TEXT("These words meant nothing to me and may matter: %s."),
			*Joined));
	}

	// ---- 7. standing: how much this reading can be trusted ----------
	// an ambiguity the matcher can actually detect: words mapped to the
	// domain but the intent stayed unclassifiable - the reading could go
	// more than one way and NEXA says so instead of picking silently
	if (Result.Primary == EIntentClass::Unclear
		&& Result.ReferencedEvidence.Num() > 0)
	{
		Result.Ambiguities.Add(
			TEXT("your words touch things I can look up, but I cannot tell "
			     "what you want done with them"));
	}
	// A reading with TWO competing referents is not a confident reading,
	// whatever else is true about it. R3 marks the conflict as tentative
	// where it is detected, and the block below used to overwrite that
	// with CONFIDENT because an explain request is read-only and touches
	// evidence - so NEXA would have presented a confident reading of
	// something it had just flagged as contradictory. That is the same
	// shape of defect as R1: a later stage quietly undoing an earlier
	// decision. The conflict wins, and nothing below may raise it.
	if (Result.bSubjectReferenceConflict)
	{
		Result.Standing = EInterpretationStanding::Tentative;
	}
	else if (bReadOnly
		|| Result.Primary == EIntentClass::UnsupportedChange)
	{
		// the reading is routable: NEXA knows what KIND of thing was asked
		// even when the exact target is still open
		Result.Standing = Result.ReferencedEvidence.Num() > 0
			|| Result.bAsksDimension
			|| Result.Primary == EIntentClass::Inventory
				? EInterpretationStanding::Confident
				: EInterpretationStanding::Tentative;
	}
	else if (Result.Primary == EIntentClass::Unclear
		&& Result.ReferencedEvidence.Num() == 0)
	{
		Result.Standing = EInterpretationStanding::Refused;
		Result.RefusalReason = FString::Printf(
			TEXT("%s could neither map any word to the domain nor classify "
			     "the intent; interpreting this would be a guess"),
			*InterpreterId());
	}
	else if (Result.Primary == EIntentClass::Unclear
		|| Result.UnmappedPhrases.Num() > 0)
	{
		Result.Standing = EInterpretationStanding::Tentative;
	}
	else
	{
		Result.Standing = EInterpretationStanding::Confident;
	}

	return Result;
}

FUnderstandingRecord MakeUnderstandingRecord(
	const FExpressionRecord& Expression,
	const FInterpretation& Interpretation)
{
	FUnderstandingRecord Record;
	Record.ExpressionId = Expression.ExpressionId;
	Record.RestatedOutcome = Interpretation.RestatedOutcome;
	Record.Assumptions = Interpretation.Assumptions;
	Record.OpenQuestions = Interpretation.OpenQuestions;
	Record.UnmappedPhrases = Interpretation.UnmappedPhrases;
	Record.Judgement = EUnderstandingJudgement::Pending;
	return Record;
}

} // namespace NexaCore
