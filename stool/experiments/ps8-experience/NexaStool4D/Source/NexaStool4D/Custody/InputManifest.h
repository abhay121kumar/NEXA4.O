// L0 Custody — the pinned input manifest and the allowlisted loader.
//
// Trust chain (PS8-SYSTEM-DESIGN-v1.1 Rev A):
//   compiled pin (ManifestPin.h)
//     -> manifest bytes hashed against the pin BEFORE parsing
//       -> strict-JSON parse of that same buffer
//         -> allowlist of {path, sha256, bytes}
//           -> artifacts loaded ONLY from the allowlist, each read once
//              into a buffer, size+hash verified over that same buffer,
//              then parsed from it (no check/use gap by construction).
//
// Refusals (all fail closed with a named reason): pin mismatch, schema
// mismatch, malformed manifest, aggregate mismatch (recomputed per the
// recipe), undeclared path, absolute/traversal/backslash path, size
// mismatch, hash mismatch, strict-JSON refusal.
//
// Note on reparse/symlink escapes: paths are refused unless they resolve
// under the declared root, and content is hash-verified regardless — a
// redirected file that is not byte-identical fails custody. OS-level
// reparse detection is not attempted here.

#pragma once

#include "CoreMinimal.h"
#include "Custody/NexaJson.h"

namespace NexaCustody
{
	struct FArtifactRecord
	{
		FString Path;      // relative to the declared root, '/' separators
		FString Sha256;    // uppercase hex
		int64 Bytes = 0;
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
		// Loads and verifies the manifest under RootDir (the declared root,
		// absolute). Returns nullptr with a named OutError on any refusal.
		static TSharedPtr<FInputManifest> LoadPinned(const FString& RootDir,
		                                             FString& OutError);

		// Loads one artifact by its manifest-relative path. Refuses any
		// path not on the allowlist. Returns invalid optional + OutError.
		bool LoadArtifact(const FString& RelativePath,
		                  FVerifiedArtifact& OutArtifact,
		                  FString& OutError) const;

		const TArray<FArtifactRecord>& Records() const { return Entries; }
		const FString& ManifestSha256() const { return ManifestSha; }
		const FString& AggregateSha256() const { return Aggregate; }

	private:
		FString Root;
		FString ManifestSha;
		FString Aggregate;
		TArray<FArtifactRecord> Entries;
		TMap<FString, int32> PathIndex;

		static bool IsPathShapeSafe(const FString& RelativePath);
	};
}
