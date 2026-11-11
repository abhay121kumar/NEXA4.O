#include "NexaStudioPanel.h"
#include "NexaLog.h"

#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "GameFramework/PlayerController.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Widgets/SLeafWidget.h"
#include "NexaCameraPawn.h"
#include "NexaEntityActor.h"
#include "NexaIcon.h"
#include "NexaProjectionSubsystem.h"
#include "NexaRenderModel.h"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/planning/vocabulary.hpp"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/STableRow.h"

#include <algorithm>
#include <utility>

// ---------------------------------------------------------------------------------------------------------------
// The look
//
// One dark, cool palette. The created world is the only bright thing on the screen; every surface here is a dark
// translucent pane with a hairline edge, so the interface reads as glass laid over the world rather than as panels
// competing with it. Colour carries meaning and nothing else: blue is what you can do, green is what is alive or
// done, red-orange is a refusal, and three weights of grey say how much a piece of text matters.
// ---------------------------------------------------------------------------------------------------------------
namespace NexaLook
{
	// The room is white, so the interface is light: dark text on pale glass. This palette was dark until the owner
	// asked for a white background, and a dark palette over a white room is unreadable - pale text on pale ground.
	// Surfaces are still glass rather than solid cards; only which side of the contrast they sit on has changed.
	static const FLinearColor Glass       (1.000f, 1.000f, 1.000f, 0.78f);   // floating cards
	static const FLinearColor GlassDeep   (1.000f, 1.000f, 1.000f, 0.88f);   // the command bar, which must stay legible
	static const FLinearColor Sunken      (0.000f, 0.000f, 0.000f, 0.045f);  // wells inside a card
	static const FLinearColor Raised      (0.000f, 0.000f, 0.000f, 0.055f);  // a hovered surface
	static const FLinearColor Edge        (0.000f, 0.000f, 0.000f, 0.100f);  // a hairline, not a border
	static const FLinearColor EdgeLit     (0.000f, 0.000f, 0.000f, 0.180f);
	static const FLinearColor Clear       (0.000f, 0.000f, 0.000f, 0.000f);

	// Blue is the accent, so it is spent in three places only: the thing you are pointing with, the thing you press
	// to send, and the small mark on whatever is currently selected. Everywhere else is grey.
	static const FLinearColor Accent      (0.114f, 0.400f, 0.906f, 1.000f);
	static const FLinearColor AccentWash  (0.114f, 0.400f, 0.906f, 0.120f);
	static const FLinearColor AccentEdge  (0.114f, 0.400f, 0.906f, 0.420f);
	static const FLinearColor AliveGreen  (0.086f, 0.596f, 0.318f, 1.000f);  // live, and finished steps
	static const FLinearColor Refusal     (0.784f, 0.239f, 0.153f, 1.000f);

	static const FLinearColor Bright      (0.078f, 0.098f, 0.129f, 1.000f);  // headings and answers
	static const FLinearColor Plain       (0.286f, 0.325f, 0.380f, 1.000f);  // ordinary text
	static const FLinearColor Quiet       (0.404f, 0.443f, 0.502f, 1.000f);  // labels and things not yet reached

	/**
	 * A rounded, optionally outlined brush, kept for the life of the application.
	 *
	 * Owning these means the interface never depends on a style asset that a packaged build might not carry, and
	 * the cache means a card rebuilt on every refresh does not allocate a brush each time.
	 */
	static const FSlateBrush* Round(const FLinearColor& Fill, float Radius, const FLinearColor& Outline = Clear, float Width = 0.f)
	{
		struct FKept { FLinearColor Fill, Outline; float Radius, Width; TUniquePtr<FSlateRoundedBoxBrush> Brush; };
		static TArray<TUniquePtr<FKept>> Cache;
		for (const TUniquePtr<FKept>& K : Cache)
		{
			if (K->Fill.Equals(Fill) && K->Outline.Equals(Outline) && K->Radius == Radius && K->Width == Width)
				return K->Brush.Get();
		}
		TUniquePtr<FKept> K = MakeUnique<FKept>();
		K->Fill = Fill; K->Outline = Outline; K->Radius = Radius; K->Width = Width;
		K->Brush = MakeUnique<FSlateRoundedBoxBrush>(Fill, Radius, Outline, Width);
		const FSlateBrush* Out = K->Brush.Get();
		Cache.Add(MoveTemp(K));
		return Out;
	}

	/**
	 * Lists on glass. Slate's core list style paints a dark recessed well behind every list - right for the editor,
	 * wrong inside a white card, where it read as a black box. These keep the core style's behaviour and remove its
	 * paint: the list shows the card through it, and a row is only text until it is selected.
	 */
	static const FTableViewStyle* ListStyle()
	{
		static FTableViewStyle Style = FTableViewStyle(FCoreStyle::Get().GetWidgetStyle<FTableViewStyle>("ListView"))
			.SetBackgroundBrush(FSlateNoResource());
		return &Style;
	}
	static const FTableRowStyle* RowStyle()
	{
		static FTableRowStyle Style = FTableRowStyle(FCoreStyle::Get().GetWidgetStyle<FTableRowStyle>("TableView.Row"))
			.SetEvenRowBackgroundBrush(FSlateNoResource()).SetOddRowBackgroundBrush(FSlateNoResource())
			.SetEvenRowBackgroundHoveredBrush(FSlateNoResource()).SetOddRowBackgroundHoveredBrush(FSlateNoResource())
			.SetActiveBrush(FSlateNoResource()).SetActiveHoveredBrush(FSlateNoResource())
			.SetInactiveBrush(FSlateNoResource()).SetInactiveHoveredBrush(FSlateNoResource())
			.SetSelectorFocusedBrush(FSlateNoResource())
			.SetTextColor(FSlateColor(Plain)).SetSelectedTextColor(FSlateColor(Accent));
		return &Style;
	}

	/** Text. Sizes are absolute here: this is a desktop application read at arm's length, not a developer overlay. */
	static FSlateFontInfo Font(int32 Size, bool bBold = false)
	{
		return FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size);
	}

	/** A button that is a rounded surface: quiet at rest, a shade lighter under the pointer, no border shouting. */
	static const FButtonStyle* Button(const FLinearColor& Fill, const FLinearColor& Hover, float Radius,
	                                  const FLinearColor& Outline = Clear, float Width = 0.f)
	{
		struct FKept { FLinearColor Fill, Hover, Outline; float Radius, Width; TUniquePtr<FButtonStyle> Style; };
		static TArray<TUniquePtr<FKept>> Cache;
		for (const TUniquePtr<FKept>& K : Cache)
		{
			if (K->Fill.Equals(Fill) && K->Hover.Equals(Hover) && K->Outline.Equals(Outline)
			    && K->Radius == Radius && K->Width == Width) return K->Style.Get();
		}
		FLinearColor Down = Hover; Down.A = FMath::Min(1.f, Down.A * 1.6f + 0.05f);
		TUniquePtr<FKept> K = MakeUnique<FKept>();
		K->Fill = Fill; K->Hover = Hover; K->Outline = Outline; K->Radius = Radius; K->Width = Width;
		K->Style = MakeUnique<FButtonStyle>();
		K->Style->SetNormal(*Round(Fill, Radius, Outline, Width))
		        .SetHovered(*Round(Hover, Radius, Outline, Width))
		        .SetPressed(*Round(Down, Radius, Outline, Width))
		        .SetDisabled(*Round(Fill, Radius, Outline, Width))
		        .SetNormalPadding(FMargin(0))
		        .SetPressedPadding(FMargin(0));
		const FButtonStyle* Out = K->Style.Get();
		Cache.Add(MoveTemp(K));
		return Out;
	}

	/** A text box with no chrome of its own: it lives inside a surface that has already been drawn. */
	static const FEditableTextBoxStyle* TextBox(int32 Size)
	{
		struct FKept { int32 Size; TUniquePtr<FEditableTextBoxStyle> Style; };
		static TArray<TUniquePtr<FKept>> Cache;
		for (const TUniquePtr<FKept>& K : Cache) if (K->Size == Size) return K->Style.Get();
		TUniquePtr<FKept> K = MakeUnique<FKept>();
		K->Size = Size;
		K->Style = MakeUnique<FEditableTextBoxStyle>();
		K->Style->SetBackgroundImageNormal(*Round(Clear, 0.f))
		        .SetBackgroundImageHovered(*Round(Clear, 0.f))
		        .SetBackgroundImageFocused(*Round(Clear, 0.f))
		        .SetBackgroundImageReadOnly(*Round(Clear, 0.f))
		        .SetFont(Font(Size))
		        .SetForegroundColor(Bright)
		        .SetFocusedForegroundColor(Bright)
		        .SetPadding(FMargin(0, 2));
		const FEditableTextBoxStyle* Out = K->Style.Get();
		Cache.Add(MoveTemp(K));
		return Out;
	}

	/** A hairline rule. */
	static TSharedRef<SWidget> Rule(float Above = 12.f, float Below = 12.f)
	{
		return SNew(SBox).HeightOverride(1.f).Padding(FMargin(0, Above, 0, Below))
			[ SNew(SImage).Image(Round(Edge, 0.f)) ];
	}

	/**
	 * A kind, said the way a person would say it.
	 *
	 * Categories are dotted machine paths - furniture.part.foot_ring, machine.part - and listing them raw told a
	 * person who asked for a stool that it was made of "14 x Machine.part" and "1 x Furniture.part.seat". The last
	 * segment is the useful word, except when that word is just "part", where the one before it carries the meaning.
	 */
	static FString PlainKind(const FString& Category)
	{
		TArray<FString> Segments;
		Category.ParseIntoArray(Segments, TEXT("."), true);
		if (Segments.Num() == 0) return Category;
		FString Word = Segments.Last();
		if (Word.Equals(TEXT("part"), ESearchCase::IgnoreCase) && Segments.Num() > 1)
			Word = Segments[Segments.Num() - 2] + TEXT(" part");
		Word = Word.Replace(TEXT("_"), TEXT(" ")).TrimStartAndEnd();
		if (!Word.IsEmpty()) Word[0] = FChar::ToUpper(Word[0]);
		return Word;
	}

	/** A word a person can read, from an identifier a machine wrote: connecting_rod_1 becomes "Connecting rod 1". */
	static FString Human(const FString& Raw)
	{
		FString Out = Raw.Replace(TEXT("_"), TEXT(" ")).Replace(TEXT("-"), TEXT(" ")).TrimStartAndEnd();
		if (Out.IsEmpty()) return Out;
		Out[0] = FChar::ToUpper(Out[0]);
		return Out;
	}
}

using namespace NexaLook;

namespace
{
// What NEXA says reads as a sentence: a capital first and a full stop last (2026-10-02: "no size is known for the Walls
// yet, ... make the Walls 2 m long" had neither).
FString AsSentence(FString S)
{
	S.TrimStartAndEndInline();
	if (S.IsEmpty()) return S;
	S[0] = FChar::ToUpper(S[0]);
	const TCHAR End = S[S.Len() - 1];
	if (End != TEXT('.') && End != TEXT('?') && End != TEXT('!') && End != TEXT(':')) S += TEXT(".");
	return S;
}

// The seven steps a person reads while the model works, in ENexaStep's order: one list for the Steps tab and the
// timeline strip (2026-11-07, the review of the owner's run of 17:15: the strip said 0.00 s while NEXA thought)
const TCHAR* const StepNames[] = { TEXT("Naming the thing and its systems"), TEXT("Listing the parts"), TEXT("How the parts nest"),
	TEXT("How the parts connect"), TEXT("Sizes, materials and what each part is"), TEXT("Motion, if it operates"), TEXT("Built as a first rough version") };
const TCHAR* StepName(ENexaStep Step) { return StepNames[FMath::Clamp(static_cast<int32>(Step), 0, 6)]; }
}

// ---------------------------------------------------------------------------------------------------------------
// A grip a person drags to make a card wider or taller (owner, 2026-10-02: "where ever the widget showing text make it
// flexible in size"). It reports how far the pointer moved along its axis, in the panel's own units; the card decides
// what that means and how far it may go. It lies along a whole edge of the one card: a small mark at rest, the whole
// edge lit under the pointer, a resize cursor always.
// ---------------------------------------------------------------------------------------------------------------
DECLARE_DELEGATE_OneParam(FNexaDrag, float);

class SNexaDragHandle : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SNexaDragHandle) : _Across(true) {}
		SLATE_ARGUMENT(bool, Across)          // true: a vertical bar dragged left and right; false: a bar dragged up and down
		SLATE_EVENT(FNexaDrag, OnDrag)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs) { bAcross = InArgs._Across; OnDrag = InArgs._OnDrag; }

	virtual FVector2D ComputeDesiredSize(float) const override { return bAcross ? FVector2D(12.f, 24.f) : FVector2D(96.f, 12.f); }

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out,
	                      int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override
	{
		// The grip lies along a card's whole edge, so the edge can be taken anywhere and the card stretched. At rest it is
		// a short quiet mark in the middle of the edge; under the pointer, or while dragged, the whole edge lights. (Until
		// 2026-10-02 it was a 96 px bar centred on the space beside the card, and with no card there it stood alone in the
		// middle of the empty screen - the owner's first screenshot of 17:17.) Drawn with lines, as the icons are.
		const FVector2D Size = Geometry.GetLocalSize();
		const bool bLit = bDragging || IsHovered();
		const double Along = bAcross ? Size.Y : Size.X;
		const double Half = bLit ? FMath::Max(0.0, Along * 0.5 - 4.0) : FMath::Min(20.0, Along * 0.5);
		TArray<FVector2D> Points;
		if (bAcross) { Points.Add(FVector2D(Size.X * 0.5, Size.Y * 0.5 - Half)); Points.Add(FVector2D(Size.X * 0.5, Size.Y * 0.5 + Half)); }
		else { Points.Add(FVector2D(Size.X * 0.5 - Half, Size.Y * 0.5)); Points.Add(FVector2D(Size.X * 0.5 + Half, Size.Y * 0.5)); }
		const FLinearColor Ink = bLit ? FLinearColor(Accent.R, Accent.G, Accent.B, 0.75f) : FLinearColor(0.f, 0.f, 0.f, 0.16f);
		FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, Ink, true, 3.f);
		return Layer + 1;
	}
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		if (Event.GetEffectingButton() != EKeys::LeftMouseButton) return FReply::Unhandled();
		bDragging = true; Last = Event.GetScreenSpacePosition();
		return FReply::Handled().CaptureMouse(SharedThis(this));
	}
	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		if (!bDragging) return FReply::Unhandled();
		const FVector2D Now = Event.GetScreenSpacePosition();
		const FVector2D Moved = (Now - Last) / FMath::Max(0.01f, Geometry.Scale);
		Last = Now;
		OnDrag.ExecuteIfBound(bAcross ? Moved.X : Moved.Y);
		return FReply::Handled();
	}
	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		if (!bDragging) return FReply::Unhandled();
		bDragging = false;
		return FReply::Handled().ReleaseMouseCapture();
	}
	virtual FCursorReply OnCursorQuery(const FGeometry&, const FPointerEvent&) const override
	{
		return FCursorReply::Cursor(bAcross ? EMouseCursor::ResizeLeftRight : EMouseCursor::ResizeUpDown);
	}

private:
	bool bAcross = true, bDragging = false;
	FVector2D Last = FVector2D::ZeroVector;
	FNexaDrag OnDrag;
};

