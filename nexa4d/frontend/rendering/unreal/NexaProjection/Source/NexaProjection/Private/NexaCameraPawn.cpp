#include "NexaCameraPawn.h"
#include "Camera/CameraComponent.h"

// The camera travels on a sphere around a pivot, and there is no limit anywhere on that sphere.
//
// The first version stored yaw and pitch as two angles and clamped pitch to +/-89 degrees. Nobody asked for 89: it
// was there because a yaw/pitch pair has a pole. At exactly 90 the look direction lines up with the up axis, yaw
// stops meaning anything, and the picture rolls over. Clamping is the usual way to avoid that, and it costs the one
// thing this product is for - going wherever you like around the thing you made and looking at it from there.
//
// So the orientation is a quaternion now. Turning left and right rotates about the world's up axis, which has no
// pole. Tilting rotates about the camera's own right axis, which also has no pole: keep dragging upward and you
// pass over the top, carry on down the far side, and come back where you started, upside down on the way, exactly
// as you would if you walked around a real object and then lay underneath it. Nothing clamps, nothing snaps and
// nothing stops.
//
// Two totals are kept alongside it - how far the person has turned and tilted altogether. They are not used to
// place the camera; they exist so a test can assert "this dragged through 576 degrees and never stopped", which an
// angle that wraps at 360 cannot show.

ANexaCameraPawn::ANexaCameraPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Root);
	Camera->bUsePawnControlRotation = false;
	bUseControllerRotationYaw = false; bUseControllerRotationPitch = false; bUseControllerRotationRoll = false;
	WantedRot = FRotator(-25.f, 45.f, 0.f).Quaternion();
	Rot = WantedRot;
	UpdatePose();
}

// The point looked at sits in the middle of the part of the view the interface leaves free: the camera stands to one side
// by the share of the width the interface covers, so the thing appears there, at any angle it is turned.
FVector ANexaCameraPawn::EyeFor(const FQuat& R, const FVector& T, float Dist, float InLeft, float InRight) const
{
	const float Shift = (InLeft - InRight) * Dist * FMath::Tan(HorizontalHalfFov());
	return T - R.GetForwardVector() * Dist - R.GetRightVector() * Shift;
}

void ANexaCameraPawn::UpdatePose()
{
	FVector Eye = EyeFor(Rot, Target, DistanceCm, InsetLeft, InsetRight);
	// outdoors, never under the ground a building stands on (SetGround)
	if (bHasGround && Eye.Z < GroundZCm + GroundMarginCm) Eye.Z = GroundZCm + GroundMarginCm;
	SetActorLocation(Eye);
	SetActorRotation(Rot);
}

void ANexaCameraPawn::SetGround(bool bHas, float InGroundZCm)
{
	if (bHasGround == bHas && FMath::IsNearlyEqual(GroundZCm, InGroundZCm, 0.5f)) return;
	bHasGround = bHas; GroundZCm = InGroundZCm;
	UpdatePose();
}

float ANexaCameraPawn::HorizontalHalfFov() const
{
	return FMath::DegreesToRadians((Camera ? Camera->FieldOfView : 90.f) * 0.5f);
}

void ANexaCameraPawn::SetViewInsets(float LeftFraction, float RightFraction)
{
	// together the two may cover at most three quarters of the width: some of the view is always the thing's
	float L = FMath::Clamp(LeftFraction, 0.f, 0.6f), R = FMath::Clamp(RightFraction, 0.f, 0.6f);
	if (L + R > 0.75f) { const float K = 0.75f / (L + R); L *= K; R *= K; }
	const bool bChanged = !FMath::IsNearlyEqual(L, WantedInsetLeft, 1e-4f) || !FMath::IsNearlyEqual(R, WantedInsetRight, 1e-4f);
	WantedInsetLeft = L; WantedInsetRight = R;
	// the room beside the thing changed: while the view still follows its fit, the thing is fitted to the new room
	if (bChanged && bFollowsFit && FitRadiusCm > 0.f) { FitDistanceCm = FitDistanceFor(FitRadiusCm); WantedDistanceCm = FittedDistance(); }
	if (!bSmooth) { InsetLeft = L; InsetRight = R; DistanceCm = WantedDistanceCm; UpdatePose(); }
}

