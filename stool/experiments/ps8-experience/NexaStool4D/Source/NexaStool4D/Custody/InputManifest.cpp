#include "Custody/InputManifest.h"

#include "Custody/ManifestPin.h"
#include "Custody/NexaSha256.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <windows.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

namespace NexaCustody
{

namespace
{
	// the one aggregate recipe this implementation supports; a manifest
	// declaring anything else is refused (guard against silent recipe drift)
	const TCHAR* SupportedAggregateRecipe =
		TEXT("per file: path NUL bytes NUL sha256; entries joined by LF "
		     "with trailing LF; aggregate = SHA256 of that text");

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

	bool IsUppercaseHex64(const FString& Text)
	{
		if (Text.Len() != 64)
		{
			return false;
		}
		for (const TCHAR C : Text)
		{
			const bool bDigit = (C >= TEXT('0') && C <= TEXT('9'));
			const bool bUpper = (C >= TEXT('A') && C <= TEXT('F'));
			if (!bDigit && !bUpper)
			{
				return false;
			}
		}
		return true;
	}

	// Resolves the OS-FINAL path (junctions/symlinks/reparse points
	// followed) so location custody holds even when a link's textual path
	// sits under the root. Fails closed when resolution is unavailable.
	bool GetOsFinalPath(const FString& InPath, bool bDirectory,
	                    FString& OutFinal, FString& OutError)
	{
#if PLATFORM_WINDOWS
		const DWORD Flags = bDirectory ? FILE_FLAG_BACKUP_SEMANTICS
		                               : FILE_ATTRIBUTE_NORMAL;
		const HANDLE Handle = CreateFileW(
			*InPath, 0 /* query metadata only */,
			FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
			nullptr, OPEN_EXISTING, Flags, nullptr);
		if (Handle == INVALID_HANDLE_VALUE)
		{
			OutError = FString::Printf(
				TEXT("custody refusal: cannot resolve final path of '%s' "
				     "(GetLastError=%u)"),
				*InPath, uint32(GetLastError()));
			return false;
		}
		WCHAR Buffer[4096];
		const DWORD Length = GetFinalPathNameByHandleW(
			Handle, Buffer, UE_ARRAY_COUNT(Buffer),
			FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);
		CloseHandle(Handle);
		if (Length == 0 || Length >= UE_ARRAY_COUNT(Buffer))
		{
			OutError = FString::Printf(
				TEXT("custody refusal: final-path resolution failed for "
				     "'%s'"), *InPath);
			return false;
		}
		FString Final(Buffer);
		if (Final.StartsWith(TEXT("\\\\?\\UNC\\")))
		{
			OutError = FString::Printf(
				TEXT("custody refusal: '%s' resolves to a network (UNC) "
				     "location"), *InPath);
			return false;
		}
		Final.RemoveFromStart(TEXT("\\\\?\\"));
		Final.ReplaceInline(TEXT("\\"), TEXT("/"));
		OutFinal = Final;
		return true;
#else
		OutFinal = FPaths::ConvertRelativePathToFull(InPath);
		return true;
#endif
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
	return LoadWithExpectedSha(RootDir, ManifestPinSha256, OutError);
}

TSharedPtr<FInputManifest> FInputManifest::LoadWithExpectedSha(
	const FString& RootDir, const FString& ExpectedManifestSha,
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
	if (ActualSha != ExpectedManifestSha)
	{
		OutError = FString::Printf(
			TEXT("custody refusal: manifest hash %s does not match the "
			     "compiled pin %s — the evidence package is not the one "
			     "this build was frozen against"),
			*ActualSha, *ExpectedManifestSha);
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

	// FString's == is case-insensitive in UE; custody vocabulary is exact
	FString Schema;
	if (!Json->TryGetString(TEXT("schema_version"), Schema)
		|| !Schema.Equals(ManifestSchemaVersion, ESearchCase::CaseSensitive))
	{
		OutError = FString::Printf(
			TEXT("custody refusal: manifest schema '%s' is not '%s'"),
			*Schema, ManifestSchemaVersion);
		return nullptr;
	}

	FString Recipe;
	if (!Json->TryGetString(TEXT("aggregate_recipe"), Recipe)
		|| !Recipe.Equals(SupportedAggregateRecipe,
		                  ESearchCase::CaseSensitive))
	{
		OutError = TEXT("custody refusal: unsupported or missing "
		                "aggregate_recipe declaration");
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
	Manifest->ManifestSha = ActualSha;

	// location custody anchor: the OS-final root, with trailing separator
	FString FinalRoot;
	if (!GetOsFinalPath(FPaths::ConvertRelativePathToFull(RootDir),
	                    /*bDirectory*/ true, FinalRoot, OutError))
	{
		return nullptr;
	}
	if (!FinalRoot.EndsWith(TEXT("/")))
	{
		FinalRoot += TEXT("/");
	}
	Manifest->Root = FinalRoot;

	// entries + aggregate recomputation per the frozen recipe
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
		// bytes: finite non-negative integer (parser guarantees finite)
		if (BytesNumber < 0.0
			|| BytesNumber != FMath::FloorToDouble(BytesNumber)
			|| BytesNumber > 9007199254740992.0 /* 2^53 */)
		{
			OutError = FString::Printf(
				TEXT("custody refusal: entry '%s' declares a non-integer "
				     "or negative byte count"), *Record.Path);
			return nullptr;
		}
		Record.Bytes = int64(BytesNumber);
		if (!IsUppercaseHex64(Record.Sha256))
		{
			OutError = FString::Printf(
				TEXT("custody refusal: entry '%s' declares a malformed "
				     "sha256 (must be exactly 64 uppercase hex characters)"),
				*Record.Path);
			return nullptr;
		}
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

	FString DeclaredAggregate;
	if (!Json->TryGetString(TEXT("aggregate_sha256"), DeclaredAggregate))
	{
		OutError = TEXT("custody refusal: manifest aggregate_sha256 missing");
		return nullptr;
	}
	if (!IsUppercaseHex64(DeclaredAggregate))
	{
		OutError = TEXT("custody refusal: malformed aggregate_sha256");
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
	// fail-closed output: a refusal can never leave prior verified data
	OutArtifact = FVerifiedArtifact();
	OutError.Reset();

	// ALLOWLIST rule: only manifest-listed paths may ever be opened
	const int32* Index = PathIndex.Find(RelativePath);
	if (!Index)
	{
		OutError = FString::Printf(
			TEXT("custody refusal: '%s' is not on the manifest allowlist"),
			*RelativePath);
		return false;
	}
	const FArtifactRecord& Record = Entries[*Index];

	// LOCATION custody: the OS-final path (reparse points followed) must
	// remain under the OS-final root — a junction/symlink escaping the root
	// is refused even when its target bytes are hash-identical
	const FString Lexical = FPaths::ConvertRelativePathToFull(
		FPaths::Combine(Root, Record.Path));
	FString FinalPath;
	if (!GetOsFinalPath(Lexical, /*bDirectory*/ false, FinalPath, OutError))
	{
		return false;
	}
	if (!FinalPath.StartsWith(Root, ESearchCase::IgnoreCase))
	{
		OutError = FString::Printf(
			TEXT("custody refusal: '%s' resolves to '%s', outside the "
			     "declared root '%s' (reparse/symlink escape)"),
			*Record.Path, *FinalPath, *Root);
		return false;
	}

	// single buffer: size and hash verified over the SAME bytes parsed
	TArray<uint8> Bytes;
	if (!ReadFileOnce(FinalPath, Bytes, OutError))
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

	// populate ONLY now, after every check succeeded
	FVerifiedArtifact Verified;
	Verified.Path = Record.Path;
	Verified.Sha256 = ActualSha;
	Verified.Bytes = Record.Bytes;
	Verified.Json = Json;
	OutArtifact = MoveTemp(Verified);
	return true;
}

} // namespace NexaCustody