// ---------------------------------------------------------------------------------------------------------------
// The rooms' names (2026-11-04, the owner's request: "tag name is must" - NEXA-3's labels, web/gl/labels.js, copied).
// Every room drawn now - standing or in a draft - carries a pill with its own name, the name it is said back by, and its
// size in feet ("18'x13'", NEXA-3's). NEXA-3's laws carry over: where people live and cook, and the biggest room they sleep
// in on each storey, always speak; the others speak when the view gives them room (the fit rule: the name against the
// room's width on the screen, never a zoom number); every tag is quieter while the view moves and the others dim while one
// room is chosen; a tag never leaves its room; and a room that a solid wall of another storey hides from the eye is not
// named (a trace four times a second, through glass and past whatever the view lifted away). Which rooms speak: the real
// view names only the chosen room, as NEXA-3's building view does; Inside names every room; a floor at a time names its
// own. Drawn over the world, never in the way of a click; nothing here reaches the world.
// ---------------------------------------------------------------------------------------------------------------
class SNexaRoomTags : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SNexaRoomTags) {}
		SLATE_ARGUMENT(TWeakObjectPtr<UNexaProjectionSubsystem>, Subsystem)
		SLATE_ARGUMENT(TWeakObjectPtr<ANexaCameraPawn>, Camera)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs) { Subsystem = InArgs._Subsystem; Camera = InArgs._Camera; }
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1.f, 1.f); }
	int32 ShownCount() const { return LastShown; }
	const FString& ShownNames() const { return LastNames; }

	virtual void Tick(const FGeometry& Geometry, const double Now, const float Delta) override
	{
		SLeafWidget::Tick(Geometry, Now, Delta);
		APlayerController* PC = Controller();
		if (!PC || !PC->PlayerCameraManager || !Subsystem.IsValid()) return;
		const FVector Eye = PC->PlayerCameraManager->GetCameraLocation();
		const FRotator Facing = PC->PlayerCameraManager->GetCameraRotation();
		bQuiet = !Eye.Equals(LastEye, 0.5) || !Facing.Equals(LastFacing, 0.05f);   // the hand is moving the view
		LastEye = Eye; LastFacing = Facing;
		if (Now - LastRead < 0.25) return;   // NEXA-3 reads what hides a room every 250 ms
		LastRead = Now;
		Tags = Subsystem->RoomTags();
		Covered.Init(false, Tags.Num());
		if (!Subsystem->SeeInside() && Subsystem->ShownStorey() < 0) return;   // the real view names the chosen room alone
		UWorld* World = PC->GetWorld();
		if (!World) return;
		// a room's floor is in the way too (2026-11-05, the owner's review: from above the whole house, inside, the rooms of the
		// floor below were named through the floor above - names floating over rooms they were not on)
		static const FString RoomLayer = UTF8_TO_TCHAR(nexa::planning::vocabulary::plainRoleNoun("space", false).c_str());
		for (int32 i = 0; i < Tags.Num(); ++i)
		{
			const FVector At = Anchor(Tags[i]);
			FVector Dir = At - Eye;
			const double Dist = Dir.Size();
			if (Dist < 50.0) continue;
			Dir /= Dist;
			FCollisionQueryParams Params(SCENE_QUERY_STAT(NexaRoomTag), false);
			for (int32 Try = 0; Try < 12; ++Try)
			{
				FHitResult Hit;
				if (!World->LineTraceSingleByChannel(Hit, Eye, At - Dir * 40.0, ECC_Visibility, Params) || !Hit.GetActor()) break;
				const ANexaEntityActor* A = Cast<ANexaEntityActor>(Hit.GetActor());
				// NEXA-3: only a wall of another storey hides a room's name; glass, and what the view lifted away, never does. And
				// the floor of a room on another storey (2026-11-05): it is drawn solid while looking inside
				if (A && !A->IsHidden() && !A->UsingGlass() && (A->IsEnvelope() || A->LayerName() == RoomLayer) && Subsystem->StoreyIndexOf(A) != Tags[i].Storey) { Covered[i] = true; break; }
				Params.AddIgnoredActor(Hit.GetActor());
			}
		}
	}

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out,
	                      int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override
	{
		LastShown = 0; LastNames.Reset();
		APlayerController* PC = Controller();
		if (!PC || !Subsystem.IsValid() || Tags.IsEmpty() || !FSlateApplication::IsInitialized()) return Layer;
		int32 ViewW = 0, ViewH = 0;
		PC->GetViewportSize(ViewW, ViewH);
		if (ViewW <= 0 || ViewH <= 0) return Layer;
		const FVector2D Local = Geometry.GetLocalSize();
		const FVector2D ToLocal(Local.X / ViewW, Local.Y / ViewH);   // the viewport's pixels in this panel's own units
		auto Project = [PC, ToLocal](const FVector& WorldCm, FVector2D& OutAt)
		{
			FVector2D Pixels;
			if (!PC->ProjectWorldLocationToScreen(WorldCm, Pixels, false)) return false;
			OutAt = Pixels * ToLocal;
			return true;
		};
		const bool bInside = Subsystem->SeeInside();
		const int32 Floor = Subsystem->ShownStorey();
		bool bAnyChosen = false;
		for (const UNexaProjectionSubsystem::FRoomTag& T : Tags) bAnyChosen |= T.bSelected;
		const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
		// NEXA-3's pill (web/gl/index.html .lbl): rgba(255,254,250,.66), radius 9, a soft shadow rgba(74,60,45,.2); the name
		// #4a3f33, the size #8a7f70; the chosen room rgba(255,251,244,.94) with a 1.6 px #c75b2a outline
		static const FLinearColor PillFill(FColor(255, 254, 250, 168)), ChosenFill(FColor(255, 251, 244, 240)), Shadow(FColor(74, 60, 45, 36));
		static const FLinearColor NameInk(FColor(74, 63, 51)), SizeInk(FColor(138, 127, 112)), ChosenEdge(FColor(199, 91, 42));
		// the chosen room first, then by how much a tag matters (tier), so where two would lie on each other the one that matters
		// more is read and the other waits until the view gives it room (2026-11-04: two pills drawn half over each other)
		TArray<int32> Order;
		for (int32 i = 0; i < Tags.Num(); ++i) Order.Add(i);
		Order.StableSort([this](int32 A, int32 B) { return Tags[A].bSelected != Tags[B].bSelected ? Tags[A].bSelected : Tags[A].Tier < Tags[B].Tier; });
		TArray<FSlateRect> Drawn;
		for (const int32 i : Order)
		{
			const UNexaProjectionSubsystem::FRoomTag& T = Tags[i];
			const bool bChosen = T.bSelected;
			if (!bChosen && !(Floor >= 0 ? T.Storey == Floor : bInside)) continue;
			if (!bChosen && Covered.IsValidIndex(i) && Covered[i]) continue;
			FVector2D Centre;
			if (!Project(Anchor(T), Centre)) continue;
			// the fit rule (NEXA-3): the room's width on the screen, at its floor through its middle - the larger of its two
			// sides, so a room seen end-on still has its width
			const double Z = T.CentreCm.Z;
			double Room = 0.0;
			FVector2D A0, A1;
			if (Project(FVector(T.CentreCm.X - T.ExtentCm.X * 0.5, T.CentreCm.Y, Z), A0) && Project(FVector(T.CentreCm.X + T.ExtentCm.X * 0.5, T.CentreCm.Y, Z), A1)) Room = FMath::Max(Room, FMath::Abs(A1.X - A0.X));
			if (Project(FVector(T.CentreCm.X, T.CentreCm.Y - T.ExtentCm.Y * 0.5, Z), A0) && Project(FVector(T.CentreCm.X, T.CentreCm.Y + T.ExtentCm.Y * 0.5, Z), A1)) Room = FMath::Max(Room, FMath::Abs(A1.X - A0.X));
			const FSlateFontInfo NameFont = Font(T.Tier == 3 ? 9 : 10), SizeFont = Font(8);
			const FString SizeWords = FString::Printf(TEXT("%d'×%d'"), T.WidthFeet, T.DepthFeet);
			const FVector2D NameSize = Measure->Measure(T.Name, NameFont), SizeSize = Measure->Measure(SizeWords, SizeFont);
			const double Need = NameSize.X + 14.0;
			if (!bChosen && T.Tier >= 2 && Need > FMath::Max(Room, 30.0) * 1.55) continue;
			if (!bChosen && T.Tier == 3 && Room < Need * 0.9) continue;
			const FVector2D Pill(FMath::Max(NameSize.X, SizeSize.X) + 16.0, NameSize.Y + SizeSize.Y + 4.0);
			// where the pill would lie on one already drawn it moves up or down by its own height, staying by its room; one
			// of the rooms that always speak (NEXA-3's law: where people live and cook never vanish) is drawn even with no room
			// near it, the others wait until the view gives them room
			auto RectAt = [&Pill](const FVector2D& At) { return FSlateRect(static_cast<float>(At.X - 2.0), static_cast<float>(At.Y - 2.0), static_cast<float>(At.X + Pill.X + 2.0), static_cast<float>(At.Y + Pill.Y + 2.0)); };
			auto Free = [&Drawn](const FSlateRect& Here) { return !Drawn.ContainsByPredicate([&Here](const FSlateRect& R) { return FSlateRect::DoRectanglesIntersect(R, Here); }); };
			const double Step = Pill.Y + 3.0;
			// how far up and down the room itself reaches on the screen, at the name's height: a pill moved off another stays
			// over its own room (2026-11-05, the owner's review: "not outside their room")
			double RoomTop = Centre.Y, RoomBottom = Centre.Y;
			for (int32 Corner = 0; Corner < 4; ++Corner)
			{
				FVector2D C;
				const FVector At(T.CentreCm.X + ((Corner & 1) ? 0.5 : -0.5) * T.ExtentCm.X, T.CentreCm.Y + ((Corner & 2) ? 0.5 : -0.5) * T.ExtentCm.Y, Anchor(T).Z);
				if (Project(At, C)) { RoomTop = FMath::Min(RoomTop, C.Y); RoomBottom = FMath::Max(RoomBottom, C.Y); }
			}
			FVector2D TopLeft = Centre - Pill * 0.5;
			bool bPlaced = bChosen;
			if (!bPlaced)
				for (const double Shift : {0.0, -Step, Step, -2.0 * Step, 2.0 * Step})
				{
					const FVector2D At = Centre - Pill * 0.5 + FVector2D(0.0, Shift);
					if (Shift != 0.0 && (At.Y + Pill.Y * 0.5 < RoomTop || At.Y + Pill.Y * 0.5 > RoomBottom)) continue;   // off its room
					if (Free(RectAt(At))) { TopLeft = At; bPlaced = true; break; }
				}
			if (!bPlaced && T.Tier != 1) continue;
			Drawn.Add(RectAt(TopLeft));
			const float Alpha = (bQuiet ? 0.5f : 1.f) * (bAnyChosen && !bChosen ? 0.4f : 1.f) * (T.Tier == 3 ? 0.85f : 1.f);
			auto Box = [&](const FVector2D& At, const FVector2D& Size, const FSlateBrush* Brush, int32 OnLayer)
			{
				FSlateDrawElement::MakeBox(Out, OnLayer, Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(At)), Brush, ESlateDrawEffect::None, FLinearColor(1.f, 1.f, 1.f, Alpha));
			};
			auto Words = [&](const FString& Text, const FSlateFontInfo& WithFont, const FVector2D& At, const FVector2D& Size, const FLinearColor& Ink)
			{
				FSlateDrawElement::MakeText(Out, Layer + 2, Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(At)), Text, WithFont, ESlateDrawEffect::None, FLinearColor(Ink.R, Ink.G, Ink.B, Ink.A * Alpha));
			};
			Box(TopLeft + FVector2D(-1.0, 1.0), Pill + FVector2D(2.0, 2.0), Round(Shadow, 10.f), Layer);
			Box(TopLeft, Pill, bChosen ? Round(ChosenFill, 9.f, ChosenEdge, 1.6f) : Round(PillFill, 9.f), Layer + 1);
			Words(T.Name, NameFont, FVector2D(Centre.X - NameSize.X * 0.5, TopLeft.Y + 2.0), NameSize, NameInk);
			Words(SizeWords, SizeFont, FVector2D(Centre.X - SizeSize.X * 0.5, TopLeft.Y + 2.0 + NameSize.Y), SizeSize, SizeInk);
			++LastShown;
			LastNames += (LastNames.IsEmpty() ? TEXT("") : TEXT(", ")) + T.Name + TEXT(" ") + SizeWords;
		}
		return Layer + 3;
	}

private:
	APlayerController* Controller() const
	{
		UWorld* World = Camera.IsValid() ? Camera->GetWorld() : nullptr;
		return World ? World->GetFirstPlayerController() : nullptr;
	}
	// NEXA-3 anchors a name 0.9 m above the room's floor, in the room's middle
	static FVector Anchor(const UNexaProjectionSubsystem::FRoomTag& T) { return FVector(T.CentreCm.X, T.CentreCm.Y, T.CentreCm.Z + 90.0); }

	TWeakObjectPtr<UNexaProjectionSubsystem> Subsystem;
	TWeakObjectPtr<ANexaCameraPawn> Camera;
	TArray<UNexaProjectionSubsystem::FRoomTag> Tags;
	TArray<bool> Covered;
	double LastRead = -1.0;
	FVector LastEye = FVector::ZeroVector;
	FRotator LastFacing = FRotator::ZeroRotator;
	bool bQuiet = false;
	mutable int32 LastShown = 0;
	mutable FString LastNames;
};

// ---------------------------------------------------------------------------------------------------------------
// Composition
//
// Everything floats over the world in one overlay, pinned to an edge and given generous room. Nothing is docked,
// nothing fills the middle, and the two big cards appear only when they have something to say.
// ---------------------------------------------------------------------------------------------------------------
void SNexaStudioPanel::Construct(const FArguments& InArgs)
{
	CardArrival = FCurveSequence(0.f, 0.22f, ECurveEaseFunction::CubicOut);
	Subsystem = InArgs._Subsystem;
	Camera = InArgs._Camera;
	// the steps' stopwatch runs on the engine's clock, drawn or not (UpdateStopwatch)
	StopwatchTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateSP(this, &SNexaStudioPanel::OnStopwatchTick));
	RefreshDetails();

	// The panel covers the whole viewport, and a widget that covers the whole viewport at the default visibility is
	// hit-testable across all of it: Slate then owns every press, and a drag over the empty middle never reaches the
	// camera. SelfHitTestInvisible makes this overlay a pane of glass - its children still take input, the space
	// between them does not - which is what lets a person grab the world itself and turn it.
	ChildSlot
	[
		SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)

		// The world, underneath everything. Slate offers an event to the topmost widget first, so every control
		// above takes its own input and only what nobody wanted reaches the world. This is what makes the middle of
		// the screen something a person can grab and turn.
		+ SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Fill)
		[
			SNew(SNexaWorldSurface)
				.Camera(InArgs._Camera)
				.Tool_Lambda([this]() { return Tool; })
				.OnPick(InArgs._OnPick)
		]

		// the rooms' names (2026-11-04, NEXA-3's labels): over the world and under every card, never in the way of a click
		+ SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Fill)
		[ SAssignNew(RoomTagsLayer, SNexaRoomTags).Subsystem(InArgs._Subsystem).Camera(InArgs._Camera).Visibility(EVisibility::HitTestInvisible) ]

		// who this is, and the window
		+ SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Top)
		[ BuildTopBar() ]

		// The one card (owner, 2026-10-02: "only one card, and in it multiple tabs, like Chrome"), in the left column
		// beside the thing, with the box you type in at its foot. Every card that used to float on its own is one of its
		// tabs. The thing stays in the middle of the screen, uncovered.
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Fill).Padding(26, 78, 0, 36)
		[ BuildCard() ]

		// what the person is pointing with
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0, 84, 16, 0)
		[ BuildToolRail() ]

		// a floor at a time (2026-11-04, NEXA-3's floors): beside the tool rail, while looking inside a building of two
		// storeys or more
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0, 84, 90, 0)
		[ BuildFloorChooser() ]

		// time, in the room between the conversation and the view buttons (centred there, never under either; at the
		// owner's window size a centred timeline ran under both, 2026-10-02)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom)
			.Padding(TAttribute<FMargin>::CreateLambda([this]()
			{
				const float Room = TimelineRoom();
				const float Total = 190.f + TimelineSliderWidth();   // 168 for the button and the times, 22 for its glass (2026-11-04)
				return FMargin(LeftColumnRight() + FMath::Max(0.f, (Room - Total) * 0.5f), 0, 0, 36);
			}))
		[ BuildTimeline() ]

		// how the world is being looked at
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 26, 36)
		[ SAssignNew(ModeButtonsBox, SBox) [ BuildModeButtons() ] ]

		+ SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Bottom)
		[ BuildFooter() ]
	];

	RefreshHierarchy(); RefreshInventory(); RefreshHistory();
}

// The size the interface is actually laid out in, reported once. If this is larger than the window, everything
// pinned right or bottom is drawn off the screen, which is exactly what it looks like.
SNexaStudioPanel::~SNexaStudioPanel()
{
	if (StopwatchTicker.IsValid()) FTSTicker::GetCoreTicker().RemoveTicker(StopwatchTicker);
}

bool SNexaStudioPanel::OnStopwatchTick(float)
{
	if (FSlateApplication::IsInitialized()) UpdateStopwatch(FSlateApplication::Get().GetCurrentTime());   // Tick's own clock
	return true;   // keep ticking
}

// When a run starts, when each step starts, and when the model last said anything. Runs from Tick and from the core
// ticker, so the steps are timed while the window is minimised too (2026-10-22: the owner's run of 12:46 showed "Naming
// the thing and its systems 7 m 32 s" for a step that took 39 s - the window was not drawn, so this did not run, and
// the whole time went to the first step). Unchanged otherwise: the same steps, the same log lines.
void SNexaStudioPanel::UpdateStopwatch(double Now)
{
	if (!Subsystem.IsValid()) return;
	const bool U = Subsystem->IsUnderstanding();
	NowSeconds = Now;
	if (U && !bStopwatchSawRun) { RunStartedAt = Now; StepStartedAt = Now; StepTimed = -1; StepSeconds.Init(0.0, 7); LastNoteSeen.Empty(); LastNoteChangeAt = Now; bStepsOpen = false;
		ActiveTab = ENexaTab::Steps;   // the run is where things happen now: its steps and their stopwatch
		bStepsDone = false; bStepsStopped = false; StoppedAtStep = -1; bAcknowledgePending = false;   // the new run's steps start afresh; a reply owed by the last run is its own
		LastPassStep = -1; StructuringPassesSeen = 0; LastStructuringNote.Empty();   // a second request in the same session starts its steps afresh
		NEXA_UE_LOG(Display, TEXT("NexaSteps: a run started; the step stopwatch is reset")); }
	if (U)
	{
		const int32 Step = CurrentStepIndex();
		if (Step != StepTimed)
		{
			// every step change is logged, so what the card shows can be checked against the log afterwards
			if (StepTimed >= 0 && StepSeconds.IsValidIndex(StepTimed))
			{
				StepSeconds[StepTimed] = Now - StepStartedAt;
				NEXA_UE_LOG(Display, TEXT("NexaSteps: step %d took %.1f s; now step %d"), StepTimed, StepSeconds[StepTimed], Step);
			}
			else NEXA_UE_LOG(Display, TEXT("NexaSteps: timing starts at step %d (previous %d)"), Step, StepTimed);
			StepTimed = Step; StepStartedAt = Now;
		}
		const FString Note = Subsystem->UnderstandingProgress();
		if (Note != LastNoteSeen) { LastNoteSeen = Note; LastNoteChangeAt = Now; }
	}
	else if (bStopwatchSawRun && StepTimed >= 0 && StepSeconds.IsValidIndex(StepTimed)) { StepSeconds[StepTimed] = Now - StepStartedAt; }
	bStopwatchSawRun = U;
}

void SNexaStudioPanel::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	// The card arrives when a selection appears and resets when it goes, so the next one arrives too.
	const uint64 SelectedNow = Subsystem.IsValid() ? Subsystem->SelectedEntity() : 0;
	if (SelectedNow != LastSelected)
	{
		LastSelected = SelectedNow;
		if (SelectedNow != 0) CardArrival.Play(SharedThis(this));
		else CardArrival.JumpToStart();
		// a new part's card opens at its top, in plain words: the engineering detail asked for on one part is not left
		// open on the next (2026-10-02: the owner's "..." stayed open, and the next card opened scrolled past its title)
		bTechnical = false;
		if (ObjectScroll.IsValid()) ObjectScroll->ScrollToStart();
		RefreshDetails();
		// nothing selected any more: the Part tab has nothing to show, and the card goes back to where it was
		if (SelectedNow == 0 && ActiveTab == ENexaTab::Part) ActiveTab = TabBeforePart;
	}
	if (ObjectCardBox.IsValid())
	{
		const float T = CardArrival.GetLerp();
		ObjectCardBox->SetRenderOpacity(SelectedNow != 0 ? T : 0.f);
		ObjectCardBox->SetRenderTransform(FSlateRenderTransform(FVector2D(FMath::Lerp(16.f, 0.f, T), 0.f)));
	}

	if (Subsystem.IsValid())
	{
		// the run finished: say so in words, and leave the steps up, all ticked, until the person says something new
		const bool U = Subsystem->IsUnderstanding();
		// the stopwatch: kept by UpdateStopwatch, which the core ticker also runs every frame while the window is not drawn
		UpdateStopwatch(InCurrentTime);
		// The reply was only ever set on this one transition - a live run finishing - so a loaded or rebuilt
		// understanding never produced one and the refusal went to the log alone. The block on the card reads the
		// refusal directly and does not depend on this. Here, only the colour is corrected: a refusal was being
		// painted as an ordinary reply because the flag was hard-coded false.
		if (bWasUnderstanding && !U && Subsystem->HasUnderstanding())
		{
			bStepsDone = true;
			// The reply is of what stands, so it is written once the pieces stand, not here: written on this transition it
			// said "11 of 400 planned pieces stand ... so far" and, said once, never changed (the owner's run of
			// 2026-10-28 18:36). The steps tick and the tab comes back now; the words follow below, when the build is idle.
			bAcknowledgePending = true;
			// the answer is said in the conversation: back there from the steps (a tab the person chose stays)
			if (ActiveTab == ENexaTab::Steps) ActiveTab = ENexaTab::Conversation;
		}
		// the owed reply, once nothing is being understood, drawn or waiting (after a milestone build the final answer is
		// applied one tick after the drawing ends: a reply in that tick would be the milestone's, so it waits for that too)
		if (bAcknowledgePending && !U && !Subsystem->IsCreating() && !Subsystem->HasPendingProjectionWork() && !Subsystem->FinalAnswerWaiting())
		{
			bAcknowledgePending = false;
			Reply = Subsystem->BuildAcknowledgement();
			bReplyIsARefusal = !Subsystem->RefusalText().IsEmpty();
			Acknowledge();
		}
		// a build the person did not type for (an understanding loaded, recovered or given by the harness): said once,
		// before its questions, so the conversation starts with what NEXA did
		else if (!U && Lines.Num() == 0 && Subsystem->HasUnderstanding() && !Subsystem->IsCreating() && !Subsystem->HasPendingProjectionWork())
		{
			Reply = Subsystem->BuildAcknowledgement();
			bReplyIsARefusal = !Subsystem->RefusalText().IsEmpty();
			Acknowledge();
		}
		// A run that ended with nothing understood (the model did not load, or nothing usable came back) is not "done":
		// the steps it reached stay ticked, the one it stopped at is marked, the rest stay empty, and the conversation
		// says why in NEXA's words (2026-10-02 18:07, the owner's run: every step was ticked green and nothing said why).
		// A run the person stopped was already answered when they said stop.
		if (bWasUnderstanding && !U && !Subsystem->HasUnderstanding())
		{
			bStepsStopped = true; StoppedAtStep = StepTimed;
			const auto* Result = Subsystem->GetUnderstanding();
			const FString Why = Subsystem->UnderstandingProgress();
			if (!(Result && Result->cancelled) && !Why.IsEmpty())
				AddLine({false, true, Why + TEXT(" Nothing was built. Send your sentence again to try once more.")});
			if (ActiveTab == ENexaTab::Steps) ActiveTab = ENexaTab::Conversation;
		}
		bWasUnderstanding = U;
	}
	RefreshQuestions();   // cheap when nothing changed: it compares the list it shows with the subsystem's
	RefreshTimeChips(); RefreshFloorChooser();   // the same: built again only when the times of day or the storeys change
	if (ScrollToEndTicks > 0 && ThreadScroll.IsValid()) { ThreadScroll->ScrollToEnd(); --ScrollToEndTicks; }
	// a tooltip left standing while the camera is dragged covers the thing it was about (the owner's screenshots,
	// 2026-10-02): none while a mouse button is down
	if (FSlateApplication::IsInitialized() && FSlateApplication::Get().GetPressedMouseButtons().Num() > 0) FSlateApplication::Get().CloseToolTip();
	// a reply that came after its sentence was answered (the local model's reading, N8 step 5): into the conversation
	if (Subsystem.IsValid())
	{
		FString LateText, LateSuggestion; bool bLateRefusal = false;
		while (Subsystem->TakeLateReply(LateText, bLateRefusal, LateSuggestion)) AddLine({false, bLateRefusal, LateText, LateSuggestion});
	}
	if (Subsystem.IsValid() && Subsystem->HasUnderstanding())
	{
		const int32 Parts = static_cast<int32>(Subsystem->GetUnderstanding()->validated.graph.parts.size());
		if (Parts != ConceptShownForParts) { ConceptShownForParts = Parts; RefreshConcept(); }
		// what stands changed without a rebuild - a change applied as a difference, a change taken back (N8): the rows
		// carry built sizes, so everything is read again once the world settles (the card kept the walls' old size)
		if (Subsystem->ShownStamp() != ConceptShownForStamp) { ConceptShownForStamp = Subsystem->ShownStamp(); bConceptRefreshWhenIdle = true; }
		// the rows carry each part's built size, which only exists once the geometry stage has run: refresh once more
		// when the building settles (the first refresh read the 1 m stand-ins and showed "x 1 m, y 1 m, z 1 m")
		const bool Busy = Subsystem->IsCreating() || Subsystem->HasPendingProjectionWork();
		if (Busy) bConceptRefreshWhenIdle = true;
		// the drawer's lists follow the build too: read during a rebuild, they showed a world of one entity (2026-10-02)
		else if (bConceptRefreshWhenIdle) { bConceptRefreshWhenIdle = false; RefreshConcept(); RefreshHierarchy(); RefreshInventory(); RefreshHistory(); RefreshDetails(); }
	}
	else if (ConceptShownForParts != -1) { ConceptShownForParts = -1; RefreshConcept(); }

	if (bReportedSize) return;
	const FVector2D Size = AllottedGeometry.GetLocalSize();
	if (Size.X < 1.f) return;
	bReportedSize = true;
	NEXA_UE_LOG(Display, TEXT("NexaPanel: laid out in %.0fx%.0f, scale %.2f"),
		Size.X, Size.Y, AllottedGeometry.Scale);
}

