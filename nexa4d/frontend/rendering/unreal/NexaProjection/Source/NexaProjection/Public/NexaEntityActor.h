// One selectable actor per world entity that has geometry. Holds the persistent entity id; the actor is
// disposable, the entity is not. Coarse proxy first, final primitive on refinement.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NexaRenderModel.h"
#include "NexaEntityActor.generated.h"

class UStaticMeshComponent;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

UCLASS()
class NEXAPROJECTION_API ANexaEntityActor : public AActor
{
	GENERATED_BODY()
public:
	// true when the plugin's own surface material is in use; false means the engine fallback, which cannot show
	// roughness or metal. Read by a run's report so a package missing the asset cannot pass unnoticed.
	static bool UsingOwnSurfaceMaterial();
	ANexaEntityActor();

	void Configure(const NexaRender::FRenderItem& Item, bool bAsCoarse);
	void ApplyDynamic(const FTransform& Offset);   // time-driven offset composed onto the base placement
	void SetHighlighted(bool bOn);
	void SetIsolationVisible(bool bVisible);
	void SetBuilt(double Fraction);                // how much of the piece stands at this time: 0 not there, 1 whole (N9)
	// A view-only displacement for explode-to-inventory. It never reaches the world, so exploding needs no undo.
	void SetExplodeOffset(const FVector& OffsetCm);
	FString DescribeMaterial() const;   // diagnostic: the colour asked for, the parameter names the material exposes

	uint64 EntityId = 0;
	bool bCoarse = true;
	bool bHighlighted = false;
	FString EntityName;

private:
	void BuildTorus(double MajorM, double MinorM);
	void ApplyColor();

	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Proc;   // created on demand (torus only)
	UPROPERTY() FString MaterialName;                        // what the part is made of, for how the surface behaves
	UPROPERTY() FString LastMaterialName;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Material;
	FTransform BaseTransform;
	FTransform LastDynamic;                   // the most recent time-driven offset, so explode can be re-applied
	FVector ExplodeOffsetCm = FVector::ZeroVector;
	double BuiltFraction = 1.0;               // N9: 0 hidden, (0,1) rising from its base, 1 whole
	bool bIsolationVisible = true;
	void RefreshVisibility();                 // hidden when isolated away or not yet built
	FLinearColor BaseColor = FLinearColor::Gray;
	FLinearColor LastColor = FLinearColor(-1.f, -1.f, -1.f, -1.f);   // sentinel: no colour pushed yet
};
