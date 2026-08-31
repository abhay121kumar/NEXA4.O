// L0 Custody — self-contained SHA-256 (FIPS 180-4).
//
// Deliberately independent of any engine or third-party hashing so the
// custody layer's byte-verification path is fully visible and testable in
// this module. Known-answer tests live in Tests/CustodyTests.cpp.

#pragma once

#include "CoreMinimal.h"

namespace NexaCustody
{
	// SHA-256 of the buffer, as 64 uppercase hex characters.
	FString Sha256Hex(TArrayView<const uint8> Bytes);
}
