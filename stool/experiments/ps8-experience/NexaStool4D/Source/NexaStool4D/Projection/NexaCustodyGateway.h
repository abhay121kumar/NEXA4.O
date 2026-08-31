// L2 Projection — the custody GATEWAY (design v1.1 Rev A).
//
// A lifecycle-scoped gateway, NOT the authority: the frozen evidence
// package is authoritative; this subsystem is merely the single entry
// through which the app reaches it. One instance per game instance (each
// PIE instance has its own; not process-global). Bootstrap() runs the whole
// chain — compiled pin -> manifest -> custody -> domain records — and ends
// in exactly one of two states: Verified (immutable package held) or
// Refused (named reason held, NO records retained; fail-closed output).
// Nothing downstream can draw a single element without a Verified gateway.

#pragma once

#include "CoreMinimal.h"
#include "Domain/StoolRecords.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "NexaCustodyGateway.generated.h"

UENUM()
enum class ENexaCustodyState : uint8
{
	NotStarted,
	Verified,
	Refused,
};

UCLASS()
class UNexaCustodyGateway : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	// Runs pin -> custody -> domain against RootDir. Returns true iff the
	// state is Verified afterwards. On refusal the package is cleared and
	// the named reason retained for the red banner.
	bool Bootstrap(const FString& RootDir);

	// Production entry: the declared root relative to the project tree
	// (stool/experiments). PS8 runs from the repo tree by design; packaged
	// distribution is outside this bounded proof.
	bool BootstrapFromProjectTree();

	ENexaCustodyState GetCustodyState() const { return CustodyState; }
	const FString& GetRefusalReason() const { return RefusalReason; }

	// Valid ONLY in the Verified state; check GetCustodyState() first.
	const NexaDomain::FEvidencePackage& GetPackage() const
	{
		return Evidence;
	}

private:
	ENexaCustodyState CustodyState = ENexaCustodyState::NotStarted;
	NexaDomain::FEvidencePackage Evidence;
	FString RefusalReason;
};
