#include "Projection/StoolStage.h"

#include "Projection/OverlayPalette.h"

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
	// /Engine/BasicShapes/Sphere is 100 uu across, so radius 50 at scale 1
	constexpr double SphereBaseRadiusUu = 50.0;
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
		// OPPOSITE the key, which is the whole point of a fill.
		//
		// The key light's rotation (-45, 40, 0) means its rays travel toward
		// yaw 40, so it lights the faces pointing back toward yaw 220 - the
		// -X/-Y side. The fill used to sit at (-160, -120, 150), on that SAME
		// side, so the +X/+Y faces received nothing from either light. The
		// 360-degree capture showed the result plainly: for roughly half the
		// orbit the occupant rendered as a black silhouette and the red
		// dangling-legs signal - the most important thing on screen - lost
		// its colour. Moved across to actually fill the key's shadow side.
		FillLight->SetRelativeLocation(FVector(170.0, 140.0, 160.0));
		// a shadowless fill is standard product-visualisation practice and
		// removes an entire per-frame shadow pass over every shell piece —
		// the key light still grounds the article (owner feedback: the
		// interactive minimum frame rate must hold)
		FillLight->SetCastShadows(false);
		FillLight->RegisterComponent();
	}

	// A light that reaches the backdrop on EVERY side.
	//
	// The scene has one directional key light. A vertical wall whose normal
	// points away from it receives nothing and renders pure black, which is
	// why the first backdrop ring left roughly half the orbit looking like
	// void even though the geometry was there. A 360-degree capture measured
	// it: 18 of 25 frames, up to 48% of the frame.
	//
	// A high, wide, shadowless POINT light fixes it from the inside without
	// adding a second directional light - two of those compete for forward
	// shading and print a warning across the evidence text (eighth review).
	if (!BackdropLight)
	{
		BackdropLight = NewObject<UPointLightComponent>(
			this, UPointLightComponent::StaticClass(),
			TEXT("BackdropLight"));
		BackdropLight->SetupAttachment(Root);
		BackdropLight->SetMobility(EComponentMobility::Movable);
		// HIGH above the centre, not beside the subject.
		//
		// Point-light falloff is inverse-square, so a lamp 2 m from the
		// occupant and 15 m from the walls over-exposes her by a factor of
		// about 56 to light them at all - the first attempt blew the floor
		// and the body to white. Lifting it to 15 m makes the distance to
		// the subject and the distance to the walls comparable, so one lamp
		// can serve both without either being wrong.
		// Bright enough that no wall reads as void, DARK enough that the
		// studio stays clearly separated from the article.
		//
		// At 1,700,000 the background tone-mapped to near white, and the
		// render check - which segments the stool by DIFFERENCING frames
		// with an 18-per-channel threshold - stopped counting the stool's
		// own light surfaces against it: coverage collapsed from 0.054 to
		// 0.021, a hair above the 0.02 floor. Over-lighting the set had
		// blunted the instrument that measures the set.
		BackdropLight->SetIntensity(520000.0f);
		// Sized to just reach the ring, not to flood the level. A point
		// light's cost scales with the screen area its volume covers, and a
		// 9000-unit radius was paying for space nothing occupies: the perf
		// run came back min 23.3 fps with a frame under the frozen 30 fps
		// floor. Distance from this lamp to the far top corner of the ring
		// is about 1900 units, so 3000 is generous.
		BackdropLight->SetAttenuationRadius(3000.0f);
		BackdropLight->SetLightColor(FLinearColor(0.86f, 0.88f, 0.94f));
		BackdropLight->SetRelativeLocation(FVector(0.0, 0.0, 1200.0));
		BackdropLight->SetCastShadows(false);
		BackdropLight->RegisterComponent();
	}

	// A neutral studio wall gives the model a product-visualization setting
	// instead of the previous black void. It is presentation only and is
	// excluded from every article/render-difference group.
	if (StudioMeshes.Num() == 0)
	{
		UStaticMesh* BackdropPlane = LoadObject<UStaticMesh>(
			nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
		// A RING of inward-facing walls, not one wall.
		//
		// The previous single plane sat at one bearing and faced the default
		// 45-degree view. A 360-degree orbit capture showed the consequence
		// immediately: for more than half the turn the camera looked past
		// its edge into black void. Eight overlapping segments close the
		// horizon in every direction.
		constexpr int32 Segments = 8;
		constexpr double RingRadiusUu = 1200.0;
		// Both scales are deliberately generous. MakeFromZ picks an
		// arbitrary perpendicular for the plane's local X, so which of these
		// two ends up vertical is not guaranteed - sized so the horizon is
		// closed either way rather than depending on that detail. The first
		// ring was 22 tall and left a black wedge above it across half the
		// orbit.
		constexpr double SegmentWidthScale = 20.0;
		constexpr double WallHeightScale = 34.0;
		constexpr double WallCentreZUu = 700.0;
		for (int32 Segment = 0; Segment < Segments; ++Segment)
		{
			const double AngleRad =
				2.0 * UE_DOUBLE_PI * double(Segment) / double(Segments);
			const FVector Outward(FMath::Cos(AngleRad), FMath::Sin(AngleRad),
			                      0.0);
			AddPiece(
				this, Root, StudioMeshes, BackdropPlane,
				*FString::Printf(TEXT("StudioBackdrop_%d"), Segment),
				TEXT("presentation_only.studio_backdrop"), TEXT("studio"),
				Outward * RingRadiusUu + FVector(0.0, 0.0, WallCentreZUu),
				FVector(SegmentWidthScale, WallHeightScale, 1.0),
				FRotationMatrix::MakeFromZ(-Outward).Rotator(), StudioGrey,
				false);
		}

		// A CEILING closes the last opening.
		//
		// With the orbit finally free to go below the floor, looking steeply
		// upward cleared the top edge of the walls: every one of the twelve
		// from-below poses showed the same ~14% band of void at the top of
		// frame. One downward-facing plane above the ring closes it. It sits
		// high enough that it never enters a normal viewing angle - at the
		// level pitches it is about 63 degrees up, well outside the frame.
		constexpr double CeilingZUu = 2350.0;
		AddPiece(
			this, Root, StudioMeshes, BackdropPlane, TEXT("StudioCeiling"),
			TEXT("presentation_only.studio_backdrop"), TEXT("studio"),
			FVector(0.0, 0.0, CeilingZUu), FVector(30.0, 30.0, 1.0),
			FRotationMatrix::MakeFromZ(FVector(0.0, 0.0, -1.0)).Rotator(),
			StudioGrey, false);

		// THE STUDIO MUST NOT CAST SHADOWS.
		//
		// AddPiece enables shadow casting by default, so the moment a
		// ceiling was added above the set it blocked the directional key
		// light from the entire scene. The render check saw it at once: the
		// base fell to 825 pixels - the base disc should be the LARGEST
		// component, not the smallest - and stool coverage halved from 0.055
		// to 0.022. An enclosure is there to be seen, never to shade what it
		// encloses. Switching it off also removes eight large planes plus a
		// ceiling from the shadow pass, which the frame-rate rule cares
		// about.
		for (UStaticMeshComponent* Piece : StudioMeshes)
		{
			if (Piece)
			{
				Piece->SetCastShadow(false);
			}
		}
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

bool ANexaStoolStage::WorldBoundsForSubject(const FString& SubjectId,
                                            FBox& OutBounds) const
{
	// The union of the visible geometry carrying this subject id. Used to
	// work out how much OF THAT THING a stroke enclosed - which cannot be
	// answered by counting samples inside the stroke alone.
	bool bFound = false;
	FBox Combined(ForceInit);
	for (const UActorComponent* Component : GetComponents())
	{
		const UPrimitiveComponent* Primitive =
			Cast<const UPrimitiveComponent>(Component);
		if (!Primitive || Primitive->ComponentTags.Num() == 0
			|| !Primitive->IsVisible())
		{
			continue;
		}
		if (Primitive->ComponentTags[0].ToString() != SubjectId)
		{
			continue;
		}
		Combined += Primitive->Bounds.GetBox();
		bFound = true;
	}
	if (bFound)
	{
		OutBounds = Combined;
	}
	return bFound;
}

void ANexaStoolStage::DrawSubjectHighlight(const FString& SubjectId) const
{
	// CHECKPOINT R2. NEXA saying "you drew around the footring" is a
	// claim about its own reading. Drawing a box around the footring is
	// how the human checks that claim instead of taking NEXA's word for
	// it - and if the box lands on the wrong thing, they can see the
	// mistake immediately and correct it.
	//
	// Every candidate source is drawn the same way: the world bounds of
	// whatever carries that subject id. Nothing is invented - if no
	// component and no declared drawing carries the id, nothing is
	// drawn, which is itself honest.
	UWorld* World = GetWorld();
	if (!World || SubjectId.IsEmpty())
	{
		return;
	}
	const FColor HighlightColour(60, 220, 255);
	constexpr float Thickness = 2.0f;
	bool bDrewSomething = false;
	FBox Combined(ForceInit);
	for (const UActorComponent* Component : GetComponents())
	{
		const UPrimitiveComponent* Primitive =
			Cast<const UPrimitiveComponent>(Component);
		if (!Primitive || Primitive->ComponentTags.Num() == 0)
		{
			continue;
		}
		if (Primitive->ComponentTags[0].ToString() != SubjectId)
		{
			continue;
		}
		if (!Primitive->IsVisible())
		{
			continue;
		}
		Combined += Primitive->Bounds.GetBox();
		bDrewSomething = true;
	}
	if (bDrewSomething)
	{
		DrawDebugBox(World, Combined.GetCenter(), Combined.GetExtent(),
		             HighlightColour, false, -1.0f, SDPG_Foreground,
		             Thickness);
	}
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

namespace
{
	// The fixed piece set. Stable indices are what make this a pool rather
	// than a rebuild: a posture change re-places these and allocates nothing.
	enum class EOccupantPiece : uint8
	{
		Torso = 0, Neck, Head, ShoulderBar, HipBar,
		ReachUpperArm, ReachForearm, RestUpperArm, RestForearm,
		LeftThigh, LeftShin, LeftFoot,
		RightThigh, RightShin, RightFoot,
		LeftGap, RightGap,
		Count
	};

	constexpr int32 OccupantPieceCount = int32(EOccupantPiece::Count);

	int32 Index(EOccupantPiece Piece) { return int32(Piece); }

	// Which catalogued SUBJECT each piece belongs to. The three ids are
	// the subject catalogue's own - occupant, occupant.legs and
	// occupant.arms - so a limb the human circles resolves to something
	// NEXA already holds evidence about, rather than to a mesh name.
	FString OccupantSubjectIdForPiece(EOccupantPiece Piece)
	{
		switch (Piece)
		{
		case EOccupantPiece::LeftShin:
		case EOccupantPiece::RightShin:
		case EOccupantPiece::LeftFoot:
		case EOccupantPiece::RightFoot:
			// the lower legs and feet: the part that is drawn RED when
			// her feet reach nothing, which is the whole point of the
			// footring conversation
			return TEXT("occupant.legs");
		case EOccupantPiece::ReachUpperArm:
		case EOccupantPiece::ReachForearm:
		case EOccupantPiece::RestUpperArm:
		case EOccupantPiece::RestForearm:
			return TEXT("occupant.arms");
		default:
			return TEXT("occupant");
		}
	}
}

void ANexaStoolStage::EnsureOccupantMeshes()
{
	if (OccupantMeshes.Num() == OccupantPieceCount)
	{
		return;   // built once; this is the pool
	}
	UStaticMesh* Cylinder = LoadObject<UStaticMesh>(
		nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UStaticMesh* Sphere = LoadObject<UStaticMesh>(
		nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (!Cylinder || !Sphere)
	{
		return;   // no fabricated fallback geometry
	}
	OccupantMeshes.Reset();
	OccupantMaterials.Reset();
	for (int32 Piece = 0; Piece < OccupantPieceCount; ++Piece)
	{
		const bool bIsHead = (Piece == Index(EOccupantPiece::Head));
		UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(
			this, UStaticMeshComponent::StaticClass(),
			*FString::Printf(TEXT("Occupant_Piece_%02d"), Piece));
		Component->SetStaticMesh(bIsHead ? Sphere : Cylinder);
		Component->SetupAttachment(Root);
		// CHECKPOINT R2. These pieces used to carry only the tag
		// "occupant" and NO collision, with the note "never clickable:
		// selection must keep resolving to stool records". That was the
		// honest limitation F.1 recorded - and it is exactly what made
		// the owner's held-out case 2 (circle a limb overlapping the
		// stool) impossible to answer. A person you cannot point at is
		// not a person the system can reason about with you.
		//
		// So each piece now carries the SUBJECT ID it belongs to as its
		// first tag - which is what SubjectIdForComponent reads - and
		// answers Visibility traces. The ids are the catalogue's own
		// (occupant, occupant.legs, occupant.arms), so a resolved limb
		// lands on a subject NEXA already holds evidence for.
		//
		// The render check's per-component hiding works off the STOOL
		// component names, and none of these ids collide with one, so
		// that measurement is unaffected.
		Component->ComponentTags.Add(FName(
			*OccupantSubjectIdForPiece(EOccupantPiece(Piece))));
		Component->ComponentTags.Add(TEXT("occupant"));
		Component->ComponentTags.Add(TEXT("occupant_presentation"));
		Component->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Component->SetCollisionResponseToAllChannels(ECR_Ignore);
		Component->SetCollisionResponseToChannel(ECC_Visibility,
		                                         ECR_Block);
		// no shadows: seventeen extra shadow casters on this machine's
		// integrated GPU is a real risk to the frozen MINIMUM frame-rate
		// rule, and a shadow adds nothing this application has to prove
		Component->SetCastShadow(false);
		UMaterialInstanceDynamic* Material = TintedMaterial(
			this, FLinearColor(NexaProjection::OccupantBodyColor));
		if (Material)
		{
			Component->SetMaterial(0, Material);
		}
		Component->RegisterComponent();
		OccupantMeshes.Add(Component);
		OccupantMaterials.Add(Material);
	}
}

void ANexaStoolStage::SetFloorHalfExtent(double FloorHalfExtentM)
{
	if (!FloorMesh || !(FloorHalfExtentM > 0.0))
	{
		return;
	}
	const double Scale = FloorHalfExtentM * MetresToUu / PlaneBaseHalfExtentUu;
	FloorMesh->SetRelativeScale3D(FVector(Scale, Scale, 1.0));
}

void ANexaStoolStage::SetFloorHidden(bool bHide)
{
	if (FloorMesh && FloorMesh->bHiddenInGame != bHide)
	{
		FloorMesh->SetHiddenInGame(bHide);
	}
}

void ANexaStoolStage::SetOccupantHidden(bool bHide)
{
	for (UStaticMeshComponent* Component : OccupantMeshes)
	{
		if (Component)
		{
			Component->SetHiddenInGame(bHide);
		}
	}
}

void ANexaStoolStage::UpdateOccupant(
	const NexaOccupant::FSeatedPosture& Posture,
	const NexaOccupant::FBodyDimensions& Body, bool bReachWithLeftArm)
{
	if (!Posture.bSolved || !Body.bResolved)
	{
		SetOccupantHidden(true);
		return;
	}
	EnsureOccupantMeshes();
	if (OccupantMeshes.Num() != OccupantPieceCount)
	{
		return;
	}

	// ---- presentation thicknesses ------------------------------------
	// Scaled from her MEASURED breadths so a larger person is drawn larger,
	// but the factors themselves are a visual choice, exactly like the
	// colours. Nothing downstream consumes them.
	const double ShoulderUu = Body.BiacromialBreadthM * MetresToUu;
	const double HipUu = Body.HipBreadthSittingM * MetresToUu;
	const double TorsoRadiusUu = ShoulderUu * 0.30;
	const double ArmRadiusUu = ShoulderUu * 0.075;
	const double ThighRadiusUu = HipUu * 0.13;
	const double ShinRadiusUu = HipUu * 0.10;
	const double HeadRadiusUu =
		FMath::Max(6.0, Body.HeadToShoulderDropM() * MetresToUu * 0.42);

	auto Place = [this](EOccupantPiece Piece, const FVector& StartM,
	                    const FVector& EndM, double RadiusUu)
	{
		UStaticMeshComponent* Component = OccupantMeshes[Index(Piece)];
		if (!Component)
		{
			return;
		}
		const FVector StartUu = StartM * MetresToUu;
		const FVector EndUu = EndM * MetresToUu;
		const FVector Delta = EndUu - StartUu;
		const double Length = FMath::Max(1.0, Delta.Length());
		Component->SetHiddenInGame(false);
		Component->SetRelativeLocation((StartUu + EndUu) * 0.5);
		Component->SetRelativeScale3D(FVector(
			RadiusUu / CylinderBaseRadiusUu, RadiusUu / CylinderBaseRadiusUu,
			Length / CylinderBaseHeightUu));
		Component->SetRelativeRotation(
			FRotationMatrix::MakeFromZ(Delta.GetSafeNormal()).Rotator());
	};
	auto PlaceBall = [this](EOccupantPiece Piece, const FVector& CentreM,
	                        double RadiusUu)
	{
		UStaticMeshComponent* Component = OccupantMeshes[Index(Piece)];
		if (!Component)
		{
			return;
		}
		Component->SetHiddenInGame(false);
		Component->SetRelativeLocation(CentreM * MetresToUu);
		Component->SetRelativeScale3D(
			FVector(RadiusUu / SphereBaseRadiusUu));
		Component->SetRelativeRotation(FRotator::ZeroRotator);
	};
	auto Hide = [this](EOccupantPiece Piece)
	{
		if (UStaticMeshComponent* Component = OccupantMeshes[Index(Piece)])
		{
			Component->SetHiddenInGame(true);
		}
	};

	// ---- torso, neck, head ------------------------------------------
	// the neck runs from the shoulder line to just below the head centre,
	// so the head sits on the body instead of floating above it
	const FVector NeckTopM = Posture.HeadM
		- (Posture.HeadM - Posture.ShoulderM).GetSafeNormal()
			* (HeadRadiusUu / MetresToUu) * 0.6;
	Place(EOccupantPiece::Torso, Posture.HipM, Posture.ShoulderM,
	      TorsoRadiusUu);
	Place(EOccupantPiece::Neck, Posture.ShoulderM, NeckTopM,
	      TorsoRadiusUu * 0.34);
	PlaceBall(EOccupantPiece::Head, Posture.HeadM, HeadRadiusUu);

	// The lateral axis is world X: the occupant faces -Y (see the facing
	// note in the posture solver), so offsetting along Y would splay the
	// body along its own facing direction instead of across it.
	const FVector LateralShoulder(Body.BiacromialBreadthM * 0.5, 0.0, 0.0);
	const FVector LateralHip(Body.HipBreadthSittingM * 0.5, 0.0, 0.0);
	Place(EOccupantPiece::ShoulderBar, Posture.ShoulderM - LateralShoulder,
	      Posture.ShoulderM + LateralShoulder, ArmRadiusUu * 1.5);
	Place(EOccupantPiece::HipBar, Posture.HipM - LateralHip,
	      Posture.HipM + LateralHip, ThighRadiusUu * 0.9);

	// ---- arms: one reaches the work, the other hangs -----------------
	const double ReachSide = bReachWithLeftArm ? -1.0 : 1.0;
	const FVector ReachShoulder =
		Posture.ShoulderM + LateralShoulder * ReachSide;
	const FVector RestShoulder =
		Posture.ShoulderM - LateralShoulder * ReachSide;
	const FVector ReachOffset = ReachShoulder - Posture.ShoulderM;
	Place(EOccupantPiece::ReachUpperArm, ReachShoulder,
	      Posture.ElbowM + ReachOffset, ArmRadiusUu);
	Place(EOccupantPiece::ReachForearm, Posture.ElbowM + ReachOffset,
	      Posture.HandM + ReachOffset, ArmRadiusUu * 0.85);
	// the resting arm hangs straight down from the shoulder: upper arm to
	// her measured elbow height, then the forearm below it
	const FVector RestElbow(RestShoulder.X, RestShoulder.Y,
	                        Posture.ElbowM.Z);
	const FVector RestHand(RestElbow.X, RestElbow.Y,
	                       RestElbow.Z - Body.ForearmHandLengthM * 0.75);
	Place(EOccupantPiece::RestUpperArm, RestShoulder, RestElbow, ArmRadiusUu);
	Place(EOccupantPiece::RestForearm, RestElbow, RestHand,
	      ArmRadiusUu * 0.85);

	// ---- legs -------------------------------------------------------
	const FColor LegColor = Posture.bFeetTakeLoad
		? NexaProjection::OccupantBodyColor
		: NexaProjection::OccupantUnsupportedColor;
	const EOccupantPiece Thighs[] = { EOccupantPiece::LeftThigh,
	                                  EOccupantPiece::RightThigh };
	const EOccupantPiece Shins[] = { EOccupantPiece::LeftShin,
	                                 EOccupantPiece::RightShin };
	const EOccupantPiece Feet[] = { EOccupantPiece::LeftFoot,
	                                EOccupantPiece::RightFoot };
	const EOccupantPiece Gaps[] = { EOccupantPiece::LeftGap,
	                                EOccupantPiece::RightGap };
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const double Sign = (Side == 0) ? -1.0 : 1.0;
		const FVector Offset(Sign * Body.HipBreadthSittingM * 0.28, 0.0, 0.0);
		Place(Thighs[Side], Posture.HipM + Offset, Posture.KneeM + Offset,
		      ThighRadiusUu);
		Place(Shins[Side], Posture.KneeM + Offset, Posture.AnkleM + Offset,
		      ShinRadiusUu);
		Place(Feet[Side], Posture.AnkleM + Offset, Posture.FootM + Offset,
		      ShinRadiusUu * 0.8);
		// The single most legible failure this layer shows: when her feet
		// reach nothing, a thin rod drops from each foot to the floor,
		// measuring the gap she cannot close.
		if (Posture.bFeetTakeLoad)
		{
			Hide(Gaps[Side]);
		}
		else
		{
			const FVector Foot = Posture.FootM + Offset;
			Place(Gaps[Side], Foot, FVector(Foot.X, Foot.Y, 0.0),
			      ShinRadiusUu * 0.22);
		}
	}

	// ---- colours ----------------------------------------------------
	auto Tint = [this](EOccupantPiece Piece, const FColor& Color)
	{
		if (UMaterialInstanceDynamic* Material =
			    OccupantMaterials[Index(Piece)])
		{
			Material->SetVectorParameterValue(TEXT("Color"),
			                                  FLinearColor(Color));
		}
	};
	for (int32 Side = 0; Side < 2; ++Side)
	{
		Tint(Shins[Side], LegColor);
		Tint(Feet[Side], LegColor);
		Tint(Gaps[Side], NexaProjection::OccupantUnsupportedColor);
	}
}

void ANexaStoolStage::DrawStabilityRose(
	const NexaStability::FStabilityField& Field) const
{
	UWorld* World = GetWorld();
	if (!World || !Field.bComputed || Field.Samples.Num() == 0)
	{
		return;
	}
	constexpr uint8 Depth = SDPG_Foreground;
	const double RoseZUu = 2.0;

	// 1. the support polygon (only when a leg layout has been DECLARED)
	if (Field.SupportPolygonM.Num() >= 3)
	{
		const int32 Count = Field.SupportPolygonM.Num();
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const FVector2D A = Field.SupportPolygonM[Index];
			const FVector2D B = Field.SupportPolygonM[(Index + 1) % Count];
			DrawDebugLine(World,
			              FVector(A.X * MetresToUu, A.Y * MetresToUu, RoseZUu),
			              FVector(B.X * MetresToUu, B.Y * MetresToUu, RoseZUu),
			              NexaProjection::SupportPolygonColor, false, -1.0f,
			              Depth, 2.0f);
			// the caster contact itself
			DrawDebugSphere(World,
			                FVector(A.X * MetresToUu, A.Y * MetresToUu,
			                        RoseZUu),
			                4.0f, 8, NexaProjection::SupportPolygonColor,
			                false, -1.0f, Depth, 1.4f);
		}
	}

	// 2. the rose: margin as a function of direction, scaled so the largest
	// margin reaches the support boundary. The SHAPE is what matters - a
	// circle means no weak direction, a lobed curve shows exactly where the
	// stool is weakest.
	const double MaxMargin = FMath::Max(1e-6, Field.MaxMarginNm);
	auto RosePoint = [&](const NexaStability::FDirectionSample& Sample)
	{
		const double Rad = Sample.DirectionDeg * UE_DOUBLE_PI / 180.0;
		const double Scaled =
			FMath::Max(0.0, Sample.MarginNm / MaxMargin)
			* Sample.SupportDistanceM;
		return FVector(FMath::Cos(Rad) * Scaled * MetresToUu,
		               FMath::Sin(Rad) * Scaled * MetresToUu, RoseZUu + 0.5);
	};
	const int32 SampleCount = Field.Samples.Num();
	// DRAW every fourth sample; the field itself keeps all 360.
	//
	// Every debug line is re-submitted to the GPU each frame, and 360 of
	// them cost real milliseconds: the perf run caught GPU time tripling to
	// 27 ms on a spike, dropping 38 frames under the frozen 30 fps floor. At
	// 90 segments the curve is visually identical at this scale. The
	// MEASUREMENT is untouched - the minimum direction and its margin still
	// come from the full 360-sample field.
	constexpr int32 DrawStride = 4;
	for (int32 Index = 0; Index < SampleCount; Index += DrawStride)
	{
		const NexaStability::FDirectionSample& A = Field.Samples[Index];
		const NexaStability::FDirectionSample& B =
			Field.Samples[(Index + DrawStride) % SampleCount];
		// negative margin is drawn red: this direction goes over
		const FColor Color = (A.MarginNm < 0.0)
			? NexaProjection::RoseNegativeColor
			: (A.bBetweenLegs ? NexaProjection::RoseBetweenLegsColor
			                  : NexaProjection::RoseNormalColor);
		DrawDebugLine(World, RosePoint(A), RosePoint(B), Color, false, -1.0f,
		              Depth, 1.6f);
	}

	// 3. the weakest direction, called out with a spoke
	const int32 MinIndex =
		FMath::Clamp(int32(Field.MinDirectionDeg), 0, SampleCount - 1);
	const NexaStability::FDirectionSample& MinSample =
		Field.Samples[MinIndex];
	const double MinRad = Field.MinDirectionDeg * UE_DOUBLE_PI / 180.0;
	DrawDebugDirectionalArrow(
		World, FVector(0.0, 0.0, RoseZUu + 1.0),
		FVector(FMath::Cos(MinRad) * MinSample.SupportDistanceM * MetresToUu,
		        FMath::Sin(MinRad) * MinSample.SupportDistanceM * MetresToUu,
		        RoseZUu + 1.0),
		12.0f, NexaProjection::WeakestDirectionColor, false, -1.0f, Depth,
		2.4f);
}

void ANexaStoolStage::DrawProposedFootring(double HeightM,
                                           double RadiusM) const
{
	UWorld* World = GetWorld();
	if (!World || !(RadiusM > 0.0))
	{
		return;
	}
	// dashed like the declared ring (it is still not verified geometry),
	// but in the PROPOSED colour and phase-shifted so the two rings stay
	// tellable apart when they overlap
	constexpr int32 Dashes = 12;
	for (int32 Index = 0; Index < Dashes; ++Index)
	{
		if (Index % 2 == 0)
		{
			continue;   // opposite phase to the declared ring
		}
		const double A = (Index / double(Dashes)) * 2.0 * UE_DOUBLE_PI;
		const double B = ((Index + 1) / double(Dashes)) * 2.0 * UE_DOUBLE_PI;
		DrawDebugLine(
			World,
			FVector(FMath::Cos(A) * RadiusM * MetresToUu,
			        FMath::Sin(A) * RadiusM * MetresToUu,
			        HeightM * MetresToUu),
			FVector(FMath::Cos(B) * RadiusM * MetresToUu,
			        FMath::Sin(B) * RadiusM * MetresToUu,
			        HeightM * MetresToUu),
			NexaProjection::ProposedChangeColor, false, -1.0f,
			SDPG_Foreground, 2.2f);
	}
}

void ANexaStoolStage::DrawDeclaredFootring(double HeightM,
                                           double RadiusM) const
{
	UWorld* World = GetWorld();
	if (!World || !(RadiusM > 0.0))
	{
		return;
	}
	// DASHED, not solid: this is declared context, not verified geometry,
	// and it must not read as part of the article.
	// fewer, longer dashes: still unmistakably a dashed circle, at half
	// the per-frame line submissions
	constexpr int32 Dashes = 12;
	for (int32 Index = 0; Index < Dashes; ++Index)
	{
		if (Index % 2 != 0)
		{
			continue;
		}
		const double A = (Index / double(Dashes)) * 2.0 * UE_DOUBLE_PI;
		const double B = ((Index + 1) / double(Dashes)) * 2.0 * UE_DOUBLE_PI;
		DrawDebugLine(
			World,
			FVector(FMath::Cos(A) * RadiusM * MetresToUu,
			        FMath::Sin(A) * RadiusM * MetresToUu,
			        HeightM * MetresToUu),
			FVector(FMath::Cos(B) * RadiusM * MetresToUu,
			        FMath::Sin(B) * RadiusM * MetresToUu,
			        HeightM * MetresToUu),
			NexaProjection::DeclaredContextColor, false, -1.0f,
			SDPG_Foreground, 1.4f);
	}
}
