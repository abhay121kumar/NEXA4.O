#include "Projection/SceneDescriptors.h"

#include "Domain/MarginProjector.h"

namespace NexaProjection
{

TArray<FComponentDescriptor> BuildComponentDescriptors(
	const NexaDomain::FArticleRecord& Article)
{
	TArray<FComponentDescriptor> Descriptors;
	for (const NexaDomain::FComponentRecord& Component : Article.Components)
	{
		FComponentDescriptor Descriptor;
		Descriptor.Name = Component.Name;
		Descriptor.Material = Component.Material;
		Descriptor.RadiusM = Component.Radius;
		Descriptor.HeightM = Component.Height;
		Descriptor.CenterZM = Component.BaseZ + Component.Height * 0.5;
		Descriptors.Add(MoveTemp(Descriptor));
	}
	return Descriptors;
}

FArticleBounds ComputeArticleBounds(
	const NexaDomain::FArticleRecord& Article)
{
	FArticleBounds Bounds;
	for (const NexaDomain::FComponentRecord& Component : Article.Components)
	{
		Bounds.MaxRadiusM = FMath::Max(Bounds.MaxRadiusM, Component.Radius);
		Bounds.TopZM = FMath::Max(Bounds.TopZM,
		                          Component.BaseZ + Component.Height);
	}
	Bounds.MaxRadiusM = FMath::Max(Bounds.MaxRadiusM,
	                               Article.SupportRadius);
	return Bounds;
}

FOverlayModel BuildOverlayModel(const NexaDomain::FArticleRecord& Article,
                                const NexaDomain::FScenarioRecord& Scenario,
                                double T)
{
	FOverlayModel Overlay;
	Overlay.ScenarioId = Scenario.Id;
	Overlay.T = FMath::IsFinite(T) ? FMath::Clamp(T, 0.0, 1.0) : 0.0;
	Overlay.SupportRadiusM = Article.SupportRadius;

	// ARTICLE-ONLY centre of mass (F-COM over the component cylinders)
	double TotalMass = 0.0;
	double MomentX = 0.0, MomentY = 0.0, MomentZ = 0.0;
	for (const NexaDomain::FComponentRecord& Component : Article.Components)
	{
		const double MassKg = Component.Density * UE_DOUBLE_PI
			* Component.Radius * Component.Radius * Component.Height;
		TotalMass += MassKg;
		MomentX += MassKg * Component.AxisX;
		MomentY += MassKg * Component.AxisY;
		MomentZ += MassKg * (Component.BaseZ + Component.Height * 0.5);
	}
	if (TotalMass > 0.0)
	{
		Overlay.ArticleComM = FVector(MomentX / TotalMass,
		                              MomentY / TotalMass,
		                              MomentZ / TotalMass);
	}

	// ARTICLE+PERSON combined COM: the person proxy sits at the DECLARED
	// offset along the lean direction, at the seat-top plane
	const FVector PersonM(Scenario.PersonOffset * Scenario.DirX,
	                      Scenario.PersonOffset * Scenario.DirY,
	                      Article.SeatTopZ);
	const double Combined = TotalMass + Article.PersonMass;
	if (Combined > 0.0)
	{
		Overlay.CombinedComM =
			(Overlay.ArticleComM * TotalMass
			 + PersonM * Article.PersonMass) / Combined;
	}

	// force arrow: applied AT the person offset along the lean direction,
	// at the declared force height. Length is STRICTLY proportional to the
	// applied load (eighth review: a minimum length made a nonzero arrow
	// appear at zero load, contradicting "length encodes applied load").
	// At zero load the arrow has zero length and must not be drawn.
	Overlay.AppliedForceN = Overlay.T * Scenario.HorizontalForce;
	const double ArrowLengthM =
		ArrowMetresPerNewton * Overlay.AppliedForceN;
	Overlay.ArrowLengthM = ArrowLengthM;
	Overlay.bDrawForceArrow = ArrowLengthM > 0.0;
	const FVector Tip(Scenario.PersonOffset * Scenario.DirX,
	                  Scenario.PersonOffset * Scenario.DirY,
	                  Scenario.ForceHeight);
	const FVector Direction(Scenario.DirX, Scenario.DirY, 0.0);
	Overlay.ForceEndM = Tip;
	Overlay.ForceStartM = Tip - Direction * ArrowLengthM;

	Overlay.MarginNm =
		NexaDomain::ComputeMarginAtT(Article, Scenario, Overlay.T);
	return Overlay;
}

} // namespace NexaProjection
