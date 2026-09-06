#include "Nexa/UI/SNexaConversationPanel.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "Nexa/NexaOperatingSubsystem.h"
#include "Nexa/UI/NexaConversationView.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SThrobber.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SExpandableArea.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	using namespace NexaPanelStyle;

	// Checkpoint B palette: off-white text on a near-black ground (contrast
	// far above 4.5:1), colour used only as an accent. Every status also
	// says its meaning in words, so colour is never the only signal.
	const FLinearColor Ground(0.043f, 0.047f, 0.055f, 0.97f);
	const FLinearColor CardHuman(0.106f, 0.196f, 0.137f, 1.0f);
	const FLinearColor CardNexa(0.086f, 0.094f, 0.114f, 1.0f);
	const FLinearColor CardStatus(0.129f, 0.110f, 0.043f, 1.0f);
	const FLinearColor CardAsk(0.086f, 0.110f, 0.169f, 1.0f);
	const FLinearColor Hairline(1.0f, 1.0f, 1.0f, 0.09f);
	const FLinearColor TextPrimary(0.957f, 0.965f, 0.976f);
	const FLinearColor TextSecondary(0.706f, 0.729f, 0.769f);
	const FLinearColor AccentHead(0.984f, 0.847f, 0.404f);
	const FLinearColor AccentWarn(1.0f, 0.545f, 0.451f);
	const FLinearColor ButtonPrimary(0.153f, 0.451f, 0.259f, 1.0f);
	const FLinearColor ButtonQuiet(0.180f, 0.196f, 0.227f, 1.0f);

	// Static brushes: Slate keeps the pointer, so these must outlive the
	// widget. Rounded, because a wall of square panels is what the owner
	// was looking at when he said "make it like a phone".
	const FSlateBrush* PanelBrush()
	{
		static const FSlateRoundedBoxBrush Brush(
			Ground, 0.0f, Hairline, 1.0f);
		return &Brush;
	}
	const FSlateBrush* CardBrush(const FLinearColor& Fill)
	{
		// one static per caller site, keyed by construction order
		static TArray<TUniquePtr<FSlateRoundedBoxBrush>> Brushes;
		for (const TUniquePtr<FSlateRoundedBoxBrush>& Existing : Brushes)
		{
			if (Existing->TintColor.GetSpecifiedColor().Equals(Fill))
			{
				return Existing.Get();
			}
		}
		Brushes.Add(MakeUnique<FSlateRoundedBoxBrush>(
			Fill, CardRadius, Hairline, 1.0f));
		return Brushes.Last().Get();
	}
	const FSlateBrush* ButtonBrush(const FLinearColor& Fill)
	{
		static TArray<TUniquePtr<FSlateRoundedBoxBrush>> Brushes;
		for (const TUniquePtr<FSlateRoundedBoxBrush>& Existing : Brushes)
		{
			if (Existing->TintColor.GetSpecifiedColor().Equals(Fill))
			{
				return Existing.Get();
			}
		}
		Brushes.Add(MakeUnique<FSlateRoundedBoxBrush>(Fill, 8.0f));
		return Brushes.Last().Get();
	}

	FSlateFontInfo PanelFont(int32 Size, bool bBold = false)
	{
		return FCoreStyle::GetDefaultFontStyle(
			bBold ? "Bold" : "Regular", Size);
	}

	FVector2D ViewportSize()
	{
		FVector2D Size(1280.0, 720.0);
		if (GEngine && GEngine->GameViewport)
		{
			GEngine->GameViewport->GetViewportSize(Size);
		}
		return Size;
	}

	// A rounded button with a touch-sized target and a plain-text label.
	TSharedRef<SWidget> RoundButton(const FString& Label,
	                                const FLinearColor& Fill,
	                                bool bBold, FOnClicked OnClicked,
	                                float MinHeight)
	{
		return SNew(SBox).MinDesiredHeight(MinHeight)
		[
			SNew(SButton)
			.ButtonStyle(FCoreStyle::Get(), "NoBorder")
			.ContentPadding(FMargin(0))
			.OnClicked(OnClicked)
			[
				SNew(SBorder)
				.BorderImage(ButtonBrush(Fill))
				.Padding(FMargin(16.0f, 11.0f))
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(FText::FromString(Label))
					.Font(PanelFont(NormalTextSize, bBold))
					.ColorAndOpacity(TextPrimary)
					.Justification(ETextJustify::Center)
				]
			]
		];
	}
}

