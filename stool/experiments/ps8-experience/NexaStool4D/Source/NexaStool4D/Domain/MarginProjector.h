// L1 Domain — synchronous margin(t) projection + agreement checking.
//
// margin(t) applies F-TIP-MARGIN with the horizontal force scaled by the
// normalized scenario progression t in [0,1] (a visualization convention,
// not dynamics): margin(t) = restoring − (t·F_h)·h_F. Component masses are
// recomputed from the article's own verified definition (F-VOL-CYL +
// F-MASS), so the projector never trusts a number it cannot rederive.
//
// PROJECTION ONLY: at t=1 the projected value must agree with its frozen
// anchor — baseline scenarios against STABILITY-STATE-v1.3, proposal
// scenarios against PROPOSAL-STATE-v1.3 before_after (split anchors, design
// v1.1 Rev A) — under the FULL frozen tolerance
//   |a−b| <= max(1e-12, 1e-9·max(|a|,|b|)).
// Disagreement surfaces as EVerdict::Disagreement; the frozen value is
// shown, the projected value flagged, never averaged, never hidden.
//
// Threshold clearance is DERIVED here (anchor margin minus contract
// threshold) — no clearance field exists anywhere in the records.

#pragma once

#include "CoreMinimal.h"
#include "Domain/StoolRecords.h"

namespace NexaDomain
{
	// the frozen numeric tolerance (contract independent_verification)
	inline bool AgreesWithinTolerance(double A, double B)
	{
		return FMath::Abs(A - B)
			<= FMath::Max(1e-12,
			              1e-9 * FMath::Max(FMath::Abs(A), FMath::Abs(B)));
	}

	// total article mass (components + nothing else), from the definition
	double ComputeArticleMassKg(const FArticleRecord& Article);

	// net restoring moment about the tipping edge for one scenario
	double ComputeRestoringNm(const FArticleRecord& Article,
	                          const FScenarioRecord& Scenario);

	// margin at normalized progression t in [0,1] (t clamped)
	double ComputeMarginAtT(const FArticleRecord& Article,
	                        const FScenarioRecord& Scenario, double T);

	struct FProjectionCheck
	{
		double ProjectedMarginNm = 0.0;
		double AnchorMarginNm = 0.0;
		bool bAgrees = false;
		// the verdict the experience may show. It is NEVER copied from the
		// anchor (L1 review defect 1): the check re-derives the verdict from
		// the projected margin AND from the anchor margin through the frozen
		// threshold, and requires both to equal the recorded verdict —
		// anything else is DISAGREEMENT. Identity is enforced inside the
		// check (scenario id must equal anchor id), and any non-finite
		// input is DISAGREEMENT.
		EVerdict DisplayVerdict = EVerdict::Disagreement;
		FString Note; // named reason when DisplayVerdict is DISAGREEMENT
	};

	// baseline t=1 against the PS5 anchor, under the frozen threshold
	FProjectionCheck CheckBaselineAtFullLoad(
		const FArticleRecord& Baseline, const FScenarioRecord& Scenario,
		const FScenarioAnchor& Anchor, double ThresholdNm);

	// proposal t=1 against the PS7 before_after anchor
	FProjectionCheck CheckProposalAtFullLoad(
		const FProposalRecord& Proposal, const FScenarioRecord& Scenario,
		const FProposalMarginAnchor& Anchor, double ThresholdNm);

	// runtime-DERIVED threshold clearance (never read from any file):
	// anchor margin minus the contract threshold
	double DeriveThresholdClearanceNm(double AnchorMarginNm,
	                                  double ThresholdNm);
}
