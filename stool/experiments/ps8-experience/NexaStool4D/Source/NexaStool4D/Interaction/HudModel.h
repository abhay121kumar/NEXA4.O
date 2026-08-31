// L3 Interaction — the pure HUD model (no UObject, headless-testable).
//
// Every string the screen shows is composed HERE, from the verified
// package, through the canonical verdict map — the drawing layer renders
// these lines verbatim and can add nothing. Duties (plan v0.2 Rev A):
//   - live margin(t) per scenario; at full load, the PRODUCTION agreement
//     check's verdict (or DISAGREEMENT with the frozen value shown);
//   - runtime-DERIVED threshold clearance, labelled as the numerical
//     guard it is — "Not robustness. Not safety. Not certification.";
//   - PS5 partial sensitivity, labelled "with masses held constant";
//   - "µ MISSING — sliding sufficiency remains undetermined
//     (INFORMATION_REQUEST)" always visible;
//   - the column-mass HOLD always visible;
//   - proposal adverse consequences; verdict source = artifact SHAs;
//   - the authored-model boundary line always visible.

#pragma once

#include "CoreMinimal.h"
#include "Domain/StoolRecords.h"

namespace NexaInteraction
{
	struct FHudModel
	{
		bool bRedBanner = false;
		FString BannerText;
		TArray<FString> Lines;
	};

	// the red custody banner: refusal reason, no scene
	FHudModel BuildRefusalHud(const FString& Reason);

	// the verified experience HUD for one article view at scrub position T.
	// bProposal selects proposal[0]; pure function: same inputs -> same
	// lines (the loop rule's one-evaluation-per-state guarantee).
	FHudModel BuildHudModel(const NexaDomain::FEvidencePackage& Package,
	                        bool bProposal, double T);
}