void SNexaConversationPanel::Construct(const FArguments& InArgs)
{
	Subsystem = InArgs._Subsystem;

	// The panel body. Vertical order is deliberate and fixed:
	// status (pinned top) / conversation (FILLS) / open question /
	// error / input (pinned bottom) / evidence drawer.
	const TSharedRef<SWidget> Body =
		SNew(SBorder)
		.BorderImage(PanelBrush())
		.Padding(FMargin(Gutter))
		[
			SNew(SVerticalBox)

			// ---- header ------------------------------------------------
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.0f)
				  .VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(NSLOCTEXT("Nexa", "PanelTitle", "NEXA"))
					.Font(PanelFont(HeadingTextSize, true))
					.ColorAndOpacity(AccentHead)
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					RoundButton(
						TEXT("Hide"), ButtonQuiet, false,
						FOnClicked::CreateSP(
							this,
							&SNexaConversationPanel::OnToggleCollapsed),
						36.0f)
				]
			]

			// everything below the header hides when collapsed
			+ SVerticalBox::Slot().FillHeight(1.0f)
			[
				SAssignNew(BodyBox, SVerticalBox)

				// ---- status: pinned at the top, stays while scrolling --
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)
				[
					SNew(SBorder)
					.BorderImage(CardBrush(CardStatus))
					.Padding(FMargin(12.0f, 10.0f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth()
						  .VAlign(VAlign_Center).Padding(0, 0, 10, 0)
						[
							SAssignNew(StatusThrobber, SThrobber)
							.NumPieces(3)
						]
						+ SHorizontalBox::Slot().FillWidth(1.0f)
						  .VAlign(VAlign_Center)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()
							[
								SAssignNew(StatusStateText, STextBlock)
								.Font(PanelFont(NormalTextSize, true))
								.ColorAndOpacity(TextPrimary)
								.AutoWrapText(true)
							]
							+ SVerticalBox::Slot().AutoHeight()
							  .Padding(0, 2, 0, 0)
							[
								SAssignNew(StatusDetailText, STextBlock)
								.Font(PanelFont(NormalTextSize))
								.ColorAndOpacity(TextSecondary)
								.AutoWrapText(true)
							]
						]
					]
				]

				// R4: the accountable middle is visible without opening logs.
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)
				[
					SNew(SBorder)
					.BorderImage(CardBrush(CardNexa))
					.Padding(FMargin(12.0f, 8.0f))
					[
						SAssignNew(AccountablePathText, STextBlock)
						.Font(PanelFont(CompactTextSize))
						.ColorAndOpacity(TextSecondary)
						.AutoWrapText(true)
					]
				]

				// ---- the conversation: FILLS whatever is left ----------
				+ SVerticalBox::Slot().FillHeight(1.0f)
				[
					SAssignNew(HistoryScroll, SScrollBox)
					+ SScrollBox::Slot()
					[
						SNew(SVerticalBox)
						// a spacer that shrinks as the conversation grows,
						// so the newest message always sits just above the
						// input rather than at the top of an empty column
						+ SVerticalBox::Slot().AutoHeight()
						[
							SAssignNew(HistoryTopSpacer, SBox)
							.HeightOverride_Lambda([this]() -> FOptionalSize
							{
								if (!HistoryScroll.IsValid()
									|| !HistoryBox.IsValid())
								{
									return FOptionalSize(0.0f);
								}
								const float Available =
									HistoryScroll->GetTickSpaceGeometry()
										.GetLocalSize().Y;
								const float Used =
									HistoryBox->GetDesiredSize().Y;
								return FOptionalSize(
									FMath::Max(0.0f, Available - Used));
							})
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SAssignNew(HistoryBox, SVerticalBox)
						]
					]
				]

				// ---- the open question and its buttons -----------------
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 0)
				[
					SAssignNew(ContextBox, SVerticalBox)
				]

				// ---- errors, in the surface, never only in a log -------
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)
				[
					SAssignNew(ErrorText, STextBlock)
					.Font(PanelFont(NormalTextSize))
					.ColorAndOpacity(AccentWarn)
					.AutoWrapText(true)
					.Visibility(EVisibility::Collapsed)
				]

				// ---- the input: PINNED to the bottom -------------------
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 0)
				[
					SNew(SBorder)
					.BorderImage(CardBrush(CardNexa))
					.Padding(FMargin(10.0f))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SBox)
							.MinDesiredHeight(float(MinInputHeight))
							.MaxDesiredHeight(150.0f)
							[
								SAssignNew(InputBox,
								           SMultiLineEditableTextBox)
								.HintText(NSLOCTEXT(
									"Nexa", "Hint",
									"Ask NEXA anything, or say what you "
									"want to become true."))
								.Font(PanelFont(NormalTextSize))
								.AutoWrapText(true)
								.OnKeyDownHandler(
									FOnKeyDown::CreateSP(
										this,
										&SNexaConversationPanel::
											OnInputKeyDown))
							]
						]
						+ SVerticalBox::Slot().AutoHeight()
						  .Padding(0, 8, 0, 0)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.0f)
							  .VAlign(VAlign_Center)
							[
								SNew(STextBlock)
								.Text(NSLOCTEXT(
									"Nexa", "InputHelp",
									"Enter sends  ·  Shift+Enter for a "
									"new line"))
								.Font(PanelFont(NormalTextSize))
								.ColorAndOpacity(TextSecondary)
							]
							+ SHorizontalBox::Slot().AutoWidth()
							[
								RoundButton(
									TEXT("Send"), ButtonPrimary, true,
									FOnClicked::CreateSP(
										this,
										&SNexaConversationPanel::
											OnSendClicked),
									float(MinButtonHeight))
							]
						]
					]
				]

				// ---- evidence drawer, closed by default ----------------
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 0)
				[
					SNew(SExpandableArea)
					.InitiallyCollapsed(true)
					.AreaTitle(NSLOCTEXT("Nexa", "Drawer",
					                     "Evidence and why (details)"))
					.AreaTitleFont(PanelFont(NormalTextSize, true))
					.BodyContent()
					[
						SNew(SBox).MaxDesiredHeight(280.0f)
						[
							SNew(SScrollBox)
							+ SScrollBox::Slot()
							[
								SAssignNew(DrawerBox, SVerticalBox)
							]
						]
					]
				]
			]
		];

	// DRAG-RESIZABLE: an SSplitter whose left slot is an invisible spacer
	// over the 3D scene and whose right slot is the panel. The handle
	// between them is the drag target, so the human sets the width by
	// pulling the edge - no preset steps, no fixed column.
	// A neutral split now; the real width is applied on the first tick
	// where the viewport reports its true size (see ApplyInitialWidth).
	ChildSlot
	[
		SAssignNew(WidthSplitter, SSplitter)
		.Orientation(Orient_Horizontal)
		.PhysicalSplitterHandleSize(6.0f)
		.HitDetectionSplitterHandleSize(10.0f)
		+ SSplitter::Slot()
		.Value(0.65f)
		[
			// the scene shows through here; input must reach the world
			SNew(SSpacer).Visibility(EVisibility::HitTestInvisible)
		]
		+ SSplitter::Slot()
		.Value(0.35f)
		.MinSize(280.0f)
		[
			Body
		]
	];

	RebuildHistory();
	RebuildContext();
	RebuildDrawer();
	RefreshStatus();
}

