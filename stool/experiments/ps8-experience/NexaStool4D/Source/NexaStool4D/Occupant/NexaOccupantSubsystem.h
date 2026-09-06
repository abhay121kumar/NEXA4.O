// L4 Occupant - the process-wide holder of the occupant state.
//
// SINGLETON (engine-scoped, as a game instance subsystem) for one reason
// that matters: the anthropometry dataset is loaded and hashed EXACTLY ONCE
// per process. If it were re-read per frame it could change mid-session, and
// then two numbers on the same screen could come from two different
// populations without anyone noticing.
//
// It also owns the DECLARED context - bench height, work distance, footring,
// caster layout, seat travel. None of that is in the verified article. Every
// piece carries its provenance, and the screen labels it declared. An
// undeclared context is left undeclared: the application produces open
// questions instead of default numbers.
//
// PRODUCER/CONSUMER: the travel sweep is heavy (hundreds of postures). It is
// computed on demand into an immutable snapshot which the game thread swaps
// in. The drawing layer only ever reads a complete snapshot.

#pragma once

#include "CoreMinimal.h"
#include "Domain/StoolRecords.h"
#include "LoadCases/LoadCaseFactory.h"
#include "Motion/TravelSweep.h"
#include "Occupant/Anthropometry.h"
#include "Occupant/OccupantPosture.h"
#include "Occupant/OccupantSnapshot.h"
#include "Stability/StabilityField.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "NexaOccupantSubsystem.generated.h"

UCLASS()
class UNexaOccupantSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// ---- what was loaded, and what was refused ----------------------
	bool IsDatasetLoaded() const { return Dataset.bLoaded; }
	const NexaOccupant::FAnthropometryDataset& GetDataset() const
	{
		return Dataset;
	}
	const FString& GetDatasetError() const { return DatasetError; }
	const NexaOccupant::FWorkContext& GetContext() const { return Context; }

	// ---- the EFFECTIVE context: declared record + accepted proposals ----
	// The declared context is a RECORD and is never mutated. An accepted
	// proposal (capability F.2) overrides a value here instead, and every
	// computation - posture, fit, assessments, catalogues, sweep - reads
	// THIS one. Per-session: a fresh session starts from the declared
	// record, with the proposal-state files as the history.
	const NexaOccupant::FWorkContext& GetEffectiveContext() const
	{
		return EffectiveContext;
	}
	// the one adjustable this domain declares
	void SetFootringProposalOverride(double HeightM);
	void ClearFootringProposalOverride();
	bool HasFootringProposalOverride() const
	{
		return bFootringOverride;
	}
	const NexaStability::FCasterLayout& GetCasterLayout() const
	{
		return CasterLayout;
	}
	const NexaMotion::FTravelRange& GetTravel() const { return Travel; }

	// ---- what the user is looking at --------------------------------
	int32 GetPersonIndex() const { return PersonIndex; }
	void CyclePerson(int32 Delta);
	NexaOccupant::EPosture GetPosture() const { return CurrentPosture; }
	void CyclePosture(int32 Delta);
	bool IsOccupantVisible() const { return bShowOccupant; }
	void ToggleOccupant() { bShowOccupant = !bShowOccupant; }
	bool IsRoseVisible() const { return bShowRose; }
	void ToggleRose() { bShowRose = !bShowRose; }

	// Recomputes everything for the given article. Cheap enough to call on
	// change (not per frame): one posture, 42 load cases, 360 samples.
	FNexaOccupantSnapshot Evaluate(
		const NexaDomain::FArticleRecord& Article) const;

	// The heavy one. Computed on request only, and cached until invalidated.
	const NexaMotion::FSweepResult& GetSweep(
		const NexaDomain::FArticleRecord& Article);
	void InvalidateSweep() { bSweepValid = false; }

private:
	void LoadDeclaredContext();

	NexaOccupant::FAnthropometryDataset Dataset;
	FString DatasetError;

	NexaOccupant::FWorkContext Context;
	NexaOccupant::FWorkContext EffectiveContext;
	bool bFootringOverride = false;
	double FootringOverrideM = 0.0;
	// declared + overrides -> EffectiveContext; sweeps invalidated
	void RebuildEffectiveContext();
	NexaStability::FCasterLayout CasterLayout;
	NexaMotion::FTravelRange Travel;

	int32 PersonIndex = 0;
	NexaOccupant::EPosture CurrentPosture =
		NexaOccupant::EPosture::LeanForwardToWork;
	bool bShowOccupant = true;
	bool bShowRose = true;

	NexaMotion::FSweepResult CachedSweep;
	bool bSweepValid = false;
};
