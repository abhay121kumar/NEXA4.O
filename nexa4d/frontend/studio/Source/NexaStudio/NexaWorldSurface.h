// The world itself, as something a person can grab.
//
// Why this exists at all: the camera was always correct and the input never reached it. Mouse *axis* bindings on the
// player controller (`BindAxisKey(MouseX)`) only fire while the game viewport holds the mouse capture, and with the
// cursor shown over a Slate interface the viewport never takes it. Measured, through the real event path: a 240-pixel
// drag across the middle of the window turned the camera by 0.0 degrees, and the wheel changed the distance by 0.0 cm.
//
// So the world takes its input the same way every other control does - as a Slate widget. This one fills the whole
// viewport and sits at the bottom of the overlay, underneath the interface. Slate offers each event to the topmost
// widget first, so a button, a card or the command bar takes its own click, and only what nobody above wanted falls
// through to here. That is the whole rule, and it needs no global click-through hack:
//
//     press on a control  -> the control handles it
//     press on the world  -> this widget handles it, and the camera moves
//
// A press that never moves is a pick, not a drag, so clicking still selects a part.
#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

class ANexaCameraPawn;
enum class ENexaTool : uint8;

DECLARE_DELEGATE_OneParam(FNexaPickAt, FVector2D);

class SNexaWorldSurface : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SNexaWorldSurface) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ANexaCameraPawn>, Camera)
		/** Which tool the rail has active, read fresh on every press. */
		SLATE_ATTRIBUTE(ENexaTool, Tool)
		/** A click that did not turn into a drag: pick whatever is under this screen position. */
		SLATE_EVENT(FNexaPickAt, OnPick)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual int32 OnPaint(const FPaintArgs&, const FGeometry&, const FSlateRect&, FSlateWindowElementList&, int32 LayerId,
	                      const FWidgetStyle&, bool) const override { return LayerId; }
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }

	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FCursorReply OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const override;

private:
	/** Right-drag always orbits, whatever the rail says; a left-drag does what the rail has active. */
	ENexaTool DragTool(const FPointerEvent& Event) const;

	TWeakObjectPtr<ANexaCameraPawn> Camera;
	TAttribute<ENexaTool> Tool;
	FNexaPickAt OnPick;

	bool bDragging = false;
	bool bMovedFar = false;          // a press that travelled is a drag, not a pick
	bool bRightButton = false;
	bool bMiddleButton = false;
	FVector2D PressedAt = FVector2D::ZeroVector;
};
