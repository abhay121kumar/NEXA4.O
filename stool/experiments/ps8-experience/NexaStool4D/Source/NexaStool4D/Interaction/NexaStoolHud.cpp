#include "Interaction/NexaStoolHud.h"

#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Nexa/Core/NexaSpatialReference.h"

#include "Nexa/NexaOperatingSubsystem.h"
#include "Nexa/UI/NexaConversationView.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Interaction/NexaStoolPlayerController.h"

namespace
{
	constexpr float Margin = 10.0f;
	constexpr float LineHeight = 15.0f;
	constexpr float TextScale = 1.05f;

	// word-wrap one model line to the panel width, measured with the real
	// font (eighth review: fixed-position unwrapped lines were clipped and
	// unreadable — evidence that cannot be read is not inspectable)
	void WrapLine(UCanvas* Canvas, UFont* Font, const FString& Line,
	              float MaxWidth, TArray<FString>& Out)
	{
		float Width = 0.0f, Height = 0.0f;
		Canvas->TextSize(Font, Line, Width, Height, TextScale, TextScale);
		if (Width <= MaxWidth)
		{
			Out.Add(Line);
			return;
		}
		TArray<FString> Words;
		Line.ParseIntoArray(Words, TEXT(" "), false);
		FString Current;
		bool bContinuation = false;
		for (const FString& Word : Words)
		{
			const FString Candidate =
				Current.IsEmpty() ? Word : Current + TEXT(" ") + Word;
			Canvas->TextSize(Font, Candidate, Width, Height, TextScale,
			                 TextScale);
			if (Width > MaxWidth && !Current.IsEmpty())
			{
				Out.Add(bContinuation ? TEXT("    ") + Current : Current);
				bContinuation = true;
				Current = Word;
			}
			else
			{
				Current = Candidate;
			}
		}
		if (!Current.IsEmpty())
		{
			Out.Add(bContinuation ? TEXT("    ") + Current : Current);
		}
	}
}