void SNexaConversationPanel::Tick(const FGeometry& AllottedGeometry,
                                  const double InCurrentTime,
                                  const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	UNexaOperatingSubsystem* Nexa = Subsystem.Get();
	if (!Nexa)
	{
		return;
	}

	// CHECKPOINT A: the input box's keyboard focus IS the typing state.
	// While focused, the custom viewport client swallows every key Slate
	// did not consume, so no camera control, product shortcut or engine
	// debug binding can fire mid-sentence. Controls return when focus
	// leaves the box.
	if (InputBox.IsValid())
	{
		const bool bFocused =
			InputBox->HasKeyboardFocus()
			|| FSlateApplication::Get().HasFocusedDescendants(
				   InputBox.ToSharedRef());
		if (bFocused != Nexa->IsTypingActive())
		{
			Nexa->SetTypingActive(bFocused);
		}
	}

	ApplyInitialWidth();
	RefreshStatus();   // carries elapsed time, so every frame

	if (Nexa->Revision() != LastRevision)
	{
		LastRevision = Nexa->Revision();
		RebuildHistory();
		RebuildContext();
		RebuildDrawer();
		// scroll on the NEXT tick: the owner's screenshot showed the newest
		// card rendered empty and NEXA's replies below the clipped edge,
		// because ScrollToEnd ran before Slate had laid the new cards out -
		// so it scrolled to the OLD end
		bScrollPending = true;
	}
	else if (bScrollPending)
	{
		bScrollPending = false;
		if (HistoryScroll.IsValid())
		{
			HistoryScroll->ScrollToEnd();
		}
	}
}