// How far the camera must stand for the box last fitted to fit, across, in the room the column and the cards leave,
// seen the way the camera looks now: its corners, not its bounding sphere. (A sphere with a margin sent the home twice
// as far into the white air at the owner's size when a card opened, 2026-10-02.)
float ANexaCameraPawn::RoomDistanceFor(const FBox& BoundsCm) const
{
	const float FreeTan = FMath::Tan(HorizontalHalfFov()) * FMath::Max(0.25f, 1.f - WantedInsetLeft - WantedInsetRight);
	const FVector Ext = BoundsCm.GetExtent(), Forward = WantedRot.GetForwardVector(), Right = WantedRot.GetRightVector();
	float Need = 0.f;
	for (int32 i = 0; i < 8; ++i)
	{
		const FVector Corner((i & 1) ? Ext.X : -Ext.X, (i & 2) ? Ext.Y : -Ext.Y, (i & 4) ? Ext.Z : -Ext.Z);   // from the centre
		const float Across = static_cast<float>(FMath::Abs(FVector::DotProduct(Corner, Right)));
		const float Along = static_cast<float>(FVector::DotProduct(Corner, Forward));   // a nearer corner looks wider
		Need = FMath::Max(Need, Across / FreeTan - Along);
	}
	return Need * 1.08f;
}

// The framed distance (the column accounted for), stepped back only as far as a card beside the thing needs and never
// more than a quarter farther: beyond that the air pales the thing more than a card's edge over it costs.
float ANexaCameraPawn::FittedDistance() const
{
	return FMath::Clamp(RoomDistanceFor(FitBoundsCm), FitDistanceCm, FitDistanceCm * 1.25f);
}

bool ANexaCameraPawn::IsMoving() const
{
	return !FMath::IsNearlyEqual(DistanceCm, WantedDistanceCm, 0.05f)
	    || !Target.Equals(WantedTarget, 0.05f)
	    || Rot.AngularDistance(WantedRot) > 0.0002f
	    || !FMath::IsNearlyEqual(InsetLeft, WantedInsetLeft, 1e-4f) || !FMath::IsNearlyEqual(InsetRight, WantedInsetRight, 1e-4f);
}

void ANexaCameraPawn::SnapToWanted()
{
	Target = WantedTarget; DistanceCm = WantedDistanceCm; Rot = WantedRot;
	InsetLeft = WantedInsetLeft; InsetRight = WantedInsetRight;
	UpdatePose();
}

void ANexaCameraPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bSmooth) { SnapToWanted(); return; }
	if (!IsMoving()) return;
	// exponential ease: frame-rate independent and it cannot overshoot
	const float Alpha = 1.f - FMath::Exp(-SmoothingPerSecond * FMath::Max(DeltaSeconds, 0.f));
	Target = FMath::Lerp(Target, WantedTarget, Alpha);
	DistanceCm = FMath::Lerp(DistanceCm, WantedDistanceCm, Alpha);
	Rot = FQuat::Slerp(Rot, WantedRot, Alpha).GetNormalized();
	InsetLeft = FMath::Lerp(InsetLeft, WantedInsetLeft, Alpha);
	InsetRight = FMath::Lerp(InsetRight, WantedInsetRight, Alpha);
	UpdatePose();
}

void ANexaCameraPawn::Orbit(float DeltaYawDeg, float DeltaPitchDeg)
{
	// Turning: about the world's up axis, so left and right always mean left and right on the screen.
	const FQuat Turn(FVector::UpVector, FMath::DegreesToRadians(DeltaYawDeg));
	// Tilting: about the camera's own right axis, so up and down follow where the camera is now looking. Taken from
	// the wanted orientation rather than the eased one, or a fast drag would fight the ease and curve.
	const FVector RightAxis = WantedRot.GetRightVector();
	FQuat Tilt(RightAxis, FMath::DegreesToRadians(-DeltaPitchDeg));
	// outdoors (SetGround): a tilt that would carry the eye lower, below the ground's margin, is not taken; the turn is
	if (bHasGround)
	{
		const float Floor = GroundZCm + GroundMarginCm;
		const float Before = static_cast<float>(EyeFor(WantedRot, WantedTarget, WantedDistanceCm, WantedInsetLeft, WantedInsetRight).Z);
		const float After = static_cast<float>(EyeFor((Turn * Tilt * WantedRot).GetNormalized(), WantedTarget, WantedDistanceCm, WantedInsetLeft, WantedInsetRight).Z);
		if (After < Floor && After < Before - 0.01f) { Tilt = FQuat::Identity; DeltaPitchDeg = 0.f; }
	}
	TotalYawDeg += DeltaYawDeg;
	TotalPitchDeg += DeltaPitchDeg;

	WantedRot = (Turn * Tilt * WantedRot).GetNormalized();
	// A drag should feel direct, so the camera itself moves now and the ease catches up from wherever it had reached.
	Rot = (Turn * Tilt * Rot).GetNormalized();
	UpdatePose();
}