// ---- the top bar -----------------------------------------------------------------------------------------------
TSharedRef<SWidget> SNexaStudioPanel::BuildTopBar()
{
	// A strip of labels. Only the chip inside it is a surface; the rest must not swallow a drag.
	return SNew(SBox).HeightOverride(58.f).Visibility(EVisibility::SelfHitTestInvisible)
	[
		SNew(SHorizontalBox)

		// the name. Roboto has no letter-spacing control, so the tracking the mark wants is set by hand.
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(26, 0, 0, 0)
		[ SNew(STextBlock).Text(FText::FromString(TEXT("N E X A"))).Font(Font(17, true)).ColorAndOpacity(Bright) ]

		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(18, 1, 0, 0)
		[
			SNew(STextBlock).Text(FText::FromString(TEXT("Create. Explore. Change. See it live.")))
				.Font(Font(11)).ColorAndOpacity(Quiet)
		]

		+ SHorizontalBox::Slot().FillWidth(1.f) [ SNew(SSpacer) ]

		// the times of day (2026-11-04, NEXA-3's light), while the world stands outdoors
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 14, 0)
		[ BuildTimeChips() ]

		// live, and which world is loaded. The window's own title bar carries minimise, maximise and close, so this
		// row does not draw a second set of them.
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 24, 0)
		[
			SNew(SBorder).BorderImage(Round(Glass, 15.f, Edge, 1.f)).Padding(FMargin(14, 6))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[ SNew(SNexaIcon).Icon(ENexaIcon::Live).Size(11.f).Thickness(2.2f).Colour(AliveGreen) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(7, 0, 0, 0)
				[ SNew(STextBlock).Text(this, &SNexaStudioPanel::LiveLabel).Font(Font(11)).ColorAndOpacity(Bright) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(13, 0, 13, 0)
				[ SNew(SBox).WidthOverride(1.f).HeightOverride(14.f) [ SNew(SImage).Image(Round(EdgeLit, 0.f)) ] ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[ SNew(STextBlock).Text(this, &SNexaStudioPanel::WorldLabel).Font(Font(11)).ColorAndOpacity(Plain) ]
			]
		]

	];
}


// ---- the look of a building (2026-11-04, the owner's request: NEXA-3's times of day and its floors) -----------------
//
// Both are views: the light the world is drawn in, and a storey alone with its walls cut low. Neither changes the world.
TSharedRef<SWidget> SNexaStudioPanel::BuildTimeChips()
{
	return SNew(SBorder).BorderImage(Round(Glass, 15.f, Edge, 1.f)).Padding(FMargin(5, 4))
		.Visibility_Lambda([this]() { return Subsystem.IsValid() && Subsystem->LookOutdoors() && Subsystem->TimesOfDay().Num() > 0 ? EVisibility::Visible : EVisibility::Collapsed; })
	[ SAssignNew(TimeChipsBox, SHorizontalBox) ];
}

TSharedRef<SWidget> SNexaStudioPanel::BuildFloorChooser()
{
	return SNew(SBorder).BorderImage(Round(Glass, 12.f, Edge, 1.f)).Padding(FMargin(6))
		.Visibility_Lambda([this]() { return Subsystem.IsValid() && Subsystem->SeeInside() && Subsystem->StoreyNames().Num() >= 2 ? EVisibility::Visible : EVisibility::Collapsed; })
	[ SAssignNew(FloorBox, SVerticalBox) ];
}

// one chip of the top bar or one row of the floors: lit while it is what the view shows
static TSharedRef<SWidget> NexaChoice(const FString& Word, const FString& Tip, TFunction<bool()> Lit, TFunction<void()> Fn, float Radius)
{
	return SNew(SButton).ButtonStyle(Button(Clear, Raised, Radius)).ContentPadding(FMargin(0))
		.ToolTipText(FText::FromString(Tip))
		.OnClicked_Lambda([Fn]() { Fn(); return FReply::Handled(); })
	[
		SNew(SBorder).BorderImage_Lambda([Lit, Radius]() { return Lit() ? Round(AccentWash, Radius, AccentEdge, 1.1f) : Round(Clear, Radius); }).Padding(FMargin(10, 3))
		[ SNew(STextBlock).Text(FText::FromString(Word)).Font(Font(10)).ColorAndOpacity_Lambda([Lit]() { return Lit() ? FSlateColor(Bright) : FSlateColor(Plain); }) ]
	];
}

void SNexaStudioPanel::RefreshTimeChips()
{
	if (!TimeChipsBox.IsValid() || !Subsystem.IsValid()) return;
	const TArray<FString>& Ids = Subsystem->TimesOfDay();
	const FString For = FString::Join(Ids, TEXT("|"));
	if (For == TimeChipsFor) return;
	TimeChipsFor = For;
	TimeChipsBox->ClearChildren();
	const TArray<FString>& Words = Subsystem->TimesOfDayWords();
	for (int32 i = 0; i < Ids.Num(); ++i)
	{
		const FString Id = Ids[i];
		const FString Word = Words.IsValidIndex(i) ? Words[i] : Id;
		TimeChipsBox->AddSlot().AutoWidth().Padding(i ? 3.f : 0.f, 0.f, 0.f, 0.f)
		[
			NexaChoice(Word, Word + TEXT(" light: the sun, the sky and the shadows as they are then."),
				[this, Id]() { return Subsystem.IsValid() && !Subsystem->DayPassing() && Subsystem->TimeOfDay() == Id; },
				[this, Id]() { if (Subsystem.IsValid()) Subsystem->SetTimeOfDay(Id); }, 11.f)
		];
	}
	TimeChipsBox->AddSlot().AutoWidth().Padding(3.f, 0.f, 0.f, 0.f)
	[
		NexaChoice(TEXT("Day passing"), TEXT("Let the day pass on its own, one time of day after another, until you choose one."),
			[this]() { return Subsystem.IsValid() && Subsystem->DayPassing(); },
			[this]() { if (Subsystem.IsValid()) Subsystem->SetDayPassing(!Subsystem->DayPassing()); }, 11.f)
	];
}

void SNexaStudioPanel::RefreshFloorChooser()
{
	if (!FloorBox.IsValid() || !Subsystem.IsValid()) return;
	const TArray<FString> Names = Subsystem->StoreyNames();
	const FString For = FString::Join(Names, TEXT("|"));
	if (For == FloorsFor) return;
	FloorsFor = For;
	FloorBox->ClearChildren();
	FloorBox->AddSlot().AutoHeight()
	[
		NexaChoice(TEXT("Whole house"), TEXT("Every floor at once, looking inside."),
			[this]() { return Subsystem.IsValid() && Subsystem->ShownStorey() < 0; },
			[this]() { if (Subsystem.IsValid()) Subsystem->SetShownStorey(-1); }, 9.f)
	];
	for (int32 i = Names.Num() - 1; i >= 0; --i)   // the top floor first, as the floors stand
	{
		const FString Name = Names[i];
		FloorBox->AddSlot().AutoHeight().Padding(0.f, 3.f, 0.f, 0.f)
		[
			NexaChoice(Name, TEXT("The ") + Name + TEXT(" alone: its walls cut low, the floors above and the roof lifted away."),
				[this, i]() { return Subsystem.IsValid() && Subsystem->ShownStorey() == i; },
				[this, i]() { if (Subsystem.IsValid()) Subsystem->SetShownStorey(i); }, 9.f)
		];
	}
}

int32 SNexaStudioPanel::RoomTagsShown() const { return RoomTagsLayer.IsValid() ? RoomTagsLayer->ShownCount() : 0; }
FString SNexaStudioPanel::RoomTagNames() const { return RoomTagsLayer.IsValid() ? RoomTagsLayer->ShownNames() : FString(); }

// ---- what NEXA is doing ------------------------------------------------------------------------------------------
//
// Seven plain-language steps stand in front of the nine real synthesis stages. Nothing is invented and nothing is
// hidden: several real stages are simply grouped under one step a person can read.
TSharedRef<SWidget> SNexaStudioPanel::BuildCreationCard()
{
	// the Steps tab: every step is shown, during the run and after it, with how long each took (in its own tab the
	// steps no longer fold away to give the conversation room, as they had to when both shared one column)
	return
		SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			// a ring while NEXA works; a green tick once the run is done (2026-10-02: "Done" sat beside the running ring)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				// a ring while NEXA works, a green tick for a finished run, a cross in the refusal colour for a stopped one
				SNew(SNexaIcon)
					.Icon_Lambda([this]()
					{
						const bool bIdle = Subsystem.IsValid() && !Subsystem->IsUnderstanding() && !Subsystem->IsCreating();
						return bStepsStopped && bIdle ? ENexaIcon::Close : bStepsDone && bIdle ? ENexaIcon::Check : ENexaIcon::Ring;
					})
					.Size(20.f).Thickness(2.0f)
					.Colour_Lambda([this]()
					{
						const bool bIdle = Subsystem.IsValid() && !Subsystem->IsUnderstanding() && !Subsystem->IsCreating();
						return bStepsStopped && bIdle ? FSlateColor(Refusal) : bStepsDone && bIdle ? FSlateColor(AliveGreen) : FSlateColor(Accent);
					})
			]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(12, 0, 0, 0)
			[
				SNew(STextBlock).Text(this, &SNexaStudioPanel::CreationTitle).Font_Lambda([this]() { return ScaledFont(14, true); })
					.ColorAndOpacity(Bright).AutoWrapText(true)
			]
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBox)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 16, 0, 0) [ StepRow(ENexaStep::Understanding, StepName(ENexaStep::Understanding)) ]
				+ SVerticalBox::Slot().AutoHeight()                      [ StepRow(ENexaStep::Planning,      StepName(ENexaStep::Planning)) ]
				+ SVerticalBox::Slot().AutoHeight()                      [ StepRow(ENexaStep::Assemblies,    StepName(ENexaStep::Assemblies)) ]
				+ SVerticalBox::Slot().AutoHeight()                      [ StepRow(ENexaStep::Components,    StepName(ENexaStep::Components)) ]
				+ SVerticalBox::Slot().AutoHeight()                      [ StepRow(ENexaStep::Materials,     StepName(ENexaStep::Materials)) ]
				+ SVerticalBox::Slot().AutoHeight()                      [ StepRow(ENexaStep::Behaviour,     StepName(ENexaStep::Behaviour)) ]
				+ SVerticalBox::Slot().AutoHeight()                      [ StepRow(ENexaStep::Finalizing,    StepName(ENexaStep::Finalizing)) ]
				+ SVerticalBox::Slot().AutoHeight() [ Rule(16.f, 10.f) ]
				+ SVerticalBox::Slot().AutoHeight()
				[ SNew(STextBlock).Text(this, &SNexaStudioPanel::WorkingLine).Font_Lambda([this]() { return ScaledFont(10); }).ColorAndOpacity(Quiet).AutoWrapText(true) ]
			]
		];
}

TSharedRef<SWidget> SNexaStudioPanel::StepRow(ENexaStep Step, const FString& Label)
{
	const int32 Index = static_cast<int32>(Step);

	// the step a stopped run ended at carries a cross in the refusal colour: it was not done, and nothing after it ran
	auto Mark = [this, Index]() -> ENexaIcon
	{
		const int32 Now = CurrentStepIndex();
		if (Now < 0 || Index < Now) return ENexaIcon::Check;
		if (Index == Now && bStepsStopped && Subsystem.IsValid() && !Subsystem->IsUnderstanding()) return ENexaIcon::Close;
		return Index == Now ? ENexaIcon::Current : ENexaIcon::Ring;
	};
	auto MarkColour = [this, Index]() -> FSlateColor
	{
		const int32 Now = CurrentStepIndex();
		if (Now < 0 || Index < Now) return FSlateColor(AliveGreen);
		if (Index == Now && bStepsStopped && Subsystem.IsValid() && !Subsystem->IsUnderstanding()) return FSlateColor(Refusal);
		return Index == Now ? FSlateColor(Accent) : FSlateColor(Quiet);
	};
	auto TextColour = [this, Index]() -> FSlateColor
	{
		const int32 Now = CurrentStepIndex();
		return (Now < 0 || Index <= Now) ? FSlateColor(Plain) : FSlateColor(Quiet);
	};
	// A finished step is a green disc with a check inside it; the disc is the ring drawn heavily.
	auto Disc = [Mark]() { return Mark() == ENexaIcon::Check ? ENexaIcon::Ring : ENexaIcon::None; };

	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(2, 6, 0, 6)
		[
			SNew(SBox).WidthOverride(18.f).HeightOverride(18.f)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[ SNew(SNexaIcon).Icon_Lambda(Disc).Size(17.f).Thickness(1.7f).Colour(AliveGreen) ]
				+ SOverlay::Slot()
				[
					SNew(SNexaIcon).Icon_Lambda([Mark]() { return Mark() == ENexaIcon::Check ? ENexaIcon::None : Mark(); })
						.Size(17.f).Thickness(1.7f).Colour_Lambda(MarkColour)
				]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(SNexaIcon).Icon_Lambda([Mark]() { return Mark() == ENexaIcon::Check ? ENexaIcon::Check : ENexaIcon::None; })
						.Size(11.f).Thickness(1.9f).Colour(AliveGreen)
				]
			]
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(12, 6, 0, 6)
		[ SNew(STextBlock).Text(FText::FromString(Label)).Font_Lambda([this]() { return ScaledFont(12); }).ColorAndOpacity_Lambda(TextColour).AutoWrapText(true) ]
		// the stopwatch: seconds so far against what this step usually takes here; a finished step keeps its time
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8, 6, 4, 6)
		[ SNew(STextBlock).Text_Lambda([this, Index]() { return StepTimeLabel(Index); }).Font_Lambda([this]() { return ScaledFont(10); }).ColorAndOpacity(Quiet) ];
}

// ---- what the person has selected ---------------------------------------------------------------------------------
TSharedRef<SWidget> SNexaStudioPanel::BuildObjectCard()
{
	// the Part tab: the part the person clicked
	return
		SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SBox).WidthOverride(38.f).HeightOverride(38.f)
				[
					SNew(SBorder).BorderImage(Round(AccentWash, 10.f, AccentEdge, 1.f))
						.HAlign(HAlign_Center).VAlign(VAlign_Center)
					[ SNew(SNexaIcon).Icon(ENexaIcon::Cube).Size(18.f).Thickness(1.5f).Colour(Accent) ]
				]
			]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(14, 0, 0, 0)
			[
				SNew(STextBlock).Text(this, &SNexaStudioPanel::SelectedName).Font_Lambda([this]() { return ScaledFont(17, true); })
					.ColorAndOpacity(Bright).AutoWrapText(true)
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)
			[
				SNew(SBox).WidthOverride(30.f).HeightOverride(26.f)
				[
					SNew(SButton).ButtonStyle(Button(Clear, Raised, 7.f)).ContentPadding(FMargin(0))
						.ToolTipText(FText::FromString(TEXT("The engineering detail behind this part, when you want it. Click again to close it.")))
						.OnClicked_Lambda([this]() { bTechnical = !bTechnical; RefreshDetails(); return FReply::Handled(); })
						.HAlign(HAlign_Center).VAlign(VAlign_Center)
					[ SNew(SNexaIcon).Icon(ENexaIcon::Dots).Size(15.f).Thickness(1.5f).Colour(Quiet) ]
				]
			]
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(0, 11, 0, 0)
		[
			SNew(STextBlock).Text(this, &SNexaStudioPanel::SelectedSentence).Font_Lambda([this]() { return ScaledFont(12); })
				.ColorAndOpacity(Plain).AutoWrapText(true).LineHeightPercentage(1.25f)
		]

		+ SVerticalBox::Slot().AutoHeight() [ Rule(12.f, 2.f) ]

		+ SVerticalBox::Slot().AutoHeight() [ FactRow(0) ]
		+ SVerticalBox::Slot().AutoHeight() [ FactRow(1) ]
		+ SVerticalBox::Slot().AutoHeight() [ FactRow(2) ]
		+ SVerticalBox::Slot().AutoHeight() [ FactRow(3) ]

		+ SVerticalBox::Slot().AutoHeight().Padding(0, 14, 0, 0)
		[ CardAction(TEXT("play"),  TEXT("Show how it works"), [this] { ShowHowItWorks(); }) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)
		[ CardAction(TEXT("parts"), TEXT("Explore parts"),     [this] { ExploreParts(); }) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)
		// The card is about the selected part, so the sentence names it. "make it bigger" meant the whole thing to every
		// reader, and since 2026-09-27 the understanding path refused it ("say which part"); fixed 2026-10-02.
		[ CardAction(TEXT("grow"),  TEXT("Make it bigger"),    [this] {
			const FString Part = Subsystem.IsValid() ? Subsystem->UnderstoodPartOf(Subsystem->SelectedEntity()) : FString();
			AskToChange(Part.IsEmpty() ? FString(TEXT("make it bigger")) : TEXT("make the ") + Part.ToLower() + TEXT(" bigger"));
		}) ]

		// the engineering detail, only when it has been asked for, named as what it is, and tall enough to read
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SVerticalBox).Visibility(this, &SNexaStudioPanel::TechnicalVisibility)
			+ SVerticalBox::Slot().AutoHeight() [ Rule(16.f, 8.f) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
			[ SNew(STextBlock).Text(FText::FromString(TEXT("For engineers: where this came from and what it is made of, exactly"))).Font_Lambda([this]() { return ScaledFont(10, true); }).ColorAndOpacity(Quiet).AutoWrapText(true) ]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBox).MaxDesiredHeight_Lambda([this]() { return FOptionalSize(260.f * TextScale); })
				[
					SNew(SScrollBox)
					+ SScrollBox::Slot()
					[ SAssignNew(Details, STextBlock).Font_Lambda([this]() { return ScaledFont(10); }).ColorAndOpacity(Quiet).AutoWrapText(true) ]
				]
			]
		];
}

TSharedRef<SWidget> SNexaStudioPanel::FactRow(int32 Which)
{
	auto Shown = [this, Which]() { return Facts[Which].IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible; };
	return SNew(SHorizontalBox).Visibility_Lambda(Shown)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top).Padding(0, 5, 0, 0)
		[
			SNew(SBox).WidthOverride_Lambda([this]() { return FOptionalSize(84.f * TextScale); })
			[
				SNew(STextBlock).Text_Lambda([this, Which]() { return FText::FromString(FactKeys[Which]); })
					.Font_Lambda([this]() { return ScaledFont(11); }).ColorAndOpacity(Quiet).AutoWrapText(true)
			]
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Top).Padding(8, 5, 0, 0)
		[
			SNew(STextBlock).Text_Lambda([this, Which]() { return FText::FromString(Facts[Which]); })
				.Font_Lambda([this]() { return ScaledFont(11); }).ColorAndOpacity(Bright).AutoWrapText(true)
		];
}

TSharedRef<SWidget> SNexaStudioPanel::CardAction(const FString& Glyph, const FString& Label, TFunction<void()> Fn)
{
	const ENexaIcon Icon = Glyph == TEXT("play") ? ENexaIcon::Play
	                     : Glyph == TEXT("parts") ? ENexaIcon::Parts : ENexaIcon::Grow;
	return SNew(SBox).MinDesiredHeight(37.f)
	[
		SNew(SButton).ButtonStyle(Button(Sunken, Raised, 10.f, Edge, 1.f)).ContentPadding(FMargin(13, 6))
			.OnClicked_Lambda([Fn]() { Fn(); return FReply::Handled(); })
			.HAlign(HAlign_Fill).VAlign(VAlign_Center)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[ SNew(SNexaIcon).Icon(Icon).Size(16.f).Thickness(1.5f).Colour(Plain) ]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(13, 0, 0, 0)
			[ SNew(STextBlock).Text(FText::FromString(Label)).Font_Lambda([this]() { return ScaledFont(12); }).ColorAndOpacity(Bright).AutoWrapText(true) ]
		]
	];
}

// ---- the tool rail --------------------------------------------------------------------------------------------
//
// Measure has no capability behind it anywhere in the system. It is shown, and shown unavailable: the alternative
// is a control that looks alive and does nothing, which is worse than an honest absence.
TSharedRef<SWidget> SNexaStudioPanel::BuildToolRail()
{
	// on glass of its own (2026-11-04): over the white room its words read on white, outdoors they lay on grass, sky and night
	return SNew(SBorder).BorderImage(Round(Glass, 18.f, Edge, 1.f)).Padding(FMargin(6, 6, 6, 0))
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight() [ ToolButton(ENexaTool::Select,    TEXT("cursor"),    TEXT("Select"),  true) ]
		+ SVerticalBox::Slot().AutoHeight() [ ToolButton(ENexaTool::Pan,       TEXT("hand"),      TEXT("Pan"),     true) ]
		+ SVerticalBox::Slot().AutoHeight() [ ToolButton(ENexaTool::Orbit,     TEXT("orbit"),     TEXT("Orbit"),   true) ]
		+ SVerticalBox::Slot().AutoHeight() [ ToolButton(ENexaTool::Zoom,      TEXT("magnifier"), TEXT("Zoom"),    true) ]
		+ SVerticalBox::Slot().AutoHeight() [ ToolButton(ENexaTool::Measure,   TEXT("ruler"),     TEXT("Measure"), false) ]
	];
}

