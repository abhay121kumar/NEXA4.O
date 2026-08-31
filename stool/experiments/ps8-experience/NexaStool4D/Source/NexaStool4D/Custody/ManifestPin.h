// L0 Custody — the compiled trust anchor.
//
// This constant IS the trust anchor for the whole PS8 evidence package
// (review 2026-08-31, fourth pass): the pin JSON on disk is only a
// candidate record; trust exists because this value is compiled into the
// binary. The custody layer hashes the manifest bytes against this constant
// BEFORE parsing them. Changing the manifest requires a new pin, a new
// build and a new freeze.
//
// Source of the value: stool/experiments/ps8-experience/
// PS8-MANIFEST-PIN-v1.1.json (manifest: PS8-INPUT-MANIFEST-v1.2.json).

#pragma once

namespace NexaCustody
{
	// SHA-256 (uppercase hex) of the exact manifest bytes.
	inline constexpr const TCHAR* ManifestPinSha256 =
		TEXT("7E74C47A745C817113001AF140487D2EFE9C0ED9D6F9354A81A1801ADAD7280A");

	// Manifest location, relative to the declared root (stool/experiments).
	inline constexpr const TCHAR* ManifestRelativePath =
		TEXT("ps8-experience/PS8-INPUT-MANIFEST-v1.2.json");

	// The only schema this build accepts.
	inline constexpr const TCHAR* ManifestSchemaVersion =
		TEXT("ps8-input-manifest-v1.2");
}