void ANexaStoolHud::DrawHUD()
{
	Super::DrawHUD();
	const ANexaStoolPlayerController* Controller =
		Cast<ANexaStoolPlayerController>(GetOwningPlayerController());
	if (!Controller || !Canvas)
	{
		return;
	}
	const NexaInteraction::FHudModel& Model = Controller->GetHudModel();
	UFont* Font = GEngine->GetSmallFont();

	// CHECKPOINT R2: the pen's stroke, drawn BEFORE the legacy panel's
	// early return so it appears on the product surface too. A reference
	// the human cannot see is not grounding - they would have no way to
	// tell what NEXA thinks they pointed at.
	DrawPenStroke(Canvas, Font, *Controller);

	// Re-wrap ONLY when the model or the viewport changed. Font
	// measurement is game-thread work, and re-measuring every line of a
	// 40-line evidence panel every frame was costing ~20 ms per frame,
	// which broke the frozen minimum interactive frame rate.
	const int32 Revision = Controller->GetHudRevision();
	const bool bCacheValid = (CachedRevision == Revision
	                          && CachedWidth == int32(Canvas->SizeX)
	                          && bCachedBanner == Model.bRedBanner);

	if (Model.bRedBanner)
	{
		if (!bCacheValid)
		{
			WrappedCache.Reset();
			WrapLine(Canvas, Font, Model.BannerText,
			         Canvas->SizeX - 2.0f * Margin, WrappedCache);
			CachedRevision = Revision;
			CachedWidth = int32(Canvas->SizeX);
			bCachedBanner = true;
		}
		DrawRect(FLinearColor(0.6f, 0.0f, 0.0f, 0.92f), 0.0f, 0.0f,
		         Canvas->SizeX, 90.0f);
		float Y = 16.0f;
		for (const FString& Line : WrappedCache)
		{
			DrawText(Line, FLinearColor::White, Margin, Y, Font, TextScale);
			Y += LineHeight;
		}
		return; // no scene, nothing else to say
	}

	// On the product surface the legacy evidence dump is HIDDEN by default
	// (owner correction 2): the human summary lives in the Slate panel's
	// drawer, and this raw column is one key (F9) away, never the default
	// experience. Capture modes keep it exactly as frozen.
	if (Controller->UsesProductSurface() && !Controller->IsDebugPanelShown())
	{
		return;
	}

	// The panel is deliberately narrower than the viewport so the scene
	// stays inspectable beside it (eighth review).
	const float PanelWidth = Canvas->SizeX * 0.31f;
	const float MaxTextWidth = PanelWidth - 2.0f * Margin;
	if (!bCacheValid)
	{
		WrappedCache.Reset();
		for (const FString& Line : Model.Lines)
		{
			WrapLine(Canvas, Font, Line, MaxTextWidth, WrappedCache);
		}
		CachedRevision = Revision;
		CachedWidth = int32(Canvas->SizeX);
		bCachedBanner = false;
	}
	const TArray<FString>& Wrapped = WrappedCache;

	const int32 Visible = FMath::Max(
		1, int32((Canvas->SizeY * 0.52f - Margin) / LineHeight));
	const int32 First =
		FMath::Clamp(Controller->GetHudScrollLines(), 0,
		             FMath::Max(0, Wrapped.Num() - Visible));
	const int32 Last = FMath::Min(Wrapped.Num(), First + Visible);
	const float PanelHeight =
		(Last - First) * LineHeight + 2.0f * Margin + LineHeight;

	// translucent panel so text stays readable over the scene
	DrawRect(FLinearColor(0.025f, 0.035f, 0.055f, 0.90f), 0.0f, 0.0f,
	         PanelWidth, PanelHeight);

	float Y = Margin;
	for (int32 Index = First; Index < Last; ++Index)
	{
		const FString& Line = Wrapped[Index];
		FLinearColor Color = FLinearColor::White;
		if (Line.Contains(TEXT("DISAGREEMENT")))
		{
			Color = FLinearColor(1.0f, 0.35f, 0.35f);
		}
		else if (Line.Contains(TEXT("INFORMATION_REQUEST"))
			|| Line.Contains(TEXT("HOLD(")))
		{
			Color = FLinearColor(1.0f, 0.82f, 0.25f);
		}
		else if (Line.StartsWith(TEXT("---")))
		{
			Color = FLinearColor(0.55f, 0.85f, 1.0f);
		}
		DrawText(Line, Color, Margin, Y, Font, TextScale);
		Y += LineHeight;
	}
	// scroll indicator: no evidence line may be silently off-screen
	DrawText(FString::Printf(
		         TEXT("[lines %d-%d of %d — PageUp/PageDown to scroll]"),
		         First + 1, Last, Wrapped.Num()),
	         FLinearColor(0.7f, 0.7f, 0.7f), Margin, Y, Font, TextScale);

	if (!Controller->UsesProductSurface())
	{
		// capture modes keep the frozen legacy panel byte-for-byte
		DrawNexaPanel(Canvas, Font);
	}
}

