// NEXA CORE - turning what a person said into a stated understanding. CP2.
//
// STRATEGY, behind an interface, for a reason that matters:
//
//   CP2 must prove the RELATIONSHIP - the human speaks, NEXA states back what
//   it thinks is wanted, the human accepts or corrects, and the purpose state
//   moves. That relationship has to work before any model is involved, or we
//   would be unable to tell a broken loop from a bad model.
//
//   So CP2 ships FStructuralInterpreter: deterministic, offline, and openly
//   limited. CP3 adds a model-backed interpreter behind this same interface.
//   The core does not change when it does.
//
// WHAT THE STRUCTURAL INTERPRETER IS, stated plainly so nobody mistakes it
// for language understanding: it lower-cases the sentence, matches the words
// against the evidence catalogue's own human terms, classifies the intent
// verb, and reports EVERY phrase it could not account for. It does not know
// what a stool is; the catalogue tells it what words mean something. Its id
// is STRUCTURAL_FALLBACK and every understanding it produces SAYS so - it is
// the deterministic floor the loop stands on, never a claim of language
// understanding. A model-backed interpreter (Codex/Claude) implements this
// same interface when the owner authorises credentials and network use;
// neither is assumed.
//
// The honesty rule it must obey: anything it fails to map becomes a visible
// UnmappedPhrase or an OpenQuestion. It never silently pretends to have
// understood.

#pragma once

#include "CoreMinimal.h"
#include "Nexa/Core/NexaEvidenceCatalog.h"
#include "Nexa/Core/NexaRecords.h"
#include "Nexa/Core/NexaSubjectCatalog.h"

namespace NexaCore
{
	// Language-level intent classes. Universal: these are about the shape of
	// a request, not about any domain.
	enum class EIntentClass : uint8
	{
		Unclear,       // nothing recognisable; NEXA must ask
		Evaluate,      // "does this work for...", "is it ok"
		Improve,       // "make it better for...", "fix", "does not work"
		Protect,       // "without making X worse", "keep X"
		Explain,       // "why", "show me how"
		Investigate,   // "find out", "check whether"
		// CHECKPOINT E: a question about something NEXA HOLDS. Read-only -
		// no purpose, no authority, no executor. The owner's live failure
		// was exactly this class being unroutable: "i want to know what is
		// the length of stool" came back as "these words meant nothing to
		// me" while the catalogue held eight verified quantities.
		Question,
		// "what is there", "what can you tell me", "what are the parts"
		Inventory,
		// a change whose capability does not exist in this application
		// (colour, size, moving things): understood, and honestly HELD
		UnsupportedChange,
		// "what is this" - explain the THING pointed at or named. Read-only,
		// and the reason the 3D view becomes answerable at all.
		ExplainSubject,
		// CAPABILITY F.2: the human directs a change to an ADJUSTABLE
		// quantity with their own value or delta ("set the footring to
		// 0.31", "lower it by 20 mm"). Flows through the SAME governed
		// loop as a derived change - nothing bypasses a stage.
		DirectedChange,
		// "undo" / "redo": restore a previous accepted version's value,
		// as a NEW directed change. Nothing is ever deleted.
		UndoChange,
		RedoChange,
	};

	const TCHAR* IntentClassName(EIntentClass Class);

	// How much the interpreter trusts its own reading. REFUSED is a real
	// outcome: an interpreter that cannot read a sentence says so instead
	// of producing a confident-looking guess.
	enum class EInterpretationStanding : uint8
	{
		Confident,   // every load-bearing word mapped, intent classified
		Tentative,   // something was unmapped or unclear; judge carefully
		Refused,     // insufficient to interpret at all; NEXA must ask
	};

	const TCHAR* InterpretationStandingName(EInterpretationStanding);

	// Everything an interpreter may consider - the raw words, the whole
	// conversation, what is already in force. Provider-independent: the
	// structural fallback and any model-backed provider take exactly this.
	struct FInterpretationRequest
	{
		FExpressionRecord Expression;        // raw, verbatim, never edited
		TArray<FString> EarlierWords;        // conversation, earliest first
		FString CurrentPurpose;              // in force, or empty
		TArray<FString> StandingConstraints; // in force, never droppable
		// What can be SEEN, and what the human is currently pointing at.
		// Optional: absent simply means the view is not answerable yet, and
		// the reading says so instead of guessing.
		const ISubjectCatalog* Subjects = nullptr;
		FId PointedSubjectId;
	};

