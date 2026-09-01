#include "Projection/StoolStage.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/StaticMesh.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RotationMatrix.h"
#include "ProceduralMeshComponent.h"

namespace
{
	constexpr double MetresToUu = 100.0;
	constexpr double CylinderBaseRadiusUu = 50.0;
	constexpr double CylinderBaseHeightUu = 100.0;
	constexpr double PlaneBaseHalfExtentUu = 50.0;
	const FLinearColor UpholsteryOrange(1.0f, 0.12f, 0.008f);
	const FLinearColor UpholsteryShadow(0.42f, 0.018f, 0.002f);
	const FLinearColor Chrome(0.48f, 0.55f, 0.64f);
	const FLinearColor Charcoal(0.018f, 0.022f, 0.028f);
	const FLinearColor StudioGrey(0.34f, 0.38f, 0.42f);

	// PRESENTATION-ONLY color encodings (the HUD legend states this):
	// they aid recognition and are never evidence of material properties
	FLinearColor ColorForMaterial(const FString& Material)
	{
		if (Material == TEXT("steel"))
		{
			return Chrome;
		}
		if (Material == TEXT("plywood"))
		{
			return UpholsteryOrange;
		}
		return FLinearColor(0.8f, 0.2f, 0.8f); // unexpected: loud, visible
	}

	UMaterialInstanceDynamic* TintedMaterial(UObject* Outer,
	                                         const FLinearColor& Color)
	{
		UMaterial* Base = LoadObject<UMaterial>(
			nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial"
			              ".BasicShapeMaterial"));
		if (!Base)
		{
			return nullptr;
		}
		UMaterialInstanceDynamic* Instance =
			UMaterialInstanceDynamic::Create(Base, Outer);
		if (!Instance)
		{
			return nullptr;
		}
		Instance->SetVectorParameterValue(TEXT("Color"), Color);
		// BasicShapeMaterial does not promise these parameters on every engine
		// version; setting them is harmless when absent and gives compatible
		// presentation materials a useful PBR hint when present.
		Instance->SetScalarParameterValue(TEXT("Roughness"), 0.38f);
		Instance->SetScalarParameterValue(TEXT("Metallic"), 0.0f);
		return Instance;
	}

	UStaticMeshComponent* AddPiece(
		AActor* Owner, USceneComponent* Root,
		TArray<TObjectPtr<UStaticMeshComponent>>& Destination,
		UStaticMesh* Mesh, const FString& PieceName,
		const FString& SubjectId, const FString& SourceGroup,
		const FVector& LocationUu, const FVector& Scale,
		const FRotator& Rotation, const FLinearColor& Color,
		bool bSelectable = true)
	{
		if (!Owner || !Root || !Mesh)
		{
			return nullptr;
		}
		UStaticMeshComponent* Piece = NewObject<UStaticMeshComponent>(
			Owner, UStaticMeshComponent::StaticClass(), *PieceName);
		Piece->SetStaticMesh(Mesh);
		Piece->SetupAttachment(Root);
		Piece->SetRelativeLocation(LocationUu);
		Piece->SetRelativeScale3D(Scale);
		Piece->SetRelativeRotation(Rotation);
		if (UMaterialInstanceDynamic* Material = TintedMaterial(Owner, Color))
		{
			Piece->SetMaterial(0, Material);
		}
		Piece->ComponentTags.Add(FName(*SubjectId));
		Piece->ComponentTags.Add(FName(*SourceGroup));
		Piece->SetCollisionEnabled(
			bSelectable ? ECollisionEnabled::QueryOnly
			            : ECollisionEnabled::NoCollision);
		Piece->SetCastShadow(true);
		Piece->RegisterComponent();
		Destination.Add(Piece);
		return Piece;
	}

	UStaticMeshComponent* AddRod(
		AActor* Owner, USceneComponent* Root,
		TArray<TObjectPtr<UStaticMeshComponent>>& Destination,
		UStaticMesh* Cylinder, const FString& PieceName,
		const FString& SubjectId, const FString& SourceGroup,
		const FVector& StartUu, const FVector& EndUu, double RadiusUu,
		const FLinearColor& Color)
	{
		const FVector Delta = EndUu - StartUu;
		return AddPiece(
			Owner, Root, Destination, Cylinder, PieceName, SubjectId,
			SourceGroup, (StartUu + EndUu) * 0.5,
			FVector(RadiusUu / CylinderBaseRadiusUu,
			        RadiusUu / CylinderBaseRadiusUu,
			        Delta.Length() / CylinderBaseHeightUu),
			FRotationMatrix::MakeFromZ(Delta.GetSafeNormal()).Rotator(), Color);
	}
}