TSharedRef<SWidget> SNexaStudioPanel::ToolButton(ENexaTool Which, const FString& Glyph, const FString& Label, bool bAvailable)
{
	const ENexaIcon Icon = Glyph == TEXT("cursor") ? ENexaIcon::Cursor
	                     : Glyph == TEXT("hand")   ? ENexaIcon::Hand
	                     : Glyph == TEXT("orbit")  ? ENexaIcon::Orbit
	                     : Glyph == TEXT("magnifier") ? ENexaIcon::Magnifier : ENexaIcon::Ruler;

	auto Chosen  = [this, Which]() { return Tool == Which; };
	auto Ink     = [this, Which, bAvailable]() -> FSlateColor
	{
		if (!bAvailable) return FSlateColor(FLinearColor(Quiet.R, Quiet.G, Quiet.B, 0.45f));
		return Tool == Which ? FSlateColor(Accent) : FSlateColor(Plain);
	};
	auto Word    = [this, Which, bAvailable]() -> FSlateColor
	{
		if (!bAvailable) return FSlateColor(FLinearColor(Quiet.R, Quiet.G, Quiet.B, 0.45f));
		return Tool == Which ? FSlateColor(Bright) : FSlateColor(Quiet);
	};
	auto Ground  = [this, Which, bAvailable]() -> const FSlateBrush*
	{
		if (Tool == Which && bAvailable) return Round(AccentWash, 23.f, AccentEdge, 1.1f);
		return Round(Glass, 23.f, Edge, 1.f);
	};

	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 5)
		[
			SNew(SBox).WidthOverride(46.f).HeightOverride(46.f)
			[
				SNew(SButton).ButtonStyle(Button(Clear, Clear, 23.f)).ContentPadding(FMargin(0))
					.IsEnabled(bAvailable)
					.ToolTipText(FText::FromString(bAvailable
						? FString::Printf(TEXT("%s the world."), *Label)
						: TEXT("Measuring is not built yet. Nothing in NEXA can measure a part, so this stays off.")))
					.OnClicked_Lambda([this, Which]() { ChooseTool(Which); return FReply::Handled(); })
					.HAlign(HAlign_Fill).VAlign(VAlign_Fill)
				[
					SNew(SBorder).BorderImage_Lambda(Ground).HAlign(HAlign_Center).VAlign(VAlign_Center)
					[ SNew(SNexaIcon).Icon(Icon).Size(19.f).Thickness(1.5f).Colour_Lambda(Ink) ]
				]
			]
		]
		// 10 below each word (16 until the rail stood on glass, 2026-11-05): at the owner's 1200x572 the glass then ran into the
		// view buttons
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 10)
		[ SNew(STextBlock).Text(FText::FromString(Label)).Font(Font(10)).ColorAndOpacity_Lambda(Word) ];
}

// ---- the box you talk to ------------------------------------------------------------------------------------
//
// This is the primary interaction in the product, so it is the widest single thing on the screen and sits where the
// eye lands after the world itself. One surface for creating and for changing: NEXA does not have two modes.
//
// The microphone and the picture button are drawn because the composition needs them and shown unavailable because
// nothing behind them exists: NEXA has no speech input and no image input. A control that looks alive and does
// nothing is worse than one that says plainly it is not ready.
TSharedRef<SWidget> SNexaStudioPanel::BuildCommandBar()
{
	// As wide as the conversation column it closes (owner ruling 2026-10-02): one column to read and to type in.
	return SNew(SBox).HeightOverride(62.f)
	[
		SNew(SBorder).BorderImage(Round(GlassDeep, 31.f, Edge, 1.f)).Padding(FMargin(9, 0))
		[
			SNew(SHorizontalBox)

			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SBox).WidthOverride(44.f).HeightOverride(44.f)
				[
					SNew(SButton).ButtonStyle(Button(AccentWash, AccentWash, 22.f, AccentEdge, 1.f))
						.ContentPadding(FMargin(0)).IsEnabled(false)
						.ToolTipText(FText::FromString(TEXT("Speaking to NEXA is not built yet. Type instead.")))
						.HAlign(HAlign_Center).VAlign(VAlign_Center)
					[ SNew(SNexaIcon).Icon(ENexaIcon::Mic).Size(19.f).Thickness(1.5f).Colour(Accent) ]
				]
			]

			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(18, 0, 12, 0)
			[
				SAssignNew(InstructionBox, SEditableTextBox)
					.Style(TextBox(13))
					.HintText(FText::FromString(TEXT("Say what to make or change")))   // short enough for the column
					.ClearKeyboardFocusOnCommit(false)
					.OnTextCommitted(this, &SNexaStudioPanel::OnInstruction)
			]

			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)
			[
				SNew(SBox).WidthOverride(34.f).HeightOverride(34.f)
				[
					SNew(SButton).ButtonStyle(Button(Clear, Raised, 17.f)).ContentPadding(FMargin(0)).IsEnabled(false)
						.ToolTipText(FText::FromString(TEXT("Showing NEXA a picture is not built yet.")))
						.HAlign(HAlign_Center).VAlign(VAlign_Center)
					[ SNew(SNexaIcon).Icon(ENexaIcon::Picture).Size(18.f).Thickness(1.4f).Colour(Quiet) ]
				]
			]

			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SBox).WidthOverride(44.f).HeightOverride(44.f)
				[
					SNew(SButton).ButtonStyle(Button(Accent, FLinearColor(0.28f, 0.55f, 1.0f, 1.f), 22.f))
						.ContentPadding(FMargin(0))
						.ToolTipText(FText::FromString(TEXT("Send. Enter does the same.")))
						.OnClicked_Lambda([this]() { Submit(); return FReply::Handled(); })
						.HAlign(HAlign_Center).VAlign(VAlign_Center)
					[ SNew(SNexaIcon).Icon(ENexaIcon::Send).Size(19.f).Thickness(1.8f).Colour(FLinearColor::White) ]
				]
			]
		]
	];
}

// ---- the one card -----------------------------------------------------------------------------------------------
//
// Owner, 2026-10-02: "there are so many cards, so many widgets ... there should be only one card, and in that widget
// multiple tabs, think like Chrome ... don't remove anything, don't remove the information, just present it nicely in
// one place". So the cards that floated on their own - the conversation, the steps, what NEXA understood, the selected
// part, the parts drawer - are the tabs of one card at the left of the screen, with the box you type in at its foot.
// The thing stays in the middle, uncovered: the interface sits beside the content, never over it. A tab appears once
// it has something to show. The card is stretched by its edges: the right edge makes it wider or narrower, the top
// edge taller or shorter; at rest each edge carries a small mark, and under the pointer the whole edge lights.
TSharedRef<SWidget> SNexaStudioPanel::BuildCard()
{
	return SNew(SBox).WidthOverride_Lambda([this]() { return FOptionalSize(ConversationWidth); })
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().FillHeight(1.f).VAlign(VAlign_Bottom)
		[
			SNew(SBox).HeightOverride_Lambda([this]() { return FOptionalSize(CardHeightNow()); }).Visibility(this, &SNexaStudioPanel::CardVisibility)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SNew(SBorder).BorderImage(Round(Glass, 18.f, Edge, 1.f)).Padding(FMargin(16, 14, 16, 12))
					[
						SNew(SVerticalBox)
						// the tabs, on a row of their own so they fit on one line at the card's usual width
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(4.f, 4.f))
							+ SWrapBox::Slot() [ TabButton(ENexaTab::Conversation, TEXT("Conversation"), TEXT("What you said and what NEXA answered.")) ]
							+ SWrapBox::Slot() [ TabButton(ENexaTab::Steps, TEXT("Steps"), TEXT("What NEXA is doing, step by step, and how long each step took.")) ]
							+ SWrapBox::Slot() [ TabButton(ENexaTab::Understood, TEXT("Understood"), TEXT("Every part NEXA understood, who said it, and how big it was built.")) ]
							+ SWrapBox::Slot() [ TabButton(ENexaTab::Part, TEXT("Part"), TEXT("The part you picked: what it is, how many, its material and size.")) ]
							+ SWrapBox::Slot() [ TabButton(ENexaTab::Parts, TEXT("Parts"), TEXT("Every piece, a search, what it is made of and what you asked for.")) ]
						]
						// what works in every tab - the text size, and the card as large as it can be - and, in the
						// conversation, keeping all of it: copied, or saved to a file
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)
						[
							SNew(SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(4.f, 4.f))
							+ SWrapBox::Slot()
							[ SmallButton([]() { return FText::FromString(TEXT("A-")); }, TEXT("Smaller text in every tab."), [this] { ScaleText(-0.1f); }) ]
							+ SWrapBox::Slot()
							[ SmallButton([]() { return FText::FromString(TEXT("A+")); }, TEXT("Larger text in every tab."), [this] { ScaleText(0.1f); }) ]
							+ SWrapBox::Slot()
							[
								SmallButton([this]() { return FText::FromString(bThreadFull ? TEXT("Normal view") : TEXT("Full view")); },
									TEXT("Stretch the card as large as the window allows, or back to the size it had. Nothing else is hidden."), [this]
								{
									bThreadFull = !bThreadFull;
									if (bThreadFull)
									{
										WidthBeforeFull = ConversationWidth; HeightBeforeFull = CardHeight;
										ConversationWidth = FMath::Max(320.f, GetCachedGeometry().GetLocalSize().X - 520.f);
										CardHeight = 100000.f;
									}
									else { ConversationWidth = WidthBeforeFull; CardHeight = HeightBeforeFull; }
									ScrollToEndTicks = 3;
								})
							]
							+ SWrapBox::Slot()
							[
								SNew(SBox).Visibility_Lambda([this]() { return ShownTab() == ENexaTab::Conversation ? EVisibility::Visible : EVisibility::Collapsed; })
								[ SmallButton([]() { return FText::FromString(TEXT("Copy")); }, TEXT("Copy the whole conversation, to paste it anywhere."), [this] { CopyConversation(); }) ]
							]
							+ SWrapBox::Slot()
							[
								SNew(SBox).Visibility_Lambda([this]() { return ShownTab() == ENexaTab::Conversation ? EVisibility::Visible : EVisibility::Collapsed; })
								[ SmallButton([]() { return FText::FromString(TEXT("Save")); }, TEXT("Save the whole conversation to a text file."), [this] { SaveConversation(); }) ]
							]
						]
						+ SVerticalBox::Slot().AutoHeight() [ Rule(10.f, 10.f) ]
						// one tab at a time, each one of the cards that used to stand on its own
						+ SVerticalBox::Slot().FillHeight(1.f)
						[
							SNew(SWidgetSwitcher).WidgetIndex_Lambda([this]() { return static_cast<int32>(ShownTab()); })
							+ SWidgetSwitcher::Slot() [ BuildThread() ]
							+ SWidgetSwitcher::Slot() [ SNew(SScrollBox) + SScrollBox::Slot() [ BuildCreationCard() ] ]
							+ SWidgetSwitcher::Slot() [ BuildConceptCard() ]
							+ SWidgetSwitcher::Slot()
							[
								// It fades up and settles the last few pixels into place, driven from Tick. A card that blinks
								// into existence is the difference between an application reacting and a thing arriving.
								SAssignNew(ObjectCardBox, SBox)
								[ SAssignNew(ObjectScroll, SScrollBox) + SScrollBox::Slot() [ BuildObjectCard() ] ]
							]
							+ SWidgetSwitcher::Slot() [ BuildPartsDrawer() ]
						]
					]
				]
				// the right edge: wider or narrower, and every line wraps to the new width
				+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Fill).Padding(0, 22, 2, 22)
				[
					SNew(SNexaDragHandle).Across(true).ToolTipText(FText::FromString(TEXT("Drag to make the card wider or narrower.")))
						.OnDrag_Lambda([this](float D) { ConversationWidth = FMath::Clamp(ConversationWidth + D, 320.f, FMath::Max(320.f, GetCachedGeometry().GetLocalSize().X - 520.f)); })
				]
				// the top edge: taller or shorter
				+ SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Top).Padding(24, 1, 24, 0)
				[
					SNew(SNexaDragHandle).Across(false).ToolTipText(FText::FromString(TEXT("Drag to make the card taller or shorter.")))
						.OnDrag_Lambda([this](float D) { CardHeight = FMath::Max(1.f, CardHeightNow() - D); })
				]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 0)
		[ BuildCommandBar() ]
	];
}

// The Conversation tab. Messages tell two voices apart by position and show little at a time (what the usability
// research on conversational interfaces says, and what every messaging app does): what you said sits on the right in a
// quiet wash, what NEXA said on the left as plain text, a refusal in the warm colour. A question carries the one
// sentence that settles it as a button; one click sends it. The thread rests on the box you type in and grows upward;
// taller than the tab, it scrolls.
TSharedRef<SWidget> SNexaStudioPanel::BuildThread()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().FillHeight(1.f).VAlign(VAlign_Bottom)
		[
			SAssignNew(ThreadScroll, SScrollBox)
			+ SScrollBox::Slot()
			[ SAssignNew(ThreadBox, SVerticalBox) ]
		];
}

TSharedRef<SWidget> SNexaStudioPanel::TabButton(ENexaTab Tab, const FString& Label, const FString& Tip)
{
	auto On = [this, Tab]() { return ShownTab() == Tab; };
	return SNew(SBox).Visibility_Lambda([this, Tab]() { return TabAvailable(Tab) ? EVisibility::Visible : EVisibility::Collapsed; })
	[
		SNew(SButton).ButtonStyle(Button(Clear, Raised, 9.f)).ContentPadding(FMargin(0))
			.ToolTipText(FText::FromString(Tip))
			.OnClicked_Lambda([this, Tab]()
			{
				if (Tab == ENexaTab::Part && ActiveTab != ENexaTab::Part) TabBeforePart = ActiveTab;
				ActiveTab = Tab;
				if (Tab == ENexaTab::Parts) { RefreshHierarchy(); RefreshInventory(); RefreshHistory(); }
				return FReply::Handled();
			})
		[
			SNew(SBorder).Padding(FMargin(11, 5))
				.BorderImage_Lambda([On]() -> const FSlateBrush* { return On() ? Round(AccentWash, 9.f, AccentEdge, 1.f) : Round(Clear, 9.f); })
			[
				SNew(STextBlock).Text(FText::FromString(Label))
					.Font_Lambda([this, On]() { return ScaledFont(11, On()); })
					.ColorAndOpacity_Lambda([On]() { return On() ? FSlateColor(Bright) : FSlateColor(Quiet); })
			]
		]
	];
}

bool SNexaStudioPanel::TabAvailable(ENexaTab Tab) const
{
	if (Tab == ENexaTab::Conversation) return true;
	if (!Subsystem.IsValid()) return false;
	switch (Tab)
	{
	case ENexaTab::Steps:      return Subsystem->IsUnderstanding() || bStepsDone || bStepsStopped || RunStartedAt > 0.0;   // a run, now or the last one
	case ENexaTab::Understood: return Subsystem->HasUnderstanding();
	case ENexaTab::Part:       return Subsystem->SelectedEntity() != 0;
	case ENexaTab::Parts:      return Subsystem->HasUnderstanding() || (Subsystem->GetKernel() && !Subsystem->GetKernel()->view().entities().empty());
	default:                   return false;
	}
}

ENexaTab SNexaStudioPanel::ShownTab() const { return TabAvailable(ActiveTab) ? ActiveTab : ENexaTab::Conversation; }

void SNexaStudioPanel::ShowPartTab()
{
	if (ActiveTab != ENexaTab::Part) TabBeforePart = ActiveTab;
	ActiveTab = ENexaTab::Part;
}

void SNexaStudioPanel::ShowTab(int32 Index)
{
	const ENexaTab Tab = static_cast<ENexaTab>(FMath::Clamp(Index, 0, 4));
	if (!TabAvailable(Tab)) return;
	if (Tab == ENexaTab::Part) { ShowPartTab(); return; }
	ActiveTab = Tab;
	if (Tab == ENexaTab::Parts) { RefreshHierarchy(); RefreshInventory(); RefreshHistory(); }
}

// Nothing said and nothing made yet: only the box to type in, at the foot of the column, as on the first screen.
// Hidden, not Collapsed, so the box stays at the foot instead of jumping to the top (the owner's first screenshot).
EVisibility SNexaStudioPanel::CardVisibility() const
{
	const bool bAny = Lines.Num() > 0 || (Subsystem.IsValid() && (Subsystem->IsUnderstanding() || Subsystem->HasUnderstanding() || Subsystem->SelectedEntity() != 0
		|| (Subsystem->GetKernel() && !Subsystem->GetKernel()->view().entities().empty())));
	return bAny ? EVisibility::Visible : EVisibility::Hidden;
}

// As tall as its top edge was dragged, within the room between the top bar and the box you type in: by default all of it.
float SNexaStudioPanel::CardHeightNow() const
{
	const float Room = GetCachedGeometry().GetLocalSize().Y - 78.f - 36.f - 62.f - 10.f;
	const float Low = FMath::Min(220.f, FMath::Max(120.f, Room));
	return FMath::Clamp(CardHeight, Low, FMath::Max(Low, Room));
}

TSharedRef<SWidget> SNexaStudioPanel::SmallButton(TFunction<FText()> Label, const FString& Tip, TFunction<void()> Fn)
{
	return SNew(SButton).ButtonStyle(Button(Sunken, Raised, 8.f, Edge, 1.f)).ContentPadding(FMargin(8, 3))
		.ToolTipText(FText::FromString(Tip))
		.OnClicked_Lambda([Fn]() { Fn(); return FReply::Handled(); })
	[ SNew(STextBlock).Text_Lambda([Label]() { return Label(); }).Font_Lambda([this]() { return ScaledFont(10); }).ColorAndOpacity(Plain) ];
}

// The timeline sits between the left column and the view buttons (about 600 px from the right); its slider takes what
// is left, up to 430 px, and the whole sits in the middle of that room. The column's edge moves when it is dragged.
float SNexaStudioPanel::LeftColumnRight() const { return 26.f + ConversationWidth + 26.f; }
float SNexaStudioPanel::LeftColumnFraction() const
{
	const float Width = GetCachedGeometry().GetLocalSize().X;
	return Width > 1.f ? FMath::Clamp(LeftColumnRight() / Width, 0.f, 0.6f) : 0.f;
}
// every card is a tab of the one card on the left now: nothing stands on the right of the thing but the tool rail
float SNexaStudioPanel::RightCardFraction() const { return 0.f; }
// the room between the card and the view buttons, measured: the buttons' own width, their 26 px margin and a 24 px gap
// (2026-10-02: with the Timeline button back, a fixed 600 px let the strip run under "Real View" on a narrow window)
float SNexaStudioPanel::TimelineRoom() const
{
	const float Buttons = ModeButtonsBox.IsValid() && ModeButtonsBox->GetDesiredSize().X > 1.f ? ModeButtonsBox->GetDesiredSize().X : 380.f;
	return GetCachedGeometry().GetLocalSize().X - LeftColumnRight() - Buttons - 26.f - 24.f;
}
float SNexaStudioPanel::TimelineSliderWidth() const
{
	return FMath::Clamp(TimelineRoom() - 190.f, 40.f, 430.f);   // the button, the times and the glass round them (2026-11-04: 168 before the glass)
}

// The newest offered sentence keeps its button while the home is as it was when it was offered: a later reply that
// offers nothing does not take it away, and a change to the home does (2026-10-14: the model's reading arrived after
// three more sentences and offered a change the person had already made by hand).
bool SNexaStudioPanel::IsLiveOffer(int32 Index) const
{
	if (!Lines.IsValidIndex(Index) || !Subsystem.IsValid()) return false;
	for (int32 i = Lines.Num() - 1; i > Index; --i) if (!Lines[i].Example.IsEmpty() && Lines[i].SettlesAsk.IsEmpty()) return false;
	return Subsystem->ContentHash() == Lines[Index].HomeHash;
}

