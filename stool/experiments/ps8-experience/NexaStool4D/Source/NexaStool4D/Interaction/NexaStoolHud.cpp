#include "Interaction/NexaStoolHud.h"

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
}