	struct FInterpretation
	{
		EIntentClass Primary = EIntentClass::Unclear;
		// A protect clause is separate because it becomes a CONSTRAINT on the
		// purpose, not part of the outcome. Losing it is how a system
		// "solves" a request by breaking something the human asked to keep.
		bool bHasProtectClause = false;
		FString ProtectClause;
		TArray<const FEvidenceHandle*> ReferencedEvidence;
		TArray<FString> UnmappedPhrases;
		TArray<FString> OpenQuestions;
		FString RestatedOutcome;
		TArray<FString> Assumptions;
		// CHECKPOINT E: set when the reading is a QUESTION about held
		// facts. bAsksDimension means the words asked about a size/length/
		// height without naming which one, so the answer lists the
		// candidate measurements and asks which - never a refusal.
		bool bAsksDimension = false;
		// the capability the human asked for that this application does
		// not have (empty unless Primary == UnsupportedChange)
		FString UnsupportedCapability;
		// the thing to explain, when Primary == ExplainSubject. Empty means
		// the human said "this" while pointing at nothing, which the answer
		// handles by listing what CAN be explained.
		FId SubjectId;
		// the same subject in the human's words, so nothing NEXA says
		// has to fall back on an id
		FString SubjectName;
		TArray<const FSubjectHandle*> ReferencedSubjects;
		// R3: language and spatial pointing are independent observations.
		// A tentative named suggestion that conflicts with the current
		// reference must expose both rather than silently ranking them.
		bool bSubjectReferenceConflict = false;
		FId SpatialSubjectId;
		FString SpatialSubjectName;
		// CAPABILITY F.2: the directed request, parsed. The unit rule is
		// NOT a guess: a number without a unit takes the TARGET's own unit
		// (the catalogue declares it), and that assumption is said aloud.
		// A vague amount ("a bit higher") sets bVagueAmount and no value -
		// NEXA asks instead of inventing a number.
		FId DirectedTargetId;          // an ADJUSTABLE evidence id
		// the same thing in the HUMAN's words. An evidence id is a
		// bookkeeping handle; showing it to a person ("You want
		// EV-FOOTRING-HEIGHT moved by...") is jargon, not accountability.
		FString DirectedTargetName;
		bool bDirectedValueSet = false;
		double DirectedValueM = 0.0;   // absolute, in the target's unit
		bool bDirectedDelta = false;
		double DirectedDeltaM = 0.0;   // signed; applied to current value
		bool bVagueAmount = false;
		// set when the words direct a change at something that is NOT
		// adjustable - answered honestly with why, never attempted
		// the dimension the human named, in their word ("width"), so a
		// refusal can be about the thing they actually asked about
		FString RequestedDimensionWord;
		FString NotAdjustableReason;

		// true when the human is telling NEXA its LAST reading was wrong.
		// The newest words then own the reading outright - a correction
		// that cannot beat the sentence it corrects is not a correction.
		bool bCorrectsPreviousReading = false;
		// readings that could go more than one way, said instead of picked
		TArray<FString> Ambiguities;
		EInterpretationStanding Standing =
			EInterpretationStanding::Tentative;
		FString RefusalReason;   // set when Standing == Refused
	};

	class IIntentInterpreter
	{
	public:
		virtual ~IIntentInterpreter() = default;

		// Never mutates the expression. Returns what it believes, including
		// what it could not work out, how sure it is, and - when it cannot
		// interpret at all - an explicit refusal.
		//
		// The request carries the WHOLE conversation and what is already in
		// force. Understanding is of the conversation, not of the last
		// utterance: a live run showed that answering a follow-up question
		// produced an understanding of that answer alone, losing the
		// original request entirely.
		virtual FInterpretation Interpret(
			const FInterpretationRequest& Request,
			const IEvidenceCatalog& Catalog) const = 0;

		// Conveniences for a first utterance, and for tests.
		FInterpretation Interpret(const FExpressionRecord& Expression,
		                          const TArray<FString>& EarlierWords,
		                          const IEvidenceCatalog& Catalog) const
		{
			FInterpretationRequest Request;
			Request.Expression = Expression;
			Request.EarlierWords = EarlierWords;
			return Interpret(Request, Catalog);
		}
		FInterpretation Interpret(const FExpressionRecord& Expression,
		                          const IEvidenceCatalog& Catalog) const
		{
			return Interpret(Expression, TArray<FString>(), Catalog);
		}

		// For the record: which interpreter produced an understanding.
		virtual FString InterpreterId() const = 0;
	};

	// The deterministic fallback. Offline, openly limited, and labelled as
	// exactly that - never as language understanding.
	class FStructuralInterpreter final : public IIntentInterpreter
	{
	public:
		// the override would otherwise hide the base class's convenience
		// forms by name
		using IIntentInterpreter::Interpret;

		virtual FInterpretation Interpret(
			const FInterpretationRequest& Request,
			const IEvidenceCatalog& Catalog) const override;

		virtual FString InterpreterId() const override
		{
			return TEXT("STRUCTURAL_FALLBACK-v2");
		}
	};

	// Exposed because a CONSTRAINT stated once stands until withdrawn, so
	// purpose formation has to re-scan EVERY expression in the conversation,
	// not only the latest one. A live qualification run proved why: the
	// protect clause in the opening sentence was silently lost as soon as
	// the human answered a follow-up question, which is precisely the
	// failure the frozen contract forbids.
	bool ExtractProtectClause(const FString& Words, FString& OutClause);

	// Builds the record the store will accept, from an interpretation.
	FUnderstandingRecord MakeUnderstandingRecord(
		const FExpressionRecord& Expression,
		const FInterpretation& Interpretation);
}