void SNexaStudioPanel::AddLine(FNexaLine Line)
{
	// The request stands first in the conversation, as the person said it (the owner's review of 2026-11-07, checkpoint 1:
	// the whole request shown). A request given before the panel had a line (the harness's -NexaSay, a resumed run) was
	// written only when its outcome came (Acknowledge), so a question asked while NEXA worked came first and the request
	// never appeared at all (the live journey of 2026-11-07 20:01). While it is still being worked on, it is written first.
	if (Lines.Num() == 0 && Subsystem.IsValid() && Subsystem->IsUnderstanding())
	{
		const FString Asked = Subsystem->GetUnderstandingPrompt();
		if (!Asked.IsEmpty() && !(Line.bYou && Line.Text == Asked)) AddLine({true, false, Asked});
	}
	if (!Line.bYou) Line.Text = AsSentence(Line.Text);
	if (!Line.Example.IsEmpty() && Subsystem.IsValid()) Line.HomeHash = Subsystem->ContentHash();   // the home the offer was made for
	Lines.Add(Line);
	const int32 Index = Lines.Num() - 1;
	if (!ThreadBox.IsValid()) return;
	TSharedRef<SVerticalBox> Row = SNew(SVerticalBox);
	if (Line.bYou)
	{
		Row->AddSlot().AutoHeight().HAlign(HAlign_Right)
		[
			SNew(SBox).MaxDesiredWidth_Lambda([this]() { return FOptionalSize(ConversationWidth * 0.86f); })
			[
				SNew(SBorder).BorderImage(Round(AccentWash, 12.f)).Padding(FMargin(12, 7))
				[ SNew(STextBlock).Text(FText::FromString(Line.Text)).Font_Lambda([this]() { return ScaledFont(12); }).ColorAndOpacity(Bright).AutoWrapText(true).LineHeightPercentage(1.25f) ]
			]
		];
	}
	else
	{
		Row->AddSlot().AutoHeight().HAlign(HAlign_Left)
		[ SNew(STextBlock).Text(FText::FromString(Line.Text)).Font_Lambda([this]() { return ScaledFont(12); }).ColorAndOpacity(Line.bRefusal ? Refusal : Bright).AutoWrapText(true).LineHeightPercentage(1.28f) ];
		if (!Line.Example.IsEmpty())
		{
			const FString Example = Line.Example, Settles = Line.SettlesAsk;
			Row->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0, 6, 0, 0)
			[
				SNew(SButton).ButtonStyle(Button(Sunken, Raised, 8.f, Edge, 1.f)).ContentPadding(FMargin(10, 5))
					.ToolTipText(FText::FromString(TEXT("Sends this sentence to NEXA.")))
					// a question's button lives while the question is open; an offered sentence's while it is the newest offer and the home is as it was
					.Visibility_Lambda([this, Settles, Index]()
					{
						if (!Settles.IsEmpty())
							return Subsystem.IsValid() && Subsystem->OpenQuestions().ContainsByPredicate([&](const UNexaProjectionSubsystem::FOpenQuestion& Q) { return Q.Ask == Settles; })
								? EVisibility::Visible : EVisibility::Collapsed;
						return IsLiveOffer(Index) ? EVisibility::Visible : EVisibility::Collapsed;
					})
					.OnClicked_Lambda([this, Example]() { UseExample(Example); return FReply::Handled(); })
				[ SNew(STextBlock).Text(FText::FromString(TEXT("Say: ") + Example)).Font_Lambda([this]() { return ScaledFont(11); }).ColorAndOpacity(Accent).AutoWrapText(true) ]
			];
		}
	}
	ThreadBox->AddSlot().AutoHeight().Padding(0, Index == 0 ? 0 : 10, 0, 0)[ Row ];
	if (ThreadScroll.IsValid()) ThreadScroll->ScrollToEnd();
	ScrollToEndTicks = 3;   // and again once the row has its height, or the newest line and its button sit just below the edge
	NEXA_UE_LOG(Display, TEXT("NexaConversationLine: %s: %s"), Line.bYou ? TEXT("you") : TEXT("NEXA"), *Line.Text);
}

// The outcome of a build is said once. For a build the person did not type for (an understanding loaded, recovered or
// given by the harness) the conversation opens with what was asked, so the first thing read is the request itself.
void SNexaStudioPanel::Acknowledge()
{
	if (Reply.IsEmpty() || Reply == LastAcknowledged) return;
	LastAcknowledged = Reply;
	if (Lines.Num() == 0 && Subsystem.IsValid() && Subsystem->HasUnderstanding())
	{
		const FString Asked = UTF8_TO_TCHAR(Subsystem->GetUnderstanding()->validated.graph.source_prompt.c_str());
		if (!Asked.IsEmpty()) AddLine({true, false, Asked});
	}
	AddLine({false, bReplyIsARefusal, Reply});
}

// ---- time ------------------------------------------------------------------------------------------------------
TSharedRef<SWidget> SNexaStudioPanel::BuildTimeline()
{
	return SNew(SBox).Visibility(this, &SNexaStudioPanel::TimelineVisibility)
	[
		// on glass of its own, as the tool rail (2026-11-04): outdoors its times lay on grass and sky
		SNew(SBorder).BorderImage(Round(Glass, 16.f, Edge, 1.f)).Padding(FMargin(8, 4, 14, 4))
		[
		SNew(SVerticalBox)
		// N9: the stage of the build the time is in, over the whole strip (its own row and the strip's full width, so it
		// takes no width from the slider and is not cut at the owner's 1200x572: pictures of 2026-10-19 00:24 and 00:31)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 3)
		[ SNew(STextBlock).Text(this, &SNexaStudioPanel::StageLabel).Font(Font(10)).ColorAndOpacity(Quiet)
		    .ToolTipText(FText::FromString(TEXT("The stage of the build at this moment."))) ]
		+ SVerticalBox::Slot().AutoHeight()
		[
		SNew(SHorizontalBox)

		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(38.f).HeightOverride(38.f)
			[
				SNew(SButton).ButtonStyle(Button(Glass, Raised, 19.f, Edge, 1.f)).ContentPadding(FMargin(0))
					.ToolTipText(FText::FromString(TEXT("Play the world through time. Space does the same.")))
					.OnClicked_Lambda([this]()
					{
						if (Subsystem.IsValid()) { Subsystem->IsPlaying() ? Subsystem->Pause() : Subsystem->Play(); }
						return FReply::Handled();
					})
					.HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(SNexaIcon)
						.Icon_Lambda([this]() { return Subsystem.IsValid() && Subsystem->IsPlaying() ? ENexaIcon::Pause : ENexaIcon::Play; })
						.Size(14.f).Thickness(1.8f).Colour(Bright)
				]
			]
		]

		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(14, 0, 0, 0)
		[
			SNew(SBox).WidthOverride(48.f)
			[ SNew(STextBlock).Text(this, &SNexaStudioPanel::TimeLabel).Font(Font(11)).ColorAndOpacity(Plain) ]
		]

		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10, 0, 0, 0)
		[
			SNew(SBox).WidthOverride_Lambda([this]() { return FOptionalSize(TimelineSliderWidth()); })
			[
				SNew(SSlider).Value(this, &SNexaStudioPanel::GetTimelineValue)
					.OnValueChanged(this, &SNexaStudioPanel::OnTimelineChanged)
					.SliderBarColor(FLinearColor(1.f, 1.f, 1.f, 0.14f)).SliderHandleColor(Bright)
					.ToolTipText(FText::FromString(TEXT("Move through time. The world changes with it.")))
			]
		]

		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(14, 0, 0, 0)
		[ SNew(STextBlock).Text(this, &SNexaStudioPanel::DurationLabel).Font(Font(11)).ColorAndOpacity(Quiet) ]
		]
		]
	];
}

// ---- how the world is being looked at -----------------------------------------------------------------------
TSharedRef<SWidget> SNexaStudioPanel::BuildModeButtons()
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth() [ ModeButton(ENexaMode::RealView, TEXT("cube"),   TEXT("Real View")) ]
		// inside the home (2026-10-27): the one control the owner asked for - the shell as glass, the services flowing
		// (the owner, 2026-10-28: Explode went - it pulled the pieces apart and showed nothing a person could use; Inside has its place)
		+ SHorizontalBox::Slot().AutoWidth().Padding(9, 0, 0, 0) [ ModeButton(ENexaMode::Inside,   TEXT("inside"), TEXT("Inside")) ]
		+ SHorizontalBox::Slot().AutoWidth().Padding(9, 0, 0, 0) [ ModeButton(ENexaMode::Timeline, TEXT("clock"),  TEXT("Timeline")) ];
}

TSharedRef<SWidget> SNexaStudioPanel::ModeButton(ENexaMode Which, const FString& Glyph, const FString& Label)
{
	const ENexaIcon Icon = Glyph == TEXT("cube") ? ENexaIcon::Cube
	                     : Glyph == TEXT("inside") ? ENexaIcon::Inside : ENexaIcon::Clock;
	auto Ink    = [this, Which]() { return ShownMode() == Which ? FSlateColor(Bright) : FSlateColor(Quiet); };
	auto Ground = [this, Which]() -> const FSlateBrush*
	{
		return ShownMode() == Which ? Round(AccentWash, 10.f, AccentEdge, 1.2f) : Round(Glass, 10.f, Edge, 1.f);
	};

	TSharedPtr<SBox> Box;
	SAssignNew(Box, SBox).HeightOverride(40.f)
	[
		SNew(SButton).ButtonStyle(Button(Clear, Clear, 10.f)).ContentPadding(FMargin(0))
			// the Timeline is a button only when there is a build to play (2026-10-31: it stood at 0.00 s and did nothing on a draft)
			.IsEnabled_Lambda([this, Which]() { return Which != ENexaMode::Timeline || (Subsystem.IsValid() && Subsystem->GetDuration() > 0.0); })
			.ToolTipText_Lambda([this, Which]() { return FText::FromString(
				Which == ENexaMode::RealView ? TEXT("The world as it is.")
				: Which == ENexaMode::Inside ? TEXT("Look inside: the walls nearest you and the roof turn to glass, the far walls stay, and the rooms, what is in them and the water, drains and wiring flowing are seen. Turn the home to look into any room.")
				: (Subsystem.IsValid() && Subsystem->GetDuration() > 0.0) ? TEXT("Bring time forward: play the build and watch it rise; move the slider to any moment.")
				: TEXT("Nothing to play yet: no design is proposed or built, so there is no build to show over time.")); })
			.OnClicked_Lambda([this, Which]() { ChooseMode(Which); return FReply::Handled(); })
		[
			SNew(SBorder).BorderImage_Lambda(Ground).Padding(FMargin(16, 0)).VAlign(VAlign_Center)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[ SNew(SNexaIcon).Icon(Icon).Size(16.f).Thickness(1.4f).Colour_Lambda(Ink) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10, 0, 0, 0)
				[ SNew(STextBlock).Text(FText::FromString(Label)).Font(Font(11)).ColorAndOpacity_Lambda(Ink) ]
			]
		]
	];
	ModeButtonWidgets.Add(Which, Box);
	return Box.ToSharedRef();
}

bool SNexaStudioPanel::ModeButtonCentre(ENexaMode Which, FVector2D& OutCentre) const
{
	const TSharedPtr<SWidget>* W = ModeButtonWidgets.Find(Which);
	if (!W || !W->IsValid()) return false;
	const FGeometry& G = (*W)->GetCachedGeometry();
	if (G.GetLocalSize().X < 1.f) return false;   // not laid out yet
	OutCentre = FVector2D(G.GetAbsolutePosition()) + FVector2D(G.GetAbsoluteSize()) * 0.5f;
	return true;
}

// ---- the footer: quiet confidence, never a dashboard ----------------------------------------------------------
TSharedRef<SWidget> SNexaStudioPanel::BuildFooter()
{
	// each side on a strip of glass (2026-11-04): outdoors the words lay on grass, and at night on the dark
	return SNew(SBox).HeightOverride(28.f).Visibility(EVisibility::HitTestInvisible)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(18, 0, 0, 0)
		[
			SNew(SBorder).BorderImage(Round(Glass, 9.f)).Padding(FMargin(8, 2))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[ SNew(STextBlock).Text(FText::FromString(TEXT("NEXA"))).Font(Font(9, true)).ColorAndOpacity(Quiet) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10, 0, 0, 0)
				[ SNew(STextBlock).Text(FText::FromString(TEXT("|"))).Font(Font(9)).ColorAndOpacity(FLinearColor(Quiet.R, Quiet.G, Quiet.B, 0.5f)) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10, 0, 0, 0)
				[ SNew(STextBlock).Text(FText::FromString(TEXT("A more human way to create the physical world."))).Font(Font(9)).ColorAndOpacity(Quiet) ]
			]
		]

		+ SHorizontalBox::Slot().FillWidth(1.f) [ SNew(SSpacer) ]

		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 18, 0)
		[
			SNew(SBorder).BorderImage(Round(Glass, 9.f)).Padding(FMargin(8, 2))
			[ SNew(STextBlock).Text(this, &SNexaStudioPanel::StatusLabel).Font(Font(9)).ColorAndOpacity(Quiet) ]
		]
	];
}

// ---- the parts drawer -------------------------------------------------------------------------------------------
//
// The Parts tab. It opens from its tab or from "Explore parts" on the Part tab, and "Close" goes back to the
// conversation. Everything the previous interface could do lives here.
TSharedRef<SWidget> SNexaStudioPanel::BuildPartsDrawer()
{
	return
		SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[ SNew(SNexaIcon).Icon(ENexaIcon::Parts).Size(17.f).Thickness(1.5f).Colour(Accent) ]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(12, 0, 0, 0)
			[ SNew(STextBlock).Text(FText::FromString(TEXT("Parts"))).Font(Font(15, true)).ColorAndOpacity(Bright) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				// a button a person can find: the word, not a 12 px glyph in the quiet colour (owner's screenshot, 2026-09-27)
				SNew(SButton).ButtonStyle(Button(Sunken, Raised, 8.f, Edge, 1.f)).ContentPadding(FMargin(12, 6))
					.ToolTipText(FText::FromString(TEXT("Close this and go back to the conversation.")))
					.OnClicked_Lambda([this]() { ActiveTab = ENexaTab::Conversation; return FReply::Handled(); })
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center) [ SNew(SNexaIcon).Icon(ENexaIcon::Close).Size(11.f).Thickness(1.6f).Colour(Plain) ]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8, 0, 0, 0) [ SNew(STextBlock).Text(FText::FromString(TEXT("Close"))).Font(Font(11)).ColorAndOpacity(Plain) ]
				]
			]
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(0, 14, 0, 0)
		[
			SNew(SBorder).BorderImage(Round(Sunken, 9.f, Edge, 1.f)).Padding(FMargin(12, 8))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[ SNew(SNexaIcon).Icon(ENexaIcon::Search).Size(14.f).Thickness(1.4f).Colour(Quiet) ]
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(10, 0, 0, 0)
				[
					SAssignNew(SearchBox, SEditableTextBox).Style(TextBox(11))
						.HintText(FText::FromString(TEXT("Find a part")))
						.OnTextChanged(this, &SNexaStudioPanel::OnSearchChanged)
				]
			]
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)
		[
			SNew(SBox).MaxDesiredHeight(120.f).Visibility(this, &SNexaStudioPanel::FoundVisibility)
			[
				SAssignNew(FoundList, SListView<TSharedPtr<FNexaListRow>>)
					.ListViewStyle(ListStyle())
					.ListItemsSource(&Found).OnGenerateRow(this, &SNexaStudioPanel::MakeListRow)
					.OnSelectionChanged(this, &SNexaStudioPanel::OnFoundSelected).SelectionMode(ESelectionMode::Single)
			]
		]

		// Everything below the search scrolls inside the drawer, so nothing is drawn past its edge (2026-10-02: "Take back"
		// and "Put back" stood below the card); each list has a height of its own, so no list is squeezed to nothing.
		+ SVerticalBox::Slot().FillHeight(1.f).Padding(0, 10, 0, 0)
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot()
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SBox).MaxDesiredHeight_Lambda([this]() { return FOptionalSize(300.f * TextScale); })
					[
						SAssignNew(List, SListView<TSharedPtr<FNexaHierarchyRow>>)
							.ListViewStyle(ListStyle())
							.ListItemsSource(&Rows).OnGenerateRow(this, &SNexaStudioPanel::MakeRow)
							.OnSelectionChanged(this, &SNexaStudioPanel::OnRowSelected).SelectionMode(ESelectionMode::Single)
					]
				]

				+ SVerticalBox::Slot().AutoHeight() [ Rule(10.f, 8.f) ]

				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f)
					[ QuietAction(TEXT("Only this"), TEXT("Hide everything except the part you picked."), [this]
						{ if (Subsystem.IsValid() && Subsystem->SelectedEntity()) Subsystem->Isolate(Subsystem->SelectedEntity()); }) ]
					+ SHorizontalBox::Slot().FillWidth(1.f).Padding(8, 0, 0, 0)
					[ QuietAction(TEXT("Show all"), TEXT("Bring the whole thing back."), [this]
						{ if (Subsystem.IsValid()) Subsystem->ClearIsolation(); }) ]
					+ SHorizontalBox::Slot().FillWidth(1.f).Padding(8, 0, 0, 0)
					[ QuietAction(TEXT("Go to"), TEXT("Move the view to the part you picked."), [this] { FrameSelected(); }) ]
				]

				+ SVerticalBox::Slot().AutoHeight().Padding(0, 14, 0, 0)
				[ SNew(STextBlock).Text(FText::FromString(TEXT("What it is made of"))).Font_Lambda([this]() { return ScaledFont(11, true); }).ColorAndOpacity(Quiet) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)
				[
					SNew(SBox).MaxDesiredHeight_Lambda([this]() { return FOptionalSize(180.f * TextScale); })
					[
						SAssignNew(KindList, SListView<TSharedPtr<FNexaListRow>>)
							.ListViewStyle(ListStyle())
							.ListItemsSource(&Kinds).OnGenerateRow(this, &SNexaStudioPanel::MakeListRow)
							.SelectionMode(ESelectionMode::None)
					]
				]

				+ SVerticalBox::Slot().AutoHeight().Padding(0, 14, 0, 0)
				[ SNew(STextBlock).Text(FText::FromString(TEXT("What you asked for"))).Font_Lambda([this]() { return ScaledFont(11, true); }).ColorAndOpacity(Quiet) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)
				[
					SNew(SBox).MaxDesiredHeight_Lambda([this]() { return FOptionalSize(180.f * TextScale); })
					[
						SAssignNew(HistoryList, SListView<TSharedPtr<FNexaListRow>>)
							.ListViewStyle(ListStyle())
							.ListItemsSource(&History).OnGenerateRow(this, &SNexaStudioPanel::MakeListRow)
							.SelectionMode(ESelectionMode::None)
					]
				]
				// Taking a change back works on changes to the world itself. A thing NEXA understood is rebuilt from what it
				// knows after every sentence, so these would take back a step of that building, not the sentence: they are
				// offered only where they do what they say (2026-10-02; taking back a sentence about an understood thing is N8)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)
				[
					// shown for an understood thing too since 2026-10-31: a sentence is taken back whole (N8 step 3) and a draft's edit
					// or the draft itself (UndoInstruction), so the buttons do what they say in every state
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f)
					[ QuietAction(TEXT("Take back"), TEXT("Undo the last change."), [this]
						{ if (Subsystem.IsValid()) { bReplyIsARefusal = !Subsystem->UndoInstruction(Reply);
						  RefreshHierarchy(); RefreshDetails(); RefreshInventory(); RefreshHistory(); } }) ]
					+ SHorizontalBox::Slot().FillWidth(1.f).Padding(8, 0, 0, 0)
					[ QuietAction(TEXT("Put back"), TEXT("Redo the change you took back."), [this]
						{ if (Subsystem.IsValid()) { bReplyIsARefusal = !Subsystem->RedoInstruction(Reply);
						  RefreshHierarchy(); RefreshDetails(); RefreshInventory(); RefreshHistory(); } }) ]
				]
			]
		];
}

// ---- shared pieces ------------------------------------------------------------------------------------------
TSharedRef<SWidget> SNexaStudioPanel::Surface(TSharedRef<SWidget> Body, float Radius)
{
	return SNew(SBorder).BorderImage(Round(Glass, Radius, Edge, 1.f)).Padding(FMargin(18, 15))[ Body ];
}

TSharedRef<SWidget> SNexaStudioPanel::QuietAction(const FString& Label, const FString& Explanation, TFunction<void()> Fn)
{
	return SNew(SBox).HeightOverride(32.f)
	[
		SNew(SButton).ButtonStyle(Button(Sunken, Raised, 8.f, Edge, 1.f)).ContentPadding(FMargin(6, 0))
			.ToolTipText(FText::FromString(Explanation))
			.OnClicked_Lambda([Fn]() { Fn(); return FReply::Handled(); })
			.HAlign(HAlign_Center).VAlign(VAlign_Center)
		[ SNew(STextBlock).Text(FText::FromString(Label)).Font(Font(10)).ColorAndOpacity(Plain) ]
	];
}

TSharedRef<SWidget> SNexaStudioPanel::DrawerCard(const FString& HeadingText, TSharedRef<SWidget> Body, bool bFill)
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[ SNew(STextBlock).Text(FText::FromString(HeadingText)).Font(Font(11, true)).ColorAndOpacity(Quiet) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0) [ Body ];
}

// ---------------------------------------------------------------------------------------------------------------
// What the interface reads back from the world
//
// Every one of these is a question asked of the projection subsystem or of the kernel's read-only view. Nothing
// here holds world state and nothing here writes to it.
// ---------------------------------------------------------------------------------------------------------------

void SNexaStudioPanel::RefreshHierarchy()
{
	Rows.Reset();
	if (Subsystem.IsValid() && Subsystem->GetKernel())
	{
		const nexa::world::World& W = Subsystem->GetKernel()->view();
		TFunction<void(uint64, int32)> Walk = [&](uint64 Id, int32 Depth) {
			const nexa::world::Entity& E = W.entity(Id);
			TSharedPtr<FNexaHierarchyRow> R = MakeShared<FNexaHierarchyRow>(); R->Entity = Id; R->Depth = Depth;
			R->Label = FString::ChrN(Depth * 3, TEXT(' ')) + Human(UTF8_TO_TCHAR(E.name.c_str()));
			Rows.Add(R);
			for (uint64 C : E.children) if (W.hasEntity(C)) Walk(C, Depth + 1);
		};
		for (uint64 Root : W.roots()) Walk(Root, 0);
	}
	if (List) List->RequestListRefresh();
}

