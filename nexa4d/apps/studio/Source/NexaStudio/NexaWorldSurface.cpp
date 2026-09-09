#include "NexaWorldSurface.h"

#include "NexaCameraPawn.h"
#include "NexaStudioPanel.h"

namespace
{
	// Degrees of turn per pixel dragged. A full sweep of a 1200-pixel window comes to a little over one full
	// revolution, which is what "grab it and turn it round" should feel like.
	constexpr float kOrbitDegPerPixel = 0.32f;
	// A press may wander a couple of pixels and still be a click; beyond that the person is dragging.
	constexpr float kDragThresholdPx = 3.0f;
}

void SNexaWorldSurface::Construct(const FArguments& InArgs)
{
	Camera = InArgs._Camera;
	Tool = InArgs._Tool;
	OnPick = InArgs._OnPick;
	SetCanTick(false);
}

// What a drag means.
//
// Dragging orbits. That is the default and it needs no tool chosen first, because "take hold of the thing and turn
// it round" is the one interaction this product cannot ask a person to configure. The rail was making people pick
// Orbit before they could orbit, and a left-drag under the default Select tool moved nothing at all: the product
// felt broken while the camera underneath it was working perfectly.
//
//     drag                  orbit
//     middle-drag           pan
//     shift + drag          pan
//     wheel                 zoom
//     click, without moving  select
//
// The rail still means something: choosing Pan or Zoom makes a plain drag do that instead, for anyone who prefers
// to work that way. Nobody has to.
ENexaTool SNexaWorldSurface::DragTool(const FPointerEvent& Event) const
{
	if (bMiddleButton || Event.IsMouseButtonDown(EKeys::MiddleMouseButton)) return ENexaTool::Pan;
	if (Event.IsShiftDown()) return ENexaTool::Pan;
	const ENexaTool Chosen = Tool.IsSet() ? Tool.Get() : ENexaTool::Select;
	// Select and Measure have nothing to say about a drag, so a drag falls back to the thing everyone wants.
	if (Chosen == ENexaTool::Select || Chosen == ENexaTool::Measure) return ENexaTool::Orbit;
	if (bRightButton || Event.IsMouseButtonDown(EKeys::RightMouseButton)) return ENexaTool::Orbit;
	return Chosen;
}

FReply SNexaWorldSurface::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	const bool bLeft = Event.GetEffectingButton() == EKeys::LeftMouseButton;
	const bool bRight = Event.GetEffectingButton() == EKeys::RightMouseButton;
	const bool bMiddle = Event.GetEffectingButton() == EKeys::MiddleMouseButton;
	if (!bLeft && !bRight && !bMiddle) return FReply::Unhandled();

	bDragging = true;
	bMovedFar = false;
	bRightButton = bRight;
	bMiddleButton = bMiddle;
	PressedAt = Event.GetScreenSpacePosition();
	// Capturing means the drag keeps working even when the pointer passes over a card on its way round.
	return FReply::Handled().CaptureMouse(SharedThis(this));
}

FReply SNexaWorldSurface::OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (!bDragging) return FReply::Unhandled();
	ANexaCameraPawn* Pawn = Camera.Get();
	if (!Pawn) return FReply::Unhandled();

	const FVector2D Delta = Event.GetScreenSpacePosition() - Event.GetLastScreenSpacePosition();
	if (Delta.IsNearlyZero()) return FReply::Handled();
	if ((Event.GetScreenSpacePosition() - PressedAt).Size() > kDragThresholdPx) bMovedFar = true;

	switch (DragTool(Event))
	{
	case ENexaTool::Orbit:
		// Drag right, the world turns to the right. Drag up, you rise above it. The camera travels around a fixed
		// pivot; the world is never rotated.
		Pawn->Orbit(Delta.X * kOrbitDegPerPixel, -Delta.Y * kOrbitDegPerPixel);
		break;

	case ENexaTool::Pan:
	{
		// Panning moves the pivot in the plane the camera is facing, so dragging right always slides the world
		// right whatever angle it is being looked at from. The step scales with distance: close in, a pixel is a
		// small move; far out, the same drag covers the same fraction of the screen.
		const FRotator Facing(0.f, Pawn->GetActorRotation().Yaw, 0.f);
		const FVector Right = FRotationMatrix(Facing).GetUnitAxis(EAxis::Y);
		const FVector Up = FVector::UpVector;
		const float Scale = FMath::Max(Pawn->DistanceCm, 10.f) * 0.0022f;
		Pawn->Pan(Right * (-Delta.X * Scale) + Up * (Delta.Y * Scale));
		break;
	}

	case ENexaTool::Zoom:
		// Drag up to come closer, down to pull away, at a steady proportion per pixel so it never jumps.
		Pawn->Zoom(FMath::Exp(Delta.Y * 0.004f));
		break;

	default:
		break;      // Select and Measure do not move the camera on a drag
	}
	return FReply::Handled();
}

FReply SNexaWorldSurface::OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (!bDragging) return FReply::Unhandled();
	const bool bWasLeft = !bRightButton && !bMiddleButton;
	const bool bWasAPick = !bMovedFar;
	bDragging = false;
	bMovedFar = false;
	bRightButton = false;
	bMiddleButton = false;

	// A left click that never travelled is a pick. A drag is not, or turning the world round would keep
	// reselecting whatever happened to be under the pointer when it stopped.
	if (bWasLeft && bWasAPick && OnPick.IsBound()) OnPick.Execute(Event.GetScreenSpacePosition());
	return FReply::Handled().ReleaseMouseCapture();
}

FReply SNexaWorldSurface::OnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event)
{
	ANexaCameraPawn* Pawn = Camera.Get();
	if (!Pawn || Event.GetWheelDelta() == 0.f) return FReply::Unhandled();
	// A fixed proportion per notch: the same gesture covers the same ground whether you are at arm's length from a
	// stool or standing off a stadium, and the camera's own clamps stop it entering or losing the thing.
	Pawn->Zoom(FMath::Pow(0.86f, Event.GetWheelDelta()));
	return FReply::Handled();
}

FCursorReply SNexaWorldSurface::OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const
{
	switch (Tool.IsSet() ? Tool.Get() : ENexaTool::Select)
	{
	case ENexaTool::Pan:   return FCursorReply::Cursor(bDragging ? EMouseCursor::GrabHandClosed : EMouseCursor::GrabHand);
	case ENexaTool::Orbit: return FCursorReply::Cursor(EMouseCursor::CardinalCross);
	case ENexaTool::Zoom:  return FCursorReply::Cursor(EMouseCursor::ResizeUpDown);
	default:               return FCursorReply::Cursor(bDragging ? EMouseCursor::GrabHandClosed : EMouseCursor::Default);
	}
}