void ANexaStoolHud::DrawPenStroke(
	UCanvas* InCanvas, UFont* Font,
	const ANexaStoolPlayerController& Controller)
{
	if (!InCanvas)
	{
		return;
	}
	const float Width = float(InCanvas->SizeX);
	const float Height = float(InCanvas->SizeY);
	if (Width <= 0.0f || Height <= 0.0f)
	{
		return;
	}

	auto DrawPolyline = [&](const TArray<NexaCore::FStrokePoint>& Points,
	                        const FLinearColor& Colour, float Thickness,
	                        bool bClose)
	{
		if (Points.Num() < 2)
		{
			// a single tap still needs to be visible: a small cross
			if (Points.Num() == 1)
			{
				const float X = float(Points[0].X) * Width;
				const float Y = float(Points[0].Y) * Height;
				constexpr float Arm = 9.0f;
				FCanvasLineItem H(FVector2D(X - Arm, Y),
				                  FVector2D(X + Arm, Y));
				H.SetColor(Colour);
				H.LineThickness = Thickness;
				InCanvas->DrawItem(H);
				FCanvasLineItem V(FVector2D(X, Y - Arm),
				                  FVector2D(X, Y + Arm));
				V.SetColor(Colour);
				V.LineThickness = Thickness;
				InCanvas->DrawItem(V);
			}
			return;
		}
		for (int32 Index = 1; Index < Points.Num(); ++Index)
		{
			FCanvasLineItem Line(
				FVector2D(float(Points[Index - 1].X) * Width,
				          float(Points[Index - 1].Y) * Height),
				FVector2D(float(Points[Index].X) * Width,
				          float(Points[Index].Y) * Height));
			Line.SetColor(Colour);
			Line.LineThickness = Thickness;
			InCanvas->DrawItem(Line);
		}
		if (bClose && Points.Num() > 2)
		{
			FCanvasLineItem Line(
				FVector2D(float(Points.Last().X) * Width,
				          float(Points.Last().Y) * Height),
				FVector2D(float(Points[0].X) * Width,
				          float(Points[0].Y) * Height));
			Line.SetColor(Colour);
			Line.LineThickness = Thickness;
			InCanvas->DrawItem(Line);
		}
	};

	// the stroke being drawn right now: open, following the cursor
	if (Controller.IsPenDrawing())
	{
		DrawPolyline(Controller.LivePenPoints(),
		             FLinearColor(0.20f, 0.85f, 1.00f, 1.0f), 3.0f, false);
	}
	else if (Controller.HasCommittedStroke())
	{
		// A committed stroke stays on screen so the human can see what
		// they referred to. Once the camera has moved away from the view
		// it was drawn in it is dimmed and LABELLED, never silently left
		// sitting over a different part of the scene: the reference is
		// still the same THING, but this drawing is no longer over it.
		const bool bSameView = Controller.CommittedStrokeMatchesThisView();
		const NexaCore::FStrokeRecord& Stroke = Controller.CommittedStroke();
		DrawPolyline(Stroke.Points,
		             bSameView
			             ? FLinearColor(0.20f, 0.85f, 1.00f, 1.0f)
			             : FLinearColor(0.45f, 0.45f, 0.50f, 0.55f),
		             bSameView ? 3.0f : 2.0f, true);
		if (Font)
		{
			NexaCore::FStrokePoint Min, Max;
			if (NexaCore::PolygonBounds(Stroke.Points, Min, Max))
			{
				const FString Label = bSameView
					? (Stroke.ResolvedSubjectId.IsEmpty()
						   ? FString(TEXT("waiting for you to say which "
						                  "one"))
						   : FString::Printf(TEXT("%s  %.0f%%"),
						                     *Stroke.ResolvedSubjectId,
						                     Stroke.ResolvedConfidence
							                     * 100.0))
					: FString(TEXT("drawn in a different view - the "
					               "reference still means the same thing"));
				InCanvas->SetDrawColor(
					bSameView ? FColor(60, 220, 255)
					          : FColor(150, 150, 160));
				InCanvas->DrawText(
					Font, Label, float(Min.X) * Width,
					FMath::Max(2.0f, float(Min.Y) * Height - 18.0f));
			}
		}
	}

	// the pen's own state, so a mode the human is in is a mode they can see
	if (Controller.IsPenMode() && Font)
	{
		InCanvas->SetDrawColor(FColor(60, 220, 255));
		InCanvas->DrawText(
			Font,
			TEXT("PEN: drag to draw around something. A circle asks NEXA "
			     "what you mean - it changes nothing."),
			12.0f, Height - 78.0f);
	}
}

