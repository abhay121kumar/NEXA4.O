#include "Domain/MarginProjector.h"

#include <limits>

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
	if (!FMath::IsFinite(T))
	{
		// propagates into DISAGREEMENT downstream — never a verdict
		return std::numeric_limits<double>::quiet_NaN();
	}
	const double Clamped = FMath::Clamp(T, 0.0, 1.0);
	const double Overturning =
		(Clamped * Scenario.HorizontalForce) * Scenario.ForceHeight;
	return ComputeRestoringNm(Article, Scenario) - Overturning;
}

namespace
{
	// the production honesty gate (L1 review defect 1): the recorded
	// verdict is NEVER trusted — it must re-derive from BOTH the projected
	// margin and the anchor margin through the frozen threshold, the two
	// margins must agree within the frozen tolerance, identities must
	// match, and every input must be finite. Anything else: DISAGREEMENT.
	FProjectionCheck MakeCheck(const FString& ScenarioId,
	                           const FString& AnchorId, double Projected,
	                           double Anchor, EVerdict RecordedVerdict,
	                           double ThresholdNm)
	{
		FProjectionCheck Check;
		Check.ProjectedMarginNm = Projected;
		Check.AnchorMarginNm = Anchor;
		Check.bAgrees = false;
		Check.DisplayVerdict = EVerdict::Disagreement;

		if (!ScenarioId.Equals(AnchorId, ESearchCase::CaseSensitive))
		{
			Check.Note = FString::Printf(
				TEXT("identity mismatch: scenario '%s' checked against "
				     "anchor '%s'"), *ScenarioId, *AnchorId);
			return Check;
		}
		if (!FMath::IsFinite(Projected) || !FMath::IsFinite(Anchor)
			|| !FMath::IsFinite(ThresholdNm))
		{
			Check.Note = TEXT("non-finite computational input");
			return Check;
		}
		if (!AgreesWithinTolerance(Projected, Anchor))
		{
			Check.Note = TEXT("projected margin disagrees with the frozen "
			                  "anchor beyond the frozen tolerance");
			return Check;
		}
		const EVerdict FromProjected =
			VerdictFromMargin(Projected, ThresholdNm);
		const EVerdict FromAnchor = VerdictFromMargin(Anchor, ThresholdNm);
		if (FromProjected != RecordedVerdict
			|| FromAnchor != RecordedVerdict)
		{
			Check.Note = TEXT("recorded verdict does not re-derive from the "
			                  "margins through the frozen threshold");
			return Check;
		}
		Check.bAgrees = true;
		Check.DisplayVerdict = RecordedVerdict;
		return Check;
	}
}

FProjectionCheck CheckBaselineAtFullLoad(const FArticleRecord& Baseline,
                                         const FScenarioRecord& Scenario,
                                         const FScenarioAnchor& Anchor,
                                         double ThresholdNm)
{
	return MakeCheck(Scenario.Id, Anchor.Id,
	                 ComputeMarginAtT(Baseline, Scenario, 1.0),
	                 Anchor.MarginNm, Anchor.Verdict, ThresholdNm);
}

FProjectionCheck CheckProposalAtFullLoad(const FProposalRecord& Proposal,
                                         const FScenarioRecord& Scenario,
                                         const FProposalMarginAnchor& Anchor,
                                         double ThresholdNm)
{
	return MakeCheck(Scenario.Id, Anchor.ScenarioId,
	                 ComputeMarginAtT(Proposal.Article, Scenario, 1.0),
	                 Anchor.AfterNm, Anchor.VerdictAfter, ThresholdNm);
}

double DeriveThresholdClearanceNm(double AnchorMarginNm, double ThresholdNm)
{
	return AnchorMarginNm - ThresholdNm;
}

} // namespace NexaDomain
