// Line-art icons, drawn rather than typed.
//
// Slate's default font is Roboto, and Roboto carries almost none of the geometric characters an interface like this
// wants: no check, no filled circle, no play triangle, no arrow, no square. Every one of them renders as a blank
// box. So the icons here are drawn as anti-aliased polylines in normalised space and scaled to whatever size the
// widget is given. They cost no asset, survive a cook, take the colour they are told to, and stay crisp at any size.
#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

enum class ENexaIcon : uint8
{
	None,
	Cursor, Hand, Orbit, Magnifier, Ruler,     // the tool rail
	Check, Ring, Current,                      // the creation steps
	Play, Pause,                               // the timeline
	Minimise, Maximise, Close,                 // the window
	Mic, Picture, Send,                        // the command bar
	Cube, Layers, Clock,                       // the modes
	Dots, ChevronDown, Undo, Redo, Search, Parts, Grow, Live
};

class SNexaIcon : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SNexaIcon)
		: _Icon(ENexaIcon::None), _Size(18.f), _Thickness(1.6f), _Colour(FLinearColor::White) {}
		SLATE_ATTRIBUTE(ENexaIcon, Icon)
		SLATE_ARGUMENT(float, Size)
		SLATE_ARGUMENT(float, Thickness)
		SLATE_ATTRIBUTE(FSlateColor, Colour)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	                      FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle,
	                      bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(Size, Size); }

private:
	TAttribute<ENexaIcon> Icon;
	float Size = 18.f;
	float Thickness = 1.6f;
	TAttribute<FSlateColor> Colour;
};
