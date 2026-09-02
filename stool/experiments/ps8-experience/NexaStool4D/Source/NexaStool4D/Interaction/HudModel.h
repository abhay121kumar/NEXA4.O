// L3 Interaction — the pure HUD model (no UObject, headless-testable). v1.1
//
// Every string the screen shows is composed HERE, from the verified
// package, through the canonical verdict map — the drawing layer renders
// these lines verbatim and can add nothing.
//
// v1.1 (seventh review) additions:
//   - overlay LEGEND: colors are presentation encodings, never evidence;
//     the arrow follows the named scenario at the DECLARED person offset;
//     cyan = ARTICLE-ONLY COM, magenta = ARTICLE+PERSON COM;
//   - SYNCHRONIZED baseline/proposal comparison at the same t;
//   - subject panel (click selection): identity -> geometry -> derived
//     values -> formula -> source artifact and hash;
//   - explanation drill-down: the COMPLETE formula chain (volume -> mass ->
//     moment terms -> restoring -> overturning -> margin -> threshold ->
//     verdict), every value recomputed live from the verified records.

#pragma once

#include "CoreMinimal.h"
#include "Domain/StoolRecords.h"
#include "Motion/TravelSweep.h"
#include "Occupant/OccupantPosture.h"
#include "Occupant/OccupantSnapshot.h"

namespace NexaInteraction
{
	struct FHudModel
	{
		bool bRedBanner = false;
		FString BannerText;
		TArray<FString> Lines;
	};

	FHudModel BuildRefusalHud(const FString& Reason);

	// The three identity/controls lines that belong at the very top of the
	// screen. Split out so the controller can put them above the plain
	// language panel and the technical evidence block below it.
	TArray<FString> BuildHudHeaderLines(
		const NexaDomain::FEvidencePackage& Package, bool bProposal,
		double T);

	// bIncludeHeader=false omits the three header lines, for when the
	// caller has already placed them itself.
	FHudModel BuildHudModel(const NexaDomain::FEvidencePackage& Package,
	                        bool bProposal, double T,
	                        bool bIncludeHeader = true);

	// click-selection drill: stable identity -> values -> formula -> source
	TArray<FString> BuildSubjectPanel(
		const NexaDomain::FEvidencePackage& Package, bool bProposal,
		const FString& SubjectId);

	// full-chain explanation for the overlay scenario of the current view
	TArray<FString> BuildExplanationPanel(
		const NexaDomain::FEvidencePackage& Package, bool bProposal,
		const FString& ScenarioId);

	// L4-L7 panel. Deliberately written in plain language: the person using
	// this is not an engineer, so the screen says "her feet are 41 mm short"
	// and never "load case PERCH_FRONT_EDGE/female-p5". The identifiers go
	// to the run log, not to the screen.
	TArray<FString> BuildOccupantPanel(
		const FNexaOccupantSnapshot& Snapshot,
		const NexaOccupant::FWorkContext& Context,
		const NexaOccupant::FAnthropometryDataset& Dataset,
		const NexaMotion::FSweepResult& Sweep);
}
