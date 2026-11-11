// Orbit camera: a pivot, an orientation, and a distance. Presets Home/Top/Side and Fit-to-bounds. View changes
// never touch world state.
//
// The orientation is a quaternion, and there is no limit on it anywhere. An earlier version stored yaw and pitch as
// two angles and clamped pitch to +/-89 degrees to avoid the pole a yaw/pitch pair has. Nothing about the product
// wanted that limit: keep dragging upward now and the camera passes over the top and carries on round.
//
// Phase 10: moves are eased rather than jumped. Every control sets a wanted pose; the pawn travels towards it each
// frame. Smoothing can be switched off, and a test can ask for the move to be completed at once, so nothing has to
// wait on wall-clock time to be verified.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "NexaCameraPawn.generated.h"

class UCameraComponent;

UCLASS()
class NEXAPROJECTION_API ANexaCameraPawn : public APawn
{
	GENERATED_BODY()
public:
	ANexaCameraPawn();
	virtual void Tick(float DeltaSeconds) override;

	void Orbit(float DeltaYawDeg, float DeltaPitchDeg);
	void Zoom(float Factor);
	void Pan(const FVector& DeltaCm);
	void PresetHome();
	void PresetTop();
	void PresetSide();
	void FitTo(const FBox& BoundsCm);
	void FrameEntity(const FBox& BoundsCm);          // fly to one part without losing the current angle
	void LookFrom(float PitchDeg, float YawDeg);     // an absolute direction, for the presets
	void UpdatePose();                                // apply the current pose immediately
	/**
	 * How much of the view's width the interface covers on each side, as fractions (the conversation column on the
	 * left). The thing is framed in what is left and stays centred there while it is turned, so a column beside the
	 * thing never stands over it (owner ruling 2026-10-02; at the owner's 1200x572 layout the home stood behind it).
	 */
	void SetViewInsets(float LeftFraction, float RightFraction);

	/**
	 * The ground a building stands on. The owner's review of 2026-11-05, item G, word for word: "Avoid showing the underside of
	 * the building as the default view". The default view is the one NEXA chooses: when it frames a thing (FitTo) and the
	 * angle then would put the eye under this ground, the view goes back to the home angle, above it. The person's own turning,
	 * tilting, zooming and panning are never limited by it (the owner, 2026-11-07: "earlier I was able to rotate ... I never
	 * said you to make changes here"; mistake 195 - from 2026-11-05 to 2026-11-07 it held the eye 0.5 m above the ground).
	 * The game mode sets it outdoors while a building stands.
	 */
	void SetGround(bool bHas, float InGroundZCm);
	bool HasGround() const { return bHasGround; }
	float GroundMarginCm = 50.f;

	void SetSmoothing(bool bOn) { bSmooth = bOn; if (!bOn) SnapToWanted(); }
	bool IsSmoothing() const { return bSmooth; }
	bool IsMoving() const;                            // true while the eased move is still travelling
	void SnapToWanted();                              // finish the move now

	// where the camera is going
	FVector WantedTarget = FVector::ZeroVector;
	FQuat WantedRot = FQuat::Identity;
	float WantedDistanceCm = 300.f;
	// where it is
	FVector Target = FVector::ZeroVector;
	FQuat Rot = FQuat::Identity;
	float DistanceCm = 300.f;
	// How far the person has turned and tilted in total, ever. Nothing is placed from these; they exist so a test
	// can say "this swept 576 degrees and never stopped", which an angle that wraps at 360 cannot show.
	float TotalYawDeg = 0.f, TotalPitchDeg = 0.f;
	float FitDistanceCm = 300.f;
	float SmoothingPerSecond = 8.f;                   // higher is snappier; the move is exponential, so it never overshoots

private:
	UPROPERTY() TObjectPtr<UCameraComponent> Camera;
	UPROPERTY() TObjectPtr<USceneComponent> Root;
	bool bSmooth = true;
	bool bHasGround = false;                          // see SetGround
	float GroundZCm = 0.f;
	FVector EyeFor(const FQuat& R, const FVector& T, float Dist, float InLeft, float InRight) const;   // where a pose puts the eye
	float InsetLeft = 0.f, InsetRight = 0.f;          // see SetViewInsets: where the view is now...
	float WantedInsetLeft = 0.f, WantedInsetRight = 0.f;   // ...and where it eases to, as a card opens or a column is dragged
	// What was last fitted, and whether the distance still follows that fit: it does until the person zooms, pans or
	// goes to a part, so a card that opens beside the thing moves the camera back until the thing fits the room left
	// beside it, and in again when the card closes (2026-10-02: at the owner's size the home stood behind both cards)
	FBox FitBoundsCm = FBox(ForceInit);
	float FitRadiusCm = 0.f;
	bool bFollowsFit = false;
	float HorizontalHalfFov() const;
	float FitDistanceFor(float RadiusCm) const;      // the distance at which a sphere this big fits beside the column
	float RoomDistanceFor(const FBox& BoundsCm) const;   // ... at which the box's corners fit between the column and a card
	float FittedDistance() const;                     // the first, stepped back towards the second by at most a quarter
	void BackToFit();                                 // the presets: the fitted distance, for the room there is now
};
