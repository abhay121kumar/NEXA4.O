// L0 custody detection-power tests (UE Automation, headless-capable).
// The FIRST test proves the compiled trust anchor: the constant in
// ManifestPin.h equals the pin-candidate record AND the manifest bytes on
// disk hash to it. Then: SHA-256 known answers, strict-JSON refusals,
// allowlist/verify-then-parse loader contract, tamper refusals.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Custody/InputManifest.h"
#include "Custody/ManifestPin.h"
#include "Custody/NexaJson.h"
#include "Custody/NexaSha256.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	FString DeclaredRootDir()
	{
		// ProjectDir = .../stool/experiments/ps8-experience/NexaStool4D/
		// declared root = .../stool/experiments
		return FPaths::ConvertRelativePathToFull(
			FPaths::Combine(FPaths::ProjectDir(), TEXT("../../")));
	}

	TArray<uint8> Utf8Bytes(const FString& Text)
	{
		const FTCHARToUTF8 Converter(*Text);
		TArray<uint8> Bytes;
		Bytes.Append(reinterpret_cast<const uint8*>(Converter.Get()),
		             Converter.Length());
		return Bytes;
	}

	constexpr EAutomationTestFlags CustodyTestFlags =
		EAutomationTestFlags::EditorContext
		| EAutomationTestFlags::CommandletContext
		| EAutomationTestFlags::ProductFilter;

	// Copies the real, valid evidence package (manifest + all artifacts)
	// into ScratchRoot so tests can attack a byte-identical package.
	bool BuildScratchPackage(const FString& ScratchRoot, FString& OutError)
	{
		TArray<uint8> ManifestBytes;
		if (!FFileHelper::LoadFileToArray(
			ManifestBytes,
			*FPaths::Combine(DeclaredRootDir(),
			                 NexaCustody::ManifestRelativePath)))
		{
			OutError = TEXT("cannot read real manifest");
			return false;
		}
		const FString ManifestCopy =
			FPaths::Combine(ScratchRoot, NexaCustody::ManifestRelativePath);
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(ManifestCopy),
		                                  true);
		if (!FFileHelper::SaveArrayToFile(ManifestBytes, *ManifestCopy))
		{
			OutError = TEXT("cannot write manifest copy");
			return false;
		}
		const TSharedPtr<NexaCustody::FInputManifest> Real =
			NexaCustody::FInputManifest::LoadPinned(DeclaredRootDir(),
			                                        OutError);
		if (!Real.IsValid())
		{
			return false;
		}
		for (const NexaCustody::FArtifactRecord& Record : Real->Records())
		{
			TArray<uint8> Bytes;
			if (!FFileHelper::LoadFileToArray(
				Bytes, *FPaths::Combine(DeclaredRootDir(), Record.Path)))
			{
				OutError = FString::Printf(TEXT("cannot read %s"),
				                           *Record.Path);
				return false;
			}
			const FString Destination =
				FPaths::Combine(ScratchRoot, Record.Path);
			IFileManager::Get().MakeDirectory(*FPaths::GetPath(Destination),
			                                  true);
			if (!FFileHelper::SaveArrayToFile(Bytes, *Destination))
			{
				OutError = FString::Printf(TEXT("cannot write %s"),
				                           *Record.Path);
				return false;
			}
		}
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaCustodyCompiledPinTest,
	"NexaStool4D.Custody.A_CompiledPin", CustodyTestFlags)
bool FNexaCustodyCompiledPinTest::RunTest(const FString& Parameters)
{
	// 1) the pin-candidate record agrees with the compiled constant
	const FString PinPath = FPaths::Combine(
		DeclaredRootDir(), TEXT("ps8-experience/PS8-MANIFEST-PIN-v1.1.json"));
	TArray<uint8> PinBytes;
	UTEST_TRUE(TEXT("pin record readable"),
	           FFileHelper::LoadFileToArray(PinBytes, *PinPath));
	FString Error;
	const TSharedPtr<NexaCustody::FNexaJsonValue> Pin =
		NexaCustody::ParseStrictJson(PinBytes, Error);
	UTEST_TRUE(FString::Printf(TEXT("pin record parses (%s)"), *Error),
	           Pin.IsValid());
	FString RecordedSha;
	UTEST_TRUE(TEXT("pin record carries manifest_sha256"),
	           Pin->TryGetString(TEXT("manifest_sha256"), RecordedSha));
	UTEST_EQUAL(TEXT("compiled constant equals the pin-candidate record"),
	            FString(NexaCustody::ManifestPinSha256), RecordedSha);

	// 2) the manifest bytes on disk hash to the compiled constant
	const FString ManifestPath = FPaths::Combine(
		DeclaredRootDir(), NexaCustody::ManifestRelativePath);
	TArray<uint8> ManifestBytes;
	UTEST_TRUE(TEXT("manifest readable"),
	           FFileHelper::LoadFileToArray(ManifestBytes, *ManifestPath));
	UTEST_EQUAL(TEXT("manifest bytes hash to the compiled pin"),
	            NexaCustody::Sha256Hex(ManifestBytes),
	            FString(NexaCustody::ManifestPinSha256));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaCustodySha256KnownAnswersTest,
	"NexaStool4D.Custody.Sha256KnownAnswers", CustodyTestFlags)
