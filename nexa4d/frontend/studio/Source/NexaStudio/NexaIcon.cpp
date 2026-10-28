#include "NexaIcon.h"

#include "Rendering/DrawElements.h"

namespace
{
	using FStroke = TArray<FVector2D>;      // one polyline in normalised space, y downwards
	using FShape = TArray<FStroke>;         // an icon is one or more polylines

	// A circle as a polyline. Sixteen segments is enough to read as round at 18 px and cheap enough to build inline.
	FStroke Circle(double Cx, double Cy, double R, int32 Segments = 20)
	{
		FStroke Out;
		Out.Reserve(Segments + 1);
		for (int32 i = 0; i <= Segments; ++i)
		{
			const double A = 2.0 * PI * i / Segments;
			Out.Add(FVector2D(Cx + R * FMath::Cos(A), Cy + R * FMath::Sin(A)));
		}
		return Out;
	}

	// An arc, used for the microphone's cradle and the undo/redo sweeps. Angles in degrees, clockwise from east.
	FStroke Arc(double Cx, double Cy, double R, double FromDeg, double ToDeg, int32 Segments = 12)
	{
		FStroke Out;
		Out.Reserve(Segments + 1);
		for (int32 i = 0; i <= Segments; ++i)
		{
			const double A = FMath::DegreesToRadians(FMath::Lerp(FromDeg, ToDeg, static_cast<double>(i) / Segments));
			Out.Add(FVector2D(Cx + R * FMath::Cos(A), Cy + R * FMath::Sin(A)));
		}
		return Out;
	}

