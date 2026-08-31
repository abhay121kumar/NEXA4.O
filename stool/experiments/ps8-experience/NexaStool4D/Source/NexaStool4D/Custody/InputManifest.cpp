#include "Custody/InputManifest.h"

#include "Custody/ManifestPin.h"
#include "Custody/NexaSha256.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace NexaCustody
{

namespace
{
	bool ReadFileOnce(const FString& AbsolutePath, TArray<uint8>& OutBytes,
	                  FString& OutError)
	{
		if (!FFileHelper::LoadFileToArray(OutBytes, *AbsolutePath))
		{
			OutError = FString::Printf(
				TEXT("custody refusal: cannot read '%s'"), *AbsolutePath);
			return false;
		}
		return true;
	}
}

bool FInputManifest::IsPathShapeSafe(const FString& RelativePath)
{
	if (RelativePath.IsEmpty()
		|| RelativePath.Contains(TEXT("\\"))
		|| RelativePath.Contains(TEXT(".."))
		|| RelativePath.StartsWith(TEXT("/"))
		|| RelativePath.Contains(TEXT(":")))
	{
		return false;
	}
	return true;
}

TSharedPtr<FInputManifest> FInputManifest::LoadPinned(const FString& RootDir,
                                                      FString& OutError)
{
	const FString ManifestPath = FPaths::ConvertRelativePathToFull(
		FPaths::Combine(RootDir, ManifestRelativePath));

	// single buffer: hash THIS, parse THIS
	TArray<uint8> Bytes;
	if (!ReadFileOnce(ManifestPath, Bytes, OutError))
	{
		return nullptr;
	}
	const FString ActualSha = Sha256Hex(Bytes);
	if (ActualSha != ManifestPinSha256)
	{
		OutError = FString::Printf(
			TEXT("custody refusal: manifest hash %s does not match the "
			     "compiled pin %s — the evidence package is not the one "
			     "this build was frozen against"),
			*ActualSha, ManifestPinSha256);
		return nullptr;
	}

	FString ParseError;
	const TSharedPtr<FNexaJsonValue> Json = ParseStrictJson(Bytes, ParseError);
	if (!Json)
	{
		OutError = FString::Printf(
			TEXT("custody refusal: manifest strict-JSON error: %s"),
			*ParseError);
		return nullptr;
	}

	FString Schema;
	if (!Json->TryGetString(TEXT("schema_version"), Schema)
		|| Schema != ManifestSchemaVersion)
	{
		OutError = FString::Printf(
			TEXT("custody refusal: manifest schema '%s' is not '%s'"),
			*Schema, ManifestSchemaVersion);
		return nullptr;
	}

	const FNexaJsonValue* Files = Json->Find(TEXT("files"));
	if (!Files || Files->Type != ENexaJsonType::Array
		|| Files->Array.Num() == 0)
	{
		OutError = TEXT("custody refusal: manifest 'files' missing or empty");
		return nullptr;
	}

	TSharedPtr<FInputManifest> Manifest = MakeShared<FInputManifest>();
	Manifest->Root = FPaths::ConvertRelativePathToFull(RootDir);
	Manifest->ManifestSha = ActualSha;

	// entries + aggregate recomputation per the frozen recipe:
	// per file: path NUL bytes NUL sha256; entries joined by LF with
	// trailing LF; aggregate = SHA256 of that text.
	TArray<uint8> AggregateText;
	for (const TSharedPtr<FNexaJsonValue>& Entry : Files->Array)
	{
		FArtifactRecord Record;
		double BytesNumber = 0.0;
		if (!Entry.IsValid()
			|| Entry->Type != ENexaJsonType::Object
			|| !Entry->TryGetString(TEXT("path"), Record.Path)
			|| !Entry->TryGetString(TEXT("sha256"), Record.Sha256)
			|| !Entry->TryGetNumber(TEXT("bytes"), BytesNumber))
		{
			OutError = TEXT("custody refusal: malformed manifest entry");
			return nullptr;
		}
		Record.Bytes = int64(BytesNumber);
		if (!IsPathShapeSafe(Record.Path))
		{
			OutError = FString::Printf(
				TEXT("custody refusal: unsafe manifest path '%s'"),
				*Record.Path);
			return nullptr;
		}
		if (Manifest->PathIndex.Contains(Record.Path))
		{
			OutError = FString::Printf(
				TEXT("custody refusal: duplicate manifest path '%s'"),
				*Record.Path);
			return nullptr;
		}

		const FTCHARToUTF8 PathUtf8(*Record.Path);
		AggregateText.Append(
			reinterpret_cast<const uint8*>(PathUtf8.Get()),
			PathUtf8.Length());
		AggregateText.Add(0);
		const FTCHARToUTF8 BytesUtf8(
			*FString::Printf(TEXT("%lld"), Record.Bytes));
		AggregateText.Append(
			reinterpret_cast<const uint8*>(BytesUtf8.Get()),
			BytesUtf8.Length());
		AggregateText.Add(0);
		const FTCHARToUTF8 ShaUtf8(*Record.Sha256);
		AggregateText.Append(
			reinterpret_cast<const uint8*>(ShaUtf8.Get()),
			ShaUtf8.Length());
		AggregateText.Add('\n');

		Manifest->PathIndex.Add(Record.Path, Manifest->Entries.Num());
		Manifest->Entries.Add(MoveTemp(Record));
	}
	// the recipe joins entries by LF and ends with a trailing LF, which the
	// per-entry '\n' above already produces

	FString DeclaredAggregate;
	if (!Json->TryGetString(TEXT("aggregate_sha256"), DeclaredAggregate))
	{
		OutError = TEXT("custody refusal: manifest aggregate_sha256 missing");
		return nullptr;
	}
	Manifest->Aggregate = Sha256Hex(AggregateText);
	if (Manifest->Aggregate != DeclaredAggregate)
	{
		OutError = FString::Printf(
			TEXT("custody refusal: recomputed aggregate %s differs from the "
			     "declared %s"),
			*Manifest->Aggregate, *DeclaredAggregate);
		return nullptr;
	}
	return Manifest;
}

bool FInputManifest::LoadArtifact(const FString& RelativePath,
                                  FVerifiedArtifact& OutArtifact,
                                  FString& OutError) const
{
	// ALLOWLIST rule: only manifest-listed paths may ever be opened; a
	// request for any undeclared path is refused; unrelated files under the
	// root are ignored (no directory scan).
	const int32* Index = PathIndex.Find(RelativePath);
	if (!Index)
	{
		OutError = FString::Printf(
			TEXT("custody refusal: '%s' is not on the manifest allowlist"),
			*RelativePath);
		return false;
	}
	const FArtifactRecord& Record = Entries[*Index];

	// canonical containment under the declared root
	const FString Absolute = FPaths::ConvertRelativePathToFull(
		FPaths::Combine(Root, Record.Path));
	if (!Absolute.StartsWith(Root))
	{
		OutError = FString::Printf(
			TEXT("custody refusal: '%s' escapes the declared root"),
			*Record.Path);
		return false;
	}

	// single buffer: size and hash verified over the SAME bytes parsed
	TArray<uint8> Bytes;
	if (!ReadFileOnce(Absolute, Bytes, OutError))
	{
		return false;
	}
	if (int64(Bytes.Num()) != Record.Bytes)
	{
		OutError = FString::Printf(
			TEXT("custody refusal: '%s' is %d bytes, manifest declares %lld"),
			*Record.Path, Bytes.Num(), Record.Bytes);
		return false;
	}
	const FString ActualSha = Sha256Hex(Bytes);
	if (ActualSha != Record.Sha256)
	{
		OutError = FString::Printf(
			TEXT("custody refusal: '%s' hashes to %s, manifest declares %s"),
			*Record.Path, *ActualSha, *Record.Sha256);
		return false;
	}

	FString ParseError;
	const TSharedPtr<FNexaJsonValue> Json = ParseStrictJson(Bytes, ParseError);
	if (!Json)
	{
		OutError = FString::Printf(
			TEXT("custody refusal: '%s' strict-JSON error: %s"),
			*Record.Path, *ParseError);
		return false;
	}

	OutArtifact.Path = Record.Path;
	OutArtifact.Sha256 = ActualSha;
	OutArtifact.Bytes = Record.Bytes;
	OutArtifact.Json = Json;
	return true;
}

} // namespace NexaCustody
