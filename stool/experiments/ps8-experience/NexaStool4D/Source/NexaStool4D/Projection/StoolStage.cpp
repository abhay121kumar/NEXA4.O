#include "Projection/StoolStage.h"

#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr double MetresToUu = 100.0;
	// /Engine/BasicShapes/Cylinder: 100 uu tall, 50 uu radius at scale 1
	constexpr double CylinderBaseRadiusUu = 50.0;
	constexpr double CylinderBaseHeightUu = 100.0;
}

ANexaStoolStage::ANexaStoolStage()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
}

void ANexaStoolStage::BuildFromDescriptors(
	const TArray<NexaProjection::FComponentDescriptor>& Descriptors)
{
	for (UStaticMeshComponent* Mesh : ComponentMeshes)
	{
		if (Mesh)
		{
			Mesh->DestroyComponent();
		}
	}
	ComponentMeshes.Reset();

	UStaticMesh* Cylinder = LoadObject<UStaticMesh>(
		nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (!Cylinder)
	{
		return; // no fabricated fallback geometry — nothing is drawn
	}
	for (const NexaProjection::FComponentDescriptor& Descriptor :
	     Descriptors)
	{
		UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(
			this, UStaticMeshComponent::StaticClass(),
			*FString::Printf(TEXT("Component_%s"), *Descriptor.Name));
		Mesh->SetStaticMesh(Cylinder);
		Mesh->SetupAttachment(Root);
		Mesh->SetRelativeLocation(FVector(
			0.0, 0.0, Descriptor.CenterZM * MetresToUu));
		Mesh->SetRelativeScale3D(FVector(
			Descriptor.RadiusM * MetresToUu / CylinderBaseRadiusUu,
			Descriptor.RadiusM * MetresToUu / CylinderBaseRadiusUu,
			Descriptor.HeightM * MetresToUu / CylinderBaseHeightUu));
		Mesh->ComponentTags.Add(FName(*Descriptor.Name)); // stable identity
		Mesh->RegisterComponent();
		ComponentMeshes.Add(Mesh);
	}
}

void ANexaStoolStage::DrawOverlays(
	const NexaProjection::FOverlayModel& Overlay) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	// stability boundary ring at the floor
	DrawDebugCircle(World,
	                FVector(0.0, 0.0, 1.0),
	                Overlay.SupportRadiusM * MetresToUu, 64,
	                FColor::Yellow, false, -1.0f, 0, 1.5f,
	                FVector(1, 0, 0), FVector(0, 1, 0), false);
	// centre-of-mass marker
	DrawDebugSphere(World, FVector(Overlay.ComM) * MetresToUu, 4.0f, 12,
	                FColor::Cyan, false, -1.0f, 0, 1.0f);
	// force arrow (length encodes the applied load at this t)
	if (Overlay.AppliedForceN > 0.0)
	{
		DrawDebugDirectionalArrow(
			World, FVector(Overlay.ForceStartM) * MetresToUu,
			FVector(Overlay.ForceEndM) * MetresToUu, 12.0f,
			FColor::Red, false, -1.0f, 0, 2.0f);
	}
	// the margin value itself is the fourth overlay, drawn by the HUD
}