ANexaStoolStage::ANexaStoolStage()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
}

void ANexaStoolStage::BuildEnvironment(double FloorHalfExtentM)
{
	// floor/contact plane — the frozen article boundary includes it
	UStaticMesh* Plane = LoadObject<UStaticMesh>(
		nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (Plane && !FloorMesh)
	{
		FloorMesh = NewObject<UStaticMeshComponent>(
			this, UStaticMeshComponent::StaticClass(), TEXT("FloorPlane"));
		FloorMesh->SetStaticMesh(Plane);
		FloorMesh->SetupAttachment(Root);
		const double Scale =
			FloorHalfExtentM * MetresToUu / PlaneBaseHalfExtentUu;
		FloorMesh->SetRelativeScale3D(FVector(Scale, Scale, 1.0));
		FloorMesh->SetRelativeLocation(FVector::ZeroVector);
		if (UMaterialInstanceDynamic* FloorMaterial = TintedMaterial(
			this, FLinearColor(0.26f, 0.29f, 0.32f)))
		{
			FloorMesh->SetMaterial(0, FloorMaterial);
		}
		FloorMesh->ComponentTags.Add(TEXT("floor_contact_plane"));
		FloorMesh->RegisterComponent();
	}

	// presentation lighting: key + fill (movable, no baked data needed)
	if (!KeyLight)
	{
		KeyLight = NewObject<UDirectionalLightComponent>(
			this, UDirectionalLightComponent::StaticClass(),
			TEXT("KeyLight"));
		KeyLight->SetupAttachment(Root);
		KeyLight->SetMobility(EComponentMobility::Movable);
		KeyLight->SetIntensity(4.0f);
		KeyLight->SetLightColor(FLinearColor(1.0f, 0.91f, 0.80f));
		KeyLight->SetWorldRotation(FRotator(-45.0f, 40.0f, 0.0f));
		KeyLight->RegisterComponent();
	}
	if (!FillLight)
	{
		// POINT light, not a second directional: two directional lights
		// compete for forward shading and the engine prints a warning over
		// the evidence text (eighth review)
		FillLight = NewObject<UPointLightComponent>(
			this, UPointLightComponent::StaticClass(), TEXT("FillLight"));
		FillLight->SetupAttachment(Root);
		FillLight->SetMobility(EComponentMobility::Movable);
		FillLight->SetIntensity(15000.0f);
		FillLight->SetAttenuationRadius(
			FMath::Max(400.0, FloorHalfExtentM * MetresToUu * 2.0));
		FillLight->SetLightColor(FLinearColor(0.72f, 0.78f, 0.95f));
		FillLight->SetRelativeLocation(FVector(-160.0, -120.0, 150.0));
		// a shadowless fill is standard product-visualisation practice and
		// removes an entire per-frame shadow pass over every shell piece —
		// the key light still grounds the article (owner feedback: the
		// interactive minimum frame rate must hold)
		FillLight->SetCastShadows(false);
		FillLight->RegisterComponent();
	}

	// A neutral studio wall gives the model a product-visualization setting
	// instead of the previous black void. It is presentation only and is
	// excluded from every article/render-difference group.
	if (StudioMeshes.Num() == 0)
	{
		UStaticMesh* BackdropPlane = LoadObject<UStaticMesh>(
			nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
		const FVector ViewDirection(1.0, 1.0, 0.0);
		AddPiece(this, Root, StudioMeshes, BackdropPlane, TEXT("StudioBackdrop"),
		         TEXT("presentation_only.studio_backdrop"), TEXT("studio"),
		         FVector(220.0, 220.0, 105.0), FVector(24.0, 16.0, 1.0),
		         FRotationMatrix::MakeFromZ(
			         -ViewDirection.GetSafeNormal()).Rotator(),
		         StudioGrey, false);
	}
}

void ANexaStoolStage::SetStoolComponentsHidden(bool bHide)
{
	for (UStaticMeshComponent* Mesh : ComponentMeshes)
	{
		if (Mesh)
		{
			Mesh->SetHiddenInGame(bHide);
		}
	}
	for (UStaticMeshComponent* Mesh : PresentationMeshes)
	{
		if (Mesh)
		{
			Mesh->SetHiddenInGame(bHide);
		}
	}
	if (PresentationBackrest)
	{
		PresentationBackrest->SetHiddenInGame(bHide);
	}
}

void ANexaStoolStage::SetComponentHidden(const FString& ComponentName,
                                         bool bHide)
{
	for (UStaticMeshComponent* Mesh : ComponentMeshes)
	{
		if (Mesh && Mesh->ComponentTags.Num() > 0
			&& Mesh->ComponentTags[0].ToString() == ComponentName)
		{
			Mesh->SetHiddenInGame(bHide);
		}
	}
	for (UStaticMeshComponent* Mesh : PresentationMeshes)
	{
		if (Mesh && Mesh->ComponentTags.Num() > 1
			&& Mesh->ComponentTags[1].ToString() == ComponentName)
		{
			Mesh->SetHiddenInGame(bHide);
		}
	}
	if (PresentationBackrest
		&& ComponentName.Equals(TEXT("seat"), ESearchCase::CaseSensitive))
	{
		PresentationBackrest->SetHiddenInGame(bHide);
	}
}

bool ANexaStoolStage::GetComponentWorldLocation(
	const FString& ComponentName, FVector& OutLocation) const
{
	for (const UStaticMeshComponent* Mesh : ComponentMeshes)
	{
		if (Mesh && Mesh->ComponentTags.Num() > 0
			&& Mesh->ComponentTags[0].ToString() == ComponentName)
		{
			OutLocation = Mesh->GetComponentLocation();
			return true;
		}
	}
	return false;
}

bool ANexaStoolStage::GetComponentBounds(const FString& ComponentName,
                                         FVector& OutOrigin,
                                         FVector& OutExtent) const
{
	bool bFound = false;
	FBox Combined(ForceInit);
	for (const UStaticMeshComponent* Mesh : ComponentMeshes)
	{
		if (Mesh && Mesh->ComponentTags.Num() > 0
			&& Mesh->ComponentTags[0].ToString() == ComponentName)
		{
			Combined += Mesh->Bounds.GetBox();
			bFound = true;
		}
	}
	for (const UStaticMeshComponent* Mesh : PresentationMeshes)
	{
		if (Mesh && Mesh->ComponentTags.Num() > 1
			&& Mesh->ComponentTags[1].ToString() == ComponentName)
		{
			Combined += Mesh->Bounds.GetBox();
			bFound = true;
		}
	}
	if (PresentationBackrest
		&& ComponentName.Equals(TEXT("seat"), ESearchCase::CaseSensitive))
	{
		Combined += PresentationBackrest->Bounds.GetBox();
		bFound = true;
	}
	if (bFound)
	{
		OutOrigin = Combined.GetCenter();
		OutExtent = Combined.GetExtent();
	}
	return bFound;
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
	for (UStaticMeshComponent* Mesh : PresentationMeshes)
	{
		if (Mesh)
		{
			Mesh->DestroyComponent();
		}
	}
	PresentationMeshes.Reset();
	if (PresentationBackrest)
	{
		PresentationBackrest->DestroyComponent();
		PresentationBackrest = nullptr;
	}
	++BuildCount;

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
			*FString::Printf(TEXT("Component_%s_%d"), *Descriptor.Name,
			                 BuildCount));
		Mesh->SetStaticMesh(Cylinder);
		Mesh->SetupAttachment(Root);
		Mesh->SetRelativeLocation(FVector(
			0.0, 0.0, Descriptor.CenterZM * MetresToUu));
		Mesh->SetRelativeScale3D(FVector(
			Descriptor.RadiusM * MetresToUu / CylinderBaseRadiusUu,
			Descriptor.RadiusM * MetresToUu / CylinderBaseRadiusUu,
			Descriptor.HeightM * MetresToUu / CylinderBaseHeightUu));
		if (UMaterialInstanceDynamic* Material = TintedMaterial(
			this, ColorForMaterial(Descriptor.Material)))
		{
			Mesh->SetMaterial(0, Material);
		}
		Mesh->ComponentTags.Add(FName(*Descriptor.Name)); // stable identity
		Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly); // clicks
		Mesh->RegisterComponent();
		ComponentMeshes.Add(Mesh);
	}
	BuildPresentationShell(Descriptors);
}