	FShape BuildShape(ENexaIcon Icon)
	{
		switch (Icon)
		{
		case ENexaIcon::Cursor:
			return { { {0.28,0.10}, {0.28,0.80}, {0.45,0.63}, {0.56,0.88}, {0.67,0.83}, {0.56,0.59}, {0.78,0.58}, {0.28,0.10} } };

		case ENexaIcon::Hand:
			return { { {0.30,0.60}, {0.30,0.34} }, { {0.44,0.60}, {0.44,0.24} }, { {0.58,0.60}, {0.58,0.28} },
			         { {0.71,0.60}, {0.71,0.40} },
			         { {0.30,0.58}, {0.30,0.74}, {0.40,0.86}, {0.62,0.86}, {0.71,0.74}, {0.71,0.58} } };

		case ENexaIcon::Orbit:
			return { Circle(0.5, 0.5, 0.34), Circle(0.5, 0.5, 0.10) };

		case ENexaIcon::Magnifier:
			return { Circle(0.44, 0.42, 0.26), { {0.63,0.61}, {0.82,0.80} } };

		case ENexaIcon::Ruler:
			return { { {0.20,0.80}, {0.27,0.60}, {0.66,0.20}, {0.80,0.34}, {0.41,0.73}, {0.20,0.80} },
			         { {0.27,0.60}, {0.41,0.73} } };

		case ENexaIcon::Check:
			return { { {0.24,0.52}, {0.42,0.70}, {0.77,0.30} } };

		case ENexaIcon::Ring:
			return { Circle(0.5, 0.5, 0.30) };

		case ENexaIcon::Current:      // a ring with a heavy middle: the step being worked on
			return { Circle(0.5, 0.5, 0.30), Circle(0.5, 0.5, 0.09), Circle(0.5, 0.5, 0.05) };

		case ENexaIcon::Play:         // stroked and closed: at this size it reads as solid
			return { { {0.33,0.20}, {0.33,0.80}, {0.82,0.50}, {0.33,0.20} } };

		case ENexaIcon::Pause:
			return { { {0.38,0.22}, {0.38,0.78} }, { {0.62,0.22}, {0.62,0.78} } };

		case ENexaIcon::Minimise:
			return { { {0.24,0.52}, {0.76,0.52} } };

		case ENexaIcon::Maximise:
			return { { {0.28,0.28}, {0.72,0.28}, {0.72,0.72}, {0.28,0.72}, {0.28,0.28} } };

		case ENexaIcon::Close:
			return { { {0.28,0.28}, {0.72,0.72} }, { {0.72,0.28}, {0.28,0.72} } };

		case ENexaIcon::Mic:
			return { { {0.40,0.44}, {0.40,0.26}, {0.44,0.20}, {0.56,0.20}, {0.60,0.26}, {0.60,0.44},
			           {0.56,0.50}, {0.44,0.50}, {0.40,0.44} },
			         Arc(0.50, 0.44, 0.22, 0.0, 180.0),
			         { {0.50,0.66}, {0.50,0.80} }, { {0.37,0.80}, {0.63,0.80} } };

		case ENexaIcon::Picture:
			return { { {0.20,0.26}, {0.80,0.26}, {0.80,0.74}, {0.20,0.74}, {0.20,0.26} },
			         { {0.28,0.66}, {0.42,0.46}, {0.55,0.60}, {0.63,0.51}, {0.74,0.66} },
			         Circle(0.63, 0.38, 0.055, 10) };

		case ENexaIcon::Send:
			return { { {0.24,0.50}, {0.74,0.50} }, { {0.55,0.31}, {0.75,0.50}, {0.55,0.69} } };

		case ENexaIcon::Cube:
			return { { {0.50,0.14}, {0.85,0.33}, {0.85,0.67}, {0.50,0.86}, {0.15,0.67}, {0.15,0.33}, {0.50,0.14} },
			         { {0.15,0.33}, {0.50,0.52}, {0.85,0.33} }, { {0.50,0.52}, {0.50,0.86} } };

		case ENexaIcon::Layers:
			return { { {0.18,0.32}, {0.50,0.17}, {0.82,0.32}, {0.50,0.47}, {0.18,0.32} },
			         { {0.18,0.50}, {0.50,0.65}, {0.82,0.50} },
			         { {0.18,0.66}, {0.50,0.81}, {0.82,0.66} } };

		case ENexaIcon::Clock:
			return { Circle(0.5, 0.5, 0.33), { {0.50,0.50}, {0.50,0.28} }, { {0.50,0.50}, {0.66,0.58} } };

		case ENexaIcon::Inside:       // a house seen through: its outline, and a person standing inside it
			return { { {0.15,0.47}, {0.50,0.15}, {0.85,0.47}, {0.85,0.86}, {0.15,0.86}, {0.15,0.47} },
			         Circle(0.50, 0.52, 0.06, 12), { {0.50,0.58}, {0.50,0.78} }, { {0.40,0.66}, {0.60,0.66} } };

		case ENexaIcon::Dots:
			return { Circle(0.24, 0.50, 0.05, 10), Circle(0.50, 0.50, 0.05, 10), Circle(0.76, 0.50, 0.05, 10) };

		case ENexaIcon::ChevronDown:
			return { { {0.30,0.42}, {0.50,0.61}, {0.70,0.42} } };

		case ENexaIcon::Undo:
			return { Arc(0.52, 0.56, 0.28, 180.0, 20.0), { {0.24,0.34}, {0.24,0.58}, {0.46,0.58} } };

		case ENexaIcon::Redo:
			return { Arc(0.48, 0.56, 0.28, 0.0, 160.0), { {0.76,0.34}, {0.76,0.58}, {0.54,0.58} } };

		case ENexaIcon::Search:
			return { Circle(0.45, 0.44, 0.25), { {0.63,0.62}, {0.80,0.79} } };

		case ENexaIcon::Parts:        // one thing separated into its pieces
			return { { {0.16,0.16}, {0.44,0.16}, {0.44,0.44}, {0.16,0.44}, {0.16,0.16} },
			         { {0.58,0.16}, {0.86,0.16}, {0.86,0.44}, {0.58,0.44}, {0.58,0.16} },
			         { {0.16,0.58}, {0.44,0.58}, {0.44,0.86}, {0.16,0.86}, {0.16,0.58} },
			         { {0.58,0.58}, {0.86,0.58}, {0.86,0.86}, {0.58,0.86}, {0.58,0.58} } };

		case ENexaIcon::Grow:         // make it bigger: a shape and the corners it grows into
			return { { {0.16,0.44}, {0.16,0.16}, {0.44,0.16} }, { {0.56,0.16}, {0.84,0.16}, {0.84,0.44} },
			         { {0.84,0.56}, {0.84,0.84}, {0.56,0.84} }, { {0.44,0.84}, {0.16,0.84}, {0.16,0.56} },
			         { {0.38,0.38}, {0.62,0.38}, {0.62,0.62}, {0.38,0.62}, {0.38,0.38} } };

		case ENexaIcon::Live:
			return { Circle(0.5, 0.5, 0.22, 14), Circle(0.5, 0.5, 0.11, 12), Circle(0.5, 0.5, 0.05, 10) };

		default:
			return {};
		}
	}
}

void SNexaIcon::Construct(const FArguments& InArgs)
{
	Icon = InArgs._Icon;
	Size = InArgs._Size;
	Thickness = InArgs._Thickness;
	Colour = InArgs._Colour;
	SetCanTick(false);
}

int32 SNexaIcon::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
                         FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle,
                         bool bParentEnabled) const
{
	const FShape Shape = BuildShape(Icon.Get(ENexaIcon::None));
	if (Shape.Num() == 0) return LayerId;

	const FVector2D Extent = AllottedGeometry.GetLocalSize();
	const double Side = FMath::Min(Extent.X, Extent.Y);
	const FVector2D Origin((Extent.X - Side) * 0.5, (Extent.Y - Side) * 0.5);

	FLinearColor Tint = Colour.Get(FSlateColor(FLinearColor::White)).GetSpecifiedColor();
	Tint.A *= InWidgetStyle.GetColorAndOpacityTint().A;
	if (!bParentEnabled || !IsEnabled()) Tint.A *= 0.35f;

	const FPaintGeometry Paint = AllottedGeometry.ToPaintGeometry();
	for (const FStroke& Stroke : Shape)
	{
		TArray<FVector2D> Points;
		Points.Reserve(Stroke.Num());
		for (const FVector2D& P : Stroke) Points.Add(Origin + FVector2D(P.X * Side, P.Y * Side));
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId, Paint, Points, ESlateDrawEffect::None, Tint, true, Thickness);
	}
	return LayerId + 1;
}