void ANexaCameraPawn::Zoom(float Factor)
{
	bFollowsFit = false;   // the person chose this distance; a card opening never changes it
	WantedDistanceCm = FMath::Clamp(WantedDistanceCm * Factor, 10.f, 100000.f);
	if (!bSmooth) SnapToWanted();
}

void ANexaCameraPawn::Pan(const FVector& DeltaCm)
{
	bFollowsFit = false;
	WantedTarget += DeltaCm;
	Target += DeltaCm;
	UpdatePose();
}

void ANexaCameraPawn::LookFrom(float PitchDeg, float YawDeg)
{
	WantedRot = FRotator(PitchDeg, YawDeg, 0.f).Quaternion();
	if (!bSmooth) SnapToWanted();
}

// a preset goes back to the fitted distance for the room there is now, and the view follows the fit again
void ANexaCameraPawn::BackToFit()
{
	if (FitRadiusCm > 0.f) { FitDistanceCm = FitDistanceFor(FitRadiusCm); WantedDistanceCm = FittedDistance(); bFollowsFit = true; }
	else WantedDistanceCm = FitDistanceCm;
}
void ANexaCameraPawn::PresetHome() { LookFrom(-25.f, 45.f); BackToFit(); if (!bSmooth) SnapToWanted(); }
void ANexaCameraPawn::PresetTop()  { LookFrom(-89.f, 45.f); BackToFit(); if (!bSmooth) SnapToWanted(); }
void ANexaCameraPawn::PresetSide() { LookFrom(0.f, 0.f);    BackToFit(); if (!bSmooth) SnapToWanted(); }

float ANexaCameraPawn::FitDistanceFor(float RadiusCm) const
{
	// FieldOfView is horizontal; the frame is 16:9, so the vertical field is the binding one. Fitting to the
	// horizontal half-angle alone put the camera inside the bounding sphere for small worlds.
	const float HorizontalHalf = HorizontalHalfFov();
	const float VerticalHalf = FMath::Atan(FMath::Tan(HorizontalHalf) * 9.f / 16.f);
	// the thing must fit in the width the conversation column leaves, which can bind before the height does; a card
	// opened beside it is answered by FittedDistance, which steps back only as far as the thing's corners need
	const float FreeHalf = FMath::Atan(FMath::Tan(HorizontalHalf) * FMath::Max(0.25f, 1.f - WantedInsetLeft));
	const float HalfFov = FMath::Max(FMath::Min(FreeHalf, VerticalHalf), 0.05f);
	return RadiusCm / FMath::Sin(HalfFov) * 1.25f;   // 25 % margin around the bounding sphere
}

void ANexaCameraPawn::FitTo(const FBox& BoundsCm)
{
	WantedTarget = BoundsCm.GetCenter();
	FitBoundsCm = BoundsCm;
	FitRadiusCm = FMath::Max(BoundsCm.GetExtent().Size(), 10.f);
	FitDistanceCm = FitDistanceFor(FitRadiusCm);
	WantedDistanceCm = FittedDistance();
	bFollowsFit = true;
	if (!bSmooth) SnapToWanted();
}

void ANexaCameraPawn::FrameEntity(const FBox& BoundsCm)
{
	// keep the angle the person chose; move in on the part they picked
	bFollowsFit = false;
	WantedTarget = BoundsCm.GetCenter();
	const float Radius = FMath::Max(BoundsCm.GetExtent().Size(), 5.f);
	const float HorizontalHalf = FMath::DegreesToRadians((Camera ? Camera->FieldOfView : 90.f) * 0.5f);
	const float VerticalHalf = FMath::Atan(FMath::Tan(HorizontalHalf) * 9.f / 16.f);
	const float HalfFov = FMath::Max(FMath::Min(HorizontalHalf, VerticalHalf), 0.05f);
	WantedDistanceCm = FMath::Clamp(Radius / FMath::Sin(HalfFov) * 1.6f, 15.f, 100000.f);
	if (!bSmooth) SnapToWanted();
}