void ANexaStoolStage::BuildPresentationShell(
	const TArray<NexaProjection::FComponentDescriptor>& Descriptors)
{
	const NexaProjection::FComponentDescriptor* Base = nullptr;
	const NexaProjection::FComponentDescriptor* Column = nullptr;
	const NexaProjection::FComponentDescriptor* Seat = nullptr;
	for (const NexaProjection::FComponentDescriptor& Descriptor : Descriptors)
	{
		if (Descriptor.Name == TEXT("base")) Base = &Descriptor;
		else if (Descriptor.Name == TEXT("column")) Column = &Descriptor;
		else if (Descriptor.Name == TEXT("seat")) Seat = &Descriptor;
	}
	if (!Base || !Column || !Seat)
	{
		return;
	}

	UStaticMesh* Sphere = LoadObject<UStaticMesh>(
		nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UStaticMesh* Cylinder = LoadObject<UStaticMesh>(
		nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (!Sphere || !Cylinder)
	{
		return;
	}

	const double BaseRadiusUu = Base->RadiusM * MetresToUu;
	const double SeatRadiusUu = Seat->RadiusM * MetresToUu;
	const double SeatTopUu = (Seat->CenterZM + Seat->HeightM * 0.5)
		* MetresToUu;

	// Domed chrome pedestal over the verified base disc.
	AddPiece(this, Root, PresentationMeshes, Sphere,
	         TEXT("Presentation_BaseDome"),
	         TEXT("presentation_only.base_dome"), TEXT("base"),
	         FVector(0.0, 0.0, 2.2),
	         FVector(BaseRadiusUu / 50.0, BaseRadiusUu / 50.0, 0.055),
	         FRotator::ZeroRotator, Chrome);

	// Telescoping black/chrome lift. Its visual sleeves are attached to the
	// verified column group but add no mass to the benchmark calculation.
	AddPiece(this, Root, PresentationMeshes, Cylinder,
	         TEXT("Presentation_LiftBlack"),
	         TEXT("presentation_only.lift_sleeve"), TEXT("column"),
	         FVector(0.0, 0.0, 38.0), FVector(0.105, 0.105, 0.34),
	         FRotator::ZeroRotator, Charcoal);
	AddPiece(this, Root, PresentationMeshes, Cylinder,
	         TEXT("Presentation_LiftChrome"),
	         TEXT("presentation_only.lift_chrome"), TEXT("column"),
	         FVector(0.0, 0.0, 55.0), FVector(0.13, 0.13, 0.12),
	         FRotator::ZeroRotator, Chrome);
	AddPiece(this, Root, PresentationMeshes, Cylinder,
	         TEXT("Presentation_LiftCollar"),
	         TEXT("presentation_only.lift_collar"), TEXT("column"),
	         FVector(0.0, 0.0, 29.0), FVector(0.16, 0.16, 0.075),
	         FRotator::ZeroRotator, Chrome);

	// Rounded orange cushion around the verified seat cylinder.
	AddPiece(this, Root, PresentationMeshes, Sphere,
	         TEXT("Presentation_SeatCushion"),
	         TEXT("presentation_only.seat_upholstery"), TEXT("seat"),
	         FVector(0.0, 0.0, SeatTopUu + 1.0),
	         FVector(SeatRadiusUu / 50.0, SeatRadiusUu / 50.0, 0.085),
	         FRotator::ZeroRotator, UpholsteryOrange);
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const double Angle = FMath::DegreesToRadians(120.0 * Index + 20.0);
		AddPiece(this, Root, PresentationMeshes, Sphere,
		         *FString::Printf(TEXT("Presentation_SeatButton_%d"), Index),
		         TEXT("presentation_only.seat_button"), TEXT("seat"),
		         FVector(FMath::Cos(Angle) * SeatRadiusUu * 0.42,
		                 FMath::Sin(Angle) * SeatRadiusUu * 0.42,
		                 SeatTopUu + 5.0),
		         FVector(0.032, 0.032, 0.016), FRotator::ZeroRotator,
		         UpholsteryShadow);
	}

	// Reference-inspired upholstered backrest. The screenshots provide no
	// engineering dimensions, so its identity is explicitly presentation-
	// only and the HUD refuses to treat it as physics evidence.
	const double BackY = SeatRadiusUu * 0.76;
	const double BackZ = SeatTopUu + 15.0;
	// Continuous swept elliptical tube: one smooth wraparound mesh rather than
	// stacked primitives. These dimensions are aesthetic estimates only.
	PresentationBackrest = NewObject<UProceduralMeshComponent>(
		this, TEXT("Presentation_Backrest_Continuous"));
	PresentationBackrest->SetupAttachment(Root);
	PresentationBackrest->ComponentTags.Add(
		TEXT("presentation_only.backrest"));
	PresentationBackrest->ComponentTags.Add(TEXT("seat"));
	PresentationBackrest->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PresentationBackrest->SetCollisionResponseToAllChannels(ECR_Ignore);
	PresentationBackrest->SetCollisionResponseToChannel(ECC_Visibility,
	                                                   ECR_Block);
	PresentationBackrest->SetCastShadow(true);
	constexpr int32 BackArcSamples = 29;
	constexpr int32 BackRingSamples = 16;
	constexpr double BackHalfAngleDeg = 72.0;
	const double BackArcRadius = SeatRadiusUu * 1.02;
	constexpr double BackDepthRadius = 4.0;
	constexpr double BackHeightRadius = 9.0;
	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<FColor> VertexColors;
	TArray<FProcMeshTangent> Tangents;
	Vertices.Reserve(BackArcSamples * BackRingSamples);
	for (int32 ArcIndex = 0; ArcIndex < BackArcSamples; ++ArcIndex)
	{
		const double Alpha = double(ArcIndex) / double(BackArcSamples - 1);
		const double Theta = FMath::DegreesToRadians(
			-BackHalfAngleDeg + 2.0 * BackHalfAngleDeg * Alpha);
		const FVector Centre(BackArcRadius * FMath::Sin(Theta),
		                     BackY - BackArcRadius * (1.0 - FMath::Cos(Theta)),
		                     BackZ);
		const FVector DepthDirection(-FMath::Sin(Theta),
		                             -FMath::Cos(Theta), 0.0);
		const FVector Along(FMath::Cos(Theta), -FMath::Sin(Theta), 0.0);
		for (int32 RingIndex = 0; RingIndex < BackRingSamples; ++RingIndex)
		{
			const double Beta = 2.0 * UE_DOUBLE_PI * double(RingIndex)
				/ double(BackRingSamples);
			const double CosBeta = FMath::Cos(Beta);
			const double SinBeta = FMath::Sin(Beta);
			Vertices.Add(Centre
				+ DepthDirection * (BackDepthRadius * CosBeta)
				+ FVector::UpVector * (BackHeightRadius * SinBeta));
			Normals.Add((DepthDirection * (-CosBeta / BackDepthRadius)
				+ FVector::UpVector * (-SinBeta / BackHeightRadius))
				.GetSafeNormal());
			UVs.Add(FVector2D(Alpha,
			                     double(RingIndex) / BackRingSamples));
			VertexColors.Add(FColor::White);
			Tangents.Add(FProcMeshTangent(Along, false));
		}
	}
	for (int32 ArcIndex = 0; ArcIndex < BackArcSamples - 1; ++ArcIndex)
	{
		for (int32 RingIndex = 0; RingIndex < BackRingSamples; ++RingIndex)
		{
			const int32 NextRing = (RingIndex + 1) % BackRingSamples;
			const int32 A = ArcIndex * BackRingSamples + RingIndex;
			const int32 B = (ArcIndex + 1) * BackRingSamples + RingIndex;
			const int32 C = (ArcIndex + 1) * BackRingSamples + NextRing;
			const int32 D = ArcIndex * BackRingSamples + NextRing;
			Triangles.Add(A); Triangles.Add(B); Triangles.Add(C);
			Triangles.Add(A); Triangles.Add(C); Triangles.Add(D);
		}
	}
	PresentationBackrest->CreateMeshSection(
		0, Vertices, Triangles, Normals, UVs, VertexColors, Tangents, true);
	PresentationBackrest->SetMaterial(
		0, TintedMaterial(this, UpholsteryOrange));
	PresentationBackrest->RegisterComponent();
	for (const double EndAngleDeg : {-BackHalfAngleDeg, BackHalfAngleDeg})
	{
		const double EndAngle = FMath::DegreesToRadians(EndAngleDeg);
		AddPiece(this, Root, PresentationMeshes, Sphere,
		         *FString::Printf(TEXT("Presentation_Backrest_End_%d"),
		                          EndAngleDeg < 0.0 ? 0 : 1),
		         TEXT("presentation_only.backrest"), TEXT("seat"),
		         FVector(BackArcRadius * FMath::Sin(EndAngle),
		                 BackY - BackArcRadius * (1.0 - FMath::Cos(EndAngle)),
		                 BackZ),
		         FVector(0.08, 0.08, 0.18), FRotator::ZeroRotator,
		         UpholsteryOrange);
	}
	for (int32 Index = 0; Index < 3; ++Index)
	{
		AddPiece(this, Root, PresentationMeshes, Sphere,
		         *FString::Printf(TEXT("Presentation_BackButton_%d"), Index),
		         TEXT("presentation_only.back_button"), TEXT("seat"),
		         FVector((Index - 1) * 9.0, BackY - 4.1, BackZ + 1.0),
		         FVector(0.027, 0.014, 0.027), FRotator::ZeroRotator,
		         UpholsteryShadow);
	}

	// Curved-looking chrome back supports, built from short straight spans.
	AddRod(this, Root, PresentationMeshes, Cylinder,
	       TEXT("Presentation_BackSupportL"),
	       TEXT("presentation_only.back_support"), TEXT("seat"),
	       FVector(-SeatRadiusUu * 0.72, 2.0, SeatTopUu - 1.0),
	       FVector(-14.0, BackY, BackZ - 2.0), 1.4, Chrome);
	AddRod(this, Root, PresentationMeshes, Cylinder,
	       TEXT("Presentation_BackSupportR"),
	       TEXT("presentation_only.back_support"), TEXT("seat"),
	       FVector(SeatRadiusUu * 0.72, 2.0, SeatTopUu - 1.0),
	       FVector(14.0, BackY, BackZ - 2.0), 1.4, Chrome);

	// U-shaped footrest: a 240-degree chrome arc plus two supports.
	constexpr int32 ArcSegments = 24;
	constexpr double ArcRadiusUu = 16.0;
	constexpr double ArcZUu = 27.0;
	FVector FirstPoint, LastPoint;
	for (int32 Index = 0; Index < ArcSegments; ++Index)
	{
		const double A0 = FMath::DegreesToRadians(150.0 + 240.0
			* double(Index) / double(ArcSegments));
		const double A1 = FMath::DegreesToRadians(150.0 + 240.0
			* double(Index + 1) / double(ArcSegments));
		const FVector P0(FMath::Cos(A0) * ArcRadiusUu,
		                 FMath::Sin(A0) * ArcRadiusUu, ArcZUu);
		const FVector P1(FMath::Cos(A1) * ArcRadiusUu,
		                 FMath::Sin(A1) * ArcRadiusUu, ArcZUu);
		if (Index == 0) FirstPoint = P0;
		if (Index == ArcSegments - 1) LastPoint = P1;
		AddRod(this, Root, PresentationMeshes, Cylinder,
		       *FString::Printf(TEXT("Presentation_Footrest_%02d"), Index),
		       TEXT("presentation_only.footrest"), TEXT("column"),
		       P0, P1, 0.75, Chrome);
	}
	AddRod(this, Root, PresentationMeshes, Cylinder,
	       TEXT("Presentation_FootrestSupportL"),
	       TEXT("presentation_only.footrest"), TEXT("column"),
	       FVector(0.0, 0.0, ArcZUu), FirstPoint, 0.75, Chrome);
	AddRod(this, Root, PresentationMeshes, Cylinder,
	       TEXT("Presentation_FootrestSupportR"),
	       TEXT("presentation_only.footrest"), TEXT("column"),
	       FVector(0.0, 0.0, ArcZUu), LastPoint, 0.75, Chrome);
}

FString ANexaStoolStage::SubjectIdForComponent(
	const UPrimitiveComponent* Component) const
{
	if (Component && Component->ComponentTags.Num() > 0)
	{
		return Component->ComponentTags[0].ToString();
	}
	return FString();
}

void ANexaStoolStage::DrawOverlays(
	const NexaProjection::FOverlayModel& Overlay) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	// Evidence overlays are drawn in the FOREGROUND depth group: the
	// presentation shell (upholstery, chrome) may never hide an evidence
	// marker. The positions are the true computed ones — only the draw
	// order changes, never the geometry.
	constexpr uint8 EvidenceDepth = SDPG_Foreground;
	// stability boundary ring at the floor
	DrawDebugCircle(World, FVector(0.0, 0.0, 1.5),
	                Overlay.SupportRadiusM * MetresToUu, 64,
	                FColor::Yellow, false, -1.0f, EvidenceDepth, 0.8f,
	                FVector(1, 0, 0), FVector(0, 1, 0), false);
	// ARTICLE-ONLY COM (cyan) and ARTICLE+PERSON COM (magenta) — labelled
	// in the HUD legend; both sit inside the shell, so without the
	// foreground pass they would be invisible evidence
	DrawDebugSphere(World, FVector(Overlay.ArticleComM) * MetresToUu, 3.5f,
	                12, FColor::Cyan, false, -1.0f, EvidenceDepth, 0.9f);
	DrawDebugSphere(World, FVector(Overlay.CombinedComM) * MetresToUu, 3.5f,
	                12, FColor::Magenta, false, -1.0f, EvidenceDepth,
	                0.9f);
	// force arrow at the declared person offset, length strictly
	// proportional to the applied load — NOT drawn at zero load (eighth
	// review). Drawn 2 cm above the seat plane so the seat mesh cannot
	// occlude it: a presentation lift only; the physics uses the declared
	// height. The 8 cm presentation lift clears the reference-inspired
	// cushion; it does not change ForceStartM/ForceEndM or any moment arm.
	if (Overlay.bDrawForceArrow)
	{
		const FVector VisualLift(0.0, 0.0, 0.08 * MetresToUu);
		DrawDebugDirectionalArrow(
			World, FVector(Overlay.ForceStartM) * MetresToUu + VisualLift,
			FVector(Overlay.ForceEndM) * MetresToUu + VisualLift, 10.0f,
			FColor::Green, false, -1.0f, EvidenceDepth, 1.6f);
	}
	// the margin value itself is the fourth overlay, drawn by the HUD
}