void SNexaConversationPanel::ApplyInitialWidth()
{
	if (bWidthApplied || !WidthSplitter.IsValid())
	{
		return;
	}
	const float Width = float(ViewportSize().X);
	if (Width < 200.0f)
	{
		return;   // the viewport has not reported a real size yet
	}
	bWidthApplied = true;
	// the panel takes its share of the viewport, clamped to a comfortable
	// reading width - and the article keeps the rest
	const float Pixels = FMath::Clamp(Width * PanelWidthFraction,
	                                  PanelMinWidth, PanelMaxWidth);
	const float Fraction = FMath::Clamp(Pixels / Width, 0.2f, 0.45f);
	WidthSplitter->SlotAt(0).SetSizeValue(1.0f - Fraction);
	WidthSplitter->SlotAt(1).SetSizeValue(Fraction);
}

void SNexaConversationPanel::RefreshStatus()
{
	UNexaOperatingSubsystem* Nexa = Subsystem.Get();
	if (!Nexa || !StatusStateText.IsValid())
	{
		return;
	}
	FString State;
	FString Detail;
	bool bWorking = false;
	Nexa->DescribeOperationState(State, Detail, bWorking);
	// What is being pointed at belongs in the status line: the human must
	// be able to see what "this" refers to BEFORE asking about it.
	const FString Pointed = Nexa->PointedSubjectName();
	if (!Pointed.IsEmpty())
	{
		Detail = FString::Printf(TEXT("Pointing at: %s.  %s"), *Pointed,
		                         *Detail);
	}
	StatusStateText->SetText(FText::FromString(State));
	StatusDetailText->SetText(FText::FromString(Detail));
	if (AccountablePathText.IsValid())
	{
		AccountablePathText->SetText(FText::FromString(
			NexaUI::BuildAccountablePathSummary(
				Nexa->State(), Nexa->Catalog(),
				static_cast<int32>(Nexa->LoopStage()))));
	}
	if (StatusThrobber.IsValid())
	{
		StatusThrobber->SetVisibility(bWorking ? EVisibility::Visible
		                                       : EVisibility::Collapsed);
	}
}

void SNexaConversationPanel::AddLine(const TSharedRef<SVerticalBox>& Box,
                                     const FString& Text,
                                     const FLinearColor& Color,
                                     bool bHeading)
{
	Box->AddSlot().AutoHeight().Padding(0, bHeading ? 4 : 2, 0, 2)
	[
		SNew(STextBlock)
		.Text(FText::FromString(Text))
		.Font(PanelFont(bHeading ? NexaPanelStyle::HeadingTextSize
		                         : NexaPanelStyle::NormalTextSize,
		                bHeading))
		.ColorAndOpacity(Color)
		.AutoWrapText(true)
	];
}

void SNexaConversationPanel::AddMessageCard(const FString& Speaker,
                                            const FString& Text,
                                            bool bHuman)
{
	// human on the right, NEXA on the left, both inset from the opposite
	// edge - the shape of a conversation, not a log
	HistoryBox->AddSlot().AutoHeight()
	.Padding(bHuman ? 34.0f : 0.0f, 4, bHuman ? 0.0f : 34.0f, 4)
	[
		SNew(SBorder)
		.BorderImage(CardBrush(bHuman ? CardHuman : CardNexa))
		.Padding(FMargin(13.0f, 11.0f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock)
				.Text(FText::FromString(Speaker))
				.Font(PanelFont(NexaPanelStyle::NormalTextSize, true))
				.ColorAndOpacity(bHuman
					? FLinearColor(0.61f, 0.93f, 0.70f)
					: FLinearColor(0.66f, 0.75f, 0.98f))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 0)
			[
				SNew(STextBlock)
				.Text(FText::FromString(Text))
				.Font(PanelFont(NexaPanelStyle::NormalTextSize))
				.ColorAndOpacity(TextPrimary)
				.AutoWrapText(true)
				.LineHeightPercentage(1.15f)
			]
		]
	];
}

