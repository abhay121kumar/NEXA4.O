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

FOverlayModel BuildOverlayModel(const NexaDomain::FArticleRecord& Article,
                                const NexaDomain::FScenarioRecord& Scenario,
                                double T)
{
	FOverlayModel Overlay;
	Overlay.ScenarioId = Scenario.Id;
	Overlay.T = FMath::IsFinite(T) ? FMath::Clamp(T, 0.0, 1.0) : 0.0;
	Overlay.SupportRadiusM = Article.SupportRadius;

	// article centre of mass from the verified records (F-COM over the
	// component cylinders; axes are on the column axis so x=y=0 here)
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
		Overlay.ComM = FVector(MomentX / TotalMass, MomentY / TotalMass,
		                       MomentZ / TotalMass);
	}

	// force arrow: applied at the declared force height, along the lean
	// direction, with a length proportional to the applied load
	Overlay.AppliedForceN = Overlay.T * Scenario.HorizontalForce;
	const double ArrowLengthM = 0.002 * Overlay.AppliedForceN; // 2 mm per N
	const FVector Tip(0.0, 0.0, Scenario.ForceHeight);
	const FVector Direction(Scenario.DirX, Scenario.DirY, 0.0);
	Overlay.ForceEndM = Tip;
	Overlay.ForceStartM = Tip - Direction * ArrowLengthM;

	Overlay.MarginNm =
		NexaDomain::ComputeMarginAtT(Article, Scenario, Overlay.T);
	return Overlay;
}

} // namespace NexaProjection
