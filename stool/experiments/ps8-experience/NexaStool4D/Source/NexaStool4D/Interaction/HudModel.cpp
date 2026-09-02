#include "Interaction/HudModel.h"

#include "Domain/MarginProjector.h"

namespace NexaInteraction
{

using namespace NexaDomain;

FHudModel BuildRefusalHud(const FString& Reason)
{
	FHudModel Model;
	Model.bRedBanner = true;
	Model.BannerText = FString::Printf(
		TEXT("CUSTODY REFUSAL — NO SCENE: %s"), *Reason);
	return Model;
}

namespace
{
	const FScenarioRecord* FindScenarioById(const FArticleRecord& Article,
	                                        const FString& Id)
	{
		for (const FScenarioRecord& Scenario : Article.Scenarios)
		{
			if (Scenario.Id == Id)
			{
				return &Scenario;
			}
		}
		return nullptr;
	}

	const FComponentRecord* FindComponentByName(
		const FArticleRecord& Article, const FString& Name)
	{
		for (const FComponentRecord& Component : Article.Components)
		{
			if (Component.Name == Name)
			{
				return &Component;
			}
		}
		return nullptr;
	}
}

TArray<FString> BuildHudHeaderLines(const FEvidencePackage& Package,
                                    bool bProposal, double T)
{
	TArray<FString> Lines;
	const bool bHasProposal = Package.Proposals.Num() > 0;
	const FProposalRecord* Proposal =
		(bProposal && bHasProposal) ? &Package.Proposals[0] : nullptr;
	const FArticleRecord& Article =
		Proposal ? Proposal->Article : Package.Baseline;
	const double Clamped =
		FMath::IsFinite(T) ? FMath::Clamp(T, 0.0, 1.0) : 0.0;

	Lines.Add(TEXT("NEXA PS8 — 4D stool experience (authored "
	               "benchmark projection)"));
	Lines.Add(Proposal
		? FString::Printf(TEXT("VIEW: %s (base radius %.6f m) — status "
		                       "PROPOSAL, not accepted; acceptance is a "
		                       "recorded human judgment (PS9)"),
		                  *Proposal->Id, Proposal->DerivedValue)
		: FString::Printf(TEXT("VIEW: BASELINE article v%s"),
		                  *Article.ArticleVersion));
	Lines.Add(FString::Printf(
		TEXT("scenario time t = %.2f | drag mouse orbit, A/D/W/S orbit, "
		     "wheel zoom, F reframe, Space play/pause, R replay, arrows "
		     "scrub, Tab switch, click select, E explanation | P person, "
		     "O activity, H hide person, G hide rose"), Clamped));
	return Lines;
}

FHudModel BuildHudModel(const FEvidencePackage& Package, bool bProposal,
                        double T, bool bIncludeHeader)
{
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

	if (bIncludeHeader)
	{
		Model.Lines.Append(BuildHudHeaderLines(Package, bProposal, T));
	}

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
				Model.Lines.Add(FString::Printf(
					TEXT("  %s — %s | frozen anchor %.9f N*m; projected "
					     "(flagged) %.9f N*m"),
					VerdictText(EVerdict::Disagreement), *Check.Note,
					Check.AnchorMarginNm, Check.ProjectedMarginNm));
			}
		}
	}

	// SYNCHRONIZED baseline/proposal comparison at the same t
	if (bHasProposal)
	{
		const FProposalRecord& Compare = Package.Proposals[0];
		// precise naming (eighth review): this is a synchronized NUMERICAL
		// comparison with a time-preserving geometry switch (Tab), NOT a
		// side-by-side visual comparison
		Model.Lines.Add(FString::Printf(
			TEXT("SYNCHRONIZED NUMERICAL COMPARISON at t = %.2f (same load "
			     "state, both articles; Tab switches the displayed geometry "
			     "without losing t — not a side-by-side visual view):"),
			Clamped));
		for (const FScenarioRecord& Scenario : Package.Baseline.Scenarios)
		{
			const FScenarioRecord* Twin =
				FindScenarioById(Compare.Article, Scenario.Id);
			if (Twin)
			{
				Model.Lines.Add(FString::Printf(
					TEXT("  %s: baseline %.3f N*m | %s %.3f N*m"),
					*Scenario.Id,
					ComputeMarginAtT(Package.Baseline, Scenario, Clamped),
					*Compare.Id,
					ComputeMarginAtT(Compare.Article, *Twin, Clamped)));
			}
		}
	}

	if (bProposal)
	{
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

	// overlay LEGEND: visual encodings, never evidence
	Model.Lines.Add(TEXT("LEGEND: colors/materials are presentation "
	                     "encodings, not physical evidence | green arrow = "
	                     "S2-EDGE-LEAN-STRONG-PUSH load at the DECLARED "
	                     "person offset | cyan = ARTICLE-ONLY COM | "
	                     "magenta = ARTICLE+PERSON COM | yellow ring = "
	                     "stability boundary"));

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

TArray<FString> BuildSubjectPanel(const FEvidencePackage& Package,
                                  bool bProposal, const FString& SubjectId)
{
	TArray<FString> Lines;
	if (SubjectId.StartsWith(TEXT("presentation_only."),
	                         ESearchCase::CaseSensitive))
	{
		Lines.Add(FString::Printf(
			TEXT("SELECTED: %s — REFERENCE-INSPIRED PRESENTATION ONLY"),
			*SubjectId));
		Lines.Add(TEXT("  no declared dimensions, mass or physics standing; "
		               "excluded from every stability calculation"));
		Lines.Add(TEXT("  purpose: improve visual communication while the "
		               "verified base/column/seat remain the only article "
		               "evidence"));
		return Lines;
	}
	const FArticleRecord& Article =
		(bProposal && Package.Proposals.Num() > 0)
		? Package.Proposals[0].Article : Package.Baseline;
	const FComponentRecord* Component =
		FindComponentByName(Article, SubjectId);
	if (SubjectId == TEXT("floor_contact_plane"))
	{
		Lines.Add(TEXT("SELECTED: floor/contact plane — part of the frozen "
		               "article boundary (flat, level; declared "
		               "assumption)"));
		Lines.Add(FString::Printf(
			TEXT("  source: definition %s…"),
			*Article.DefinitionSha256.Left(12)));
		return Lines;
	}
	if (!Component)
	{
		Lines.Add(FString::Printf(
			TEXT("SELECTED: '%s' — not a stable identity of the frozen "
			     "package (selection refused)"), *SubjectId));
		return Lines;
	}
	const double Volume = UE_DOUBLE_PI * Component->Radius
		* Component->Radius * Component->Height;
	const double Mass = Component->Density * Volume;
	Lines.Add(FString::Printf(TEXT("SELECTED: component '%s' (stable "
	                               "identity)"), *Component->Name));
	Lines.Add(FString::Printf(
		TEXT("  declared: radius %.4f m, height %.4f m, base_z %.4f m, "
		     "material %s (density %.1f kg/m^3)"),
		Component->Radius, Component->Height, Component->BaseZ,
		*Component->Material, Component->Density));
	Lines.Add(FString::Printf(
		TEXT("  derived: volume = pi*r^2*h = %.9f m^3 [F-VOL-CYL]"),
		Volume));
	Lines.Add(FString::Printf(
		TEXT("  derived: mass = rho*V = %.6f kg [F-MASS]"), Mass));
	Lines.Add(FString::Printf(
		TEXT("  source: definition %s… (sha %s…) | masses anchored by "
		     "MASS-PROPERTIES %s…"),
		*Article.ArticleVersion, *Article.DefinitionSha256.Left(12),
		*Package.MassPropertiesSha256.Left(12)));
	return Lines;
}

TArray<FString> BuildExplanationPanel(const FEvidencePackage& Package,
                                      bool bProposal,
                                      const FString& ScenarioId)
{
	TArray<FString> Lines;
	const FArticleRecord& Article =
		(bProposal && Package.Proposals.Num() > 0)
		? Package.Proposals[0].Article : Package.Baseline;
	const FScenarioRecord* Scenario =
		FindScenarioById(Article, ScenarioId);
	if (!Scenario)
	{
		Lines.Add(TEXT("EXPLANATION: unknown scenario"));
		return Lines;
	}
	Lines.Add(FString::Printf(
		TEXT("EXPLANATION — %s on %s (every value recomputed live from "
		     "the verified records):"), *ScenarioId,
		bProposal ? TEXT("PROPOSAL") : TEXT("BASELINE")));
	double Restoring = 0.0;
	for (const FComponentRecord& Component : Article.Components)
	{
		const double Volume = UE_DOUBLE_PI * Component.Radius
			* Component.Radius * Component.Height;
		const double Mass = Component.Density * Volume;
		const double Projection = Component.AxisX * Scenario->DirX
			+ Component.AxisY * Scenario->DirY;
		const double Term = Mass * Article.Gravity
			* (Article.SupportRadius - Projection);
		Restoring += Term;
		Lines.Add(FString::Printf(
			TEXT("  %s: V=pi*r^2*h=%.9f m^3 [F-VOL-CYL] -> m=rho*V=%.6f "
			     "kg [F-MASS] -> term m*g*(R-s)=%.6f N*m (s=%.4f m, "
			     "lean-direction projection)"),
			*Component.Name, Volume, Mass, Term, Projection));
	}
	const double PersonTerm = Article.PersonMass * Article.Gravity
		* (Article.SupportRadius - Scenario->PersonOffset);
	Restoring += PersonTerm;
	Lines.Add(FString::Printf(
		TEXT("  person proxy: m=%.1f kg at declared offset %.2f m -> term "
		     "m*g*(R-offset)=%.6f N*m"),
		Article.PersonMass, Scenario->PersonOffset, PersonTerm));
	const double Overturning =
		Scenario->HorizontalForce * Scenario->ForceHeight;
	const double Margin = Restoring - Overturning;
	Lines.Add(FString::Printf(
		TEXT("  restoring = sum of terms = %.6f N*m [F-TIP-MARGIN]"),
		Restoring));
	Lines.Add(FString::Printf(
		TEXT("  overturning = F*h = %.1f N * %.2f m = %.6f N*m "
		     "[F-TIP-MARGIN]"),
		Scenario->HorizontalForce, Scenario->ForceHeight, Overturning));
	Lines.Add(FString::Printf(
		TEXT("  margin = restoring - overturning = %.6f N*m"), Margin));
	Lines.Add(FString::Printf(
		TEXT("  verdict = %s [F-STABILITY-VERDICT, threshold %.1f N*m from "
		     "contract %s…]"),
		VerdictText(VerdictFromMargin(Margin, Package.MarginThresholdNm)),
		Package.MarginThresholdNm, *Package.ContractSha256.Left(12)));
	Lines.Add(FString::Printf(
		TEXT("  evidence: definition %s… | stability %s… | conditional on "
		     "the declared no-sliding assumption (mu MISSING)"),
		*Article.DefinitionSha256.Left(12),
		*Package.StabilitySha256.Left(12)));
	return Lines;
}

TArray<FString> BuildOccupantPanel(
	const FNexaOccupantSnapshot& Snapshot,
	const NexaOccupant::FWorkContext& Context,
	const NexaOccupant::FAnthropometryDataset& Dataset,
	const NexaMotion::FSweepResult& Sweep)
{
	TArray<FString> Lines;

	// ---- the person -------------------------------------------------
	if (!Snapshot.bOccupantAvailable)
	{
		Lines.Add(TEXT("NOBODY IS SITTING ON IT"));
		Lines.Add(FString::Printf(TEXT("  %s"),
		                          *Snapshot.UnavailableReason));
		Lines.Add(TEXT("  Nothing below can be said without a person: the"));
		Lines.Add(TEXT("  load cases are DERIVED from who sits here, not"));
		Lines.Add(TEXT("  typed in. No person, no load cases."));
		return Lines;
	}

	Lines.Add(FString::Printf(TEXT("WHO IS SITTING: %s"),
	                          *Snapshot.Person.HumanLabel));
	Lines.Add(FString::Printf(
		TEXT("  %.0f cm tall, %.0f kg  -  %s"),
		Snapshot.Body.StatureM * 100.0, Snapshot.Body.WeightKg,
		NexaOccupant::PostureHumanText(Snapshot.Posture.Posture)));
	Lines.Add(FString::Printf(TEXT("  body dimensions: %s"),
	                          *Dataset.DatasetId));
	Lines.Add(FString::Printf(TEXT("  %s"), *Dataset.PopulationCaveat));
	Lines.Add(TEXT(""));

	// ---- what that means, in words ----------------------------------
	Lines.Add(TEXT("WHAT THAT MEANS FOR HER"));
	for (const FString& Line : Snapshot.Fit.HumanLines)
	{
		Lines.Add(FString::Printf(TEXT("  %s"), *Line));
	}
	if (Snapshot.Pressure.bComputed)
	{
		Lines.Add(FString::Printf(
			TEXT("  Seat pressure under her: %.1f kPa average over "
			     "%.0f cm2."),
			Snapshot.Pressure.MeanPressureKPa,
			Snapshot.Pressure.ContactAreaM2 * 10000.0));
		Lines.Add(TEXT("  (no comfort judgement is made from this number)"));
	}
	else if (Snapshot.Pressure.Limitations.Num() > 0)
	{
		Lines.Add(FString::Printf(TEXT("  %s"),
		                          *Snapshot.Pressure.Limitations[0]));
	}
	Lines.Add(TEXT(""));

	// ---- which activity decides each part ---------------------------
	Lines.Add(TEXT("WHICH ACTIVITY DECIDES EACH PART"));
	for (const NexaLoadCases::FGoverningResult& Result : Snapshot.Governing)
	{
		if (!Result.bResolved)
		{
			Lines.Add(FString::Printf(
				TEXT("  %s: nothing decides it yet"), *Result.ComponentName));
			continue;
		}
		Lines.Add(FString::Printf(TEXT("  %s  <-  %s"),
		                          *Result.ComponentName,
		                          *Result.GoverningHumanText));
		Lines.Add(FString::Printf(
			TEXT("     %s; %.0f%% worse than the next activity"),
			*Result.DemandMeaning, Result.MarginOverRunnerUpPct));
	}
	Lines.Add(FString::Printf(
		TEXT("  (%d activities worked out, %d left as open questions)"),
		Snapshot.DerivedCaseCount, Snapshot.RefusedCaseCount));
	Lines.Add(TEXT(""));

	// ---- where it is weakest ----------------------------------------
	Lines.Add(TEXT("WHERE IT IS WEAKEST"));
	if (!Snapshot.Field.bComputed)
	{
		Lines.Add(FString::Printf(TEXT("  %s"),
		                          *Snapshot.Field.RefusalReason));
	}
	else
	{
		for (const FString& Line : Snapshot.Field.HumanLines)
		{
			Lines.Add(FString::Printf(TEXT("  %s"), *Line));
		}
		// This panel does NOT follow the scrub bar. It answers the worst
		// case, at the full declared push, for whoever is currently sitting
		// there - which is why scrubbing the load does not change it. Said
		// plainly, because a number that looks live but is not is worse
		// than one that is honestly static.
		Lines.Add(TEXT("  (worst case at FULL declared load - this does not "
		               "follow the scrub bar)"));
	}
	Lines.Add(TEXT(""));

	// ---- across the whole height range ------------------------------
	Lines.Add(TEXT("ACROSS THE WHOLE HEIGHT RANGE"));
	if (!Sweep.bComputed)
	{
		Lines.Add(FString::Printf(TEXT("  %s"), *Sweep.RefusalReason));
	}
	else
	{
		for (const FString& Line : Sweep.HumanLines)
		{
			Lines.Add(FString::Printf(TEXT("  %s"), *Line));
		}
		for (const NexaMotion::FPassBand& Band : Sweep.PassBands)
		{
			Lines.Add(FString::Printf(TEXT("  %s"), *Band.HumanLine));
		}
		for (const NexaMotion::FTravelConflict& Conflict : Sweep.Conflicts)
		{
			Lines.Add(FString::Printf(TEXT("  %s"), *Conflict.HumanLine));
		}
	}
	Lines.Add(TEXT(""));

	// ---- what is DECLARED rather than verified ----------------------
	Lines.Add(TEXT("DECLARED, NOT VERIFIED"));
	if (Context.bDeclared)
	{
		Lines.Add(FString::Printf(
			TEXT("  bench %.0f mm high, work %.0f mm away"),
			Context.BenchHeightM * 1000.0,
			Context.WorkDistanceM * 1000.0));
	}
	else
	{
		Lines.Add(TEXT("  nothing about the workstation has been declared"));
	}
	if (Context.bFootringDeclared)
	{
		Lines.Add(FString::Printf(
			TEXT("  footring %.0f mm high, %.0f mm radius (dashed on screen)"),
			Context.FootringHeightM * 1000.0,
			Context.FootringRadiusM * 1000.0));
	}
	Lines.Add(TEXT(""));

	// ---- the open questions -----------------------------------------
	TArray<FString> Open;
	Open.Append(Snapshot.Fit.OpenQuestions);
	Open.Append(Snapshot.Field.OpenQuestions);
	Open.Append(Sweep.OpenQuestions);
	if (Open.Num() > 0)
	{
		Lines.Add(TEXT("STILL UNANSWERED"));
		for (const FString& Line : Open)
		{
			Lines.Add(FString::Printf(TEXT("  - %s"), *Line));
		}
	}
	return Lines;
}

} // namespace NexaInteraction