void SNexaConversationPanel::RebuildHistory()
{
	if (!HistoryBox.IsValid())
	{
		return;
	}
	HistoryBox->ClearChildren();
	UNexaOperatingSubsystem* Nexa = Subsystem.Get();
	if (!Nexa)
	{
		return;
	}
	// consecutive lines from the same speaker are ONE card: NEXA saying
	// six things in a row is one turn in a conversation, not six
	FString Pending;
	bool bPendingHuman = false;
	bool bHavePending = false;
	for (const NexaCore::FTranscriptRecord& Record
	     : Nexa->State().Transcript())
	{
		const bool bHuman = Record.Speaker == NexaCore::ESpeaker::Human;
		if (bHavePending && bHuman == bPendingHuman)
		{
			Pending += TEXT("\n") + Record.Text;
			continue;
		}
		if (bHavePending)
		{
			AddMessageCard(bPendingHuman ? TEXT("You") : TEXT("NEXA"),
			               Pending, bPendingHuman);
		}
		Pending = Record.Text;
		bPendingHuman = bHuman;
		bHavePending = true;
	}
	if (bHavePending)
	{
		AddMessageCard(bPendingHuman ? TEXT("You") : TEXT("NEXA"), Pending,
		               bPendingHuman);
	}
}

TSharedRef<SWidget> SNexaConversationPanel::DecisionButton(
	const FString& Label, FReply (SNexaConversationPanel::*Handler)(),
	bool bPrimary)
{
	return SNew(SBox).Padding(FMargin(0, 4, 8, 0))
	[
		RoundButton(Label, bPrimary ? ButtonPrimary : ButtonQuiet, bPrimary,
		            FOnClicked::CreateSP(this, Handler),
		            float(NexaPanelStyle::MinButtonHeight))
	];
}