void SNexaStudioPanel::RefreshInventory()
{
	Kinds.Reset();
	if (Subsystem.IsValid() && Subsystem->HasUnderstanding())
	{
		// A thing NEXA understood is made of the parts it understood, by their names and how many (2026-10-02: the drawer
		// said "30 x Piece, 10 x Understood part, 1 x Two storey family home" - the world's categories, not the home's parts)
		for (const auto& P : Subsystem->GetUnderstanding()->validated.graph.parts)
		{
			TSharedPtr<FNexaListRow> R = MakeShared<FNexaListRow>();
			const FString Name = Human(UTF8_TO_TCHAR(P.name.c_str()));
			R->Label = P.count > 1 ? FString::Printf(TEXT("%d x %s"), P.count, *Name) : Name;
			R->Entity = Subsystem->EntityOfPart(UTF8_TO_TCHAR(P.id.c_str()));
			Kinds.Add(R);
		}
	}
	else if (Subsystem.IsValid())
		for (const auto& Row : Subsystem->Inventory())
		{
			TSharedPtr<FNexaListRow> R = MakeShared<FNexaListRow>();
			R->Label = FString::Printf(TEXT("%d x %s"), Row.Count, *PlainKind(Row.Kind));
			R->Entity = Row.Example;
			Kinds.Add(R);
		}
	if (KindList) KindList->RequestListRefresh();
}

void SNexaStudioPanel::RefreshHistory()
{
	History.Reset();
	// what was asked for and done; a refused sentence is in the conversation with its reason, not here (2026-10-02)
	if (Subsystem.IsValid())
		for (const FString& Line : Subsystem->DoneLines())
		{
			TSharedPtr<FNexaListRow> R = MakeShared<FNexaListRow>(); R->Label = Line; History.Add(R);
		}
	if (HistoryList) HistoryList->RequestListRefresh();
}

// The object card, rebuilt from the world's own view. The plain-language sentence and the four facts are read
// straight from the entity; identifiers never reach the card unless the technical detail has been asked for.
void SNexaStudioPanel::RefreshDetails()
{
	for (int32 i = 0; i < 4; ++i) { Facts[i].Empty(); FactKeys[i].Empty(); }
	Sentence.Empty();

	// the engineering detail is read only when it is open: a selection that never opens it costs nothing
	if (Details && Subsystem.IsValid())
		Details->SetText(bTechnical ? FText::FromString(Subsystem->Inspect(Subsystem->SelectedEntity(), true)) : FText::GetEmpty());

	if (!Subsystem.IsValid() || !Subsystem->GetKernel()) return;
	const uint64 Selected = Subsystem->SelectedEntity();
	if (!Selected) return;

	const nexa::world::World& W = Subsystem->GetKernel()->view();
	if (!W.hasEntity(Selected)) return;
	const nexa::world::Entity& E = W.entity(Selected);

	// the sentence
	TArray<FString> Said;
	const FString Name = Human(UTF8_TO_TCHAR(E.name.c_str()));
	const int32 Children = static_cast<int32>(E.children.size());
	if (E.parent != nexa::foundation::kNoId && W.hasEntity(E.parent))
		Said.Add(FString::Printf(TEXT("%s, part of the %s."), *Name,
			*Human(UTF8_TO_TCHAR(W.entity(E.parent).name.c_str())).ToLower()));
	else
		Said.Add(FString::Printf(TEXT("%s."), *Name));
	if (Children > 0)
		Said.Add(FString::Printf(TEXT("It is built from %d %s."), Children, Children == 1 ? TEXT("part") : TEXT("parts")));
	for (const auto& Pair : W.behaviours())
	{
		if (Pair.second.target != Selected) continue;
		Said.Add(Pair.second.enabled
			? FString::Printf(TEXT("It moves over time: its %s changes."), UTF8_TO_TCHAR(Pair.second.state_var.c_str()))
			: FString(TEXT("It can move, though that is switched off at the moment.")));
		break;
	}
	Sentence = FString::Join(Said, TEXT(" "));

	// the facts, in a person's words (2026-10-02: "Type: Understood", "Size: Box, 3.905 m x 1 m x 0.2 m")
	int32 At = 0;
	auto Add = [&](const FString& Key, const FString& Value)
	{
		if (At >= 4 || Value.IsEmpty()) return;
		FactKeys[At] = Key; Facts[At] = Value; ++At;
	};
	// two decimals at most, never "3.905" or "0.036"
	auto Metres = [](double V)
	{
		FString S = FString::Printf(TEXT("%.2f"), V);
		while (S.Contains(TEXT(".")) && (S.EndsWith(TEXT("0")) || S.EndsWith(TEXT(".")))) { const bool Dot = S.EndsWith(TEXT(".")); S.LeftChopInline(1); if (Dot) break; }
		return S + TEXT(" m");
	};
	const nexa::knowledge::PhysicalPart* Part = Subsystem->UnderstoodPartRecordOf(Selected);
	const bool bIsThePart = Part && E.category == "understood.part";
	if (Part)
	{
		// what an understood part is, said as its role's plain words; a piece says which part it belongs to
		if (bIsThePart)
		{
			if (Part->role != nexa::knowledge::PartRole::Unknown)
			{
				FString What = UTF8_TO_TCHAR(nexa::planning::vocabulary::plainRoleWords(nexa::knowledge::name(Part->role), false).c_str());
				if (!What.IsEmpty()) What[0] = FChar::ToUpper(What[0]);
				Add(TEXT("What it is"), What);
			}
			if (Part->count > 1) Add(TEXT("How many"), FString::Printf(TEXT("%d, all one part: a change to one changes them all"), Part->count));
		}
		else Add(TEXT("Part of"), TEXT("the ") + FString(UTF8_TO_TCHAR(Part->name.c_str())));
	}
	else if (!E.category.empty())
	{
		// A category is a dotted machine path such as "furniture.part.foot ring". Its last segment repeats the part's
		// own name, which is already the heading, so the card shows the family the part belongs to instead.
		TArray<FString> Segments;
		FString(UTF8_TO_TCHAR(E.category.c_str())).ParseIntoArray(Segments, TEXT("."), true);
		if (Segments.Num() > 1) Segments.Pop();
		Add(TEXT("Type"), Human(FString::Join(Segments, TEXT(" "))));
	}
	if (Children > 0 && !Part) Add(TEXT("Parts"), FString::FromInt(Children));

	FString Materials;
	for (uint64 C : W.componentsOf(Selected, "material"))
	{
		const auto* MaterialName = W.component(C).props.get<std::string>("name");
		if (!MaterialName || MaterialName->empty()) continue;
		if (!Materials.IsEmpty()) Materials += TEXT(", ");
		Materials += Human(UTF8_TO_TCHAR(MaterialName->c_str()));
	}
	// a material nobody said is NEXA's own choice, and says so (2026-10-02: "Material: Stone" for a chimney of no stated stuff)
	if (!Materials.IsEmpty() && Part && Part->material.empty()) Materials += TEXT(" (NEXA's guess)");
	Add(TEXT("Material"), Materials);

	// the size: an understood part's as it was built (an opening's own opening, not its pane), else the piece's box
	const bool bSaidSize = Part && Subsystem->GetUnderstanding() && std::any_of(Subsystem->GetUnderstanding()->validated.graph.dimensions.begin(), Subsystem->GetUnderstanding()->validated.graph.dimensions.end(),
		[&](const nexa::knowledge::PhysicalDimension& D) { return D.part == Part->id; });
	FString Size;
	if (bIsThePart)
		if (const auto Built = Subsystem->LastBuilt().find(Part->id); Built != Subsystem->LastBuilt().end())
		{
			TArray<FString> Bits;
			static const std::pair<const char*, const TCHAR*> Measures[] = {{"length", TEXT("long")}, {"width", TEXT("wide")}, {"height", TEXT("tall")}};
			for (const auto& [Measure, Word] : Measures)
				if (Built->second.has(Measure)) Bits.Add(Metres(Built->second.m.at(Measure)) + TEXT(" ") + Word);
			Size = FString::Join(Bits, TEXT(", "));
			if (Built->second.set_by.count("length") && Built->second.set_by.at("length").words.find("marker") != std::string::npos) Size = TEXT("shown as a small block: it is not laid out yet");
		}
	if (Size.IsEmpty())
		for (uint64 C : W.componentsOf(Selected, "geometry"))
		{
			const auto& Component = W.component(C);
			double X = 0, Y = 0, Z = 0;
			const auto* PX = Component.props.find("x"); const auto* PY = Component.props.find("y"); const auto* PZ = Component.props.find("z");
			if (PX && PY && PZ && nexa::foundation::propertyNumber(*PX, X) && nexa::foundation::propertyNumber(*PY, Y) && nexa::foundation::propertyNumber(*PZ, Z))
				Size = Metres(X) + TEXT(" long, ") + Metres(Y) + TEXT(" wide, ") + Metres(Z) + TEXT(" tall");
			else
			{
				TArray<FString> Sizes;
				for (const char* Key : {"radius", "height", "major_radius", "minor_radius"})
				{
					const auto* P = Component.props.find(Key);
					double V = 0.0;
					if (P && nexa::foundation::propertyNumber(*P, V)) Sizes.Add(Human(UTF8_TO_TCHAR(Key)).ToLower() + TEXT(" ") + Metres(V));
				}
				Size = FString::Join(Sizes, TEXT(", "));
			}
			break;
		}
	if (!Size.IsEmpty() && Part && !bSaidSize && !Size.StartsWith(TEXT("shown"))) Size += TEXT(" (NEXA's guess)");
	Add(TEXT("Size"), Size);
}

// ---- creation progress ------------------------------------------------------------------------------------------
//
// The nine real synthesis stages, grouped into the seven steps a person reads. Understanding and planning are shown
// finished the moment synthesis begins, because by then they genuinely are: the intent has been parsed and the plan
// has been built before the first stage runs.
int32 SNexaStudioPanel::CurrentStepIndex() const
{
	if (!Subsystem.IsValid()) return -1;
	if (bStepsStopped && !Subsystem->IsUnderstanding()) return FMath::Max(0, StoppedAtStep);   // where the run stopped
	if (bStepsDone && !Subsystem->IsUnderstanding() && !Subsystem->IsCreating()) return -1;   // every step ticked
	// While the local model works, the seven steps track its passes instead of the synthesis stages: the outline is
	// "understanding" and "planning", the structure is "assemblies" and "components", behaviour is "behaviour".
	if (Subsystem->IsUnderstanding())
	{
		using S = nexa::application::Progress::Stage;
		// the steps are the passes; a repair belongs to the pass being repaired, so the last real pass is kept
		int32 Step = LastPassStep;
		FString Note; int32 StageNow = -1;
		Subsystem->UnderstandingNoteAndStage(Note, StageNow);   // one lock: the note always belongs to this stage
		switch (static_cast<S>(StageNow))
		{
		case S::Understanding: Step = static_cast<int32>(ENexaStep::Understanding); break;
		// the outline pass starts the instant the systems land, so "systems ready" IS the listing step: otherwise the
		// stopwatch charged the outline's minute to the naming step and "Listing the parts" never showed a time
		case S::SystemsReady: case S::OutlineReady: Step = static_cast<int32>(ENexaStep::Planning); break;
		// Both structure passes report "structuring"; each starts with its own note ("... how the parts nest", then
		// "... how the parts connect"), and a repair in between reports "repairing". So a new pass is a new note under
		// this stage. Until 2026-10-01 the rule was "before nesting -> nesting, else connecting", which is not the same
		// answer twice: this function runs many times a frame, the second call already saw "nesting" as the last step,
		// and the whole nesting time was charged to "How the parts connect" (run 1 of the Week-0 baseline: nest blank,
		// connect 3 m 55 s = hierarchy + its two repairs + relationships + its repair).
		case S::Structuring:
			if (Note != LastStructuringNote) { LastStructuringNote = Note; ++StructuringPassesSeen; }
			Step = StructuringPassesSeen <= 1 ? static_cast<int32>(ENexaStep::Assemblies) : static_cast<int32>(ENexaStep::Components);
			break;
		case S::StructureReady: Step = static_cast<int32>(ENexaStep::Components); break;
		case S::Sizing: case S::SizesReady: Step = static_cast<int32>(ENexaStep::Materials); break;
		case S::Animating: Step = static_cast<int32>(ENexaStep::Behaviour); break;
		case S::BehaviourReady: case S::Finished: Step = static_cast<int32>(ENexaStep::Finalizing); break;
		case S::Repairing: default: break;
		}
		if (Step < 0) Step = static_cast<int32>(ENexaStep::Understanding);
		LastPassStep = Step;
		return Step;
	}
	const int32 Done = Subsystem->CreationStagesDone();
	if (Done < 0) return -1;
	if (Done <= 1) return static_cast<int32>(ENexaStep::Assemblies);
	if (Done <= 3) return static_cast<int32>(ENexaStep::Components);
	if (Done <= 4) return static_cast<int32>(ENexaStep::Materials);
	if (Done <= 7) return static_cast<int32>(ENexaStep::Behaviour);
	return static_cast<int32>(ENexaStep::Finalizing);
}

FText SNexaStudioPanel::CreationTitle() const
{
	if (bStepsDone && Subsystem.IsValid() && !Subsystem->IsUnderstanding() && !Subsystem->IsCreating() && Subsystem->HasUnderstanding())
	{
		// N7: "built" only when the construction gate passed; otherwise a coarse concept, and said so
		const auto* U = Subsystem->GetUnderstanding();
		const FString Thing = Human(UTF8_TO_TCHAR(U->validated.graph.subject.c_str())).ToLower();
		// a draft is not built (2026-10-31: the tab said "is built" over a proposal)
		if (Subsystem->HasOpenProposal() && Subsystem->GetOpenProposal() && Subsystem->GetOpenProposal()->new_design)
			return FText::FromString(TEXT("Proposed - your ") + Thing + TEXT(" is drawn, not built; say \"approve\" to build it"));
		return FText::FromString(U->construction_gate.passed && Subsystem->RefusalText().IsEmpty() ? TEXT("Done - your ") + Thing + TEXT(" is built")
		                         : TEXT("Done - NEXA understood the ") + Thing + TEXT(" but has not built it yet") + (Subsystem->OpenQuestions().Num() > 0 ? FString(TEXT("; it has a question for you")) : FString()));
	}
	if (Subsystem.IsValid() && Subsystem->IsUnderstanding())
	{
		const FString Note = Subsystem->UnderstandingProgress();
		return FText::FromString(Note.IsEmpty() ? TEXT("Understanding your request...") : Note + TEXT("..."));
	}
	// a run that ended with nothing understood (the model did not load, or gave nothing usable): the conversation says why
	if (bStepsStopped && Subsystem.IsValid() && !Subsystem->IsUnderstanding())
		return FText::FromString(TEXT("Stopped - nothing was built. The conversation says why."));
	if (!Subsystem.IsValid() || !Subsystem->GetKernel()) return FText::FromString(TEXT("Creating..."));
	const nexa::world::World& W = Subsystem->GetKernel()->view();
	for (uint64 Root : W.roots())
	{
		if (!W.hasEntity(Root)) continue;
		return FText::FromString(FString::Printf(TEXT("Creating your %s..."),
			*Human(UTF8_TO_TCHAR(W.entity(Root).name.c_str())).ToLower()));
	}
	return FText::FromString(TEXT("Creating..."));
}

EVisibility SNexaStudioPanel::TechnicalVisibility() const { return bTechnical ? EVisibility::Visible : EVisibility::Collapsed; }
// time is always there, as the owner's committed interface had it (2026-10-02: "now i can not see the timeline widget")
EVisibility SNexaStudioPanel::TimelineVisibility() const { return EVisibility::Visible; }
EVisibility SNexaStudioPanel::FoundVisibility() const { return Found.Num() ? EVisibility::Visible : EVisibility::Collapsed; }

FText SNexaStudioPanel::SelectedName() const
{
	if (!Subsystem.IsValid() || !Subsystem->GetKernel()) return FText::GetEmpty();
	const uint64 Selected = Subsystem->SelectedEntity();
	const nexa::world::World& W = Subsystem->GetKernel()->view();
	if (!Selected || !W.hasEntity(Selected)) return FText::GetEmpty();
	return FText::FromString(Human(UTF8_TO_TCHAR(W.entity(Selected).name.c_str())));
}

FText SNexaStudioPanel::SelectedSentence() const { return FText::FromString(Sentence); }
FText SNexaStudioPanel::SelectedFact(int32 Which) const { return FText::FromString(Facts[FMath::Clamp(Which, 0, 3)]); }
FText SNexaStudioPanel::SelectedFactKey(int32 Which) const { return FText::FromString(FactKeys[FMath::Clamp(Which, 0, 3)]); }
FText SNexaStudioPanel::LiveLabel() const
{
	return FText::FromString(Subsystem.IsValid() && Subsystem->HasWorld() ? TEXT("Live") : TEXT("Idle"));
}

// Which world is loaded, said plainly. There is nothing to choose between, so this is a label and not a menu.
FText SNexaStudioPanel::WorldLabel() const
{
	// a sketch drawn while the model works is named as one (2026-11-04): a house on screen that is neither built nor the draft yet
	if (Subsystem.IsValid() && Subsystem->IsUnderstanding() && Subsystem->SketchGhostCount() > 0 && Subsystem->HasUnderstanding())
		return FText::FromString(Human(UTF8_TO_TCHAR(Subsystem->GetUnderstanding()->validated.graph.subject.c_str())) + (Subsystem->SketchIsAHouse() ? TEXT(" - sketch, still working") : TEXT(" - parts so far, still working")));
	// a draft on screen is named as one (2026-10-31, the owner's run of 09:15: a solid-looking house with nothing to say it was not built)
	if (Subsystem.IsValid() && Subsystem->HasOpenProposal() && Subsystem->GetOpenProposal() && Subsystem->GetOpenProposal()->new_design)
		return FText::FromString(Human(UTF8_TO_TCHAR(Subsystem->GetOpenProposal()->proposed.validated.graph.subject.c_str())) + TEXT(" - draft, not built"));
	if (Subsystem.IsValid() && Subsystem->HasUnderstanding() && (!Subsystem->GetKernel() || Subsystem->GetKernel()->view().entities().empty()))
		return FText::FromString(Human(UTF8_TO_TCHAR(Subsystem->GetUnderstanding()->validated.graph.subject.c_str())));
	if (!Subsystem.IsValid() || !Subsystem->GetKernel()) return FText::FromString(TEXT("4D World"));
	const nexa::world::World& W = Subsystem->GetKernel()->view();
	for (uint64 Root : W.roots())
	{
		if (W.hasEntity(Root)) return FText::FromString(Human(UTF8_TO_TCHAR(W.entity(Root).name.c_str())));
	}
	return FText::FromString(TEXT("4D World"));
}

// The footer. Local and private are facts about this build: everything runs on this machine and nothing is sent
// anywhere. The last word is the only one that moves.
FText SNexaStudioPanel::StatusLabel() const
{
	const bool bBusy = Subsystem.IsValid() && (Subsystem->IsCreating() || Subsystem->HasPendingProjectionWork());
	return FText::FromString(bBusy ? TEXT("Local  |  Private  |  Working") : TEXT("Local  |  Private  |  Ready"));
}

// While the model works and there is no build to play yet, the strip says NEXA is thinking - how long and at which of
// the seven steps - and not a construction time of 0.00 s over a slider that moves nothing (2026-11-07, the review of
// the owner's run of 17:15). A build already on screen keeps its real times while a new request is understood.
bool SNexaStudioPanel::ThinkingWithNothingToPlay() const
{
	return Subsystem.IsValid() && Subsystem->IsUnderstanding() && Subsystem->GetDuration() <= 0.0;
}

FText SNexaStudioPanel::TimeLabel() const
{
	if (ThinkingWithNothingToPlay())
	{
		const int32 S = FMath::Max(0, FMath::RoundToInt(NowSeconds - RunStartedAt));
		return FText::FromString(FString::Printf(TEXT("%d:%02d"), S / 60, S % 60));   // mm:ss fits the 48 px box
	}
	return FText::FromString(FString::Printf(TEXT("%.2fs"), Subsystem.IsValid() ? Subsystem->GetTime() : 0.0));
}

// N9: the construction stage the time is in ("Ground Floor structure"), drawn over the strip; empty when the world has
// no stages. Its own label, because the time's box is 48 px wide and clipped the name (pictures of 2026-10-19 00:14).
FText SNexaStudioPanel::StageLabel() const
{
	if (ThinkingWithNothingToPlay())
	{
		const int32 Step = StepTimed >= 0 ? StepTimed : static_cast<int32>(ENexaStep::Understanding);
		return FText::FromString(FString::Printf(TEXT("NEXA is thinking - step %d of 7: %s. The build to play comes with the design."),
			Step + 1, StepName(static_cast<ENexaStep>(Step))));
	}
	return FText::FromString(Subsystem.IsValid() ? Subsystem->StageNameAt(Subsystem->GetTime()) : FString());
}

FText SNexaStudioPanel::DurationLabel() const
{
	if (ThinkingWithNothingToPlay()) return FText::FromString(TEXT("thinking"));
	return FText::FromString(FString::Printf(TEXT("%.1fs"), Subsystem.IsValid() ? Subsystem->GetDuration() : 0.0));
}

// What the strip reads, for the picture harness's log (the judge checks it, as a person reads it)
FString SNexaStudioPanel::TimelineWords() const
{
	return TimeLabel().ToString() + TEXT(" | ") + StageLabel().ToString() + TEXT(" | ") + DurationLabel().ToString();
}

FText SNexaStudioPanel::PlayGlyph() const { return FText::GetEmpty(); }

float SNexaStudioPanel::GetTimelineValue() const
{
	if (!Subsystem.IsValid()) return 0.f;
	const double Duration = Subsystem->GetDuration();
	return Duration > 0.0 ? static_cast<float>(Subsystem->GetTime() / Duration) : 0.f;
}

