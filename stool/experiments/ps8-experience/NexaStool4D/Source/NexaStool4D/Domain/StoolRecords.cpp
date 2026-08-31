#include "Domain/StoolRecords.h"

namespace NexaDomain
{

namespace
{
	using NexaCustody::ENexaJsonType;
	using NexaCustody::FNexaJsonValue;
	using NexaCustody::FVerifiedArtifact;

	const TCHAR* ContractPath =
		TEXT("ps1-contract/PS001-PROOF-CONTRACT-v1.1.json");
	const TCHAR* DefinitionPath =
		TEXT("ps2-article/PS2-ARTICLE-DEFINITION-v1.3.json");
	const TCHAR* MassPath =
		TEXT("ps4-math/run-v1.3/MASS-PROPERTIES-v1.3.json");
	const TCHAR* StabilityPath =
		TEXT("ps5-physics/run-v1.3/STABILITY-STATE-v1.3.json");
	const TCHAR* ProposalStatePath =
		TEXT("ps7-proposal/run-v1.3/PROPOSAL-STATE-v1.3.json");
	const TCHAR* ProposalDefinitionDir = TEXT("ps7-proposal/run-v1.3/");

	bool Fail(FString& OutError, const FString& Message)
	{
		OutError = FString::Printf(TEXT("domain refusal: %s"), *Message);
		return false;
	}

	// typed-value helper: reads {"value": <number>, ...} at Key
	bool TypedNumber(const FNexaJsonValue& Owner, const FString& Key,
	                 double& Out, FString& OutError)
	{
		const FNexaJsonValue* Field = Owner.Find(Key);
		if (!Field || Field->Type != ENexaJsonType::Object
			|| !Field->TryGetNumber(TEXT("value"), Out))
		{
			return Fail(OutError, FString::Printf(
				TEXT("missing or non-numeric typed value '%s'"), *Key));
		}
		return true;
	}

	bool RequireString(const FNexaJsonValue& Owner, const FString& Key,
	                   FString& Out, FString& OutError)
	{
		if (!Owner.TryGetString(Key, Out))
		{
			return Fail(OutError, FString::Printf(
				TEXT("missing string field '%s'"), *Key));
		}
		return true;
	}

