// L2 Projection — the thin actor layer over the pure descriptors. v1.2
//
// Eighth-review corrections:
//   - exactly ONE directional light (the key). The fill is a POINT light,
//     so no two directional lights compete for forward shading (the engine
//     warning was obscuring evidence text on screen);
//   - the force arrow is drawn only when the applied load is nonzero;
//   - SetStoolComponentsHidden / SetComponentHidden expose per-component
//     visibility so the render check can segment the stool from the floor
//     by differencing real frames (no color heuristics).
//
// Seventh-review corrections (kept):
//   - VISIBLE: presentation lighting, a floor/contact plane (part of the
//     frozen article boundary), and contrasting per-material colors — all
//     PRESENTATION-ONLY visual encodings, never evidence (the HUD legend
//     says so);
//   - BUILD ONCE: geometry is built once per article definition and only
//     rebuilt when the article actually changes (scrubbing changes load
//     state, not geometry — stable visible identity); GetBuildCount()
//     exposes the guarantee to tests;
//   - overlays: force arrow at the DECLARED person offset, and TWO
//     labelled COM markers (article-only cyan, article+person magenta).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Projection/SceneDescriptors.h"

#include "StoolStage.generated.h"

class UDirectionalLightComponent;
class UStaticMeshComponent;
class UProceduralMeshComponent;

UCLASS()
class ANexaStoolStage : public AActor
{
	GENERATED_BODY()

public:
	ANexaStoolStage();

	// builds floor plane + lights once (presentation only)
	void BuildEnvironment(double FloorHalfExtentM);

	// (re)builds the stool meshes from verified descriptors — called once
	// per ARTICLE, never per scrub
	void BuildFromDescriptors(
		const TArray<NexaProjection::FComponentDescriptor>& Descriptors);

	// draws the fixed overlay set for this frame from the overlay model
	void DrawOverlays(const NexaProjection::FOverlayModel& Overlay) const;

	// maps a clicked component back to its stable record identity
	FString SubjectIdForComponent(const UPrimitiveComponent* Component) const;

	int32 GetBuildCount() const { return BuildCount; }

	// render-check support: hide the whole stool, or one named component,
	// so a frame difference isolates exactly those pixels
	void SetStoolComponentsHidden(bool bHide);
	void SetComponentHidden(const FString& ComponentName, bool bHide);

	// world-space anchor of one component (screen-region prediction)
	bool GetComponentWorldLocation(const FString& ComponentName,
	                               FVector& OutLocation) const;

	// world-space bounds of one component, for exact projected boxes
	bool GetComponentBounds(const FString& ComponentName,
	                        FVector& OutOrigin, FVector& OutExtent) const;

private:
	UPROPERTY()
	TObjectPtr<USceneComponent> Root;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> ComponentMeshes;

	// Reference-inspired appearance around the three verified components.
	// These meshes are deliberately kept outside ComponentMeshes because
	// they have no declared mass, dimensions or physics standing in PS001.
	// Their second component tag binds each visual piece to the verified
	// base/column/seat group for render-difference checks.
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> PresentationMeshes;

	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> PresentationBackrest;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> StudioMeshes;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> FloorMesh;

	// exactly one directional light; the fill is a point light so nothing
	// competes for forward shading (eighth review)
	UPROPERTY()
	TObjectPtr<UDirectionalLightComponent> KeyLight;

	UPROPERTY()
	TObjectPtr<class UPointLightComponent> FillLight;

	int32 BuildCount = 0;

	void BuildPresentationShell(
		const TArray<NexaProjection::FComponentDescriptor>& Descriptors);
};