void SNexaStudioPanel::OnTimelineChanged(float V)
{
	if (Subsystem.IsValid()) Subsystem->SetTime(V * Subsystem->GetDuration());
}

// ---- what the person does ---------------------------------------------------------------------------------------

void SNexaStudioPanel::OnInstruction(const FText& Text, ETextCommit::Type Commit)
{
	if (Commit != ETextCommit::OnEnter) return;
	Submit();
}

void SNexaStudioPanel::Submit()
{
	if (!Subsystem.IsValid() || !InstructionBox.IsValid()) return;
	const FString Words = InstructionBox->GetText().ToString().TrimStartAndEnd();
	if (Words.IsEmpty()) return;
	// the reply is read in the conversation: that tab is shown (2026-10-02: a drawer left open hid it). The steps of the
	// last run stay in their tab, ticked, until the next run starts.
	ActiveTab = ENexaTab::Conversation;
	AddLine({true, false, Words});
	bReplyIsARefusal = !Subsystem->Say(Words, Reply);
	if (!Reply.IsEmpty()) AddLine({false, bReplyIsARefusal, Reply, Subsystem->Suggestion()});
	InstructionBox->SetText(FText::GetEmpty());
	RefreshHierarchy(); RefreshDetails(); RefreshInventory(); RefreshHistory();
}

bool SNexaStudioPanel::SendAsTyped(const FString& Words, FString& OutReply)
{
	if (!Subsystem.IsValid() || !InstructionBox.IsValid()) return false;
	InstructionBox->SetText(FText::FromString(Words));
	Submit();
	OutReply = Reply;
	return !bReplyIsARefusal;
}

void SNexaStudioPanel::AskToChange(const FString& Words)
{
	if (!Subsystem.IsValid()) return;
	ActiveTab = ENexaTab::Conversation;   // the reply is read there
	AddLine({true, false, Words});   // a card's button speaks for the person: the sentence is theirs
	bReplyIsARefusal = !Subsystem->Say(Words, Reply);
	if (!Reply.IsEmpty()) AddLine({false, bReplyIsARefusal, Reply, Subsystem->Suggestion()});
	RefreshHierarchy(); RefreshDetails(); RefreshInventory(); RefreshHistory();
}

// Behaviour and time. If the selection has nothing that moves, that is said rather than mimed.
void SNexaStudioPanel::ShowHowItWorks()
{
	if (!Subsystem.IsValid()) return;
	// N9: the same play as the sentence "show the home being constructed from foundation to roof" - the build from the
	// start, the reply naming the stages; a thing with no story over time is told so in the same words
	FString R;
	const bool bPlays = Subsystem->PlayConstruction(R);
	if (bPlays) Mode = ENexaMode::Timeline;
	Reply = R;
	bReplyIsARefusal = !bPlays;
}

void SNexaStudioPanel::ExploreParts()
{
	ActiveTab = ENexaTab::Parts;
	RefreshHierarchy(); RefreshInventory(); RefreshHistory();
}

void SNexaStudioPanel::ChooseTool(ENexaTool Which) { Tool = Which; }

ENexaMode SNexaStudioPanel::ShownMode() const
{
	if (Mode == ENexaMode::Timeline || !Subsystem.IsValid()) return Mode;
	return Subsystem->SeeInside() ? ENexaMode::Inside : ENexaMode::RealView;
}

// A control pressed by the picture harness through the same handler its widget runs (2026-10-31, the owner's run of 09:15:
// the harness had never pressed Real View, Inside, Timeline, Take back or Put back). The mode buttons are clicked through
// Slate by the game mode where it can; this is for the rest: the slider, play and pause, take back and put back.
FString SNexaStudioPanel::PressControl(const FString& Name)
{
	const FString N = Name.ToLower().TrimStartAndEnd();
	if (!Subsystem.IsValid()) return TEXT("no subsystem");
	if (N == TEXT("realview")) ChooseMode(ENexaMode::RealView);
	else if (N == TEXT("inside")) ChooseMode(ENexaMode::Inside);
	else if (N == TEXT("timeline")) ChooseMode(ENexaMode::Timeline);
	else if (N == TEXT("play")) { if (Subsystem->GetDuration() > 0.0) Subsystem->Play(); }
	else if (N == TEXT("pause")) Subsystem->Pause();
	else if (N.StartsWith(TEXT("scrub:"))) OnTimelineChanged(FMath::Clamp(FCString::Atof(*N.Mid(6)), 0.f, 1.f));
	else if (N == TEXT("takeback")) { bReplyIsARefusal = !Subsystem->UndoInstruction(Reply); RefreshHierarchy(); RefreshDetails(); RefreshInventory(); RefreshHistory(); }
	else if (N == TEXT("putback")) { bReplyIsARefusal = !Subsystem->RedoInstruction(Reply); RefreshHierarchy(); RefreshDetails(); RefreshInventory(); RefreshHistory(); }
	// the look of a building (2026-11-04): a time of day chip, the day passing, a floor at a time - the same handlers the
	// chips and the floor buttons run
	else if (N.StartsWith(TEXT("tod:"))) Subsystem->SetTimeOfDay(N.Mid(4));
	else if (N == TEXT("daypassing")) Subsystem->SetDayPassing(!Subsystem->DayPassing());
	// a time-of-day chip pressed through its handler (2026-11-06, for the pictures of a lit room at night): "time:night"
	else if (N.StartsWith(TEXT("time:"))) Subsystem->SetTimeOfDay(N.Mid(5));
	else if (N == TEXT("floor:whole")) Subsystem->SetShownStorey(-1);
	else if (N.StartsWith(TEXT("floor:"))) Subsystem->SetShownStorey(FCString::Atoi(*N.Mid(6)));
	// a drag of the camera, as the orbit tool turns it (2026-11-05, for the pictures of the ground the eye stays above):
	// "orbit:<turn degrees>,<tilt degrees>", in steps of at most 5 degrees, as a hand drags
	else if (N.StartsWith(TEXT("orbit:")))
	{
		FString Yaw, Pitch;
		if (!N.Mid(6).Split(TEXT(","), &Yaw, &Pitch)) { Yaw = N.Mid(6); Pitch = TEXT("0"); }
		const float TurnDeg = FCString::Atof(*Yaw), TiltDeg = FCString::Atof(*Pitch);
		const int32 Steps = FMath::Max(1, FMath::CeilToInt(FMath::Max(FMath::Abs(TurnDeg), FMath::Abs(TiltDeg)) / 5.f));
		if (Camera.IsValid()) for (int32 i = 0; i < Steps; ++i) Camera->Orbit(TurnDeg / Steps, TiltDeg / Steps);
	}
	// the wheel, as a factor of the distance (2026-11-05, for close pictures): "zoom:0.5" goes half the way in
	else if (N.StartsWith(TEXT("zoom:"))) { if (Camera.IsValid()) Camera->Zoom(FMath::Clamp(FCString::Atof(*N.Mid(5)), 0.05f, 20.f)); }
	else if (N == TEXT("state")) {}   // read the state only
	else return TEXT("unknown control ") + Name;
	const TArray<FString> Floors = Subsystem->StoreyNames();
	const int32 FloorShown = Subsystem->ShownStorey();
	return FString::Printf(TEXT("eye=%.0f cm%s mode=%s inside=%s time=%.2f/%.2f playing=%s look=%s light=%s%s floor=%s (%d storeys) tags=%d [%s] reply=\"%s\""),
		Camera.IsValid() ? Camera->GetActorLocation().Z : 0.0, Camera.IsValid() && Camera->HasGround() ? TEXT(" (a building on the ground)") : TEXT(""),
		ShownMode() == ENexaMode::RealView ? TEXT("real") : ShownMode() == ENexaMode::Inside ? TEXT("inside") : TEXT("timeline"),
		Subsystem->SeeInside() ? TEXT("on") : TEXT("off"), Subsystem->GetTime(), Subsystem->GetDuration(), Subsystem->IsPlaying() ? TEXT("yes") : TEXT("no"),
		Subsystem->LookOutdoors() ? TEXT("outdoors") : TEXT("white room"), *Subsystem->TimeOfDay(), Subsystem->DayPassing() ? TEXT(" (the day passing)") : TEXT(""),
		Floors.IsValidIndex(FloorShown) ? *Floors[FloorShown] : TEXT("whole"), Floors.Num(), RoomTagsShown(), *RoomTagNames().Left(300), *Reply.Left(160));
}

void SNexaStudioPanel::ChooseMode(ENexaMode Which)
{
	Mode = Which;
	if (!Subsystem.IsValid()) return;
	switch (Which)
	{
	case ENexaMode::RealView:
		Subsystem->SetSeeInside(false);
		FrameEverything();
		break;
	case ENexaMode::Inside:
		// inside the home (2026-10-27; the second pass 2026-10-28): the envelope between the camera and the rooms as glass,
		// the far walls solid, everything inside solid, the services flowing; the pieces stay where they are, so the camera
		// keeps the angle the person chose and only frames the whole thing
		Subsystem->SetSeeInside(true);
		FrameEverything();
		break;
	case ENexaMode::Timeline:
		if (Subsystem->GetDuration() > 0.0 && !Subsystem->IsPlaying()) Subsystem->Play();
		break;
	}
}

void SNexaStudioPanel::FrameEverything()
{
	if (!Camera.IsValid() || !Subsystem.IsValid()) return;
	FBox All(ForceInit);
	for (const uint64 Entity : Subsystem->ProjectedEntities())
		if (const ANexaEntityActor* Actor = Subsystem->ActorFor(Entity)) All += Actor->GetComponentsBoundingBox(true);
	const FBox Drawn = Subsystem->OverlayBounds();   // a draft, or a sketch, when nothing stands (2026-10-31)
	if (Drawn.IsValid) All += Drawn;
	if (All.IsValid) Camera->FitTo(All);
}

void SNexaStudioPanel::FrameSelected()
{
	if (!Camera.IsValid() || !Subsystem.IsValid()) return;
	const uint64 Selected = Subsystem->SelectedEntity();
	if (!Selected) return;
	if (const ANexaEntityActor* Actor = Subsystem->ActorFor(Selected))
		Camera->FrameEntity(Actor->GetComponentsBoundingBox(true));
}




void SNexaStudioPanel::FocusInstructionBox()
{
	if (InstructionBox.IsValid()) FSlateApplication::Get().SetKeyboardFocus(InstructionBox, EFocusCause::SetDirectly);
}

bool SNexaStudioPanel::IsTyping() const
{
	return (InstructionBox.IsValid() && InstructionBox->HasKeyboardFocus())
	    || (SearchBox.IsValid() && SearchBox->HasKeyboardFocus());
}

FString SNexaStudioPanel::InstructionText() const
{
	return InstructionBox.IsValid() ? InstructionBox->GetText().ToString() : FString();
}

// ---- rows in the drawer -----------------------------------------------------------------------------------------

void SNexaStudioPanel::OnSearchChanged(const FText& Text)
{
	Found.Reset();
	if (Subsystem.IsValid() && !Text.IsEmpty())
		for (const auto& Hit : Subsystem->Search(Text.ToString(), 12))
		{
			TSharedPtr<FNexaListRow> R = MakeShared<FNexaListRow>();
			R->Label = Human(Hit.Name); R->Entity = Hit.Entity;
			Found.Add(R);
		}
	if (FoundList) FoundList->RequestListRefresh();
}

TSharedRef<ITableRow> SNexaStudioPanel::MakeRow(TSharedPtr<FNexaHierarchyRow> Item, const TSharedRef<STableViewBase>& Owner)
{
	// a concept row stands for no entity (0); with nothing selected in the world it must not look selected too
	const bool bChosen = Subsystem.IsValid() && Item.IsValid() && Item->Entity != 0 && Subsystem->SelectedEntity() == Item->Entity;
	return SNew(STableRow<TSharedPtr<FNexaHierarchyRow>>, Owner).Style(RowStyle()).Padding(FMargin(2, 3))
	[
		SNew(STextBlock).Text(FText::FromString(Item.IsValid() ? Item->Label : FString()))
			.Font_Lambda([this, bChosen]() { return ScaledFont(11, bChosen); }).ColorAndOpacity(bChosen ? FSlateColor(Accent) : FSlateColor(Plain)).AutoWrapText(true)
	];
}

TSharedRef<ITableRow> SNexaStudioPanel::MakeListRow(TSharedPtr<FNexaListRow> Item, const TSharedRef<STableViewBase>& Owner)
{
	return SNew(STableRow<TSharedPtr<FNexaListRow>>, Owner).Style(RowStyle()).Padding(FMargin(2, 3))
	[
		SNew(STextBlock).Text(FText::FromString(Item.IsValid() ? Item->Label : FString()))
			.Font_Lambda([this]() { return ScaledFont(10); }).ColorAndOpacity(Plain).AutoWrapText(true)
	];
}

void SNexaStudioPanel::OnRowSelected(TSharedPtr<FNexaHierarchyRow> Item, ESelectInfo::Type Info)
{
	if (!Item.IsValid() || !Subsystem.IsValid()) return;
	Subsystem->Select(Item->Entity);
	RefreshDetails();
}

void SNexaStudioPanel::OnFoundSelected(TSharedPtr<FNexaListRow> Item, ESelectInfo::Type Info)
{
	if (!Item.IsValid() || !Subsystem.IsValid()) return;
	Subsystem->Select(Item->Entity);
	RefreshDetails();
	FrameSelected();
}


// ---- the concept card -------------------------------------------------------------------------------------------
//
// The validated hierarchy from the local model. It is honest about what it is: a structure NEXA understood and
// checked, not a thing NEXA built. Nothing on this card is in the world, and it says so at the top where it cannot be
// missed. The moment geometry exists for these parts, this card is the wrong one and the object card takes over.
TSharedRef<SWidget> SNexaStudioPanel::BuildConceptCard()
{
	// The title, the state banner and the reason it was not built are pinned at the top of the card and never scroll:
	// they are the part a person must not have to go looking for. Everything below them scrolls, because it used to be
	// clipped with no scrolling at all and anything past the bottom edge was simply gone. (The Understood tab.)
	return
		SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[ SNew(SNexaIcon).Icon(ENexaIcon::Parts).Size(17.f).Thickness(1.5f).Colour(Accent) ]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(12, 0, 0, 0)
			[ SNew(STextBlock).Text(this, &SNexaStudioPanel::ConceptTitle).Font_Lambda([this]() { return ScaledFont(15, true); }).ColorAndOpacity(Bright).AutoWrapText(true) ]
		]

		// the label that keeps this honest
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)
		[
			SNew(SBorder).BorderImage(Round(AccentWash, 8.f, AccentEdge, 1.f)).Padding(FMargin(10, 5))
			[ SNew(STextBlock).Text_Lambda([this]() -> FText {
				// the world beside this card is built from it, coarsely, or nothing is built yet: say which
				// plain words, following the build (C1-W4-FE): never "gate", "roles" or a scope name (owner ruling 2026-10-02)
				const bool bBuilt = Subsystem.IsValid() && Subsystem->GetKernel() && !Subsystem->GetKernel()->view().entities().empty();
				const auto* U = Subsystem.IsValid() ? Subsystem->GetUnderstanding() : nullptr;
				const bool bOpen = Subsystem.IsValid() && !Subsystem->RefusalText().IsEmpty();
				// a new request refused beside an earlier thing: the world is that earlier thing, kept as it was, never a
				// sketch of this one (2026-10-30, checkpoint 6 of the owner's review)
				if (const FString Earlier = Subsystem.IsValid() ? Subsystem->EarlierThingStanding() : FString(); bBuilt && bOpen && !Earlier.IsEmpty())
					return FText::FromString(TEXT("Not built. What stands beside this card is the earlier ") + Earlier + TEXT(", kept as it was"));
				if (bBuilt && U && U->construction_gate.passed && !bOpen) return FText::FromString(TEXT("Built from what NEXA understood. A rough first version: sizes are guesses, nothing is measured"));
				if (bBuilt && bOpen) return FText::FromString(Subsystem->OpenQuestions().Num() > 0 ? TEXT("A rough sketch, not built yet. NEXA needs your answer first") : TEXT("A rough sketch, not built yet"));
				if (bBuilt) return FText::FromString(TEXT("A rough sketch, not built yet"));
				return FText::FromString(TEXT("What NEXA understood so far. Nothing is built yet"));
			  }).Font_Lambda([this]() { return ScaledFont(10, true); }).ColorAndOpacity(Accent).AutoWrapText(true) ]
		]
		// What NEXA asks (board cell C1-W3-FE, OPEN-QUESTIONS-INTERFACE-v2) is said in the conversation, not here: a
		// card below the steps was hidden by the size of the owner's screen (2026-10-02), and a question nobody can see
		// is no question.

		// everything from here down scrolls inside whatever height the card has left
		+ SVerticalBox::Slot().FillHeight(1.f)
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot()
			[
			SNew(SVerticalBox)

		// while the model still works, one line: what has landed so far is what is shown and built beside it
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)
		[
			SNew(STextBlock).Font_Lambda([this]() { return ScaledFont(10); }).ColorAndOpacity(Quiet).AutoWrapText(true)
			.Visibility_Lambda([this]() { return Subsystem.IsValid() && Subsystem->IsUnderstanding() ? EVisibility::Visible : EVisibility::Collapsed; })
			.Text(FText::FromString(TEXT("NEXA is still working: this list and the picture grow after each step.")))
		]

		// The rows are plain lines of text in one scrolling column, each as tall as its words wrap. They were two lists
		// with heights of their own inside this scroll, and on the owner's screen the second was drawn over the first and
		// under the banner (2026-10-02): no list can overlap another now, at any width or text size.
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 0) [ SAssignNew(ConceptBox, SVerticalBox) ]

		+ SVerticalBox::Slot().AutoHeight() [ Rule(10.f, 6.f) ]

		+ SVerticalBox::Slot().AutoHeight() [ SAssignNew(ConceptNoteBox, SVerticalBox) ]

		+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)
		[ SNew(STextBlock).Text(this, &SNexaStudioPanel::ConceptVerdict).Font_Lambda([this]() { return ScaledFont(10); }).ColorAndOpacity(Quiet).AutoWrapText(true) ]
			]
		];
}

// The question card's contents, from the subsystem's latest list. Rebuilt only when the list changes: after every
// answer the backend rebuilds and recomputes it, and the card follows, never its own memory (C1-W4-FE).
void SNexaStudioPanel::RefreshQuestions()
{
	if (!Subsystem.IsValid()) return;
	const bool bOpen = !Subsystem->RefusalText().IsEmpty();
	FString Signature;
	if (bOpen) { for (const auto& Q : Subsystem->OpenQuestions()) Signature += Q.Ask + TEXT("|") + Q.Example + TEXT("\n"); if (Signature.IsEmpty()) Signature = Subsystem->RefusalText(); }
	if (Signature == QuestionsShown) return;
	QuestionsShown = Signature;
	if (!bOpen) return;
	const auto& Qs = Subsystem->OpenQuestions();
	if (Qs.Num() == 0)
	{
		// no question could be formed: the reasons themselves, as they were written, once
		const FString Why = Subsystem->RefusalText();
		if (!Lines.ContainsByPredicate([&](const FNexaLine& L) { return L.Text == AsSentence(Why); })) AddLine({false, true, Why});
		NEXA_UE_LOG(Display, TEXT("NexaQuestionCard: no question could be formed; the refusal is said as written"));
		return;
	}
	// each question once, as a line of the conversation; its button stays while the question is open and goes when it
	// is settled, so after an answer the remaining questions are not asked all over again
	int32 Added = 0;
	for (const auto& Q : Qs)
	{
		if (Lines.ContainsByPredicate([&](const FNexaLine& L) { return L.SettlesAsk == Q.Ask; })) continue;
		FNexaLine L; L.Text = Q.Ask; L.SettlesAsk = Q.Ask;
		if (Q.bAnswerable && !Q.Example.IsEmpty()) L.Example = Q.Example;
		AddLine(L); ++Added;
	}
	NEXA_UE_LOG(Display, TEXT("NexaQuestionCard: %d question(s) open, %d new in the conversation"), Qs.Num(), Added);
}

// An offered sentence is sent as if the person had typed it (owner ruling 2026-10-02: one click, no second step). It
// appears in the conversation as theirs, and NEXA's answer follows it.
void SNexaStudioPanel::UseExample(const FString& Words)   // not "Sentence": that is a member, and Unreal refuses a parameter that hides one
{
	FString Answer; SendAsTyped(Words, Answer);
	NEXA_UE_LOG(Display, TEXT("NexaQuestionCard: the offered sentence \"%s\" was sent"), *Words);
}

FText SNexaStudioPanel::ConceptTitle() const
{
	if (!Subsystem.IsValid() || !Subsystem->HasUnderstanding()) return FText::GetEmpty();
	return FText::FromString(Human(UTF8_TO_TCHAR(Subsystem->GetUnderstanding()->validated.graph.subject.c_str())));
}