	bool ParseArticle(const FVerifiedArtifact& Artifact,
	                  FArticleRecord& Out, FString& OutError)
	{
		const FNexaJsonValue& Root = *Artifact.Json;
		Out.DefinitionSha256 = Artifact.Sha256;
		if (!RequireString(Root, TEXT("article_version"),
		                   Out.ArticleVersion, OutError))
		{
			return false;
		}

		const FNexaJsonValue* Materials = Root.Find(TEXT("materials"));
		const FNexaJsonValue* Components = Root.Find(TEXT("components"));
		if (!Materials || Materials->Type != ENexaJsonType::Object
			|| !Components || Components->Type != ENexaJsonType::Object
			|| Components->Object.Num() == 0)
		{
			return Fail(OutError, TEXT("materials/components malformed"));
		}
		for (const TPair<FString, TSharedPtr<FNexaJsonValue>>& Pair :
		     Components->Object)
		{
			const FNexaJsonValue& Node = *Pair.Value;
			FComponentRecord Component;
			Component.Name = Pair.Key;
			if (!RequireString(Node, TEXT("material"), Component.Material,
			                   OutError)
				|| !TypedNumber(Node, TEXT("radius"), Component.Radius,
				                OutError)
				|| !TypedNumber(Node, TEXT("height"), Component.Height,
				                OutError)
				|| !TypedNumber(Node, TEXT("base_z"), Component.BaseZ,
				                OutError))
			{
				return false;
			}
			const FNexaJsonValue* Axis = Node.Find(TEXT("axis_xy"));
			const FNexaJsonValue* AxisValue =
				Axis ? Axis->Find(TEXT("value")) : nullptr;
			if (!AxisValue || AxisValue->Type != ENexaJsonType::Array
				|| AxisValue->Array.Num() != 2
				|| AxisValue->Array[0]->Type != ENexaJsonType::Number
				|| AxisValue->Array[1]->Type != ENexaJsonType::Number)
			{
				return Fail(OutError, FString::Printf(
					TEXT("axis_xy malformed on component '%s'"), *Pair.Key));
			}
			Component.AxisX = AxisValue->Array[0]->Number;
			Component.AxisY = AxisValue->Array[1]->Number;

			const FNexaJsonValue* Material =
				Materials->Find(Component.Material);
			if (!Material
				|| !TypedNumber(*Material, TEXT("density"),
				                Component.Density, OutError))
			{
				return Fail(OutError, FString::Printf(
					TEXT("component '%s' uses undeclared material '%s'"),
					*Pair.Key, *Component.Material));
			}
			Out.Components.Add(MoveTemp(Component));
		}

		const FNexaJsonValue* Support = Root.Find(TEXT("support_boundary"));
		if (!Support
			|| !TypedNumber(*Support, TEXT("radius"), Out.SupportRadius,
			                OutError))
		{
			return false;
		}
		const FNexaJsonValue* Stack = Root.Find(TEXT("declared_stack_check"));
		if (!Stack
			|| !TypedNumber(*Stack, TEXT("seat_top_z"), Out.SeatTopZ,
			                OutError))
		{
			return false;
		}
		const FNexaJsonValue* Conventions = Root.Find(TEXT("conventions"));
		if (!Conventions
			|| !TypedNumber(*Conventions, TEXT("gravity"), Out.Gravity,
			                OutError))
		{
			return false;
		}

		const FNexaJsonValue* Proxy = Root.Find(TEXT("user_load_proxy"));
		if (!Proxy
			|| !TypedNumber(*Proxy, TEXT("person_mass"), Out.PersonMass,
			                OutError))
		{
			return false;
		}
		const FNexaJsonValue* Mu =
			Proxy->Find(TEXT("friction_coefficient_mu"));
		FString MuStatus;
		if (!Mu || !Mu->TryGetString(TEXT("status"), MuStatus))
		{
			return Fail(OutError, TEXT("friction_coefficient_mu untyped"));
		}
		Out.bFrictionMissing = (MuStatus == TEXT("MISSING"));

		const FNexaJsonValue* Scenarios = Root.Find(TEXT("scenarios"));
		if (!Scenarios || Scenarios->Type != ENexaJsonType::Array
			|| Scenarios->Array.Num() == 0)
		{
			return Fail(OutError, TEXT("scenarios missing"));
		}
		for (const TSharedPtr<FNexaJsonValue>& Node : Scenarios->Array)
		{
			FScenarioRecord Scenario;
			if (!RequireString(*Node, TEXT("scenario_id"), Scenario.Id,
			                   OutError)
				|| !TypedNumber(*Node, TEXT("person_offset_x"),
				                Scenario.PersonOffset, OutError)
				|| !TypedNumber(*Node, TEXT("horizontal_force"),
				                Scenario.HorizontalForce, OutError)
				|| !TypedNumber(*Node, TEXT("force_height_z"),
				                Scenario.ForceHeight, OutError))
			{
				return false;
			}
			const FNexaJsonValue* Direction =
				Node->Find(TEXT("lean_direction"));
			const FNexaJsonValue* DirectionValue =
				Direction ? Direction->Find(TEXT("value")) : nullptr;
			if (!DirectionValue
				|| DirectionValue->Type != ENexaJsonType::Array
				|| DirectionValue->Array.Num() != 2)
			{
				return Fail(OutError, FString::Printf(
					TEXT("lean_direction malformed in '%s'"), *Scenario.Id));
			}
			Scenario.DirX = DirectionValue->Array[0]->Number;
			Scenario.DirY = DirectionValue->Array[1]->Number;
			Out.Scenarios.Add(MoveTemp(Scenario));
		}
		return true;
	}
}

bool BuildEvidencePackage(const NexaCustody::FInputManifest& Manifest,
                          FEvidencePackage& OutPackage, FString& OutError)
{
	OutPackage = FEvidencePackage();

	FVerifiedArtifact Contract, Definition, Mass, Stability, ProposalState;
	if (!Manifest.LoadArtifact(ContractPath, Contract, OutError)
		|| !Manifest.LoadArtifact(DefinitionPath, Definition, OutError)
		|| !Manifest.LoadArtifact(MassPath, Mass, OutError)
		|| !Manifest.LoadArtifact(StabilityPath, Stability, OutError)
		|| !Manifest.LoadArtifact(ProposalStatePath, ProposalState,
		                          OutError))
	{
		return false;
	}
	OutPackage.ContractSha256 = Contract.Sha256;
	OutPackage.StabilitySha256 = Stability.Sha256;
	OutPackage.ProposalStateSha256 = ProposalState.Sha256;
	OutPackage.MassPropertiesSha256 = Mass.Sha256;

	// ---- contract: the frozen verdict threshold ----
	const FNexaJsonValue* Formulas = Contract.Json->Find(TEXT("formulas"));
	const FNexaJsonValue* VerdictFormula =
		Formulas ? Formulas->Find(TEXT("F-STABILITY-VERDICT")) : nullptr;
	if (!VerdictFormula
		|| !TypedNumber(*VerdictFormula, TEXT("margin_threshold"),
		                OutPackage.MarginThresholdNm, OutError))
	{
		return Fail(OutError,
		            TEXT("contract F-STABILITY-VERDICT threshold missing"));
	}

	// ---- baseline article ----
	if (!ParseArticle(Definition, OutPackage.Baseline, OutError))
	{
		return false;
	}

	// ---- cross-bindings: every state must bind the definition bytes ----
	FString BoundSha;
	if (!Stability.Json->TryGetString(TEXT("definition_sha256"), BoundSha)
		|| BoundSha != Definition.Sha256)
	{
		return Fail(OutError,
		            TEXT("stability state does not bind the definition "
		                 "artifact's bytes"));
	}
	if (!Mass.Json->TryGetString(TEXT("definition_sha256"), BoundSha)
		|| BoundSha != Definition.Sha256)
	{
		return Fail(OutError,
		            TEXT("mass properties do not bind the definition "
		                 "artifact's bytes"));
	}
	if (!ProposalState.Json->TryGetString(
			TEXT("baseline_definition_sha256"), BoundSha)
		|| BoundSha != Definition.Sha256)
	{
		return Fail(OutError,
		            TEXT("proposal state does not bind the definition "
		                 "artifact's bytes"));
	}

	// ---- PS4 anchor: baseline total mass ----
	if (!TypedNumber(*Mass.Json, TEXT("total_mass"),
	                 OutPackage.BaselineTotalMassKg, OutError))
	{
		return false;
	}

	// ---- PS5 anchors ----
	const FNexaJsonValue* Scenarios = Stability.Json->Find(TEXT("scenarios"));
	if (!Scenarios || Scenarios->Type != ENexaJsonType::Array
		|| Scenarios->Array.Num() == 0)
	{
		return Fail(OutError, TEXT("stability scenarios missing"));
	}
	for (const TSharedPtr<FNexaJsonValue>& Node : Scenarios->Array)
	{
		FScenarioAnchor Anchor;
		FString VerdictString;
		if (!RequireString(*Node, TEXT("scenario_id"), Anchor.Id, OutError)
			|| !TypedNumber(*Node, TEXT("restoring_moment"),
			                Anchor.RestoringNm, OutError)
			|| !TypedNumber(*Node, TEXT("overturning_moment"),
			                Anchor.OverturningNm, OutError)
			|| !TypedNumber(*Node, TEXT("stability_margin"),
			                Anchor.MarginNm, OutError)
			|| !RequireString(*Node, TEXT("verdict"), VerdictString,
			                  OutError))
		{
			return false;
		}
		if (!ParseVerdict(VerdictString, Anchor.Verdict))
		{
			return Fail(OutError, FString::Printf(
				TEXT("unknown verdict spelling '%s' in stability state"),
				*VerdictString));
		}
		const FNexaJsonValue* Sliding = Node->Find(TEXT("sliding_check"));
		if (!Sliding
			|| !Sliding->TryGetString(TEXT("result"), Anchor.SlidingResult))
		{
			return Fail(OutError, TEXT("sliding_check missing"));
		}
		const FNexaJsonValue* Sensitivities =
			Node->Find(TEXT("sensitivities"));
		if (!Sensitivities
			|| !TypedNumber(*Sensitivities,
			                TEXT("d_margin_d_support_radius"),
			                Anchor.PartialSensitivityRadius, OutError))
		{
			return false;
		}
		OutPackage.StabilityAnchors.Add(MoveTemp(Anchor));
	}
	const FNexaJsonValue* Requests =
		Stability.Json->Find(TEXT("information_requests"));
	if (Requests && Requests->Type == ENexaJsonType::Array)
	{
		for (const TSharedPtr<FNexaJsonValue>& Node : Requests->Array)
		{
			FString Name;
			if (Node->TryGetString(TEXT("missing_value_name"), Name))
			{
				OutPackage.InformationRequests.Add(Name);
			}
		}
	}

	// ---- PS7: proposals with their verified definitions ----
	const FNexaJsonValue* Proposals =
		ProposalState.Json->Find(TEXT("proposals"));
	if (!Proposals || Proposals->Type != ENexaJsonType::Array)
	{
		return Fail(OutError, TEXT("proposals missing"));
	}
	for (const TSharedPtr<FNexaJsonValue>& Node : Proposals->Array)
	{
		FProposalRecord Proposal;
		FString DefinitionName, RecordedSha;
		if (!RequireString(*Node, TEXT("proposal_id"), Proposal.Id, OutError)
			|| !RequireString(*Node, TEXT("status"), Proposal.Status,
			                  OutError)
			|| !RequireString(*Node, TEXT("proposal_definition"),
			                  DefinitionName, OutError)
			|| !RequireString(*Node, TEXT("proposal_definition_sha256"),
			                  RecordedSha, OutError))
		{
			return false;
		}
		if (!Proposal.Status.Equals(TEXT("PROPOSAL"),
		                            ESearchCase::CaseSensitive))
		{
			return Fail(OutError, FString::Printf(
				TEXT("proposal '%s' carries non-PROPOSAL status '%s'"),
				*Proposal.Id, *Proposal.Status));
		}
		const FNexaJsonValue* Derived =
			Node->Find(TEXT("derived_from_candidate"));
		if (!Derived
			|| !Derived->TryGetString(TEXT("variable"), Proposal.Variable)
			|| !Derived->TryGetNumber(TEXT("derived_value"),
			                          Proposal.DerivedValue))
		{
			return Fail(OutError, TEXT("derived_from_candidate malformed"));
		}

		FVerifiedArtifact ProposalDefinition;
		if (!Manifest.LoadArtifact(ProposalDefinitionDir + DefinitionName,
		                           ProposalDefinition, OutError))
		{
			return false;
		}
		if (ProposalDefinition.Sha256 != RecordedSha)
		{
			return Fail(OutError, FString::Printf(
				TEXT("proposal definition bytes differ from the hash "
				     "recorded in the proposal state (%s)"), *Proposal.Id));
		}
		if (!ParseArticle(ProposalDefinition, Proposal.Article, OutError))
		{
			return false;
		}

		const FNexaJsonValue* BeforeAfter = Node->Find(TEXT("before_after"));
		const FNexaJsonValue* Margins =
			BeforeAfter ? BeforeAfter->Find(TEXT("margins")) : nullptr;
		if (!Margins || Margins->Type != ENexaJsonType::Object)
		{
			return Fail(OutError, TEXT("before_after margins missing"));
		}
		for (const TPair<FString, TSharedPtr<FNexaJsonValue>>& Pair :
		     Margins->Object)
		{
			FProposalMarginAnchor Anchor;
			Anchor.ScenarioId = Pair.Key;
			const FNexaJsonValue& Row = *Pair.Value;
			FString Before, After;
			if (!Row.TryGetNumber(TEXT("before_nm"), Anchor.BeforeNm)
				|| !Row.TryGetNumber(TEXT("after_nm"), Anchor.AfterNm)
				|| !Row.TryGetNumber(TEXT("delta_nm"), Anchor.DeltaNm)
				|| !Row.TryGetString(TEXT("verdict_before"), Before)
				|| !Row.TryGetString(TEXT("verdict_after"), After)
				|| !ParseVerdict(Before, Anchor.VerdictBefore)
				|| !ParseVerdict(After, Anchor.VerdictAfter))
			{
				return Fail(OutError, FString::Printf(
					TEXT("before_after row malformed for '%s'"), *Pair.Key));
			}
			Proposal.MarginAnchors.Add(MoveTemp(Anchor));
		}

		const FNexaJsonValue* Adverse =
			Node->Find(TEXT("adverse_consequences"));
		if (Adverse && Adverse->Type == ENexaJsonType::Array)
		{
			for (const TSharedPtr<FNexaJsonValue>& Row : Adverse->Array)
			{
				FAdverseConsequence Consequence;
				if (!Row->TryGetString(TEXT("metric"), Consequence.Metric)
					|| !Row->TryGetNumber(TEXT("before"), Consequence.Before)
					|| !Row->TryGetNumber(TEXT("after"), Consequence.After))
				{
					return Fail(OutError,
					            TEXT("adverse consequence malformed"));
				}
				Row->TryGetString(TEXT("meaning"), Consequence.Meaning);
				Proposal.AdverseConsequences.Add(MoveTemp(Consequence));
			}
		}
		OutPackage.Proposals.Add(MoveTemp(Proposal));
	}

	const FNexaJsonValue* NonPromotable =
		ProposalState.Json->Find(TEXT("non_promotable_directions"));
	if (NonPromotable && NonPromotable->Type == ENexaJsonType::Array)
	{
		for (const TSharedPtr<FNexaJsonValue>& Node : NonPromotable->Array)
		{
			FNonPromotableDirection Direction;
			if (!Node->TryGetString(TEXT("variable"), Direction.Variable)
				|| !Node->TryGetNumber(TEXT("derived_value"),
				                       Direction.DerivedValue)
				|| !Node->TryGetString(TEXT("reason"), Direction.Reason))
			{
				return Fail(OutError,
				            TEXT("non_promotable_directions malformed"));
			}
			OutPackage.NonPromotableDirections.Add(MoveTemp(Direction));
		}
	}
	return true;
}

} // namespace NexaDomain