void SNexaConversationPanel::RebuildContext()
{
	if (!ContextBox.IsValid())
	{
		return;
	}
	ContextBox->ClearChildren();
	UNexaOperatingSubsystem* Nexa = Subsystem.Get();
	if (!Nexa)
	{
		return;
	}

	// the open question lives in its own card, so "what am I being asked"
	// is never mixed into the conversation flow
	const TSharedRef<SVerticalBox> Inner = SNew(SVerticalBox);
	bool bAny = false;

	auto AddButtons =
		[this, &Inner, &bAny](
			std::initializer_list<
				TPair<FString, FReply (SNexaConversationPanel::*)()>>
				Buttons)
	{
		const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		bool bFirst = true;
		for (const auto& Pair : Buttons)
		{
			Row->AddSlot().AutoWidth()
			[
				DecisionButton(Pair.Key, Pair.Value, bFirst)
			];
			bFirst = false;
		}
		Inner->AddSlot().AutoHeight()[Row];
		bAny = true;
	};
	auto Line = [&Inner, &bAny](const FString& Text,
	                            const FLinearColor& Colour, bool bHead)
	{
		Inner->AddSlot().AutoHeight().Padding(0, bHead ? 0 : 2, 0, 2)
		[
			SNew(STextBlock)
			.Text(FText::FromString(Text))
			.Font(PanelFont(bHead ? NexaPanelStyle::HeadingTextSize
			                      : NexaPanelStyle::NormalTextSize,
			                bHead))
			.ColorAndOpacity(Colour)
			.AutoWrapText(true)
		];
		bAny = true;
	};

	switch (Nexa->LoopStage())
	{
	case NexaCore::ELoopStage::AwaitingAuthority:
	{
		Line(TEXT("NEXA is asking your permission"), AccentHead, true);
		if (const NexaCore::FAuthorityRecord* Authority =
			    Nexa->State().FindAuthority(Nexa->ActiveAuthorityId()))
		{
			Line(FString::Printf(TEXT("What: %s"),
			                     *Authority->RequestedFor), TextPrimary,
			     false);
			Line(FString::Printf(TEXT("Where it may write: %s"),
			                     *Authority->Scope), TextSecondary, false);
		}
		if (Nexa->State().Decisions().Num() > 0)
		{
			Line(FString::Printf(
				     TEXT("Why: %s"),
				     *Nexa->State().Decisions().Last().Reason),
			     TextSecondary, false);
		}
		Line(FString::Printf(TEXT("Executor: %s"),
		                     *Nexa->ExecutorProviderId()), TextSecondary,
		     false);
		Line(TEXT("Verification: NEXA recomputes the requirement from the "
		          "domain model AND an independent derivation, re-runs the "
		          "model at the proposed value, and rejects on any "
		          "disagreement."), TextSecondary, false);
		AddButtons({
			{ TEXT("Grant this bounded action"),
			  &SNexaConversationPanel::OnProceedClicked },
			{ TEXT("Refuse"),
			  &SNexaConversationPanel::OnDeclineClicked } });
		break;
	}
	case NexaCore::ELoopStage::InFlight:
		AddButtons({
			{ TEXT("Cancel this task"),
			  &SNexaConversationPanel::OnDeclineClicked } });
		break;
	case NexaCore::ELoopStage::AwaitingAcceptance:
	{
		Line(TEXT("A verified proposal needs YOUR decision"), AccentHead,
		     true);
		const NexaCore::FVerifierFinding& Finding =
			Nexa->LastVerification();
		Line(FString::Printf(TEXT("Proposed: %s = %.3f"),
		                     *Finding.AdjustableTargetId,
		                     Finding.ProposedValue), TextPrimary, false);
		for (const FString& Text : Finding.Recomputation)
		{
			Line(Text, TextSecondary, false);
		}
		// CAPABILITY F.2: the precise before/after over EVERY assessment -
		// improved, worsened and unchanged all shown, so acceptance is an
		// informed decision, not a button press
		for (const FString& Text : Finding.BeforeAfter)
		{
			Line(Text, TextSecondary, false);
		}
		if (Nexa->State().Decisions().Num() > 0)
		{
			const NexaCore::FDecisionRecord& Decision =
				Nexa->State().Decisions().Last();
			if (const NexaCore::FRouteRecord* Route =
				    Nexa->State().FindRoute(Decision.ChosenRouteId))
			{
				for (const FString& Consequence : Route->Consequences)
				{
					Line(FString::Printf(TEXT("Consequence: %s"),
					                     *Consequence), TextSecondary,
					     false);
				}
			}
		}
		AddButtons({
			{ TEXT("Accept verified proposal"),
			  &SNexaConversationPanel::OnProceedClicked },
			{ TEXT("Reject proposal"),
			  &SNexaConversationPanel::OnDeclineClicked } });
		break;
	}
	case NexaCore::ELoopStage::AwaitingCorrection:
		Line(TEXT("The result FAILED NEXA's checks"), AccentWarn, true);
		Line(Nexa->LastVerification().FailureDetail, AccentWarn, false);
		AddButtons({
			{ TEXT("Request correction"),
			  &SNexaConversationPanel::OnProceedClicked },
			{ TEXT("Reject and stop"),
			  &SNexaConversationPanel::OnDeclineClicked } });
		break;
	default:
		switch (Nexa->Stage())
		{
		case ENexaConversationStage::AwaitingJudgement:
			Line(TEXT("Is that right?"), AccentHead, true);
			AddButtons({
				{ TEXT("Yes, that is what I want"),
				  &SNexaConversationPanel::OnAcceptUnderstanding },
				{ TEXT("I cannot tell yet"),
				  &SNexaConversationPanel::OnCannotTell } });
			Line(TEXT("Or just type the correction below."), TextSecondary,
			     false);
			break;
		case ENexaConversationStage::AwaitingAnswer:
			Line(TEXT("NEXA asked you something - answer below"),
			     AccentHead, true);
			AddButtons({
				{ TEXT("I cannot tell yet"),
				  &SNexaConversationPanel::OnCannotTell } });
			break;
		default:
			break;
		}
		break;
	}

	if (!bAny)
	{
		return;
	}
	ContextBox->AddSlot().AutoHeight()
	[
		SNew(SBorder)
		.BorderImage(CardBrush(CardAsk))
		.Padding(FMargin(13.0f, 11.0f))
		[
			Inner
		]
	];
}

