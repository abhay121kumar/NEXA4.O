// L1 v1.1 (review 2026-08-31): typed extraction (unit/status/custody, not
// bare numbers), the FULL 8-artifact provenance chain, PS6->PS7->geometry
// candidate binding, identity set-equality, production relationship
// validation, and fail-closed collections. Nothing here trusts a recorded
// conclusion it can re-derive.

#include "Domain/StoolRecords.h"

#include "Domain/MarginProjector.h"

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
	const TCHAR* ArticleStatePath =
		TEXT("ps2-article/run-v1.3/ARTICLE-STATE-v1.3.json");
	const TCHAR* MassPath =
		TEXT("ps4-math/run-v1.3/MASS-PROPERTIES-v1.3.json");
	const TCHAR* StabilityPath =
		TEXT("ps5-physics/run-v1.3/STABILITY-STATE-v1.3.json");
	const TCHAR* PossibilityPath =
		TEXT("ps6-possibility/run-v1.3/POSSIBILITY-STATE-v1.3.json");
	const TCHAR* ProposalStatePath =
		TEXT("ps7-proposal/run-v1.3/PROPOSAL-STATE-v1.3.json");
	const TCHAR* ProposalDefinitionDir = TEXT("ps7-proposal/run-v1.3/");

	const TCHAR* ExpectedArticleId = TEXT("PS001-STOOL-BENCHMARK");

	bool Fail(FString& OutError, const FString& Message)
	{
		OutError = FString::Printf(TEXT("domain refusal: %s"), *Message);
		return false;
	}

	bool ExactString(const FString& A, const TCHAR* B)
	{
		return A.Equals(B, ESearchCase::CaseSensitive);
	}

	bool RequireSchema(const FVerifiedArtifact& Artifact,
	                   const TCHAR* Expected, FString& OutError)
	{
		FString Schema;
		if (!Artifact.Json->TryGetString(TEXT("schema_version"), Schema)
			|| !ExactString(Schema, Expected))
		{
			return Fail(OutError, FString::Printf(
				TEXT("'%s' schema '%s' is not '%s'"),
				*Artifact.Path, *Schema, Expected));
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

	bool RequireBoundSha(const FVerifiedArtifact& Artifact,
	                     const FString& Key, const FString& Expected,
	                     FString& OutError)
	{
		FString Bound;
		if (!Artifact.Json->TryGetString(Key, Bound)
			|| !ExactString(Bound, *Expected))
		{
			return Fail(OutError, FString::Printf(
				TEXT("'%s'.%s does not bind the expected artifact bytes"),
				*Artifact.Path, *Key));
		}
		return true;
	}

	enum class EStatusClass : uint8 { Declared, DerivedOnly };

	bool StatusAllowed(const FString& Status, EStatusClass Class)
	{
		if (Class == EStatusClass::DerivedOnly)
		{
			return ExactString(Status, TEXT("DERIVED"));
		}
		return ExactString(Status, TEXT("DECLARED_BENCHMARK_ASSUMPTION"))
			|| ExactString(Status, TEXT("OWNER_PROVIDED"))
			|| ExactString(Status, TEXT("SOURCED"));
	}

	// typed extraction: exact unit, allowed status class, finite value —
	// bare-number reads no longer exist (L1 review defect 3)
	bool TypedScalar(const FNexaJsonValue& Owner, const FString& Key,
	                 const TCHAR* ExpectedUnit, EStatusClass Class,
	                 double& Out, FString& OutError)
	{
		const FNexaJsonValue* Field = Owner.Find(Key);
		if (!Field || Field->Type != ENexaJsonType::Object)
		{
			return Fail(OutError, FString::Printf(
				TEXT("missing typed value '%s'"), *Key));
		}
		FString Unit, Status;
		if (!Field->TryGetString(TEXT("unit"), Unit)
			|| !ExactString(Unit, ExpectedUnit))
		{
			return Fail(OutError, FString::Printf(
				TEXT("unit substitution on '%s': got '%s', requires '%s'"),
				*Key, *Unit, ExpectedUnit));
		}
		if (!Field->TryGetString(TEXT("status"), Status)
			|| !StatusAllowed(Status, Class))
		{
			return Fail(OutError, FString::Printf(
				TEXT("status refusal on '%s': '%s' is not allowed here"),
				*Key, *Status));
		}
		if (!Field->TryGetNumber(TEXT("value"), Out)
			|| !FMath::IsFinite(Out))
		{
			return Fail(OutError, FString::Printf(
				TEXT("missing or non-finite value on '%s'"), *Key));
		}
		return true;
	}

	// derived custody the projector RELIES on: exact formula identity and
	// exact operand identities, plus the recomputed relationship
	bool DerivedScalar(const FNexaJsonValue& Owner, const FString& Key,
	                   const TCHAR* ExpectedUnit,
	                   const TCHAR* ExpectedFormula,
	                   const TMap<FString, FString>& ExpectedOperands,
	                   double& Out, FString& OutError)
	{
		if (!TypedScalar(Owner, Key, ExpectedUnit,
		                 EStatusClass::DerivedOnly, Out, OutError))
		{
			return false;
		}
		const FNexaJsonValue* Field = Owner.Find(Key);
		FString Formula;
		if (!Field->TryGetString(TEXT("formula_id"), Formula)
			|| !ExactString(Formula, ExpectedFormula))
		{
			return Fail(OutError, FString::Printf(
				TEXT("formula identity refusal on '%s': got '%s', the "
				     "relied-on relation is '%s'"),
				*Key, *Formula, ExpectedFormula));
		}
		const FNexaJsonValue* Operands = Field->Find(TEXT("operand_ids"));
		if (!Operands || Operands->Type != ENexaJsonType::Object
			|| Operands->Object.Num() != ExpectedOperands.Num())
		{
			return Fail(OutError, FString::Printf(
				TEXT("operand identity refusal on '%s'"), *Key));
		}
		for (const TPair<FString, FString>& Expected : ExpectedOperands)
		{
			FString Actual;
			if (!Operands->TryGetString(Expected.Key, Actual)
				|| !ExactString(Actual, *Expected.Value))
			{
				return Fail(OutError, FString::Printf(
					TEXT("operand identity refusal on '%s': symbol '%s'"),
					*Key, *Expected.Key));
			}
		}
		return true;
	}

	bool RequireClose(double A, double B, const FString& What,
	                  FString& OutError)
	{
		if (!AgreesWithinTolerance(A, B))
		{
			return Fail(OutError, FString::Printf(
				TEXT("%s: %.12f does not agree with %.12f"), *What, A, B));
		}
		return true;
	}

	bool ParseArticle(const FVerifiedArtifact& Artifact,
	                  FArticleRecord& Out, FString& OutError)
	{
		const FNexaJsonValue& Root = *Artifact.Json;
		Out.DefinitionSha256 = Artifact.Sha256;
		FString ArticleId;
		if (!RequireSchema(Artifact, TEXT("ps001-article-definition-v1.3"),
		                   OutError)
			|| !RequireString(Root, TEXT("article_id"), ArticleId, OutError)
			|| !ExactString(ArticleId, ExpectedArticleId)
			|| !RequireString(Root, TEXT("article_version"),
			                  Out.ArticleVersion, OutError))
		{
			return OutError.IsEmpty()
				? Fail(OutError, TEXT("subject substitution: wrong article "
				                      "id"))
				: false;
		}

		const FNexaJsonValue* Materials = Root.Find(TEXT("materials"));
		const FNexaJsonValue* Components = Root.Find(TEXT("components"));
		if (!Materials || Materials->Type != ENexaJsonType::Object
			|| !Components || Components->Type != ENexaJsonType::Object)
		{
			return Fail(OutError, TEXT("materials/components malformed"));
		}
		// the frozen article is exactly base+column+seat
		TSet<FString> ComponentNames;
		for (const TPair<FString, TSharedPtr<FNexaJsonValue>>& Pair :
		     Components->Object)
		{
			ComponentNames.Add(Pair.Key);
		}
		const TSet<FString> ExpectedNames =
			{ TEXT("base"), TEXT("column"), TEXT("seat") };
		if (ComponentNames.Num() != 3
			|| !ComponentNames.Includes(ExpectedNames))
		{
			return Fail(OutError,
			            TEXT("component set is not exactly "
			                 "{base, column, seat}"));
		}

		for (const TPair<FString, TSharedPtr<FNexaJsonValue>>& Pair :
		     Components->Object)
		{
			const FNexaJsonValue& Node = *Pair.Value;
			FComponentRecord Component;
			Component.Name = Pair.Key;
			if (!RequireString(Node, TEXT("material"), Component.Material,
			                   OutError))
			{
				return false;
			}
			// base radius/heights are declared; column/seat base_z are the
			// relied-on stacking derivations
			if (!TypedScalar(Node, TEXT("radius"), TEXT("m"),
			                 (ExactString(Component.Name, TEXT("base"))
			                  && ExactString(Out.ArticleVersion,
			                                 TEXT("1.3")) == false)
			                 ? EStatusClass::Declared
			                 : EStatusClass::Declared,
			                 Component.Radius, OutError)
				|| !TypedScalar(Node, TEXT("height"), TEXT("m"),
				                EStatusClass::Declared, Component.Height,
				                OutError))
			{
				return false;
			}
			if (Component.Radius <= 0.0 || Component.Height <= 0.0)
			{
				return Fail(OutError, FString::Printf(
					TEXT("non-positive dimension on '%s'"), *Pair.Key));
			}
			if (ExactString(Component.Name, TEXT("base")))
			{
				if (!TypedScalar(Node, TEXT("base_z"), TEXT("m"),
				                 EStatusClass::Declared, Component.BaseZ,
				                 OutError))
				{
					return false;
				}
			}
			else
			{
				const bool bColumn =
					ExactString(Component.Name, TEXT("column"));
				TMap<FString, FString> Operands;
				Operands.Add(TEXT("z_below"),
				             bColumn ? TEXT("components.base.base_z")
				                     : TEXT("components.column.base_z"));
				Operands.Add(TEXT("h_below"),
				             bColumn ? TEXT("components.base.height")
				                     : TEXT("components.column.height"));
				if (!DerivedScalar(Node, TEXT("base_z"), TEXT("m"),
				                   TEXT("F-STACK-Z"), Operands,
				                   Component.BaseZ, OutError))
				{
					return false;
				}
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
				|| !TypedScalar(*Material, TEXT("density"), TEXT("kg/m^3"),
				                EStatusClass::Declared, Component.Density,
				                OutError)
				|| Component.Density <= 0.0)
			{
				return OutError.IsEmpty()
					? Fail(OutError, TEXT("non-physical density"))
					: false;
			}
			Out.Components.Add(MoveTemp(Component));
		}

		// stacking recomputation the projector's geometry relies on
		const FComponentRecord* Base = nullptr;
		const FComponentRecord* Column = nullptr;
		const FComponentRecord* Seat = nullptr;
		for (const FComponentRecord& Component : Out.Components)
		{
			if (Component.Name == TEXT("base")) { Base = &Component; }
			else if (Component.Name == TEXT("column")) { Column = &Component; }
			else if (Component.Name == TEXT("seat")) { Seat = &Component; }
		}
		if (!RequireClose(Column->BaseZ, Base->BaseZ + Base->Height,
		                  TEXT("column stacking"), OutError)
			|| !RequireClose(Seat->BaseZ, Column->BaseZ + Column->Height,
			                 TEXT("seat stacking"), OutError))
		{
			return false;
		}

		// support radius: relied-on F-EQ relation to the base rim, recomputed
		const FNexaJsonValue* Support = Root.Find(TEXT("support_boundary"));
		TMap<FString, FString> SupportOperands;
		SupportOperands.Add(TEXT("source"), TEXT("components.base.radius"));
		if (!Support
			|| !DerivedScalar(*Support, TEXT("radius"), TEXT("m"),
			                  TEXT("F-EQ"), SupportOperands,
			                  Out.SupportRadius, OutError)
			|| !RequireClose(Out.SupportRadius, Base->Radius,
			                 TEXT("support boundary vs base rim"), OutError))
		{
			return false;
		}
		if (Out.SupportRadius <= 0.0)
		{
			return Fail(OutError, TEXT("non-positive support radius"));
		}

		const FNexaJsonValue* Stack = Root.Find(TEXT("declared_stack_check"));
		TMap<FString, FString> TopOperands;
		TopOperands.Add(TEXT("z_below"), TEXT("components.seat.base_z"));
		TopOperands.Add(TEXT("h_below"), TEXT("components.seat.height"));
		if (!Stack
			|| !DerivedScalar(*Stack, TEXT("seat_top_z"), TEXT("m"),
			                  TEXT("F-STACK-Z"), TopOperands, Out.SeatTopZ,
			                  OutError)
			|| !RequireClose(Out.SeatTopZ, Seat->BaseZ + Seat->Height,
			                 TEXT("seat top recomputation"), OutError))
		{
			return false;
		}

		const FNexaJsonValue* Conventions = Root.Find(TEXT("conventions"));
		if (!Conventions
			|| !TypedScalar(*Conventions, TEXT("gravity"), TEXT("m/s^2"),
			                EStatusClass::Declared, Out.Gravity, OutError)
			|| Out.Gravity <= 0.0)
		{
			return OutError.IsEmpty()
				? Fail(OutError, TEXT("non-physical gravity"))
				: false;
		}

		const FNexaJsonValue* Proxy = Root.Find(TEXT("user_load_proxy"));
		if (!Proxy
			|| !TypedScalar(*Proxy, TEXT("person_mass"), TEXT("kg"),
			                EStatusClass::Declared, Out.PersonMass, OutError)
			|| Out.PersonMass <= 0.0)
		{
			return OutError.IsEmpty()
				? Fail(OutError, TEXT("non-physical person mass"))
				: false;
		}
		const FNexaJsonValue* Mu =
			Proxy->Find(TEXT("friction_coefficient_mu"));
		FString MuStatus;
		if (!Mu || !Mu->TryGetString(TEXT("status"), MuStatus))
		{
			return Fail(OutError, TEXT("friction_coefficient_mu untyped"));
		}
		if (ExactString(MuStatus, TEXT("MISSING")))
		{
			Out.bFrictionMissing = true;
		}
		else if (StatusAllowed(MuStatus, EStatusClass::Declared))
		{
			Out.bFrictionMissing = false;
		}
		else
		{
			// unknown status is a refusal, never a silent default
			return Fail(OutError, FString::Printf(
				TEXT("friction status '%s' is not in the closed "
				     "vocabulary"), *MuStatus));
		}

		const FNexaJsonValue* Scenarios = Root.Find(TEXT("scenarios"));
		if (!Scenarios || Scenarios->Type != ENexaJsonType::Array
			|| Scenarios->Array.Num() == 0)
		{
			return Fail(OutError, TEXT("scenarios missing"));
		}
		TSet<FString> ScenarioIds;
		for (const TSharedPtr<FNexaJsonValue>& Node : Scenarios->Array)
		{
			FScenarioRecord Scenario;
			if (!RequireString(*Node, TEXT("scenario_id"), Scenario.Id,
			                   OutError)
				|| !TypedScalar(*Node, TEXT("person_offset_x"), TEXT("m"),
				                EStatusClass::Declared,
				                Scenario.PersonOffset, OutError)
				|| !TypedScalar(*Node, TEXT("horizontal_force"), TEXT("N"),
				                EStatusClass::Declared,
				                Scenario.HorizontalForce, OutError))
			{
				return false;
			}
			TMap<FString, FString> HeightOperands;
			HeightOperands.Add(TEXT("source"),
			                   TEXT("declared_stack_check.seat_top_z"));
			double PersonHeight = 0.0;
			if (!DerivedScalar(*Node, TEXT("force_height_z"), TEXT("m"),
			                   TEXT("F-EQ"), HeightOperands,
			                   Scenario.ForceHeight, OutError)
				|| !DerivedScalar(*Node, TEXT("person_height_z"), TEXT("m"),
				                  TEXT("F-EQ"), HeightOperands, PersonHeight,
				                  OutError)
				|| !RequireClose(Scenario.ForceHeight, Out.SeatTopZ,
				                 TEXT("force height vs seat top"), OutError)
				|| !RequireClose(PersonHeight, Out.SeatTopZ,
				                 TEXT("person height vs seat top"), OutError))
			{
				return false;
			}
			if (Scenario.PersonOffset < 0.0
				|| Scenario.HorizontalForce < 0.0)
			{
				return Fail(OutError, FString::Printf(
					TEXT("negative scenario value in '%s'"), *Scenario.Id));
			}
			const FNexaJsonValue* Direction =
				Node->Find(TEXT("lean_direction"));
			const FNexaJsonValue* DirectionValue =
				Direction ? Direction->Find(TEXT("value")) : nullptr;
			if (!DirectionValue
				|| DirectionValue->Type != ENexaJsonType::Array
				|| DirectionValue->Array.Num() != 2
				|| DirectionValue->Array[0]->Type != ENexaJsonType::Number
				|| DirectionValue->Array[1]->Type != ENexaJsonType::Number)
			{
				return Fail(OutError, FString::Printf(
					TEXT("lean_direction malformed in '%s'"), *Scenario.Id));
			}
			Scenario.DirX = DirectionValue->Array[0]->Number;
			Scenario.DirY = DirectionValue->Array[1]->Number;
			const double Norm = FMath::Sqrt(
				Scenario.DirX * Scenario.DirX
				+ Scenario.DirY * Scenario.DirY);
			if (!FMath::IsFinite(Norm)
				|| FMath::Abs(Norm - 1.0) > 1e-9)
			{
				return Fail(OutError, FString::Printf(
					TEXT("lean direction is not a unit vector in '%s'"),
					*Scenario.Id));
			}
			if (ScenarioIds.Contains(Scenario.Id))
			{
				return Fail(OutError, FString::Printf(
					TEXT("duplicate scenario id '%s'"), *Scenario.Id));
			}
			ScenarioIds.Add(Scenario.Id);
			Out.Scenarios.Add(MoveTemp(Scenario));
		}
		return true;
	}

	bool SameIdSet(const TSet<FString>& A, const TSet<FString>& B)
	{
		return A.Num() == B.Num() && A.Includes(B);
	}
}

bool BuildEvidencePackage(const NexaCustody::FInputManifest& Manifest,
                          FEvidencePackage& OutPackage, FString& OutError)
{
	OutPackage = FEvidencePackage();

	FVerifiedArtifact Contract, Definition, ArticleState, Mass, Stability,
		Possibility, ProposalState;
	if (!Manifest.LoadArtifact(ContractPath, Contract, OutError)
		|| !Manifest.LoadArtifact(DefinitionPath, Definition, OutError)
		|| !Manifest.LoadArtifact(ArticleStatePath, ArticleState, OutError)
		|| !Manifest.LoadArtifact(MassPath, Mass, OutError)
		|| !Manifest.LoadArtifact(StabilityPath, Stability, OutError)
		|| !Manifest.LoadArtifact(PossibilityPath, Possibility, OutError)
		|| !Manifest.LoadArtifact(ProposalStatePath, ProposalState,
		                          OutError))
	{
		return false;
	}
	OutPackage.ContractSha256 = Contract.Sha256;
	OutPackage.StabilitySha256 = Stability.Sha256;
	OutPackage.ProposalStateSha256 = ProposalState.Sha256;
	OutPackage.MassPropertiesSha256 = Mass.Sha256;

	// ---- per-artifact schema pins ----
	if (!RequireSchema(Contract, TEXT("ps001-proof-contract-v1.1"), OutError)
		|| !RequireSchema(ArticleState, TEXT("ps001-article-state-v1.3"),
		                  OutError)
		|| !RequireSchema(Mass, TEXT("ps001-mass-properties-v1.0"), OutError)
		|| !RequireSchema(Stability, TEXT("ps001-stability-state-v1.0"),
		                  OutError)
		|| !RequireSchema(Possibility,
		                  TEXT("ps001-possibility-state-v1.3"), OutError)
		|| !RequireSchema(ProposalState,
		                  TEXT("ps001-proposal-state-v1.3"), OutError))
	{
		return false;
	}

	// ---- contract: the frozen verdict threshold (typed) ----
	const FNexaJsonValue* Formulas = Contract.Json->Find(TEXT("formulas"));
	const FNexaJsonValue* VerdictFormula =
		Formulas ? Formulas->Find(TEXT("F-STABILITY-VERDICT")) : nullptr;
	if (!VerdictFormula
		|| !TypedScalar(*VerdictFormula, TEXT("margin_threshold"),
		                TEXT("N*m"), EStatusClass::Declared,
		                OutPackage.MarginThresholdNm, OutError)
		|| OutPackage.MarginThresholdNm <= 0.0)
	{
		return OutError.IsEmpty()
			? Fail(OutError, TEXT("contract threshold non-physical"))
			: false;
	}

	// ---- baseline article ----
	if (!ParseArticle(Definition, OutPackage.Baseline, OutError))
	{
		return false;
	}

	// ---- FULL provenance chain (L1 review defect 2) ----
	FString StateVersion;
	if (!RequireBoundSha(ArticleState, TEXT("contract_sha256"),
	                     Contract.Sha256, OutError)
		|| !RequireBoundSha(ArticleState, TEXT("definition_sha256"),
		                    Definition.Sha256, OutError)
		|| !RequireString(*ArticleState.Json, TEXT("article_version"),
		                  StateVersion, OutError)
		|| !ExactString(StateVersion, *OutPackage.Baseline.ArticleVersion)
		|| !RequireBoundSha(Mass, TEXT("definition_sha256"),
		                    Definition.Sha256, OutError)
		|| !RequireBoundSha(Stability, TEXT("definition_sha256"),
		                    Definition.Sha256, OutError)
		|| !RequireBoundSha(Possibility, TEXT("definition_sha256"),
		                    Definition.Sha256, OutError)
		|| !RequireBoundSha(Possibility, TEXT("stability_sha256"),
		                    Stability.Sha256, OutError)
		|| !RequireBoundSha(ProposalState,
		                    TEXT("baseline_definition_sha256"),
		                    Definition.Sha256, OutError)
		|| !RequireBoundSha(ProposalState, TEXT("possibility_sha256"),
		                    Possibility.Sha256, OutError))
	{
		return OutError.IsEmpty()
			? Fail(OutError, TEXT("article-state version mismatch"))
			: false;
	}

	// ---- PS4 anchor + production mass recomputation ----
	if (!TypedScalar(*Mass.Json, TEXT("total_mass"), TEXT("kg"),
	                 EStatusClass::DerivedOnly,
	                 OutPackage.BaselineTotalMassKg, OutError))
	{
		return false;
	}
	if (!RequireClose(ComputeArticleMassKg(OutPackage.Baseline),
	                  OutPackage.BaselineTotalMassKg,
	                  TEXT("recomputed article mass vs PS4 anchor"),
	                  OutError))
	{
		return false;
	}

	// ---- PS5 anchors: typed, verdict re-derived, relationship checked ----
	const FNexaJsonValue* Scenarios = Stability.Json->Find(TEXT("scenarios"));
	if (!Scenarios || Scenarios->Type != ENexaJsonType::Array
		|| Scenarios->Array.Num() == 0)
	{
		return Fail(OutError, TEXT("stability scenarios missing"));
	}
	TSet<FString> AnchorIds;
	for (const TSharedPtr<FNexaJsonValue>& Node : Scenarios->Array)
	{
		FScenarioAnchor Anchor;
		FString VerdictString;
		if (!RequireString(*Node, TEXT("scenario_id"), Anchor.Id, OutError)
			|| !TypedScalar(*Node, TEXT("restoring_moment"), TEXT("N*m"),
			                EStatusClass::DerivedOnly, Anchor.RestoringNm,
			                OutError)
			|| !TypedScalar(*Node, TEXT("overturning_moment"), TEXT("N*m"),
			                EStatusClass::DerivedOnly, Anchor.OverturningNm,
			                OutError)
			|| !TypedScalar(*Node, TEXT("stability_margin"), TEXT("N*m"),
			                EStatusClass::DerivedOnly, Anchor.MarginNm,
			                OutError)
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
		// the recorded verdict must re-derive; the margin must re-derive
		if (VerdictFromMargin(Anchor.MarginNm,
		                      OutPackage.MarginThresholdNm)
			!= Anchor.Verdict)
		{
			return Fail(OutError, FString::Printf(
				TEXT("stability verdict for '%s' does not re-derive from "
				     "its margin through the frozen threshold"),
				*Anchor.Id));
		}
		if (!RequireClose(Anchor.RestoringNm - Anchor.OverturningNm,
		                  Anchor.MarginNm,
		                  FString::Printf(TEXT("margin relationship '%s'"),
		                                  *Anchor.Id), OutError))
		{
			return false;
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
			|| !TypedScalar(*Sensitivities,
			                TEXT("d_margin_d_support_radius"),
			                TEXT("N*m/m"), EStatusClass::DerivedOnly,
			                Anchor.PartialSensitivityRadius, OutError))
		{
			return false;
		}
		if (AnchorIds.Contains(Anchor.Id))
		{
			return Fail(OutError, FString::Printf(
				TEXT("duplicate stability anchor '%s'"), *Anchor.Id));
		}
		AnchorIds.Add(Anchor.Id);
		OutPackage.StabilityAnchors.Add(MoveTemp(Anchor));
	}

	// identity set-equality: anchors <-> baseline scenarios
	TSet<FString> BaselineIds;
	for (const FScenarioRecord& Scenario : OutPackage.Baseline.Scenarios)
	{
		BaselineIds.Add(Scenario.Id);
	}
	if (!SameIdSet(BaselineIds, AnchorIds))
	{
		return Fail(OutError, TEXT("stability anchors and baseline "
		                           "scenarios are not the same id set"));
	}

	// ---- information requests: fail-closed and consistent with mu ----
	const FNexaJsonValue* Requests =
		Stability.Json->Find(TEXT("information_requests"));
	if (!Requests || Requests->Type != ENexaJsonType::Array)
	{
		return Fail(OutError, TEXT("information_requests missing"));
	}
	for (const TSharedPtr<FNexaJsonValue>& Node : Requests->Array)
	{
		FString Name;
		if (!Node->TryGetString(TEXT("missing_value_name"), Name))
		{
			return Fail(OutError, TEXT("malformed information request"));
		}
		OutPackage.InformationRequests.Add(Name);
	}
	const bool bMuRequested = OutPackage.InformationRequests.Contains(
		TEXT("user_load_proxy.friction_coefficient_mu"));
	if (OutPackage.Baseline.bFrictionMissing != bMuRequested)
	{
		return Fail(OutError, TEXT("friction MISSING status and the mu "
		                           "information request are inconsistent"));
	}

	// ---- PS6: candidates and abstract directions ----
	struct FCandidateTuple
	{
		FString ScenarioId;
		FString Variable;
		double DerivedValue = 0.0;
	};
	TArray<FCandidateTuple> Candidates;
	const FNexaJsonValue* CandidateArray =
		Possibility.Json->Find(TEXT("candidates"));
	if (!CandidateArray || CandidateArray->Type != ENexaJsonType::Array)
	{
		return Fail(OutError, TEXT("possibility candidates missing"));
	}
	for (const TSharedPtr<FNexaJsonValue>& Node : CandidateArray->Array)
	{
		FCandidateTuple Tuple;
		if (!Node->TryGetString(TEXT("scenario_id"), Tuple.ScenarioId)
			|| !Node->TryGetString(TEXT("variable"), Tuple.Variable)
			|| !Node->TryGetNumber(TEXT("derived_value"),
			                       Tuple.DerivedValue))
		{
			return Fail(OutError, TEXT("malformed PS6 candidate"));
		}
		Candidates.Add(MoveTemp(Tuple));
	}
	struct FAbstractTuple
	{
		FString Variable;
		double DerivedValue = 0.0;
		FString Reason;
	};
	TArray<FAbstractTuple> Abstracts;
	const FNexaJsonValue* AbstractArray =
		Possibility.Json->Find(TEXT("abstract_directions"));
	if (!AbstractArray || AbstractArray->Type != ENexaJsonType::Array)
	{
		return Fail(OutError, TEXT("possibility abstract_directions "
		                           "missing"));
	}
	for (const TSharedPtr<FNexaJsonValue>& Node : AbstractArray->Array)
	{
		FAbstractTuple Tuple;
		if (!Node->TryGetString(TEXT("variable"), Tuple.Variable)
			|| !Node->TryGetNumber(TEXT("derived_value"),
			                       Tuple.DerivedValue)
			|| !Node->TryGetString(TEXT("hold_reason"), Tuple.Reason))
		{
			return Fail(OutError, TEXT("malformed PS6 abstract direction"));
		}
		Abstracts.Add(MoveTemp(Tuple));
	}

	// ---- PS7: proposals, bound to PS6 and to their own geometry ----
	const FNexaJsonValue* Proposals =
		ProposalState.Json->Find(TEXT("proposals"));
	if (!Proposals || Proposals->Type != ENexaJsonType::Array
		|| Proposals->Array.Num() == 0)
	{
		return Fail(OutError, TEXT("proposals missing or empty"));
	}
	if (Proposals->Array.Num() != Candidates.Num())
	{
		return Fail(OutError, TEXT("proposal count differs from the PS6 "
		                           "candidate count"));
	}
	for (const TSharedPtr<FNexaJsonValue>& Node : Proposals->Array)
	{
		FProposalRecord Proposal;
		FString DefinitionName, RecordedSha, CandidateScenario;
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
		if (!ExactString(Proposal.Status, TEXT("PROPOSAL")))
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
			                          Proposal.DerivedValue)
			|| !Derived->TryGetString(TEXT("scenario_id"),
			                          CandidateScenario))
		{
			return Fail(OutError, TEXT("derived_from_candidate malformed"));
		}
		// the PS7 tuple must exist verbatim among the PS6 candidates
		bool bBoundToCandidate = false;
		for (const FCandidateTuple& Tuple : Candidates)
		{
			if (ExactString(Tuple.Variable, *Proposal.Variable)
				&& ExactString(Tuple.ScenarioId, *CandidateScenario)
				&& AgreesWithinTolerance(Tuple.DerivedValue,
				                         Proposal.DerivedValue))
			{
				bBoundToCandidate = true;
				break;
			}
		}
		if (!bBoundToCandidate)
		{
			return Fail(OutError, FString::Printf(
				TEXT("proposal '%s' does not match any retained PS6 "
				     "candidate (teleported possibility)"), *Proposal.Id));
		}

		FVerifiedArtifact ProposalDefinition;
		if (!Manifest.LoadArtifact(ProposalDefinitionDir + DefinitionName,
		                           ProposalDefinition, OutError))
		{
			return false;
		}
		if (!ExactString(ProposalDefinition.Sha256, *RecordedSha))
		{
			return Fail(OutError, FString::Printf(
				TEXT("proposal definition bytes differ from the hash "
				     "recorded in the proposal state (%s)"), *Proposal.Id));
		}
		if (!ParseArticle(ProposalDefinition, Proposal.Article, OutError))
		{
			return false;
		}
		// the derived value must BE the changed geometry
		if (ExactString(Proposal.Variable, TEXT("base_radius_m")))
		{
			const FComponentRecord* Base = nullptr;
			for (const FComponentRecord& Component :
			     Proposal.Article.Components)
			{
				if (Component.Name == TEXT("base")) { Base = &Component; }
			}
			if (!RequireClose(Base->Radius, Proposal.DerivedValue,
			                  TEXT("proposal base radius vs derived value"),
			                  OutError)
				|| !RequireClose(Proposal.Article.SupportRadius,
				                 Proposal.DerivedValue,
				                 TEXT("proposal support radius vs derived "
				                      "value"), OutError))
			{
				return false;
			}
		}
		else
		{
			return Fail(OutError, FString::Printf(
				TEXT("proposal variable '%s' is not a realizable geometry "
				     "variable this build understands"),
				*Proposal.Variable));
		}
		// proposal scenarios must be the same id set as the baseline
		TSet<FString> ProposalIds;
		for (const FScenarioRecord& Scenario : Proposal.Article.Scenarios)
		{
			ProposalIds.Add(Scenario.Id);
		}
		if (!SameIdSet(ProposalIds, BaselineIds))
		{
			return Fail(OutError, TEXT("proposal scenarios differ from the "
			                           "baseline scenario set"));
		}

		const FNexaJsonValue* BeforeAfter = Node->Find(TEXT("before_after"));
		const FNexaJsonValue* Margins =
			BeforeAfter ? BeforeAfter->Find(TEXT("margins")) : nullptr;
		if (!Margins || Margins->Type != ENexaJsonType::Object
			|| Margins->Object.Num() == 0)
		{
			return Fail(OutError, TEXT("before_after margins missing"));
		}
		TSet<FString> MarginIds;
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
			// relationships enforced in production, not just in tests
			if (!RequireClose(Anchor.AfterNm - Anchor.BeforeNm,
			                  Anchor.DeltaNm,
			                  FString::Printf(TEXT("delta relationship "
			                                       "'%s'"), *Pair.Key),
			                  OutError))
			{
				return false;
			}
			const FScenarioAnchor* StabilityAnchor = nullptr;
			for (const FScenarioAnchor& Candidate :
			     OutPackage.StabilityAnchors)
			{
				if (Candidate.Id == Anchor.ScenarioId)
				{
					StabilityAnchor = &Candidate;
				}
			}
			if (!StabilityAnchor
				|| !RequireClose(Anchor.BeforeNm, StabilityAnchor->MarginNm,
				                 FString::Printf(
				                     TEXT("before margin vs stability "
				                          "anchor '%s'"), *Pair.Key),
				                 OutError)
				|| Anchor.VerdictBefore != StabilityAnchor->Verdict)
			{
				return OutError.IsEmpty()
					? Fail(OutError, TEXT("verdict_before differs from the "
					                      "stability anchor"))
					: false;
			}
			if (VerdictFromMargin(Anchor.AfterNm,
			                      OutPackage.MarginThresholdNm)
				!= Anchor.VerdictAfter)
			{
				return Fail(OutError, FString::Printf(
					TEXT("verdict_after for '%s' does not re-derive"),
					*Pair.Key));
			}
			if (MarginIds.Contains(Anchor.ScenarioId))
			{
				return Fail(OutError, TEXT("duplicate before_after row"));
			}
			MarginIds.Add(Anchor.ScenarioId);
			Proposal.MarginAnchors.Add(MoveTemp(Anchor));
		}
		if (!SameIdSet(MarginIds, BaselineIds))
		{
			return Fail(OutError, TEXT("before_after rows do not cover "
			                           "exactly the baseline scenarios"));
		}

		const FNexaJsonValue* Adverse =
			Node->Find(TEXT("adverse_consequences"));
		if (!Adverse || Adverse->Type != ENexaJsonType::Array)
		{
			return Fail(OutError, TEXT("adverse_consequences missing"));
		}
		for (const TSharedPtr<FNexaJsonValue>& Row : Adverse->Array)
		{
			FAdverseConsequence Consequence;
			if (!Row->TryGetString(TEXT("metric"), Consequence.Metric)
				|| !Row->TryGetNumber(TEXT("before"), Consequence.Before)
				|| !Row->TryGetNumber(TEXT("after"), Consequence.After))
			{
				return Fail(OutError, TEXT("adverse consequence malformed"));
			}
			Row->TryGetString(TEXT("meaning"), Consequence.Meaning);
			Proposal.AdverseConsequences.Add(MoveTemp(Consequence));
		}
		OutPackage.Proposals.Add(MoveTemp(Proposal));
	}

	// ---- non-promotable directions must mirror PS6 abstract directions ----
	const FNexaJsonValue* NonPromotable =
		ProposalState.Json->Find(TEXT("non_promotable_directions"));
	if (!NonPromotable || NonPromotable->Type != ENexaJsonType::Array)
	{
		return Fail(OutError, TEXT("non_promotable_directions missing"));
	}
	if (NonPromotable->Array.Num() != Abstracts.Num())
	{
		return Fail(OutError, TEXT("non-promotable count differs from the "
		                           "PS6 abstract-direction count"));
	}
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
		bool bMirrored = false;
		for (const FAbstractTuple& Tuple : Abstracts)
		{
			if (ExactString(Tuple.Variable, *Direction.Variable)
				&& AgreesWithinTolerance(Tuple.DerivedValue,
				                         Direction.DerivedValue)
				&& ExactString(Tuple.Reason, *Direction.Reason))
			{
				bMirrored = true;
				break;
			}
		}
		if (!bMirrored)
		{
			return Fail(OutError, FString::Printf(
				TEXT("non-promotable direction '%s' does not mirror any "
				     "retained PS6 abstract direction"),
				*Direction.Variable));
		}
		OutPackage.NonPromotableDirections.Add(MoveTemp(Direction));
	}
	return true;
}

} // namespace NexaDomain