bool FNexaCustodySha256KnownAnswersTest::RunTest(const FString& Parameters)
{
	UTEST_EQUAL(TEXT("SHA-256 of empty input"),
	            NexaCustody::Sha256Hex(TArrayView<const uint8>()),
	            FString(TEXT("E3B0C44298FC1C149AFBF4C8996FB92427AE41E464"
	                         "9B934CA495991B7852B855")));
	const TArray<uint8> Abc = Utf8Bytes(TEXT("abc"));
	UTEST_EQUAL(TEXT("SHA-256 of 'abc'"), NexaCustody::Sha256Hex(Abc),
	            FString(TEXT("BA7816BF8F01CFEA414140DE5DAE2223B00361A396"
	                         "177A9CB410FF61F20015AD")));
	// spans the two-block padding boundary (56 bytes)
	const TArray<uint8> Long = Utf8Bytes(
		TEXT("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq"));
	UTEST_EQUAL(TEXT("SHA-256 of the 56-byte NIST vector"),
	            NexaCustody::Sha256Hex(Long),
	            FString(TEXT("248D6A61D20638B8E5C026930C3E6039A33CE45964"
	                         "FF2167F6ECEDD419DB06C1")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaCustodyStrictJsonRefusalsTest,
	"NexaStool4D.Custody.StrictJsonRefusals", CustodyTestFlags)
bool FNexaCustodyStrictJsonRefusalsTest::RunTest(const FString& Parameters)
{
	FString Error;

	UTEST_FALSE(TEXT("duplicate key refused"),
	            NexaCustody::ParseStrictJson(
	                Utf8Bytes(TEXT("{\"a\": 1, \"a\": 2}")), Error)
	            .IsValid());
	UTEST_TRUE(TEXT("duplicate-key error is named"),
	           Error.Contains(TEXT("duplicate JSON key")));

	Error.Empty();
	UTEST_FALSE(TEXT("NaN refused"),
	            NexaCustody::ParseStrictJson(
	                Utf8Bytes(TEXT("{\"v\": NaN}")), Error).IsValid());
	UTEST_TRUE(TEXT("NaN error is named"),
	           Error.Contains(TEXT("non-finite")));

	Error.Empty();
	UTEST_FALSE(TEXT("Infinity refused"),
	            NexaCustody::ParseStrictJson(
	                Utf8Bytes(TEXT("{\"v\": Infinity}")), Error).IsValid());

	Error.Empty();
	UTEST_FALSE(TEXT("-Infinity refused"),
	            NexaCustody::ParseStrictJson(
	                Utf8Bytes(TEXT("{\"v\": -Infinity}")), Error).IsValid());

	Error.Empty();
	UTEST_FALSE(TEXT("trailing content refused"),
	            NexaCustody::ParseStrictJson(
	                Utf8Bytes(TEXT("{} {}")), Error).IsValid());

	Error.Empty();
	const TSharedPtr<NexaCustody::FNexaJsonValue> Good =
		NexaCustody::ParseStrictJson(Utf8Bytes(
			TEXT("{\"s\": \"x\", \"n\": -1.5e3, \"a\": [true, null]}")),
			Error);
	UTEST_TRUE(FString::Printf(TEXT("valid JSON parses (%s)"), *Error),
	           Good.IsValid());
	double Number = 0.0;
	UTEST_TRUE(TEXT("number field reads"),
	           Good->TryGetNumber(TEXT("n"), Number));
	UTEST_EQUAL(TEXT("number value"), Number, -1500.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaCustodyManifestLoadsTest,
	"NexaStool4D.Custody.ManifestLoadsAndAggregates", CustodyTestFlags)
bool FNexaCustodyManifestLoadsTest::RunTest(const FString& Parameters)
{
	FString Error;
	const TSharedPtr<NexaCustody::FInputManifest> Manifest =
		NexaCustody::FInputManifest::LoadPinned(DeclaredRootDir(), Error);
	UTEST_TRUE(FString::Printf(TEXT("pinned manifest loads (%s)"), *Error),
	           Manifest.IsValid());
	UTEST_EQUAL(TEXT("manifest lists the 8-file package"),
	            Manifest->Records().Num(), 8);
	// every artifact on the allowlist verifies and parses
	for (const NexaCustody::FArtifactRecord& Record : Manifest->Records())
	{
		NexaCustody::FVerifiedArtifact Artifact;
		FString LoadError;
		UTEST_TRUE(FString::Printf(TEXT("verifies+parses: %s (%s)"),
		                           *Record.Path, *LoadError),
		           Manifest->LoadArtifact(Record.Path, Artifact, LoadError));
		UTEST_EQUAL(TEXT("returned hash matches the manifest record"),
		            Artifact.Sha256, Record.Sha256);
		UTEST_TRUE(TEXT("parsed JSON present"), Artifact.Json.IsValid());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaCustodyAllowlistRefusalsTest,
	"NexaStool4D.Custody.AllowlistRefusals", CustodyTestFlags)
bool FNexaCustodyAllowlistRefusalsTest::RunTest(const FString& Parameters)
{
	FString Error;
	const TSharedPtr<NexaCustody::FInputManifest> Manifest =
		NexaCustody::FInputManifest::LoadPinned(DeclaredRootDir(), Error);
	UTEST_TRUE(TEXT("pinned manifest loads"), Manifest.IsValid());

	NexaCustody::FVerifiedArtifact Artifact;

	// an EXISTING file under the root, but undeclared -> refused
	FString LoadError;
	UTEST_FALSE(TEXT("undeclared existing path refused"),
	            Manifest->LoadArtifact(
	                TEXT("ps8-experience/PS8-MANIFEST-PIN-v1.1.json"),
	                Artifact, LoadError));
	UTEST_TRUE(TEXT("undeclared-path error is named"),
	           LoadError.Contains(TEXT("not on the manifest allowlist")));

	LoadError.Empty();
	UTEST_FALSE(TEXT("traversal path refused"),
	            Manifest->LoadArtifact(
	                TEXT("../experiments/ps1-contract/"
	                     "PS001-PROOF-CONTRACT-v1.1.json"),
	                Artifact, LoadError));

	LoadError.Empty();
	UTEST_FALSE(TEXT("absolute path refused"),
	            Manifest->LoadArtifact(
	                TEXT("D:/personal project/NEXA-4/stool/experiments/"
	                     "ps1-contract/PS001-PROOF-CONTRACT-v1.1.json"),
	                Artifact, LoadError));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaCustodyTamperRefusalsTest,
	"NexaStool4D.Custody.TamperRefusals", CustodyTestFlags)
bool FNexaCustodyTamperRefusalsTest::RunTest(const FString& Parameters)
{
	// scratch root under Saved/ (gitignored, on D:) with a tampered copy
	const FString ScratchRoot = FPaths::ConvertRelativePathToFull(
		FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("CustodyTests")));
	const FString ScratchManifestDir =
		FPaths::Combine(ScratchRoot, TEXT("ps8-experience"));
	IFileManager::Get().MakeDirectory(*ScratchManifestDir, true);

	// 1) tampered manifest bytes -> pin refusal
	TArray<uint8> ManifestBytes;
	UTEST_TRUE(TEXT("manifest readable"),
	           FFileHelper::LoadFileToArray(
	               ManifestBytes,
	               *FPaths::Combine(DeclaredRootDir(),
	                                NexaCustody::ManifestRelativePath)));
	ManifestBytes.Add(uint8(' '));  // one appended byte
	const FString TamperedManifestPath = FPaths::Combine(
		ScratchRoot, NexaCustody::ManifestRelativePath);
	UTEST_TRUE(TEXT("tampered manifest written"),
	           FFileHelper::SaveArrayToFile(ManifestBytes,
	                                        *TamperedManifestPath));
	FString Error;
	UTEST_FALSE(TEXT("tampered manifest refused"),
	            NexaCustody::FInputManifest::LoadPinned(ScratchRoot, Error)
	            .IsValid());
	UTEST_TRUE(TEXT("pin-mismatch error is named"),
	           Error.Contains(TEXT("compiled pin")));

	// 2) genuine manifest + tampered artifact -> hash refusal
	//    (copy the real package into scratch, then flip one artifact byte)
	FString LoadError;
	const TSharedPtr<NexaCustody::FInputManifest> Real =
		NexaCustody::FInputManifest::LoadPinned(DeclaredRootDir(), LoadError);
	UTEST_TRUE(TEXT("real manifest loads"), Real.IsValid());
	// write the REAL manifest bytes into scratch
	ManifestBytes.Pop();  // undo the appended byte
	UTEST_TRUE(TEXT("real manifest copied to scratch"),
	           FFileHelper::SaveArrayToFile(ManifestBytes,
	                                        *TamperedManifestPath));
	for (const NexaCustody::FArtifactRecord& Record : Real->Records())
	{
		TArray<uint8> ArtifactBytes;
		UTEST_TRUE(TEXT("artifact readable"),
		           FFileHelper::LoadFileToArray(
		               ArtifactBytes,
		               *FPaths::Combine(DeclaredRootDir(), Record.Path)));
		const FString Destination =
			FPaths::Combine(ScratchRoot, Record.Path);
		IFileManager::Get().MakeDirectory(
			*FPaths::GetPath(Destination), true);
		UTEST_TRUE(TEXT("artifact copied"),
		           FFileHelper::SaveArrayToFile(ArtifactBytes,
		                                        *Destination));
	}
	const TSharedPtr<NexaCustody::FInputManifest> Scratch =
		NexaCustody::FInputManifest::LoadPinned(ScratchRoot, LoadError);
	UTEST_TRUE(FString::Printf(TEXT("scratch package loads (%s)"),
	                           *LoadError),
	           Scratch.IsValid());
	// flip one byte inside one artifact (same size -> only the hash catches)
	const NexaCustody::FArtifactRecord& Victim = Scratch->Records()[0];
	TArray<uint8> VictimBytes;
	const FString VictimPath = FPaths::Combine(ScratchRoot, Victim.Path);
	UTEST_TRUE(TEXT("victim readable"),
	           FFileHelper::LoadFileToArray(VictimBytes, *VictimPath));
	VictimBytes[VictimBytes.Num() / 2] ^= 0x01u;
	UTEST_TRUE(TEXT("victim tampered"),
	           FFileHelper::SaveArrayToFile(VictimBytes, *VictimPath));
	NexaCustody::FVerifiedArtifact Artifact;
	LoadError.Empty();
	UTEST_FALSE(TEXT("tampered artifact refused"),
	            Scratch->LoadArtifact(Victim.Path, Artifact, LoadError));
	UTEST_TRUE(TEXT("hash-mismatch error is named"),
	           LoadError.Contains(TEXT("hashes to")));

	IFileManager::Get().DeleteDirectory(*ScratchRoot, false, true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaCustodyOutputClearingTest,
	"NexaStool4D.Custody.OutputClearingOnRefusal", CustodyTestFlags)
bool FNexaCustodyOutputClearingTest::RunTest(const FString& Parameters)
{
	// L0 review defect 2: a refusal must never leave previously verified
	// data in the caller's output object.
	FString Error;
	const TSharedPtr<NexaCustody::FInputManifest> Manifest =
		NexaCustody::FInputManifest::LoadPinned(DeclaredRootDir(), Error);
	UTEST_TRUE(TEXT("pinned manifest loads"), Manifest.IsValid());

	NexaCustody::FVerifiedArtifact Artifact;
	FString LoadError;
	UTEST_TRUE(TEXT("first load succeeds"),
	           Manifest->LoadArtifact(Manifest->Records()[0].Path,
	                                  Artifact, LoadError));
	UTEST_TRUE(TEXT("first load populated"), Artifact.Json.IsValid());

	// reuse the SAME output object for a refused load
	UTEST_FALSE(TEXT("undeclared path refused"),
	            Manifest->LoadArtifact(
	                TEXT("ps8-experience/PS8-MANIFEST-PIN-v1.1.json"),
	                Artifact, LoadError));
	UTEST_TRUE(TEXT("path cleared"), Artifact.Path.IsEmpty());
	UTEST_TRUE(TEXT("hash cleared"), Artifact.Sha256.IsEmpty());
	UTEST_EQUAL(TEXT("bytes cleared"), Artifact.Bytes, int64(0));
	UTEST_FALSE(TEXT("JSON cleared"), Artifact.Json.IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaCustodyJunctionEscapeTest,
	"NexaStool4D.Custody.JunctionEscapeRefusal", CustodyTestFlags)
bool FNexaCustodyJunctionEscapeTest::RunTest(const FString& Parameters)
{
	// L0 review defect 1: a junction under the root resolving OUTSIDE it
	// must be refused even when the target file is byte-identical (content
	// custody alone would pass; location custody must refuse).
	const FString ScratchRoot = FPaths::ConvertRelativePathToFull(
		FPaths::Combine(FPaths::ProjectSavedDir(),
		                TEXT("CustodyJunction/root")));
	const FString OutsideDir = FPaths::ConvertRelativePathToFull(
		FPaths::Combine(FPaths::ProjectSavedDir(),
		                TEXT("CustodyJunction/outside")));
	IFileManager::Get().DeleteDirectory(
		*FPaths::GetPath(ScratchRoot), false, true);

	FString Error;
	UTEST_TRUE(FString::Printf(TEXT("scratch package builds (%s)"), *Error),
	           BuildScratchPackage(ScratchRoot, Error));
	const TSharedPtr<NexaCustody::FInputManifest> Scratch =
		NexaCustody::FInputManifest::LoadPinned(ScratchRoot, Error);
	UTEST_TRUE(FString::Printf(TEXT("scratch package loads (%s)"), *Error),
	           Scratch.IsValid());

	// pick the artifact under ps1-contract/ and relocate its whole
	// directory outside the root, byte-identical
	const NexaCustody::FArtifactRecord* Victim = nullptr;
	for (const NexaCustody::FArtifactRecord& Record : Scratch->Records())
	{
		if (Record.Path.StartsWith(TEXT("ps1-contract/")))
		{
			Victim = &Record;
			break;
		}
	}
	UTEST_NOT_NULL(TEXT("contract artifact present"), Victim);

	const FString InsideDir =
		FPaths::Combine(ScratchRoot, TEXT("ps1-contract"));
	const FString FileName = FPaths::GetCleanFilename(Victim->Path);
	TArray<uint8> Bytes;
	UTEST_TRUE(TEXT("victim readable"),
	           FFileHelper::LoadFileToArray(
	               Bytes, *FPaths::Combine(InsideDir, FileName)));
	IFileManager::Get().MakeDirectory(*OutsideDir, true);
	UTEST_TRUE(TEXT("byte-identical outside copy written"),
	           FFileHelper::SaveArrayToFile(
	               Bytes, *FPaths::Combine(OutsideDir, FileName)));
	UTEST_TRUE(TEXT("inside directory removed"),
	           IFileManager::Get().DeleteDirectory(*InsideDir, false, true));

	// real NTFS junction: root/ps1-contract -> outside (no admin needed)
	int32 ReturnCode = -1;
	FString StdOut, StdErr;
	const FString Args = FString::Printf(
		TEXT("/c mklink /J \"%s\" \"%s\""),
		*InsideDir.Replace(TEXT("/"), TEXT("\\")),
		*OutsideDir.Replace(TEXT("/"), TEXT("\\")));
	FPlatformProcess::ExecProcess(TEXT("cmd.exe"), *Args, &ReturnCode,
	                              &StdOut, &StdErr);
	UTEST_EQUAL(FString::Printf(TEXT("junction created (%s%s)"),
	                            *StdOut, *StdErr), ReturnCode, 0);

	// content custody would PASS here (bytes identical); location custody
	// must refuse
	NexaCustody::FVerifiedArtifact Artifact;
	FString LoadError;
	UTEST_FALSE(TEXT("junction escape refused"),
	            Scratch->LoadArtifact(Victim->Path, Artifact, LoadError));
	UTEST_TRUE(FString::Printf(TEXT("escape error is named (%s)"),
	                           *LoadError),
	           LoadError.Contains(TEXT("outside the declared root")));
	UTEST_FALSE(TEXT("no data leaked on refusal"), Artifact.Json.IsValid());

	IFileManager::Get().DeleteDirectory(
		*FPaths::GetPath(ScratchRoot), false, true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNexaCustodySchemaRefusalsTest,
	"NexaStool4D.Custody.ManifestSchemaRefusals", CustodyTestFlags)
bool FNexaCustodySchemaRefusalsTest::RunTest(const FString& Parameters)
{
	// L0 review: exact numeric/hash/recipe validation, proven through the
	// LoadWithExpectedSha test seam (forged manifests cannot pass the
	// production pin, which is the point of the pin).
	const FString ScratchRoot = FPaths::ConvertRelativePathToFull(
		FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("CustodySchema")));

	const FString GoodRecipe =
		TEXT("per file: path NUL bytes NUL sha256; entries joined by LF "
		     "with trailing LF; aggregate = SHA256 of that text");
	const FString Sha64 = FString::ChrN(64, TEXT('A'));

	struct FCase
	{
		const TCHAR* Name;
		FString Body;
		const TCHAR* ExpectedFragment;
	};
	const FString Head = FString::Printf(
		TEXT("{\"schema_version\": \"%s\", \"aggregate_recipe\": \"%s\", "),
		NexaCustody::ManifestSchemaVersion, *GoodRecipe);
	TArray<FCase> Cases;
	Cases.Add({TEXT("fractional bytes"),
		Head + FString::Printf(
			TEXT("\"files\": [{\"path\": \"a.json\", \"sha256\": \"%s\", "
			     "\"bytes\": 10.5}], \"aggregate_sha256\": \"%s\"}"),
			*Sha64, *Sha64),
		TEXT("non-integer or negative byte count")});
	Cases.Add({TEXT("negative bytes"),
		Head + FString::Printf(
			TEXT("\"files\": [{\"path\": \"a.json\", \"sha256\": \"%s\", "
			     "\"bytes\": -3}], \"aggregate_sha256\": \"%s\"}"),
			*Sha64, *Sha64),
		TEXT("non-integer or negative byte count")});
	Cases.Add({TEXT("malformed sha256 (63 chars)"),
		Head + FString::Printf(
			TEXT("\"files\": [{\"path\": \"a.json\", \"sha256\": \"%s\", "
			     "\"bytes\": 3}], \"aggregate_sha256\": \"%s\"}"),
			*FString::ChrN(63, TEXT('A')), *Sha64),
		TEXT("malformed sha256")});
	Cases.Add({TEXT("malformed sha256 (lowercase/non-hex)"),
		Head + FString::Printf(
			TEXT("\"files\": [{\"path\": \"a.json\", \"sha256\": \"%s\", "
			     "\"bytes\": 3}], \"aggregate_sha256\": \"%s\"}"),
			*FString::ChrN(64, TEXT('z')), *Sha64),
		TEXT("malformed sha256")});
	Cases.Add({TEXT("unsupported recipe"),
		FString::Printf(
			TEXT("{\"schema_version\": \"%s\", \"aggregate_recipe\": "
			     "\"some other recipe\", \"files\": [{\"path\": \"a.json\", "
			     "\"sha256\": \"%s\", \"bytes\": 3}], "
			     "\"aggregate_sha256\": \"%s\"}"),
			NexaCustody::ManifestSchemaVersion, *Sha64, *Sha64),
		TEXT("unsupported or missing aggregate_recipe")});

	for (const FCase& Case : Cases)
	{
		const FString ManifestPath = FPaths::Combine(
			ScratchRoot, NexaCustody::ManifestRelativePath);
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(ManifestPath),
		                                  true);
		const FTCHARToUTF8 Utf8(*Case.Body);
		TArray<uint8> Bytes;
		Bytes.Append(reinterpret_cast<const uint8*>(Utf8.Get()),
		             Utf8.Length());
		UTEST_TRUE(TEXT("forged manifest written"),
		           FFileHelper::SaveArrayToFile(Bytes, *ManifestPath));
		const FString ForgedSha = NexaCustody::Sha256Hex(Bytes);
		FString Error;
		UTEST_FALSE(FString::Printf(TEXT("refused: %s"), Case.Name),
		            NexaCustody::FInputManifest::LoadWithExpectedSha(
		                ScratchRoot, ForgedSha, Error).IsValid());
		UTEST_TRUE(FString::Printf(TEXT("named refusal for %s (%s)"),
		                           Case.Name, *Error),
		           Error.Contains(Case.ExpectedFragment));
	}

	IFileManager::Get().DeleteDirectory(*ScratchRoot, false, true);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