void SNexaConversationPanel::RebuildDrawer()
{
	if (!DrawerBox.IsValid())
	{
		return;
	}
	DrawerBox->ClearChildren();
	UNexaOperatingSubsystem* Nexa = Subsystem.Get();
	if (!Nexa)
	{
		return;
	}
	const TSharedRef<SVerticalBox> Box = DrawerBox.ToSharedRef();
	for (const NexaUI::FConversationLine& Line
	     : NexaUI::BuildPurposePanel(Nexa->State()))
	{
		AddLine(Box, Line.Text,
		        Line.Role == NexaUI::ELineRole::Header ? AccentHead
		                                               : TextSecondary,
		        Line.Role == NexaUI::ELineRole::Header);
	}
	for (const NexaUI::FConversationLine& Line
	     : NexaUI::BuildEvidencePanel(Nexa->Catalog()))
	{
		AddLine(Box, Line.Text,
		        Line.Role == NexaUI::ELineRole::Header ? AccentHead
		                                               : TextSecondary,
		        Line.Role == NexaUI::ELineRole::Header);
	}
}

void SNexaConversationPanel::SetError(const FString& Text)
{
	if (ErrorText.IsValid())
	{
		// words first, colour second: the message names itself an error
		ErrorText->SetText(FText::FromString(
			Text.IsEmpty() ? FString()
			               : FString::Printf(TEXT("Error: %s"), *Text)));
		ErrorText->SetVisibility(Text.IsEmpty() ? EVisibility::Collapsed
		                                        : EVisibility::Visible);
	}
}

FReply SNexaConversationPanel::OnToggleCollapsed()
{
	bCollapsed = !bCollapsed;
	if (BodyBox.IsValid())
	{
		BodyBox->SetVisibility(bCollapsed ? EVisibility::Collapsed
		                                  : EVisibility::Visible);
	}
	return FReply::Handled();
}

FReply SNexaConversationPanel::OnInputKeyDown(const FGeometry& Geometry,
                                              const FKeyEvent& KeyEvent)
{
	if (KeyEvent.GetKey() == EKeys::Enter && !KeyEvent.IsShiftDown())
	{
		return OnSendClicked();
	}
	return FReply::Unhandled();   // Shift+Enter and everything else: type
}

FReply SNexaConversationPanel::OnSendClicked()
{
	UNexaOperatingSubsystem* Nexa = Subsystem.Get();
	if (!Nexa || !InputBox.IsValid())
	{
		return FReply::Handled();
	}
	FString Error;
	if (Nexa->SubmitFromUi(InputBox->GetText().ToString(),
	                       NexaCore::Actors::Owner, Error))
	{
		InputBox->SetText(FText::GetEmpty());
		SetError(FString());
	}
	else
	{
		SetError(Error);
	}
	return FReply::Handled();
}

FReply SNexaConversationPanel::OnProceedClicked()
{
	if (UNexaOperatingSubsystem* Nexa = Subsystem.Get())
	{
		FString Error;
		SetError(Nexa->Proceed(NexaCore::Actors::Owner, Error)
			         ? FString() : Error);
	}
	return FReply::Handled();
}

FReply SNexaConversationPanel::OnDeclineClicked()
{
	if (UNexaOperatingSubsystem* Nexa = Subsystem.Get())
	{
		FString Error;
		SetError(Nexa->Decline(NexaCore::Actors::Owner, Error)
			         ? FString() : Error);
	}
	return FReply::Handled();
}

FReply SNexaConversationPanel::OnAcceptUnderstanding()
{
	if (UNexaOperatingSubsystem* Nexa = Subsystem.Get())
	{
		FString Error;
		SetError(Nexa->AcceptUnderstanding(NexaCore::Actors::Owner, Error)
			         ? FString() : Error);
	}
	return FReply::Handled();
}

FReply SNexaConversationPanel::OnCannotTell()
{
	if (UNexaOperatingSubsystem* Nexa = Subsystem.Get())
	{
		FString Error;
		SetError(Nexa->MarkUnresolved(NexaCore::Actors::Owner, Error)
			         ? FString() : Error);
	}
	return FReply::Handled();
}
