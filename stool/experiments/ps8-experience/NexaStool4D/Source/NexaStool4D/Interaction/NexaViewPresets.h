// THE FOUR VIEW PRESETS, as arithmetic.
//
// These four rules used to live inside the player controller, where they
// could not be tested without standing up a world - so they were never
// tested at all, and Fit was silently identical to Home for as long as
// the buttons have existed (owner live failure 2026-09-05). Extracted
// here they are pure functions over a pose: no actor, no world, no
// engine state, and therefore assertable headlessly.
//
// A pose is what the human is looking from. Nothing here reads or writes
// evidence, purpose, authority or proposal state: these are view
// controls, and the accountable loop must be completely unaffected by
// them.

#pragma once

#include "CoreMinimal.h"

namespace NexaView
{
	struct FViewPose
	{
		double YawDeg = 0.0;
		double PitchDeg = 0.0;
		double DistanceUu = 0.0;
	};

	// THE SLATE LAYERS, declared rather than written as bare numbers at
	// the call sites. The view toolbar used to be added at 9 while the
	// conversation panel was added at 10, and the panel's root owns the
	// whole viewport rectangle - so the buttons the human could see at
	// the bottom-left were underneath it and could lose the click
	// (owner live failure 2026-09-05). Naming both layers here, with the
	// ordering asserted by a test, is what stops that slipping back.
	inline constexpr int32 ConversationPanelZOrder = 10;
	inline constexpr int32 ViewToolbarZOrder = 11;

	// The angles Top and Side mean, stated once so the buttons and the
	// tests cannot drift apart.
	inline constexpr double TopPitchDeg = -82.0;
	inline constexpr double TopDistanceScale = 1.1;
	inline constexpr double SideYawDeg = 90.0;
	inline constexpr double SidePitchDeg = -6.0;

	// HOME: go back to where the view started. Everything returns.
	inline FViewPose ApplyHome(const FViewPose& Current,
	                           const FViewPose& Home)
	{
		return Home;
	}

	// TOP: look down from above. The yaw the human chose is kept - which
	// way is "north" is their business, only the elevation changes.
	inline FViewPose ApplyTop(const FViewPose& Current,
	                          const FViewPose& Home)
	{
		FViewPose Next = Current;
		Next.PitchDeg = TopPitchDeg;
		Next.DistanceUu = Home.DistanceUu * TopDistanceScale;
		return Next;
	}

	// SIDE: a named elevation. Both angles are stated, so this one does
	// override the human's yaw - that is what "side view" means.
	inline FViewPose ApplySide(const FViewPose& Current,
	                           const FViewPose& Home)
	{
		FViewPose Next = Current;
		Next.YawDeg = SideYawDeg;
		Next.PitchDeg = SidePitchDeg;
		Next.DistanceUu = Home.DistanceUu;
		return Next;
	}

	// FIT: frame what is visible FROM WHERE THE HUMAN IS STANDING.
	// Only the distance changes; the angle is theirs to keep. This is the
	// whole difference between Fit and Home, and it is the thing that was
	// missing: Fit used to overwrite the angle with Home's, so after any
	// orbit the two buttons did exactly the same thing.
	inline FViewPose ApplyFit(const FViewPose& Current,
	                          double FittedDistanceUu)
	{
		FViewPose Next = Current;
		Next.DistanceUu = FittedDistanceUu;
		return Next;
	}
}