void ANexaStoolHud::DrawNexaPanel(UCanvas* InCanvas, UFont* Font)
{
	if (!InCanvas || !Font || !GetGameInstance())
	{
		return;
	}
	UNexaOperatingSubsystem* Nexa =
		GetGameInstance()->GetSubsystem<UNexaOperatingSubsystem>();
	if (!Nexa)
	{
		return;
	}

	const float PanelWidth = InCanvas->SizeX * 0.36f;
	const float PanelLeft = InCanvas->SizeX - PanelWidth;
	const float MaxTextWidth = PanelWidth - 2.0f * Margin;

	// the view takes the loop stage as an int to stay engine-header-free;
	// this call site sees both types, so IT pins the mapping - drift is a
	// compile error, not a wrong on-screen hint
	static_assert(int32(NexaCore::ELoopStage::AwaitingAuthority) == 2
	                  && int32(NexaCore::ELoopStage::InFlight) == 3
	                  && int32(NexaCore::ELoopStage::Verifying) == 4
	                  && int32(NexaCore::ELoopStage::AwaitingAcceptance) == 5
	                  && int32(NexaCore::ELoopStage::AwaitingCorrection) == 6,
	              "ELoopStage values moved; update the view's hint cases");
	const NexaUI::FConversationViewModel View =
		NexaUI::BuildConversationView(
			Nexa->State(), Nexa->Catalog(), Nexa->Buffer(),
			Nexa->IsTypingActive(), int32(Nexa->Stage()),
			int32(Nexa->LoopStage()), 18);

	// re-wrap only when the state or the viewport actually changed
	if (CachedNexaRevision != Nexa->Revision()
		|| CachedNexaWidth != int32(InCanvas->SizeX))
	{
		NexaWrappedCache.Reset();
		for (const NexaUI::FConversationLine& Line : View.Lines)
		{
			TArray<FString> Pieces;
			WrapLine(InCanvas, Font, Line.Text, MaxTextWidth, Pieces);
			for (const FString& Piece : Pieces)
			{
				FNexaHudLine Wrapped;
				Wrapped.Text = Piece;
				Wrapped.Role = uint8(Line.Role);
				NexaWrappedCache.Add(Wrapped);
			}
		}
		CachedNexaRevision = Nexa->Revision();
		CachedNexaWidth = int32(InCanvas->SizeX);
	}

	// show the tail: the most recent conversation is what matters on screen,
	// and the full history is in the session file regardless
	const int32 Visible = FMath::Max(
		1, int32((InCanvas->SizeY - 4.0f * LineHeight - 2.0f * Margin)
			/ LineHeight));
	const int32 First =
		FMath::Max(0, NexaWrappedCache.Num() - Visible);
	const float PanelHeight = FMath::Min(
		float(InCanvas->SizeY),
		(NexaWrappedCache.Num() - First) * LineHeight + 4.0f * LineHeight
			+ 2.0f * Margin);

	DrawRect(FLinearColor(0.045f, 0.035f, 0.06f, 0.92f), PanelLeft, 0.0f,
	         PanelWidth, PanelHeight);

	float Y = Margin;
	for (int32 Index = First; Index < NexaWrappedCache.Num(); ++Index)
	{
		const FNexaHudLine& Line = NexaWrappedCache[Index];
		FLinearColor Color(0.86f, 0.88f, 0.92f);
		switch (NexaUI::ELineRole(Line.Role))
		{
		case NexaUI::ELineRole::Header:
			Color = FLinearColor(0.55f, 0.85f, 1.0f);
			break;
		case NexaUI::ELineRole::HumanSpeech:
			Color = FLinearColor(1.0f, 0.93f, 0.62f);
			break;
		case NexaUI::ELineRole::PurposeLabel:
			Color = FLinearColor(0.65f, 1.0f, 0.75f);
			break;
		case NexaUI::ELineRole::OpenQuestion:
			Color = FLinearColor(1.0f, 0.62f, 0.55f);
			break;
		case NexaUI::ELineRole::HoldLabel:
			Color = FLinearColor(1.0f, 0.45f, 0.45f);
			break;
		case NexaUI::ELineRole::AssumedLabel:
			Color = FLinearColor(0.68f, 0.70f, 0.76f);
			break;
		default:
			break;
		}
		DrawText(Line.Text, Color, PanelLeft + Margin, Y, Font, TextScale);
		Y += LineHeight;
	}

	// the live typing line, and what the human can do now
	if (View.bTyping)
	{
		DrawRect(FLinearColor(0.10f, 0.16f, 0.10f, 0.95f), PanelLeft,
		         Y + 2.0f, PanelWidth, LineHeight + 6.0f);
		DrawText(View.TypedText, FLinearColor(0.75f, 1.0f, 0.75f),
		         PanelLeft + Margin, Y + 4.0f, Font, TextScale);
		Y += LineHeight + 8.0f;
	}
	DrawText(View.StageHint, FLinearColor(0.62f, 0.72f, 0.85f),
	         PanelLeft + Margin, Y, Font, TextScale);
}
