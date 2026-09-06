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
#include "Occupant/OccupantPosture.h"
#include "Projection/SceneDescriptors.h"
#include "Stability/StabilityField.h"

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

	// Resizes the floor after the camera has been refitted. Once the view
	// pulls back to fit a person, a floor sized for the stool alone ends
	// inside the frame and the black beyond it is visible. Presentation
	// only: the floor cancels out of the render check, which differences
	// frames that all contain it.
	void SetFloorHalfExtent(double FloorHalfExtentM);

	// Hides the floor plane while the camera is underneath it.
	//
	// The floor is a single-sided plane, so from below you used to look
	// straight through it into void. The first attempt at fixing that
	// clamped the orbit so the camera could never go below the floor - which
	// removed the any-angle rotation the owner had explicitly asked for, to
	// solve a cosmetic problem. Wrong trade. The right one: keep every
	// angle, and take the floor out of the way when the viewer is beneath
	// it, so the article is actually visible from underneath. The backdrop
	// ring extends well below zero, so there is still no void down there.
	void SetFloorHidden(bool bHide);

	// (re)builds the stool meshes from verified descriptors — called once
	// per ARTICLE, never per scrub
	void BuildFromDescriptors(
		const TArray<NexaProjection::FComponentDescriptor>& Descriptors);

	// draws the fixed overlay set for this frame from the overlay model
	void DrawOverlays(const NexaProjection::FOverlayModel& Overlay) const;

	// L4: the occupant as real MESH geometry, not debug lines.
	//
	// Every segment ENDPOINT is a joint the solver placed from measured body
	// dimensions. Segment THICKNESS is presentation only - like the colours,
	// it is a visual encoding and never evidence - and it is scaled from her
	// measured breadths so it grows with the person.
	//
	// OBJECT POOL: the piece set is fixed and created once. A posture change
	// re-places the existing components; it never allocates. The pool also
	// survives BuildFromDescriptors (a Tab article switch), because that
	// destroys only the stool arrays.
	//
	// bReachWithLeftArm picks which arm reaches the work; the other hangs.
	// Two arms both reaching forward read as a scarecrow, not a person.
	void UpdateOccupant(const NexaOccupant::FSeatedPosture& Posture,
	                    const NexaOccupant::FBodyDimensions& Body,
	                    bool bReachWithLeftArm);

	// Hidden whenever there is no occupant to show, and ALWAYS in the
	// machine capture modes: a lit mesh's on-screen colour changes with the
	// lighting, so it cannot be guaranteed disjoint from the render check's
	// reserved evidence colour bands the way an unlit debug line can.
	void SetOccupantHidden(bool bHide);

	bool HasOccupantMeshes() const { return OccupantMeshes.Num() > 0; }

	// L6: the stability rose on the floor - support polygon plus the margin
	// as a function of push direction, with the weakest direction called
	// out. This is the picture that cannot exist in a 3D viewer.
	void DrawStabilityRose(
		const NexaStability::FStabilityField& Field) const;

	// L4: the declared footring, drawn as declared context (dashed, not
	// solid) so it never reads as part of the verified article
	void DrawDeclaredFootring(double HeightM, double RadiusM) const;
	// the verified proposal's footring position, drawn in the PROPOSED
	// colour so the human can inspect the change in the scene BEFORE
	// accepting it - and see what was accepted afterwards
	void DrawProposedFootring(double HeightM, double RadiusM) const;

	// maps a clicked component back to its stable record identity
	// CHECKPOINT R2: the world bounds of whatever carries this subject
	// id, so a stroke can be measured against how much of the THING it
	// enclosed rather than only against how much of itself it filled.
	bool WorldBoundsForSubject(const FString& SubjectId,
	                           FBox& OutBounds) const;

	// CHECKPOINT R2: outline whatever carries this subject id, so the
	// human can SEE which thing NEXA resolved their stroke to.
	void DrawSubjectHighlight(const FString& SubjectId) const;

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

	// The occupant lives in its OWN array, deliberately. Every stool-facing
	// operation - SetComponentHidden, SetStoolComponentsHidden, the
	// component bounds lookups the render check uses, and the rebuild in
	// BuildFromDescriptors - walks ComponentMeshes and PresentationMeshes
	// only. Keeping the body out of both means the occupant cannot disturb
	// the render check's component segmentation or the click selection.
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> OccupantMeshes;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> OccupantMaterials;

	void EnsureOccupantMeshes();

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> FloorMesh;

	// exactly one directional light; the fill is a point light so nothing
	// competes for forward shading (eighth review)
	UPROPERTY()
	TObjectPtr<UDirectionalLightComponent> KeyLight;

	UPROPERTY()
	TObjectPtr<class UPointLightComponent> FillLight;

	// lights the backdrop ring from inside on every bearing, so no wall
	// renders black and reads as void
	UPROPERTY()
	TObjectPtr<class UPointLightComponent> BackdropLight;

	int32 BuildCount = 0;

	void BuildPresentationShell(
		const TArray<NexaProjection::FComponentDescriptor>& Descriptors);
};
