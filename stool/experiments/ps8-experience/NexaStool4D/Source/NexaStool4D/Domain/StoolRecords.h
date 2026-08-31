// L1 Domain — immutable typed records built from the VERIFIED artifacts.
//
// The builder consumes only custody-verified JSON (L0), extracts fields
// fail-closed (any missing/malformed field or unknown verdict spelling is a
// named refusal), and re-checks the cross-bindings the chain promised:
// stability/mass/proposal states must bind the definition artifact's exact
// hash, and each proposal's definition bytes must match the hash recorded
// in the proposal state. There is deliberately NO clearance field anywhere:
// threshold clearance is DERIVED at runtime (plan v0.2 Rev A).

#pragma once

#include "CoreMinimal.h"
#include "Custody/InputManifest.h"
#include "Domain/DomainTypes.h"

namespace NexaDomain
{
	struct FComponentRecord
	{
		FString Name;        // stable identity (record id = component name)
		FString Material;
		double Radius = 0.0;
		double Height = 0.0;
		double BaseZ = 0.0;
		double Density = 0.0;
		double AxisX = 0.0;
		double AxisY = 0.0;
	};

	struct FScenarioRecord
	{
		FString Id;
		double PersonOffset = 0.0;
		double HorizontalForce = 0.0;
		double ForceHeight = 0.0;
		double DirX = 1.0;
		double DirY = 0.0;
	};

	// one article (baseline or a proposal's definition), physics-complete
	struct FArticleRecord
	{
		FString ArticleVersion;
		FString DefinitionSha256;
		TArray<FComponentRecord> Components;
		TArray<FScenarioRecord> Scenarios;
		double SupportRadius = 0.0;
		double SeatTopZ = 0.0;
		double PersonMass = 0.0;
		double Gravity = 0.0;
		bool bFrictionMissing = true;
	};

	// frozen PS5 anchor values for one scenario (baseline agreement anchor)
	struct FScenarioAnchor
	{
		FString Id;
		double RestoringNm = 0.0;
		double OverturningNm = 0.0;
		double MarginNm = 0.0;
		EVerdict Verdict = EVerdict::Disagreement;
		FString SlidingResult;
		double PartialSensitivityRadius = 0.0; // masses held constant
	};

	struct FProposalMarginAnchor
	{
		FString ScenarioId;
		double BeforeNm = 0.0;
		double AfterNm = 0.0;   // the proposal agreement anchor
		double DeltaNm = 0.0;
		EVerdict VerdictBefore = EVerdict::Disagreement;
		EVerdict VerdictAfter = EVerdict::Disagreement;
	};

	struct FAdverseConsequence
	{
		FString Metric;
		double Before = 0.0;
		double After = 0.0;
		FString Meaning;
	};

	struct FProposalRecord
	{
		FString Id;
		FString Status;              // must be exactly "PROPOSAL"
		FString Variable;
		double DerivedValue = 0.0;
		FArticleRecord Article;      // parsed from ITS verified definition
		TArray<FProposalMarginAnchor> MarginAnchors;
		TArray<FAdverseConsequence> AdverseConsequences;
	};

	struct FNonPromotableDirection
	{
		FString Variable;
		double DerivedValue = 0.0;
		FString Reason;              // e.g. PHYSICAL_MEANS_UNSPECIFIED
	};

	// the complete verified evidence the experience may project
	struct FEvidencePackage
	{
		FArticleRecord Baseline;
		TArray<FScenarioAnchor> StabilityAnchors;
		TArray<FString> InformationRequests;
		TArray<FProposalRecord> Proposals;
		TArray<FNonPromotableDirection> NonPromotableDirections;
		double MarginThresholdNm = 0.0;   // from the verified contract
		double BaselineTotalMassKg = 0.0; // from the verified PS4 artifact
		FString ContractSha256;
		FString StabilitySha256;
		FString ProposalStateSha256;
		FString MassPropertiesSha256;
	};

	// Builds the package from the pinned manifest. Fail-closed: returns
	// false with a named OutError on any missing field, unknown verdict,
	// broken cross-binding, or custody refusal.
	bool BuildEvidencePackage(const NexaCustody::FInputManifest& Manifest,
	                          FEvidencePackage& OutPackage,
	                          FString& OutError);
}
