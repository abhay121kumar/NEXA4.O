// NEXA UI - the conversation panel as a PRODUCT SURFACE.
// Owner corrections 2 and 3, checkpoint B
// (nexa/docs/CHECKPOINT-B-EXPECTED-v1.0.md, frozen before implementation).
//
// LAYOUT, and every part of it is a fix for something the owner saw:
//   - the panel FILLS the column height. The conversation takes all the
//     space that is left over, so a short chat sits at the top and a long
//     one scrolls - never a squeezed box with dead space beneath it.
//   - the input is PINNED to the bottom edge, always in the same place,
//     always reachable, never floating in the middle of emptiness.
//   - the status line is PINNED to the top and stays visible while the
//     conversation scrolls.
//   - the width is DRAG-RESIZABLE from the panel's left edge (an SSplitter
//     handle), because a fixed column cannot suit every screen or every
//     sentence length.
//   - cards are rounded with real padding and one clear type hierarchy;
//     touch-sized targets throughout.
//
// CHECKPOINT A wiring: the input box's Slate keyboard focus IS the typing
// state; the viewport client swallows every unconsumed key while it holds,
// so no keystroke can reach a camera control or an engine debug system.
//
// Style floors live in NexaPanelStyle and are pinned by a source-scan test:
// shrinking a font below the floor is a failing test, not a surprise
// screenshot.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UNexaOperatingSubsystem;
class SVerticalBox;
class SScrollBox;
class SMultiLineEditableTextBox;
class STextBlock;
class SSplitter;

// Checkpoint B floors (px at 100% scaling). The style test parses these
// NUMBERS out of this header; keep each on its own line.
namespace NexaPanelStyle
{
	constexpr int32 NormalTextSize = 16;
	// R4's accountable-path strip is a dense one-line summary, so it sits
	// one step below body text - still a NAMED size, because checkpoint
	// B's style test refuses literal font sizes: a number written at a
	// call site is a number nobody can audit.
	constexpr int32 CompactTextSize = 13;
	constexpr int32 HeadingTextSize = 19;
	constexpr int32 MinButtonHeight = 44;
	constexpr int32 MinInputHeight = 56;
	// responsive width: fraction of the viewport, clamped, and then freely
	// dragged by the human from the panel's left edge
	constexpr float PanelWidthFraction = 0.35f;
	constexpr float PanelMinWidth = 420.0f;
	constexpr float PanelMaxWidth = 760.0f;
	// corner radius and gutter, so the surface reads as cards rather than
	// as a wall of text
	constexpr float CardRadius = 10.0f;
	constexpr float Gutter = 14.0f;
}

class SNexaConversationPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SNexaConversationPanel) {}
		SLATE_ARGUMENT(TWeakObjectPtr<UNexaOperatingSubsystem>, Subsystem)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual void Tick(const FGeometry& AllottedGeometry,
	                  const double InCurrentTime,
	                  const float InDeltaTime) override;

private:
	TWeakObjectPtr<UNexaOperatingSubsystem> Subsystem;
	TSharedPtr<SSplitter> WidthSplitter;      // drag handle on the left edge
	TSharedPtr<SVerticalBox> BodyBox;         // hidden when collapsed
	TSharedPtr<STextBlock> StatusStateText;
	TSharedPtr<STextBlock> StatusDetailText;
	TSharedPtr<STextBlock> AccountablePathText;
	TSharedPtr<SWidget> StatusThrobber;
	TSharedPtr<SScrollBox> HistoryScroll;
	TSharedPtr<SVerticalBox> HistoryBox;
	TSharedPtr<SVerticalBox> ContextBox;
	TSharedPtr<SVerticalBox> DrawerBox;
	TSharedPtr<SMultiLineEditableTextBox> InputBox;
	TSharedPtr<STextBlock> ErrorText;
	int32 LastRevision = -1;
	bool bScrollPending = false;   // scroll after layout, not before
	bool bCollapsed = false;
	// The initial width is applied on the first tick where the viewport
	// reports a real size. Computing it in Construct put the panel at 60%
	// of the screen and hid the article: at construct time the viewport
	// still reported its pre-resize size, so the fraction hit the clamp
	// ceiling. After this fires once, the human's own drag is never
	// overridden.
	bool bWidthApplied = false;
	void ApplyInitialWidth();
	// Enter sends, Shift+Enter makes a new line - the way every chat the
	// owner already uses behaves.
	FReply OnInputKeyDown(const FGeometry& Geometry,
	                      const FKeyEvent& KeyEvent);
	// keeps the newest message just above the input when the conversation
	// is shorter than the panel, instead of stranding it at the top of an
	// empty column
	TSharedPtr<SWidget> HistoryTopSpacer;

	void RebuildHistory();
	void RebuildContext();
	void RebuildDrawer();
	void RefreshStatus();

	FReply OnSendClicked();
	FReply OnProceedClicked();
	FReply OnDeclineClicked();
	FReply OnAcceptUnderstanding();
	FReply OnCannotTell();
	FReply OnToggleCollapsed();

	void SetError(const FString& Text);
	void AddMessageCard(const FString& Speaker, const FString& Text,
	                    bool bHuman);
	void AddLine(const TSharedRef<SVerticalBox>& Box, const FString& Text,
	             const FLinearColor& Color, bool bHeading = false);
	TSharedRef<SWidget> DecisionButton(
		const FString& Label, FReply (SNexaConversationPanel::*Handler)(),
		bool bPrimary);
};