FText SNexaStudioPanel::ConceptVerdict() const
{
	if (!Subsystem.IsValid() || !Subsystem->HasUnderstanding()) return FText::GetEmpty();
	const auto& R = *Subsystem->GetUnderstanding();
	const auto& A = R.validated.assessment;
	using nexa::knowledge::Dimension; using nexa::knowledge::Outcome;
	// Ten independent checks, named in a person's words. Nothing here is summed into one verdict, because the checks
	// cannot prove more than they check: "plausible" was once written here on the strength of finite positive sizes.
	auto Word = [](Dimension D) -> FString {
		switch (D)
		{
		case Dimension::SchemaIntegrity: return TEXT("the answer's form");
		case Dimension::ReferenceIntegrity: return TEXT("references");
		case Dimension::HierarchyIntegrity: return TEXT("how the parts nest");
		case Dimension::StructuralSelfConsistency: return TEXT("whether it holds together");
		case Dimension::RequestedContentCoverage: return TEXT("what you asked for");
		case Dimension::RelationshipConsistency: return TEXT("how the parts relate");
		case Dimension::DimensionBounds: return TEXT("sizes");
		case Dimension::ExternalKnowledgeCoverage: return TEXT("what a source lists");
		case Dimension::PhysicalSystemCompleteness: return TEXT("completeness (not judged here)");
		default: return TEXT("what NEXA can build");
		}
	};
	TArray<FString> Failing;
	// Whether it is complete enough to build is not one of the answer's checks: the banner above says whether it is
	// built, in words. Listing it here read "Not holding: completeness (not judged here)" while the model was still
	// working (2026-10-02) - a check that had not been made, shown as one that failed.
	for (int32 i = 0; i < nexa::knowledge::kDimensions; ++i)
		if (static_cast<Dimension>(i) != Dimension::PhysicalSystemCompleteness && A.of(static_cast<Dimension>(i)) == Outcome::Fail) Failing.Add(Word(static_cast<Dimension>(i)));
	FString Line = Failing.Num() == 0 ? TEXT("Checked: every check of the answer holds.") : TEXT("Checked. Not holding yet: ") + FString::Join(Failing, TEXT(", ")) + TEXT(".");
	if (A.degraded)
	{
		const int32 N = (int32)R.validated.removed_information.size();
		Line += FString::Printf(TEXT(" %d piece%s of the answer %s left out so the rest holds."), N, N == 1 ? TEXT("") : TEXT("s"), N == 1 ? TEXT("was") : TEXT("were"));
	}
	// a capability id ("construction.storey-stack/v1") means nothing to a person: say it plainly; the ids are in the log
	if (!R.validated.unsupported_requirements.empty())
		Line += FString::Printf(TEXT(" %d part%s of it need%s something NEXA cannot build yet."), (int32)R.validated.unsupported_requirements.size(),
			R.validated.unsupported_requirements.size() == 1 ? TEXT("") : TEXT("s"), R.validated.unsupported_requirements.size() == 1 ? TEXT("s") : TEXT(""));
	// repair_attempts counts rounds, not references: say what happened in those terms
	if (R.repair_attempts == 1) Line += TEXT(" The model was asked once to correct its answer.");
	else if (R.repair_attempts > 1) Line += FString::Printf(TEXT(" The model was asked %d times to correct its answer."), R.repair_attempts);
	const int32 Built = (Subsystem.IsValid() && Subsystem->GetKernel()) ? (int32)Subsystem->GetKernel()->view().entities().size() : 0;
	// "built" only when admission let it through: a refused answer (one that lost information, say) has a sketch on
	// screen, not a build, whatever the gate found (the owner's 11:24 run read "Built as 87 pieces" beside "not built yet")
	const FString Took = UNexaProjectionSubsystem::PlainDuration(R.seconds_total);
	// a new request refused beside an earlier thing: its pieces are that thing's, never a sketch of this one (2026-10-30,
	// checkpoint 6 of the owner's review)
	const FString Earlier = Subsystem.IsValid() ? Subsystem->EarlierThingStanding() : FString();
	if (Built > 0 && R.construction_gate.passed && Subsystem->RefusalText().IsEmpty()) Line += FString::Printf(TEXT(" Built as %d pieces you can select and change. A rough first version; nothing is measured. Understood in %s."), Built, *Took);
	else if (Built > 0 && !Earlier.IsEmpty()) Line += FString::Printf(TEXT(" Not built. The %d pieces on screen are the earlier %s, kept as it was. %s so far."), Built, *Earlier, *Took);
	else if (Built > 0) Line += FString::Printf(TEXT(" A rough sketch of %d pieces; not built yet. %s so far."), Built, *Took);
	else Line += FString::Printf(TEXT(" Nothing here is built. %s so far."), *Took);
	return FText::FromString(Line);
}

// The tree: systems, then each part under its parent. A part whose parent is a system, or has none, sits under its
// system; a part mounted on another part sits under that part. Names, never ids.
// Who said it, in the words the card shows (board cell C1-W2-FE): what the person said, what their request said, what
// the model or the knowledge pack said, and what NEXA only assumed, so a coarse concept never hides whose claim a part is.
static FString OriginWords(nexa::knowledge::Provenance P, const std::string& Source)
{
	using nexa::knowledge::Provenance;
	switch (P)
	{
		case Provenance::UserStated: return Source.rfind(nexa::application::kSaidByThePerson, 0) == 0 ? TEXT("said by you") : TEXT("from your request");
		case Provenance::ModelInferred: return TEXT("from the model");
		case Provenance::RetrievedReference: return TEXT("from the knowledge pack");
		case Provenance::ProviderDefault: return TEXT("NEXA's assumption");
		case Provenance::Derived: return TEXT("worked out by NEXA");
		case Provenance::Estimated: return TEXT("estimate");
		default: return FString();
	}
}

void SNexaStudioPanel::RefreshConcept()
{
	ConceptRows.Reset(); ConceptNotes.Reset();
	if (Subsystem.IsValid() && Subsystem->HasUnderstanding())
	{
		const nexa::knowledge::PhysicalGraph& G = Subsystem->GetUnderstanding()->validated.graph;
		auto Row = [&](const FString& Label, int32 Depth) {
			TSharedPtr<FNexaHierarchyRow> R = MakeShared<FNexaHierarchyRow>(); R->Depth = Depth;
			R->Label = FString::ChrN(Depth * 3, TEXT(' ')) + Label; ConceptRows.Add(R);
		};
		// how big the part was BUILT, in words, from the plan on screen - never attributed to whoever named the part: the
		// model named the Structural Frame, the 0.3 m block it is drawn as is NEXA's (2026-10-02)
		auto Metres = [](double V)
		{
			FString S = FString::Printf(TEXT("%.2f"), V);
			while (S.Contains(TEXT(".")) && (S.EndsWith(TEXT("0")) || S.EndsWith(TEXT(".")))) { const bool Dot = S.EndsWith(TEXT(".")); S.LeftChopInline(1); if (Dot) break; }
			return S + TEXT(" m");
		};
		const nexa::application::BuiltSizes& Built = Subsystem->LastBuilt();
		auto NotLaidOut = [&](const std::string& Id) { const auto It = Built.find(Id); return It != Built.end() && It->second.set_by.count("length") && It->second.set_by.at("length").words.find("marker") != std::string::npos; };
		auto SizeOf = [&](const nexa::knowledge::PhysicalPart& P) -> FString {
			const auto It = Built.find(P.id);
			if (It == Built.end()) return FString();
			if (NotLaidOut(P.id)) return TEXT("shown as a small block, not laid out yet");
			TArray<FString> Bits;
			static const std::pair<const char*, const TCHAR*> Measures[] = {{"length", TEXT("long")}, {"width", TEXT("wide")}, {"height", TEXT("tall")}};
			for (const auto& [Measure, Word] : Measures) if (It->second.has(Measure)) Bits.Add(Metres(It->second.m.at(Measure)) + TEXT(" ") + Word);
			return Bits.Num() ? TEXT("built ") + FString::Join(Bits, TEXT(", ")) : FString();
		};
		TFunction<void(const nexa::knowledge::PhysicalPart&, int32)> AddPart = [&](const nexa::knowledge::PhysicalPart& P, int32 Depth) {
			FString Label = Human(UTF8_TO_TCHAR(P.name.c_str()));
			if (P.count > 1) Label += FString::Printf(TEXT(" (%d of them)"), P.count);
			// what the part is, in a person's words ("a way between floors", never the role id "circulation")
			if (P.role != nexa::knowledge::PartRole::Unknown)
			{
				const std::string What = nexa::planning::vocabulary::plainRoleLabel(nexa::knowledge::name(P.role));
				if (!What.empty()) Label += TEXT(", ") + FString(UTF8_TO_TCHAR(What.c_str()));
			}
			if (!P.material.empty()) Label += TEXT(", ") + Human(UTF8_TO_TCHAR(P.material.c_str())).ToLower();
			const FString Origin = OriginWords(P.provenance, P.source); if (!Origin.IsEmpty()) Label += TEXT(" - ") + Origin;
			const FString Size = SizeOf(P); if (!Size.IsEmpty()) Label += TEXT("; ") + Size;
			Row(Label, Depth);
			for (const auto& Child : G.parts) if (Child.parent == P.id) AddPart(Child, Depth + 1);
		};
		for (const auto& S : G.systems)
		{
			Row(Human(UTF8_TO_TCHAR(S.name.c_str())), 0);
			for (const auto& P : G.parts)
				if (P.system == S.id && (P.parent.empty() || P.parent == S.id || !G.part(P.parent))) AddPart(P, 1);
		}
		for (const auto& P : G.parts) if (!G.system(P.system) && P.parent.empty()) AddPart(P, 0);

		auto Note = [&](const FString& L) { TSharedPtr<FNexaListRow> R = MakeShared<FNexaListRow>(); R->Label = L; ConceptNotes.Add(R); };
		for (const auto& Rel : G.relationships)
		{
			// both ends by the part's own name ("First Floor above Ground Floor"), never one of them lower-cased like an id
			const auto* A = G.part(Rel.from); const auto* B = G.part(Rel.to);
			Note(Human(UTF8_TO_TCHAR((A ? A->name : Rel.from).c_str())) + TEXT(" ") + FString(UTF8_TO_TCHAR(nexa::knowledge::name(Rel.type))).Replace(TEXT("_"), TEXT(" "))
			     + TEXT(" ") + Human(UTF8_TO_TCHAR((B ? B->name : Rel.to).c_str()))
			     + (OriginWords(Rel.provenance, Rel.source).IsEmpty() ? FString() : TEXT(" - ") + OriginWords(Rel.provenance, Rel.source)));
		}
		if (G.cycle)
		{
			FString Stages;
			for (const auto& St : G.cycle->stages) { if (!Stages.IsEmpty()) Stages += TEXT(" > "); Stages += UTF8_TO_TCHAR(St.name.c_str()); }
			Note(TEXT("One cycle: ") + Stages);
		}
		for (const auto& B : G.behaviours)
		{
			const auto* P = G.part(B.part);
			Note(Human(UTF8_TO_TCHAR((P ? P->name : B.part).c_str())) + TEXT(" ") + FString(UTF8_TO_TCHAR(nexa::knowledge::name(B.kind))).Replace(TEXT("_"), TEXT(" ")) + TEXT("s"));
		}
		for (const auto& D : G.dimensions)
		{
			const auto* P = G.part(D.part);
			// a size the person stated is theirs, not an estimate (until 2026-10-01 every size was labelled "(estimate)")
			const bool bStated = D.provenance == nexa::knowledge::Provenance::UserStated || D.provenance == nexa::knowledge::Provenance::Derived;
			const FString Whose = bStated ? OriginWords(D.provenance, D.source) : FString(TEXT("the model's estimate"));
			// a size of a part drawn as a marker is not the size it is drawn at, and says so
			const FString Used = NotLaidOut(D.part) ? FString(TEXT("; not used yet: the part is not laid out")) : FString();
			Note(FString::Printf(TEXT("%s %s %s%g %s (%s%s)"), *Human(UTF8_TO_TCHAR((P ? P->name : D.part).c_str())),
				UTF8_TO_TCHAR(nexa::knowledge::name(D.measure)), bStated ? TEXT("") : TEXT("about "), D.value, UTF8_TO_TCHAR(nexa::knowledge::name(D.unit)), *Whose, *Used));
		}
		// the model writes its unknowns with part ids ("material of foundation_2"): a person reads the part's name. Whole
		// ids only - "floors" never matches inside "floors_2" - so the order of the parts does not matter.
		auto WithPartNames = [&](FString Said) {
			auto WordChar = [](TCHAR C) { return FChar::IsAlnum(C) || C == TEXT('_'); };
			for (const auto& Known : G.parts)
			{
				const FString PartId = UTF8_TO_TCHAR(Known.id.c_str()), PartName = Human(UTF8_TO_TCHAR(Known.name.c_str()));
				if (PartId.IsEmpty() || PartName.IsEmpty() || PartId == PartName) continue;
				int32 From = 0;
				while (From < Said.Len())
				{
					const int32 Hit = Said.Find(PartId, ESearchCase::CaseSensitive, ESearchDir::FromStart, From);
					if (Hit == INDEX_NONE) break;
					const int32 After = Hit + PartId.Len();
					if ((Hit == 0 || !WordChar(Said[Hit - 1])) && (After >= Said.Len() || !WordChar(Said[After]))) { Said = Said.Left(Hit) + PartName + Said.Mid(After); From = Hit + PartName.Len(); }
					else From = After;
				}
			}
			return Said;
		};
		// a correction NEXA made to the model's answer is not an unknown: it is said as what it is (2026-10-02)
		// the model sometimes writes a field's name as its unknown ("material_behaviours"): said in words
		auto PlainUnknown = [](const FString& Said) -> FString {
			if (Said == TEXT("material_behaviours")) return TEXT("how each material behaves");
			if (Said == TEXT("materials")) return TEXT("the materials");
			if (Said == TEXT("shapes")) return TEXT("the shapes");
			if (Said == TEXT("dimensions")) return TEXT("the sizes");
			if (Said == TEXT("precision")) return TEXT("how exact it needs to be");
			return Said;
		};
		for (const auto& U : G.uncertainties)
		{
			// a size worked out from the person's own sentence is a note, not an unknown
			const FString Said = PlainUnknown(WithPartNames(FString(UTF8_TO_TCHAR(U.c_str()))));
			Note((U.rfind("The model ", 0) == 0 ? TEXT("Corrected: ") : U.find("was worked out from your sentence") != std::string::npos ? TEXT("Worked out: ") : TEXT("Not known: ")) + Said);
		}
	}
	// each row a line of wrapped text, at the person's text size
	if (ConceptBox.IsValid())
	{
		ConceptBox->ClearChildren();
		for (const auto& R : ConceptRows)
			ConceptBox->AddSlot().AutoHeight().Padding(FMargin(R->Depth * 14.f, 2.f, 0.f, 2.f))
			[ SNew(STextBlock).Text(FText::FromString(R->Label.TrimStart())).Font_Lambda([this, Depth = R->Depth]() { return ScaledFont(11, Depth == 0); }).ColorAndOpacity(Plain).AutoWrapText(true) ];
	}
	if (ConceptNoteBox.IsValid())
	{
		ConceptNoteBox->ClearChildren();
		for (const auto& N : ConceptNotes)
			ConceptNoteBox->AddSlot().AutoHeight().Padding(FMargin(0.f, 2.f))
			[ SNew(STextBlock).Text(FText::FromString(N->Label)).Font_Lambda([this]() { return ScaledFont(10); }).ColorAndOpacity(Plain).AutoWrapText(true) ];
	}
}

// ---- the stopwatch --------------------------------------------------------------------------------------------------

namespace
{
FString Clock(double Seconds)
{
	const int32 S = FMath::Max(0, FMath::RoundToInt(Seconds));
	return S < 60 ? FString::Printf(TEXT("%d s"), S) : FString::Printf(TEXT("%d m %02d s"), S / 60, S % 60);
}
}

// The longest each step took on this machine with the 7B, protocol v4 and the shipped knowledge pack: four runs of the
// frozen home prompt on 2026-09-30/10-01 (the owner's and the three Week-0 baseline runs, docs/results/cycle-1/week-0/).
// Per step, model seconds: naming 14-16 plus a warm model load of about 18; listing 52-57; nesting 118-139 (the
// hierarchy and its two repairs); connecting 66-96 (the relations and its repair); sizes and materials 280-421 (421 when
// the sizes answer is cut off and asked again). Re-measure when the protocol, the pack, the model or the machine
// changes. Estimates for the eye, not promises: the line says so when a step runs over.
float SNexaStudioPanel::ExpectedSecondsFor(int32 Index)
{
	switch (static_cast<ENexaStep>(Index))
	{
		case ENexaStep::Understanding: return 35.f;    // with the model already on disk cache; a cold first load here takes 20 s to 4 min more
		case ENexaStep::Planning: return 60.f;
		case ENexaStep::Assemblies: return 140.f;
		case ENexaStep::Components: return 100.f;
		case ENexaStep::Materials: return 425.f;
		case ENexaStep::Behaviour: return 60.f;        // not measured: a home has no motion pass
		default: return 30.f;
	}
}

FText SNexaStudioPanel::StepTimeLabel(int32 Index) const
{
	const bool bRunning = Subsystem.IsValid() && Subsystem->IsUnderstanding();
	if (bRunning && Index == StepTimed)
		return FText::FromString(FString::Printf(TEXT("%s / ~%s"), *Clock(NowSeconds - StepStartedAt), *Clock(ExpectedSecondsFor(Index))));
	if (StepSeconds.IsValidIndex(Index) && StepSeconds[Index] > 0.0) return FText::FromString(Clock(StepSeconds[Index]));
	if (bRunning) return FText::FromString(FString::Printf(TEXT("~%s"), *Clock(ExpectedSecondsFor(Index))));
	return FText::GetEmpty();
}

FText SNexaStudioPanel::WorkingLine() const
{
	if (!Subsystem.IsValid() || !Subsystem->IsUnderstanding())
		return FText::FromString(TEXT("The local model takes minutes on this machine. Each step shows here when it lands, and a rough sketch is redrawn after every step."));
	const float Expected = StepTimed >= 0 ? ExpectedSecondsFor(StepTimed) : 30.f;
	const double InStep = NowSeconds - StepStartedAt;
	FString Line = FString::Printf(TEXT("Working for %s. This step usually takes about %s here; a whole run 5 to 13 minutes for a home. The model last answered %s ago."),
		*Clock(NowSeconds - RunStartedAt), *Clock(Expected), *Clock(NowSeconds - LastNoteChangeAt));
	if (StepTimed == static_cast<int32>(ENexaStep::Understanding) && !Subsystem->UnderstandingProgress().Contains(TEXT("systems"))) Line += TEXT(" The first step includes starting the local model, 20 s to 4 min on this machine.");
	if (InStep > Expected)
	{
		// why, when the run knows (2026-11-04, the owner's run of 2026-10-31: 17 minutes against "5 to 13" with no reason given)
		const FString Why = Subsystem->WhyItTakesThisLong();
		Line += Why.IsEmpty() ? TEXT(" Longer than usual for this step: the model is still answering, nothing is stuck while these seconds move.")
		                      : TEXT(" Longer than usual: ") + Why + TEXT(". Nothing is stuck while these seconds move.");
	}
	return FText::FromString(Line);
}

// ---- reading it whole: text size, the conversation copied or saved (owner, 2026-10-02) --------------------------------

FSlateFontInfo SNexaStudioPanel::ScaledFont(int32 Size, bool bBold) const
{
	return Font(FMath::Max(7, FMath::RoundToInt(Size * TextScale)), bBold);
}

void SNexaStudioPanel::ScaleText(float By)
{
	TextScale = FMath::Clamp(FMath::RoundToFloat((TextScale + By) * 10.f) / 10.f, 0.8f, 1.8f);
	ScrollToEndTicks = 3;   // the newest line stays in view as the lines grow or shrink
	NEXA_UE_LOG(Display, TEXT("NexaPanel: text size %.0f%%"), TextScale * 100.f);
}

FString SNexaStudioPanel::ConversationText() const
{
	FString Out;
	for (const FNexaLine& L : Lines)
	{
		Out += (L.bYou ? TEXT("You: ") : TEXT("NEXA: ")) + L.Text + LINE_TERMINATOR;
		if (!L.Example.IsEmpty()) Out += TEXT("      Say: ") + L.Example + LINE_TERMINATOR;
		Out += LINE_TERMINATOR;
	}
	return Out;
}

void SNexaStudioPanel::CopyConversation()
{
	const FString Text = ConversationText();
	FPlatformApplicationMisc::ClipboardCopy(*Text);
	AddLine({false, false, FString::Printf(TEXT("Copied the whole conversation, %d lines, to paste anywhere."), Lines.Num())});
}

void SNexaStudioPanel::SaveConversation()
{
	// beside the Studio's own saved files, on the drive the project lives on; never anywhere else
	const FString Dir = FPaths::ProjectSavedDir() / TEXT("conversations");
	IFileManager::Get().MakeDirectory(*Dir, true);
	const FString File = FPaths::ConvertRelativePathToFull(Dir / (TEXT("conversation-") + FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S")) + TEXT(".txt")));
	const bool bOk = FFileHelper::SaveStringToFile(ConversationText(), *File, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	NEXA_UE_LOG(Display, TEXT("NexaPanel: conversation %s %s"), bOk ? TEXT("saved to") : TEXT("could not be saved to"), *File);
	AddLine({false, !bOk, bOk ? TEXT("Saved the whole conversation to ") + File : TEXT("I could not save the conversation to ") + File});
}
