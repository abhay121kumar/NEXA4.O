// NEXA UI - the conversation view model. CP2.
//
// Pure, UObject-free, and depends on Nexa/Core only. It turns accountable
// state into lines of text; it renders nothing and decides nothing.
//
// Kept separate from the drawing layer for the same reason the stool HUD is:
// the composition of every line the human reads must be testable headlessly.
// The existing HUD caches its word-wrapping on a revision counter, so this
// view model exposes one too, and nothing here re-measures a font.

#pragma once

#include "CoreMinimal.h"
#include "Nexa/Core/NexaAccountableState.h"
#include "Nexa/Core/NexaEvidenceCatalog.h"

namespace NexaUI
{
	enum class ELineRole : uint8
	{
		Header,
		NexaSpeech,
		HumanSpeech,
		PurposeLabel,
		AssumedLabel,
		OpenQuestion,
		HoldLabel,
		Prompt,
		Divider,
	};

	struct FConversationLine
	{
		ELineRole Role = ELineRole::NexaSpeech;
		FString Text;
	};

	struct FConversationViewModel
	{
		TArray<FConversationLine> Lines;
		FString StageHint;      // what the human can do right now
		FString TypedText;      // the live buffer, with a caret
		bool bTyping = false;
	};

	// TranscriptTail limits how much history is shown; the full history is
	// always in the file regardless of what fits on screen. Both stages are
	// passed as ints so this file needs no subsystem or engine header: the
	// LOOP stage (authority / in flight / verified / correction) outranks the
	// conversation stage in the hint, because when the loop is waiting on the
	// human, that is the one question actually open.
	FConversationViewModel BuildConversationView(
		const NexaCore::FAccountableState& State,
		const NexaCore::IEvidenceCatalog& Catalog,
		const FString& TypingBuffer, bool bTypingActive,
		int32 StageAsInt, int32 LoopStageAsInt, int32 TranscriptTail);

	// A compact statement of what NEXA currently holds as the purpose,
	// including its constraints and standing goals. This is the panel the
	// contract requires to be visible at all times.
	TArray<FConversationLine> BuildPurposePanel(
		const NexaCore::FAccountableState& State);

	// What NEXA can and cannot look up, so the human can see the edge of its
	// knowledge instead of inferring it from a wrong answer.
	TArray<FConversationLine> BuildEvidencePanel(
		const NexaCore::IEvidenceCatalog& Catalog);

	// R4: compact, always-visible state of the accountable middle. Derived
	// only from records; it is not a decorative completion percentage.
	FString BuildAccountablePathSummary(
		const NexaCore::FAccountableState& State,
		const NexaCore::IEvidenceCatalog& Catalog,
		int32 LoopStageAsInt);
}
