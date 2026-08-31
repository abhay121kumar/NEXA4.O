// L2 Projection — the thin actor layer over the pure descriptors.
//
// ANexaStoolStage owns one static-mesh component per verified component
// descriptor (stable identity: the component tag is the record name). The
// four fixed overlays are re-drawn each frame FROM the overlay model —
// created once conceptually, only their values update; no pool, no queue
// (design v1.1 Rev A). Nothing in this class computes physics; it draws
// what L1/L2 models hand it, in Unreal units (1 m = 100 uu).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Projection/SceneDescriptors.h"

#include "StoolStage.generated.h"

UCLASS()
class ANexaStoolStage : public AActor
{
	GENERATED_BODY()

public:
	ANexaStoolStage();

	// (re)builds the stool meshes from verified descriptors — the ONLY way
	// geometry enters the scene
	void BuildFromDescriptors(
		const TArray<NexaProjection::FComponentDescriptor>& Descriptors);

	// draws the fixed overlay set for this frame from the overlay model
	void DrawOverlays(const NexaProjection::FOverlayModel& Overlay) const;

private:
	UPROPERTY()
	TObjectPtr<USceneComponent> Root;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> ComponentMeshes;
};
