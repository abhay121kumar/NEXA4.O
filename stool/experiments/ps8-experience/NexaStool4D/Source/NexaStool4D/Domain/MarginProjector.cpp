#include "Domain/MarginProjector.h"

namespace NexaDomain
{

double ComputeArticleMassKg(const FArticleRecord& Article)
{
	double Total = 0.0;
	for (const FComponentRecord& Component : Article.Components)
	{
		// F-VOL-CYL + F-MASS over the verified definition values
		// UE_DOUBLE_PI, not the float-precision PI macro: the truncated
		// float constant shifts margins by ~2e-6 N*m, which the frozen
		// tolerance rightly refuses (caught by BaselineAgreementAtFullLoad)
		const double Volume = UE_DOUBLE_PI
			* Component.Radius * Component.Radius * Component.Height;
		Total += Component.Density * Volume;
	}
	return Total;
}

double ComputeRestoringNm(const FArticleRecord& Article,
                          const FScenarioRecord& Scenario)
{
	// F-TIP-MARGIN restoring term: sum of m_i·g·(R_support − s_i), where
	// s_i is each mass centre's projection on the lean direction, plus the
	// person proxy at the declared offset
	double Restoring = 0.0;
	for (const FComponentRecord& Component : Article.Components)
	{
		// UE_DOUBLE_PI, not the float-precision PI macro: the truncated
		// float constant shifts margins by ~2e-6 N*m, which the frozen
		// tolerance rightly refuses (caught by BaselineAgreementAtFullLoad)
		const double Volume = UE_DOUBLE_PI
			* Component.Radius * Component.Radius * Component.Height;
		const double MassKg = Component.Density * Volume;
		const double Projection = Component.AxisX * Scenario.DirX
			+ Component.AxisY * Scenario.DirY;
		Restoring += MassKg * Article.Gravity
			* (Article.SupportRadius - Projection);
	}
	Restoring += Article.PersonMass * Article.Gravity
		* (Article.SupportRadius - Scenario.PersonOffset);
	return Restoring;
}

double ComputeMarginAtT(const FArticleRecord& Article,
                        const FScenarioRecord& Scenario, double T)
{
	const double Clamped = FMath::Clamp(T, 0.0, 1.0);
	const double Overturning =
		(Clamped * Scenario.HorizontalForce) * Scenario.ForceHeight;
	return ComputeRestoringNm(Article, Scenario) - Overturning;
}

namespace
{
	FProjectionCheck MakeCheck(double Projected, double Anchor,
	                           EVerdict AnchorVerdict)
	{
		FProjectionCheck Check;
		Check.ProjectedMarginNm = Projected;
		Check.AnchorMarginNm = Anchor;
		Check.bAgrees = AgreesWithinTolerance(Projected, Anchor);
		Check.DisplayVerdict =
			Check.bAgrees ? AnchorVerdict : EVerdict::Disagreement;
		return Check;
	}
}

FProjectionCheck CheckBaselineAtFullLoad(const FArticleRecord& Baseline,
                                         const FScenarioRecord& Scenario,
                                         const FScenarioAnchor& Anchor)
{
	return MakeCheck(ComputeMarginAtT(Baseline, Scenario, 1.0),
	                 Anchor.MarginNm, Anchor.Verdict);
}

FProjectionCheck CheckProposalAtFullLoad(const FProposalRecord& Proposal,
                                         const FScenarioRecord& Scenario,
                                         const FProposalMarginAnchor& Anchor)
{
	return MakeCheck(ComputeMarginAtT(Proposal.Article, Scenario, 1.0),
	                 Anchor.AfterNm, Anchor.VerdictAfter);
}

double DeriveThresholdClearanceNm(double AnchorMarginNm, double ThresholdNm)
{
	return AnchorMarginNm - ThresholdNm;
}

} // namespace NexaDomain
