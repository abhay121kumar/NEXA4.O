// L2 Projection — pure scene/overlay models (no UObject, headless-testable).
//
// Geometry can ONLY come from verified records: these functions are the
// single path from FArticleRecord to anything visible. The stage actor and
// debug overlays consume these descriptors verbatim; nothing else may
// invent a position, radius or force. All values in metres/newtons; the
// actor layer converts to Unreal units (x100) at the last moment.

#pragma once

#include "CoreMinimal.h"
#include "Domain/StoolRecords.h"

namespace NexaProjection
{
	struct FComponentDescriptor
	{
		FString Name;      // stable identity = the record's component name
		FString Material;
		double RadiusM = 0.0;
		double HeightM = 0.0;
		double CenterZM = 0.0;
	};

	TArray<FComponentDescriptor> BuildComponentDescriptors(
		const NexaDomain::FArticleRecord& Article);

	// the four fixed overlays, per design v1.1 Rev A: force arrow, COM
	// marker, stability-boundary ring, margin value (drawn by the HUD)
	struct FOverlayModel
	{
		FString ScenarioId;
		double T = 0.0;                 // clamped scrub position
		double SupportRadiusM = 0.0;    // boundary ring
		FVector ComM = FVector::ZeroVector;   // article centre of mass
		FVector ForceStartM = FVector::ZeroVector;
		FVector ForceEndM = FVector::ZeroVector;
		double AppliedForceN = 0.0;     // t * F_h
		double MarginNm = 0.0;          // ComputeMarginAtT(article, s, t)
	};

	FOverlayModel BuildOverlayModel(
		const NexaDomain::FArticleRecord& Article,
		const NexaDomain::FScenarioRecord& Scenario, double T);
}
