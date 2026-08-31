#include "Projection/NexaCustodyGateway.h"

#include "Custody/InputManifest.h"
#include "Misc/Paths.h"

bool UNexaCustodyGateway::Bootstrap(const FString& RootDir)
{
	// fail-closed: any prior state is discarded before the attempt
	CustodyState = ENexaCustodyState::NotStarted;
	Evidence = NexaDomain::FEvidencePackage();
	RefusalReason.Reset();

	FString Error;
	const TSharedPtr<NexaCustody::FInputManifest> Manifest =
		NexaCustody::FInputManifest::LoadPinned(RootDir, Error);
	if (!Manifest.IsValid())
	{
		CustodyState = ENexaCustodyState::Refused;
		RefusalReason = Error;
		return false;
	}
	if (!NexaDomain::BuildEvidencePackage(*Manifest, Evidence, Error))
	{
		CustodyState = ENexaCustodyState::Refused;
		Evidence = NexaDomain::FEvidencePackage(); // no partial data
		RefusalReason = Error;
		return false;
	}
	CustodyState = ENexaCustodyState::Verified;
	return true;
}

bool UNexaCustodyGateway::BootstrapFromProjectTree()
{
	return Bootstrap(FPaths::ConvertRelativePathToFull(
		FPaths::Combine(FPaths::ProjectDir(), TEXT("../../"))));
}
