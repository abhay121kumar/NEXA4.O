// L2 Projection — pure scene/overlay models (no UObject, headless-testable).
//
// Geometry can ONLY come from verified records: these functions are the
// single path from FArticleRecord to anything visible. The stage actor and
// debug overlays consume these descriptors verbatim; nothing else may
// invent a position, radius or force. All values in metres/newtons; the
// actor layer converts to Unreal units (x100) at the last moment.
//
// v1.1 (seventh review): article bounds for derived camera framing; the
// force arrow is applied at the scenario's DECLARED person offset along the
// lean direction (not the article centre); TWO labelled centre-of-mass
// points — ARTICLE-ONLY and ARTICLE+PERSON — because the stability
// calculation includes the 75 kg person proxy and an unlabelled marker
// would misread as the combined system.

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

	// full article bounds, for camera framing derived from the verified
	// geometry instead of fixed numbers
	struct FArticleBounds
	{
		double MaxRadiusM = 0.0;
		double TopZM = 0.0;
	};

	FArticleBounds ComputeArticleBounds(
		const NexaDomain::FArticleRecord& Article);

	// visual scale of the force arrow: strictly proportional to the load,
	// no minimum length (eighth review)
	inline constexpr double ArrowMetresPerNewton = 0.002; // 2 mm per N

	struct FOverlayModel
	{
		FString ScenarioId;   // the scenario the overlays follow
		double T = 0.0;
		double SupportRadiusM = 0.0;          // boundary ring
		FVector ArticleComM = FVector::ZeroVector;   // ARTICLE-ONLY COM
		FVector CombinedComM = FVector::ZeroVector;  // ARTICLE+PERSON COM
		FVector ForceStartM = FVector::ZeroVector;
		FVector ForceEndM = FVector::ZeroVector;     // at the person offset
		double AppliedForceN = 0.0;
		double ArrowLengthM = 0.0;   // == ArrowMetresPerNewton * force
		bool bDrawForceArrow = false; // false at zero load
		double MarginNm = 0.0;
	};

	FOverlayModel BuildOverlayModel(
		const NexaDomain::FArticleRecord& Article,
		const NexaDomain::FScenarioRecord& Scenario, double T);
}
