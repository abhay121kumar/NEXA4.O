// L0 Custody — the pinned input manifest and the allowlisted loader. v1.1
//
// Trust chain (PS8-SYSTEM-DESIGN-v1.1 Rev A):
//   compiled pin (ManifestPin.h)
//     -> manifest bytes hashed against the pin BEFORE parsing
//       -> strict-JSON parse of that same buffer
//         -> schema validated exactly (bytes: finite non-negative integer;
//            sha256: exactly 64 hex; aggregate recipe: the one supported
//            version; aggregate recomputed and compared)
//           -> allowlist of {path, sha256, bytes}
//             -> artifacts loaded ONLY from the allowlist; per artifact the
//                OS-FINAL path (reparse points/junctions/symlinks resolved
//                via GetFinalPathNameByHandle) must remain under the
//                OS-final declared root, THEN the file is read once into a
//                buffer, size+hash verified over that same buffer, then
//                parsed from it (no check/use gap by construction).
//
// v1.1 corrections (L0 review, 31 Aug 2026):
//   1. LOCATION custody implemented, not just content custody: a junction/
//      symlink beneath the root that resolves outside it is refused even
//      when the target bytes are hash-identical (the manifest's promise
//      "traversal, symlink and reparse escapes are refused" is now code).
//   2. Fail-closed output: OutArtifact is cleared on entry and populated
//      only after every check succeeds — a refusal can never leave a
//      previously verified artifact in the caller's output.
//   3. Exact schema validation (bytes / sha256 / recipe) with named
//      refusals.

#pragma once

#include "CoreMinimal.h"
#include "Custody/NexaJson.h"

namespace NexaCustody
{
	struct FArtifactRecord
	{
		FString Path;      // relative to the declared root, '/' separators
		FString Sha256;    // exactly 64 uppercase hex characters
		int64 Bytes = 0;   // finite, non-negative integer in the manifest
	};

	struct FVerifiedArtifact
	{
		FString Path;
		FString Sha256;
		int64 Bytes = 0;
		TSharedPtr<FNexaJsonValue> Json;
	};

	class FInputManifest
	{
	public:
		// Production entry: verifies the manifest bytes against the
		// COMPILED pin, then validates and indexes it.
		static TSharedPtr<FInputManifest> LoadPinned(const FString& RootDir,
		                                             FString& OutError);

		// Test seam for the post-pin guards: identical behaviour but the
		// expected manifest hash is a parameter, so forged manifests can be
		// used to prove each schema refusal. Production code must only call
		// LoadPinned.
		static TSharedPtr<FInputManifest> LoadWithExpectedSha(
			const FString& RootDir, const FString& ExpectedManifestSha,
			FString& OutError);

		// Loads one artifact by its manifest-relative path. Clears
		// OutArtifact first; populates it only if EVERY check succeeds.
		bool LoadArtifact(const FString& RelativePath,
		                  FVerifiedArtifact& OutArtifact,
		                  FString& OutError) const;

		const TArray<FArtifactRecord>& Records() const { return Entries; }
		const FString& ManifestSha256() const { return ManifestSha; }
		const FString& AggregateSha256() const { return Aggregate; }

	private:
		FString Root;        // OS-final resolved root, trailing separator
		FString ManifestSha;
		FString Aggregate;
		TArray<FArtifactRecord> Entries;
		TMap<FString, int32> PathIndex;

		static bool IsPathShapeSafe(const FString& RelativePath);
	};
}
