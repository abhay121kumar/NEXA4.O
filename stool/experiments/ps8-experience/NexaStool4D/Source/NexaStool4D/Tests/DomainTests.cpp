// L1 domain detection-power tests, v1.1 (sixth review):
// - the PRODUCTION verdict gate re-derives verdicts (a forged verdict with a
//   correct margin is DISAGREEMENT);
// - identity is enforced inside the production checks;
// - non-finite runtime inputs are DISAGREEMENT, never a verdict;
// - all six verdict words round-trip; non-canonical spellings refused;
// - end-to-end forged packages (unit substitution, status case change,
//   PS6 candidate substitution, proposal-geometry mismatch, scenario-id
//   substitution) are refused by name — built as REAL packages on disk and
//   loaded through the custody test seam with a recomputed manifest.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Custody/InputManifest.h"
#include "Custody/ManifestPin.h"
#include "Custody/NexaSha256.h"
#include "Domain/DomainTypes.h"
#include "Domain/MarginProjector.h"
#include "Domain/StoolRecords.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#include <limits>

namespace
{
	FString DomainDeclaredRootDir()
	{
		return FPaths::ConvertRelativePathToFull(
			FPaths::Combine(FPaths::ProjectDir(), TEXT("../../")));
	}

	constexpr EAutomationTestFlags DomainTestFlags =
		EAutomationTestFlags::EditorContext
		| EAutomationTestFlags::CommandletContext
		| EAutomationTestFlags::ProductFilter;

	bool BuildPackage(NexaDomain::FEvidencePackage& OutPackage,
	                  FString& OutError)
	{
		const TSharedPtr<NexaCustody::FInputManifest> Manifest =
			NexaCustody::FInputManifest::LoadPinned(DomainDeclaredRootDir(),
			                                        OutError);
		if (!Manifest.IsValid())
		{
			return false;
		}
		return NexaDomain::BuildEvidencePackage(*Manifest, OutPackage,
		                                        OutError);
	}

	const NexaDomain::FScenarioRecord* FindScenario(
		const NexaDomain::FArticleRecord& Article, const FString& Id)
	{
		for (const NexaDomain::FScenarioRecord& Scenario : Article.Scenarios)
		{
			if (Scenario.Id == Id)
			{
				return &Scenario;
			}
		}
		return nullptr;
	}

