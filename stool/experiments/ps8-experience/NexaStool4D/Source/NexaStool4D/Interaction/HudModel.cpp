#include "Interaction/HudModel.h"

#include "Domain/MarginProjector.h"

namespace NexaInteraction
{

FHudModel BuildRefusalHud(const FString& Reason)
{
	FHudModel Model;
	Model.bRedBanner = true;
	Model.BannerText = FString::Printf(
		TEXT("CUSTODY REFUSAL — NO SCENE: %s"), *Reason);
	return Model;
}

FHudModel BuildHudModel(const NexaDomain::FEvidencePackage& Package,
                        bool bProposal, double T)
{
	using namespace NexaDomain;
	FHudModel Model;
	const bool bHasProposal = Package.Proposals.Num() > 0;
	if (bProposal && !bHasProposal)
	{
		return BuildRefusalHud(TEXT("no proposal exists in the package"));
	}
	const FProposalRecord* Proposal =
		bProposal ? &Package.Proposals[0] : nullptr;
	const FArticleRecord& Article =
		bProposal ? Proposal->Article : Package.Baseline;
	const double Clamped =
		FMath::IsFinite(T) ? FMath::Clamp(T, 0.0, 1.0) : 0.0;

	Model.Lines.Add(TEXT("NEXA PS8 — 4D stool experience (authored "
	                     "benchmark projection)"));
	Model.Lines.Add(bProposal
		? FString::Printf(TEXT("VIEW: %s (base radius %.6f m) — status "
		                       "PROPOSAL, not accepted; acceptance is a "
		                       "recorded human judgment (PS9)"),
		                  *Proposal->Id, Proposal->DerivedValue)
		: FString::Printf(TEXT("VIEW: BASELINE article v%s"),
		                  *Article.ArticleVersion));
	Model.Lines.Add(FString::Printf(TEXT("scenario time t = %.2f "
	                                     "(quasi-static progression, not "
	                                     "dynamics)"), Clamped));

	for (const FScenarioRecord& Scenario : Article.Scenarios)
	{
		const double MarginNow =
			ComputeMarginAtT(Article, Scenario, Clamped);
		Model.Lines.Add(FString::Printf(
			TEXT("%s: applied %.1f N of %.1f N | margin(t) = %.3f N*m"),
			*Scenario.Id, Clamped * Scenario.HorizontalForce,
			Scenario.HorizontalForce, MarginNow));

		if (Clamped >= 1.0)
		{
			FProjectionCheck Check;
			if (bProposal)
			{
				const FProposalMarginAnchor* Anchor = nullptr;
				for (const FProposalMarginAnchor& Candidate :
				     Proposal->MarginAnchors)
				{
					if (Candidate.ScenarioId == Scenario.Id)
					{
						Anchor = &Candidate;
					}
				}
				Check = CheckProposalAtFullLoad(
					*Proposal, Scenario, *Anchor,
					Package.MarginThresholdNm);
				if (Check.bAgrees)
				{
					Model.Lines.Add(FString::Printf(
						TEXT("  before %.3f -> after %.3f N*m | verdict: "
						     "%s"),
						Anchor->BeforeNm, Anchor->AfterNm,
						VerdictText(Check.DisplayVerdict)));
				}
			}
			else
			{
				const FScenarioAnchor* Anchor = nullptr;
				for (const FScenarioAnchor& Candidate :
				     Package.StabilityAnchors)
				{
					if (Candidate.Id == Scenario.Id)
					{
						Anchor = &Candidate;
					}
				}
				Check = CheckBaselineAtFullLoad(
					Article, Scenario, *Anchor,
					Package.MarginThresholdNm);
				if (Check.bAgrees)
				{
					Model.Lines.Add(FString::Printf(
						TEXT("  verdict: %s (frozen margin %.6f N*m; "
						     "sensitivity %.6f N*m/m with masses held "
						     "constant)"),
						VerdictText(Check.DisplayVerdict),
						Anchor->MarginNm,
						Anchor->PartialSensitivityRadius));
				}
			}
			if (!Check.bAgrees)
			{
				// never averaged, never hidden: the frozen value shown,
				// the projected value flagged
				Model.Lines.Add(FString::Printf(
					TEXT("  %s — %s | frozen anchor %.9f N*m; projected "
					     "(flagged) %.9f N*m"),
					VerdictText(EVerdict::Disagreement), *Check.Note,
					Check.AnchorMarginNm, Check.ProjectedMarginNm));
			}
		}
	}

	if (bProposal)
	{
		// derived at runtime — no clearance field exists anywhere
		for (const FProposalMarginAnchor& Anchor : Proposal->MarginAnchors)
		{
			if (Anchor.VerdictBefore
				== EVerdict::BoundedScenarioNotSatisfied)
			{
				Model.Lines.Add(FString::Printf(
					TEXT("threshold clearance (derived): %+.6f N*m over "
					     "the declared %.1f N*m — applies only under exact "
					     "authored benchmark assumptions. Not robustness. "
					     "Not safety. Not certification."),
					DeriveThresholdClearanceNm(Anchor.AfterNm,
					                           Package.MarginThresholdNm),
					Package.MarginThresholdNm));
			}
		}
		for (const FAdverseConsequence& Adverse :
		     Proposal->AdverseConsequences)
		{
			Model.Lines.Add(FString::Printf(
				TEXT("ADVERSE: %s %.4f -> %.4f (%s)"), *Adverse.Metric,
				Adverse.Before, Adverse.After, *Adverse.Meaning));
		}
	}

	// always-visible honesty block
	if (Article.bFrictionMissing)
	{
		Model.Lines.Add(FString::Printf(
			TEXT("%s: mu MISSING — sliding sufficiency remains "
			     "undetermined; every tipping verdict is conditional on "
			     "the declared no-sliding assumption"),
			VerdictText(EVerdict::InformationRequest)));
	}
	for (const FNonPromotableDirection& Direction :
	     Package.NonPromotableDirections)
	{
		Model.Lines.Add(FString::Printf(
			TEXT("%s(%s): %s x%.6f is a computed sensitivity direction "
			     "with no declared physical means — it can never become a "
			     "proposal in this slice"),
			VerdictText(EVerdict::Hold), *Direction.Reason,
			*Direction.Variable, Direction.DerivedValue));
	}
	Model.Lines.Add(FString::Printf(
		TEXT("verdict source: frozen artifacts STABILITY %s… / PROPOSAL "
		     "%s… — never this visual layer"),
		*Package.StabilitySha256.Left(12),
		*Package.ProposalStateSha256.Left(12)));
	Model.Lines.Add(TEXT("boundary: authored benchmark model — physics is "
	                     "a deterministic oracle inside the declared "
	                     "assumptions, not real-world ground truth"));
	return Model;
}

} // namespace NexaInteraction