	// Copies the real package into ScratchRoot, applies a text mutation to
	// one artifact, recomputes a minimal manifest over the mutated files,
	// and returns that manifest's sha for the custody test seam.
	bool BuildForgedPackage(const FString& ScratchRoot,
	                        const FString& MutatedRelativePath,
	                        const FString& OldText, const FString& NewText,
	                        FString& OutManifestSha, FString& OutError)
	{
		FString LoadError;
		const TSharedPtr<NexaCustody::FInputManifest> Real =
			NexaCustody::FInputManifest::LoadPinned(DomainDeclaredRootDir(),
			                                        LoadError);
		if (!Real.IsValid())
		{
			OutError = LoadError;
			return false;
		}
		bool bMutationApplied = false;
		for (const NexaCustody::FArtifactRecord& Record : Real->Records())
		{
			FString Content;
			if (!FFileHelper::LoadFileToString(
				Content,
				*FPaths::Combine(DomainDeclaredRootDir(), Record.Path)))
			{
				OutError = FString::Printf(TEXT("cannot read %s"),
				                           *Record.Path);
				return false;
			}
			if (Record.Path == MutatedRelativePath)
			{
				if (!Content.Contains(OldText))
				{
					OutError = FString::Printf(
						TEXT("mutation pattern not found in %s"),
						*Record.Path);
					return false;
				}
				Content.ReplaceInline(*OldText, *NewText,
				                      ESearchCase::CaseSensitive);
				bMutationApplied = true;
			}
			const FString Destination =
				FPaths::Combine(ScratchRoot, Record.Path);
			IFileManager::Get().MakeDirectory(*FPaths::GetPath(Destination),
			                                  true);
			if (!FFileHelper::SaveStringToFile(
				Content, *Destination,
				FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
			{
				OutError = FString::Printf(TEXT("cannot write %s"),
				                           *Record.Path);
				return false;
			}
		}
		if (!bMutationApplied)
		{
			OutError = TEXT("mutated path is not in the manifest");
			return false;
		}

		// REBIND the provenance chain like a determined forger would:
		// downstream artifacts record upstream hashes, so after a mutation
		// the recorded bindings must be patched with the new hashes —
		// otherwise the binding guard fires before the deep semantic guard
		// under test ever runs (defense in depth).
		TMap<FString, FString> OriginalSha;
		for (const NexaCustody::FArtifactRecord& Record : Real->Records())
		{
			OriginalSha.Add(Record.Path, Record.Sha256);
		}
		auto ShaOf = [&ScratchRoot](const FString& RelativePath) -> FString
		{
			TArray<uint8> Bytes;
			FFileHelper::LoadFileToArray(
				Bytes, *FPaths::Combine(ScratchRoot, RelativePath));
			return NexaCustody::Sha256Hex(Bytes);
		};
		auto PatchSha = [&ScratchRoot](const FString& RelativePath,
		                               const FString& Old,
		                               const FString& New)
		{
			FString Content;
			const FString Absolute =
				FPaths::Combine(ScratchRoot, RelativePath);
			FFileHelper::LoadFileToString(Content, *Absolute);
			Content.ReplaceInline(*Old, *New, ESearchCase::CaseSensitive);
			FFileHelper::SaveStringToFile(
				Content, *Absolute,
				FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		};
		const FString DefinitionRel =
			TEXT("ps2-article/PS2-ARTICLE-DEFINITION-v1.3.json");
		const FString StabilityRel =
			TEXT("ps5-physics/run-v1.3/STABILITY-STATE-v1.3.json");
		const FString PossibilityRel =
			TEXT("ps6-possibility/run-v1.3/POSSIBILITY-STATE-v1.3.json");
		const FString ProposalStateRel =
			TEXT("ps7-proposal/run-v1.3/PROPOSAL-STATE-v1.3.json");
		const FString ProposalDefRel =
			TEXT("ps7-proposal/run-v1.3/PS001-DEFINITION-1.4-proposal-1"
			     ".json");
		// order matters: upstream first, recomputing after each patch wave
		const FString NewDefSha = ShaOf(DefinitionRel);
		for (const TCHAR* Dependent :
		     { TEXT("ps2-article/run-v1.3/ARTICLE-STATE-v1.3.json"),
		       TEXT("ps4-math/run-v1.3/MASS-PROPERTIES-v1.3.json"),
		       *StabilityRel, *PossibilityRel, *ProposalStateRel })
		{
			PatchSha(Dependent, OriginalSha[DefinitionRel], NewDefSha);
		}
		PatchSha(PossibilityRel, OriginalSha[StabilityRel],
		         ShaOf(StabilityRel));
		PatchSha(ProposalStateRel, OriginalSha[PossibilityRel],
		         ShaOf(PossibilityRel));
		PatchSha(ProposalStateRel, OriginalSha[ProposalDefRel],
		         ShaOf(ProposalDefRel));

		// minimal manifest over the (mutated) scratch files, per the recipe
		FString Files;
		TArray<uint8> AggregateText;
		for (const NexaCustody::FArtifactRecord& Record : Real->Records())
		{
			TArray<uint8> Bytes;
			FFileHelper::LoadFileToArray(
				Bytes, *FPaths::Combine(ScratchRoot, Record.Path));
			const FString Sha = NexaCustody::Sha256Hex(Bytes);
			Files += FString::Printf(
				TEXT("%s{\"path\": \"%s\", \"sha256\": \"%s\", "
				     "\"bytes\": %d}"),
				Files.IsEmpty() ? TEXT("") : TEXT(", "),
				*Record.Path, *Sha, Bytes.Num());
			const FTCHARToUTF8 PathUtf8(*Record.Path);
			AggregateText.Append(
				reinterpret_cast<const uint8*>(PathUtf8.Get()),
				PathUtf8.Length());
			AggregateText.Add(0);
			const FTCHARToUTF8 SizeUtf8(
				*FString::Printf(TEXT("%d"), Bytes.Num()));
			AggregateText.Append(
				reinterpret_cast<const uint8*>(SizeUtf8.Get()),
				SizeUtf8.Length());
			AggregateText.Add(0);
			const FTCHARToUTF8 ShaUtf8(*Sha);
			AggregateText.Append(
				reinterpret_cast<const uint8*>(ShaUtf8.Get()),
				ShaUtf8.Length());
			AggregateText.Add('\n');
		}
		const FString Manifest = FString::Printf(
			TEXT("{\"schema_version\": \"%s\", \"aggregate_recipe\": "
			     "\"per file: path NUL bytes NUL sha256; entries joined by "
			     "LF with trailing LF; aggregate = SHA256 of that text\", "
			     "\"files\": [%s], \"aggregate_sha256\": \"%s\"}"),
			NexaCustody::ManifestSchemaVersion, *Files,
			*NexaCustody::Sha256Hex(AggregateText));
		const FString ManifestPath = FPaths::Combine(
			ScratchRoot, NexaCustody::ManifestRelativePath);
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(ManifestPath),
		                                  true);
		if (!FFileHelper::SaveStringToFile(
			Manifest, *ManifestPath,
			FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
		{
			OutError = TEXT("cannot write forged manifest");
			return false;
		}
		TArray<uint8> ManifestBytes;
		FFileHelper::LoadFileToArray(ManifestBytes, *ManifestPath);
		OutManifestSha = NexaCustody::Sha256Hex(ManifestBytes);
		return true;
	}

	// runs one forged-package case: custody must ACCEPT (bytes are
	// internally consistent), the DOMAIN build must refuse by name
	bool ExpectDomainRefusal(FAutomationTestBase& Test, const FString& Tag,
	                         const FString& MutatedRelativePath,
	                         const FString& OldText, const FString& NewText,
	                         const FString& ExpectedFragment)
	{
		const FString ScratchRoot = FPaths::ConvertRelativePathToFull(
			FPaths::Combine(FPaths::ProjectSavedDir(),
			                TEXT("DomainForge"), Tag));
		IFileManager::Get().DeleteDirectory(*ScratchRoot, false, true);
		FString ManifestSha, Error;
		if (!Test.TestTrue(
			FString::Printf(TEXT("%s: forged package builds (%s)"), *Tag,
			                *Error),
			BuildForgedPackage(ScratchRoot, MutatedRelativePath, OldText,
			                   NewText, ManifestSha, Error)))
		{
			return false;
		}
		const TSharedPtr<NexaCustody::FInputManifest> Manifest =
			NexaCustody::FInputManifest::LoadWithExpectedSha(
				ScratchRoot, ManifestSha, Error);
		if (!Test.TestTrue(
			FString::Printf(TEXT("%s: custody accepts consistent bytes "
			                     "(%s)"), *Tag, *Error),
			Manifest.IsValid()))
		{
			return false;
		}
		NexaDomain::FEvidencePackage Package;
		const bool bBuilt = NexaDomain::BuildEvidencePackage(
			*Manifest, Package, Error);
		Test.TestFalse(
			FString::Printf(TEXT("%s: domain build refused"), *Tag), bBuilt);
		Test.TestTrue(
			FString::Printf(TEXT("%s: refusal is named (%s)"), *Tag, *Error),
			Error.Contains(ExpectedFragment));
		IFileManager::Get().DeleteDirectory(*ScratchRoot, false, true);
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaDomainRecordsBuildTest,
	"NexaStool4D.Domain.RecordsBuildFromVerifiedPackage", DomainTestFlags)
bool FNexaDomainRecordsBuildTest::RunTest(const FString& Parameters)
{
	NexaDomain::FEvidencePackage Package;
	FString Error;
	UTEST_TRUE(FString::Printf(TEXT("package builds (%s)"), *Error),
	           BuildPackage(Package, Error));

	UTEST_EQUAL(TEXT("three components"),
	            Package.Baseline.Components.Num(), 3);
	UTEST_EQUAL(TEXT("two scenarios"),
	            Package.Baseline.Scenarios.Num(), 2);
	UTEST_EQUAL(TEXT("two stability anchors"),
	            Package.StabilityAnchors.Num(), 2);
	UTEST_EQUAL(TEXT("one proposal"), Package.Proposals.Num(), 1);
	UTEST_EQUAL(TEXT("proposal variable"),
	            Package.Proposals[0].Variable,
	            FString(TEXT("base_radius_m")));
	UTEST_EQUAL(TEXT("one non-promotable direction"),
	            Package.NonPromotableDirections.Num(), 1);
	UTEST_EQUAL(TEXT("column direction held"),
	            Package.NonPromotableDirections[0].Reason,
	            FString(TEXT("PHYSICAL_MEANS_UNSPECIFIED")));
	UTEST_TRUE(TEXT("friction is MISSING"),
	           Package.Baseline.bFrictionMissing);
	UTEST_EQUAL(TEXT("one information request"),
	            Package.InformationRequests.Num(), 1);
	UTEST_EQUAL(TEXT("contract threshold is 5 N*m"),
	            Package.MarginThresholdNm, 5.0);
	// production (not test) already recomputed mass, stacking, support
	// radius, margin relationships and verdict derivations, or the build
	// above would have refused
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaDomainBaselineAgreementTest,
	"NexaStool4D.Domain.BaselineAgreementAtFullLoad", DomainTestFlags)
bool FNexaDomainBaselineAgreementTest::RunTest(const FString& Parameters)
{
	NexaDomain::FEvidencePackage Package;
	FString Error;
	UTEST_TRUE(FString::Printf(TEXT("package builds (%s)"), *Error),
	           BuildPackage(Package, Error));

	for (const NexaDomain::FScenarioAnchor& Anchor :
	     Package.StabilityAnchors)
	{
		const NexaDomain::FScenarioRecord* Scenario =
			FindScenario(Package.Baseline, Anchor.Id);
		UTEST_NOT_NULL(TEXT("anchor scenario exists"), Scenario);
		const NexaDomain::FProjectionCheck Check =
			NexaDomain::CheckBaselineAtFullLoad(
				Package.Baseline, *Scenario, Anchor,
				Package.MarginThresholdNm);
		UTEST_TRUE(FString::Printf(
			TEXT("%s: projected %.9f agrees with anchor %.9f (%s)"),
			*Anchor.Id, Check.ProjectedMarginNm, Check.AnchorMarginNm,
			*Check.Note),
		           Check.bAgrees);
		UTEST_EQUAL(TEXT("display verdict equals the re-derived verdict"),
		            uint8(Check.DisplayVerdict), uint8(Anchor.Verdict));
		const double MarginAtZero = NexaDomain::ComputeMarginAtT(
			Package.Baseline, *Scenario, 0.0);
		UTEST_TRUE(TEXT("margin(0) equals the restoring anchor"),
		           NexaDomain::AgreesWithinTolerance(MarginAtZero,
		                                             Anchor.RestoringNm));
		const double MarginAtHalf = NexaDomain::ComputeMarginAtT(
			Package.Baseline, *Scenario, 0.5);
		UTEST_TRUE(TEXT("margin decreases with load"),
		           MarginAtZero > MarginAtHalf
		           && MarginAtHalf > Check.ProjectedMarginNm);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaDomainProposalAgreementTest,
	"NexaStool4D.Domain.ProposalAgreementAtFullLoad", DomainTestFlags)
bool FNexaDomainProposalAgreementTest::RunTest(const FString& Parameters)
{
	NexaDomain::FEvidencePackage Package;
	FString Error;
	UTEST_TRUE(FString::Printf(TEXT("package builds (%s)"), *Error),
	           BuildPackage(Package, Error));
	const NexaDomain::FProposalRecord& Proposal = Package.Proposals[0];
	UTEST_EQUAL(TEXT("two margin anchors"),
	            Proposal.MarginAnchors.Num(), 2);
	for (const NexaDomain::FProposalMarginAnchor& Anchor :
	     Proposal.MarginAnchors)
	{
		const NexaDomain::FScenarioRecord* Scenario =
			FindScenario(Proposal.Article, Anchor.ScenarioId);
		UTEST_NOT_NULL(TEXT("scenario exists"), Scenario);
		const NexaDomain::FProjectionCheck Check =
			NexaDomain::CheckProposalAtFullLoad(
				Proposal, *Scenario, Anchor, Package.MarginThresholdNm);
		UTEST_TRUE(FString::Printf(
			TEXT("%s: proposal projection %.9f agrees with %.9f (%s)"),
			*Anchor.ScenarioId, Check.ProjectedMarginNm,
			Check.AnchorMarginNm, *Check.Note),
		           Check.bAgrees);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaDomainProductionVerdictGateTest,
	"NexaStool4D.Domain.ProductionVerdictGate", DomainTestFlags)
bool FNexaDomainProductionVerdictGateTest::RunTest(const FString& Parameters)
{
	// review defect 1: correct margin + FORGED verdict must be DISAGREEMENT
	// from the PRODUCTION check, with the frozen values preserved
	NexaDomain::FEvidencePackage Package;
	FString Error;
	UTEST_TRUE(FString::Printf(TEXT("package builds (%s)"), *Error),
	           BuildPackage(Package, Error));
	NexaDomain::FScenarioAnchor Forged = Package.StabilityAnchors[1];
	UTEST_EQUAL(TEXT("S2 is the failing scenario"),
	            uint8(Forged.Verdict),
	            uint8(NexaDomain::EVerdict::BoundedScenarioNotSatisfied));
	Forged.Verdict = NexaDomain::EVerdict::BoundedScenarioSatisfied;

	const NexaDomain::FScenarioRecord* Scenario =
		FindScenario(Package.Baseline, Forged.Id);
	UTEST_NOT_NULL(TEXT("scenario present"), Scenario);
	const NexaDomain::FProjectionCheck Check =
		NexaDomain::CheckBaselineAtFullLoad(
			Package.Baseline, *Scenario, Forged,
			Package.MarginThresholdNm);
	UTEST_FALSE(TEXT("forged verdict does not pass"), Check.bAgrees);
	UTEST_EQUAL(TEXT("display is DISAGREEMENT"),
	            uint8(Check.DisplayVerdict),
	            uint8(NexaDomain::EVerdict::Disagreement));
	UTEST_TRUE(TEXT("refusal names the verdict re-derivation"),
	           Check.Note.Contains(TEXT("does not re-derive")));

	// identity mismatch is also a production DISAGREEMENT
	const NexaDomain::FScenarioRecord* Other =
		FindScenario(Package.Baseline, Package.StabilityAnchors[0].Id);
	const NexaDomain::FProjectionCheck Mismatch =
		NexaDomain::CheckBaselineAtFullLoad(
			Package.Baseline, *Other, Package.StabilityAnchors[1],
			Package.MarginThresholdNm);
	UTEST_EQUAL(TEXT("identity mismatch is DISAGREEMENT"),
	            uint8(Mismatch.DisplayVerdict),
	            uint8(NexaDomain::EVerdict::Disagreement));
	UTEST_TRUE(TEXT("identity refusal is named"),
	           Mismatch.Note.Contains(TEXT("identity mismatch")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaDomainNonFiniteRuntimeTest,
	"NexaStool4D.Domain.NonFiniteRuntimeIsDisagreement", DomainTestFlags)
bool FNexaDomainNonFiniteRuntimeTest::RunTest(const FString& Parameters)
{
	using NexaDomain::EVerdict;
	const double NaN = std::numeric_limits<double>::quiet_NaN();

	UTEST_EQUAL(TEXT("NaN margin is DISAGREEMENT, never UNDERDETERMINED"),
	            uint8(NexaDomain::VerdictFromMargin(NaN, 5.0)),
	            uint8(EVerdict::Disagreement));
	UTEST_EQUAL(TEXT("NaN threshold is DISAGREEMENT"),
	            uint8(NexaDomain::VerdictFromMargin(1.0, NaN)),
	            uint8(EVerdict::Disagreement));

	NexaDomain::FEvidencePackage Package;
	FString Error;
	UTEST_TRUE(FString::Printf(TEXT("package builds (%s)"), *Error),
	           BuildPackage(Package, Error));
	const NexaDomain::FScenarioAnchor& Anchor = Package.StabilityAnchors[0];
	const NexaDomain::FScenarioRecord* Scenario =
		FindScenario(Package.Baseline, Anchor.Id);
	// NaN timeline propagates into DISAGREEMENT, not a verdict
	const double NanMargin = NexaDomain::ComputeMarginAtT(
		Package.Baseline, *Scenario, NaN);
	UTEST_FALSE(TEXT("NaN timeline yields no finite margin"),
	            FMath::IsFinite(NanMargin));
	NexaDomain::FScenarioAnchor NanAnchor = Anchor;
	NanAnchor.MarginNm = NaN;
	const NexaDomain::FProjectionCheck Check =
		NexaDomain::CheckBaselineAtFullLoad(
			Package.Baseline, *Scenario, NanAnchor,
			Package.MarginThresholdNm);
	UTEST_EQUAL(TEXT("non-finite anchor is DISAGREEMENT"),
	            uint8(Check.DisplayVerdict),
	            uint8(NexaDomain::EVerdict::Disagreement));
	UTEST_TRUE(TEXT("non-finite refusal is named"),
	           Check.Note.Contains(TEXT("non-finite")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaDomainDerivedClearanceTest,
	"NexaStool4D.Domain.DerivedClearance", DomainTestFlags)
bool FNexaDomainDerivedClearanceTest::RunTest(const FString& Parameters)
{
	NexaDomain::FEvidencePackage Package;
	FString Error;
	UTEST_TRUE(FString::Printf(TEXT("package builds (%s)"), *Error),
	           BuildPackage(Package, Error));
	for (const NexaDomain::FProposalMarginAnchor& Anchor :
	     Package.Proposals[0].MarginAnchors)
	{
		if (Anchor.ScenarioId != TEXT("S2-EDGE-LEAN-STRONG-PUSH"))
		{
			continue;
		}
		const double Clearance = NexaDomain::DeriveThresholdClearanceNm(
			Anchor.AfterNm, Package.MarginThresholdNm);
		UTEST_TRUE(TEXT("clearance positive"), Clearance > 0.0);
		UTEST_TRUE(TEXT("clearance is the numerical guard, not a robust "
		                "margin"), Clearance < 1e-3);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaDomainForgedPackageRefusalsTest,
	"NexaStool4D.Domain.ForgedPackageRefusals", DomainTestFlags)
bool FNexaDomainForgedPackageRefusalsTest::RunTest(const FString& Parameters)
{
	// each case: bytes internally consistent (custody accepts), semantics
	// forged (domain must refuse by name)
	ExpectDomainRefusal(*this, TEXT("unit-substitution"),
		TEXT("ps2-article/PS2-ARTICLE-DEFINITION-v1.3.json"),
		TEXT("\"kg/m^3\""), TEXT("\"kg/mm^3\""),
		TEXT("unit substitution"));

	ExpectDomainRefusal(*this, TEXT("status-case-change"),
		TEXT("ps2-article/PS2-ARTICLE-DEFINITION-v1.3.json"),
		TEXT("\"SOURCED\""), TEXT("\"sourced\""),
		TEXT("status refusal"));

	ExpectDomainRefusal(*this, TEXT("ps6-candidate-substitution"),
		TEXT("ps6-possibility/run-v1.3/POSSIBILITY-STATE-v1.3.json"),
		TEXT("\"base_radius_m\""), TEXT("\"seat_height_m\""),
		TEXT("teleported possibility"));

	ExpectDomainRefusal(*this, TEXT("proposal-geometry-mismatch"),
		TEXT("ps7-proposal/run-v1.3/PS001-DEFINITION-1.4-proposal-1.json"),
		TEXT("0.2098874896867728"), TEXT("0.2222"),
		TEXT("vs derived value"));

	ExpectDomainRefusal(*this, TEXT("scenario-id-substitution"),
		TEXT("ps5-physics/run-v1.3/STABILITY-STATE-v1.3.json"),
		TEXT("\"S1-CENTRED-LIGHT-REACH\""), TEXT("\"S1-RENAMED\""),
		TEXT("same id set"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaDomainToleranceAndVerdictMapTest,
	"NexaStool4D.Domain.ToleranceAndCanonicalVerdicts", DomainTestFlags)
bool FNexaDomainToleranceAndVerdictMapTest::RunTest(const FString& Parameters)
{
	UTEST_TRUE(TEXT("near-zero agreement via the absolute term"),
	           NexaDomain::AgreesWithinTolerance(0.0, 5e-13));
	UTEST_FALSE(TEXT("near-zero disagreement beyond the absolute term"),
	            NexaDomain::AgreesWithinTolerance(0.0, 1e-9));
	UTEST_TRUE(TEXT("large-value agreement via the relative term"),
	           NexaDomain::AgreesWithinTolerance(1.0e6, 1.0e6 + 5.0e-4));
	UTEST_FALSE(TEXT("large-value disagreement beyond the relative term"),
	            NexaDomain::AgreesWithinTolerance(1.0e6, 1.0e6 + 5.0e-3));

	// ALL SIX verdict words round-trip exactly (review: DISAGREEMENT too)
	using NexaDomain::EVerdict;
	const EVerdict All[] = {
		EVerdict::BoundedScenarioSatisfied,
		EVerdict::BoundedScenarioNotSatisfied,
		EVerdict::Underdetermined, EVerdict::Hold,
		EVerdict::InformationRequest, EVerdict::Disagreement };
	for (const EVerdict Verdict : All)
	{
		EVerdict Parsed;
		UTEST_TRUE(TEXT("canonical text round-trips"),
		           NexaDomain::ParseVerdict(
		               NexaDomain::VerdictText(Verdict), Parsed));
		UTEST_EQUAL(TEXT("round-trip identity"),
		            uint8(Parsed), uint8(Verdict));
	}
	EVerdict Unused;
	UTEST_FALSE(TEXT("friendly rephrasing is refused"),
	            NexaDomain::ParseVerdict(TEXT("Looks stable!"), Unused));
	UTEST_FALSE(TEXT("lowercase spelling is refused"),
	            NexaDomain::ParseVerdict(
	                TEXT("bounded_scenario_satisfied"), Unused));

	UTEST_EQUAL(TEXT("margin above threshold"),
	            uint8(NexaDomain::VerdictFromMargin(5.0, 5.0)),
	            uint8(EVerdict::BoundedScenarioSatisfied));
	UTEST_EQUAL(TEXT("negative margin"),
	            uint8(NexaDomain::VerdictFromMargin(-0.001, 5.0)),
	            uint8(EVerdict::BoundedScenarioNotSatisfied));
	UTEST_EQUAL(TEXT("the [0, threshold) band is UNDERDETERMINED"),
	            uint8(NexaDomain::VerdictFromMargin(2.5, 5.0)),
	            uint8(EVerdict::Underdetermined));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
