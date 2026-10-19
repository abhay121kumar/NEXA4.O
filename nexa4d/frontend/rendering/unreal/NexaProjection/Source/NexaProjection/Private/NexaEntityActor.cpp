#include "NexaEntityActor.h"
#include "NexaLog.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

ANexaEntityActor::ANexaEntityActor()
{
	PrimaryActorTick.bCanEverTick = false;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->SetCastShadow(false);   // thousands of small parts: shadow passes are the dominant GPU cost on the minimum profile
}

// Engine basic shapes and the base material are resolved once per process, not once per actor.
static UStaticMesh* BasicShape(const TCHAR* Name)
{
	static TMap<FString, TWeakObjectPtr<UStaticMesh>> Cache;
	TWeakObjectPtr<UStaticMesh>* Found = Cache.Find(Name);
	if (Found && Found->IsValid()) return Found->Get();
	UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Name, Name));
	Cache.Add(Name, M);
	return M;
}

// The plugin's own surface material (Content/M_NexaSurface, written by Tools/make_surface_material.py) exposes
// colour, roughness, metallic and specular, so a surface can look like what it is made of. The engine's basic
// material remains the fallback: it has a fixed glossy specular that puts a white sheen over every lit face.
static bool GUsingOwnSurfaceMaterial = false;

static UMaterialInterface* BaseMaterial()
{
	static TWeakObjectPtr<UMaterialInterface> Cache;
	if (Cache.IsValid()) return Cache.Get();
	UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/NexaProjection/M_NexaSurface.M_NexaSurface"));
	// Which material is in use decides whether a surface can look like what it is made of, so it is never silent:
	// the packaged application shipped without this asset once, and the pictures merely looked a little dark.
	GUsingOwnSurfaceMaterial = (M != nullptr);
	if (M)
	{
		NEXA_UE_LOG(Display, TEXT("NexaSurface: using the plugin's own material, so a surface can look like what it is made of"));
	}
	else
	{
		M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		NEXA_UE_LOG(Warning, TEXT("NexaSurface: FALLBACK - /NexaProjection/M_NexaSurface is missing, so every surface will be equally glossy and a painted one will not read as its colour"));
	}
	Cache = M;
	return M;
}

bool ANexaEntityActor::UsingOwnSurfaceMaterial()
{
	BaseMaterial();                     // decide it now if nothing has been drawn yet
	return GUsingOwnSurfaceMaterial;
}

void ANexaEntityActor::Configure(const NexaRender::FRenderItem& Item, bool bAsCoarse)
{
	EntityId = Item.Entity; EntityName = Item.Name; bCoarse = bAsCoarse; BaseColor = Item.Color; MaterialName = Item.MadeOf;
	const TCHAR* ShapeName = TEXT("Cube");
	bool bTorus = false;
	switch (Item.Primitive)
	{
		case NexaRender::EPrimitive::Box: case NexaRender::EPrimitive::Proxy: ShapeName = TEXT("Cube"); break;
		case NexaRender::EPrimitive::Cylinder: case NexaRender::EPrimitive::Capsule: ShapeName = TEXT("Cylinder"); break;
		case NexaRender::EPrimitive::Sphere: ShapeName = TEXT("Sphere"); break;
		case NexaRender::EPrimitive::Plane: ShapeName = TEXT("Plane"); break;
		case NexaRender::EPrimitive::Torus: bTorus = true; break;
	}
	// The engine basic shapes are 100 cm, so a part's real dimensions are carried as scale. It must be folded into the
	// actor transform here: setting it on the mesh component alone was silently overwritten by SetActorTransform,
	// which made every part render as a one-metre cube regardless of its geometry.
	BaseTransform = Item.Transform;
	if (!bTorus) BaseTransform.SetScale3D(Item.Transform.GetScale3D() * Item.Scale);
	if (bTorus)
	{
		if (!Proc)
		{
			Proc = NewObject<UProceduralMeshComponent>(this, TEXT("Proc"));
			Proc->SetupAttachment(Mesh);
			Proc->SetMobility(EComponentMobility::Movable);
			Proc->bUseComplexAsSimpleCollision = true;
			Proc->SetCastShadow(false);
			Proc->RegisterComponent();
		}
		Mesh->SetStaticMesh(nullptr);
		Mesh->SetVisibility(false);
		Proc->SetVisibility(true);
		BuildTorus(Item.TorusMajorM, Item.TorusMinorM);
	}
	else
	{
		if (Proc) { Proc->ClearAllMeshSections(); Proc->SetVisibility(false); }
		Mesh->SetVisibility(true);
		UStaticMesh* Shape = BasicShape(ShapeName);
		if (Mesh->GetStaticMesh() != Shape) Mesh->SetStaticMesh(Shape);
	}
	FTransform Placed = BaseTransform;
	Placed.SetRotation(BaseTransform.GetRotation() * LastDynamic.GetRotation());
	Placed.SetTranslation(BaseTransform.GetTranslation() + BaseTransform.GetRotation().RotateVector(LastDynamic.GetTranslation()) + ExplodeOffsetCm);
	SetActorTransform(Placed);
	if (!Material)
	{
		if (UMaterialInterface* Base = BaseMaterial()) Material = UMaterialInstanceDynamic::Create(Base, this);
		// every slot, not only the first: the engine's cylinder has separate sections for its sides and its ends, and
		// leaving one on the default material showed a black seat with a grey top
		if (Material)
		{
			const int32 Slots = FMath::Max(Mesh->GetNumMaterials(), 1);
			for (int32 Slot = 0; Slot < Slots; ++Slot) Mesh->SetMaterial(Slot, Material);
			if (Proc) Proc->SetMaterial(0, Material);
		}
	}
	else if (bTorus && Proc && Proc->GetMaterial(0) != Material) Proc->SetMaterial(0, Material);
	ApplyColor();
}

void ANexaEntityActor::BuildTorus(double MajorM, double MinorM)
{
	const int32 Segments = 32, Rings = 12;
	const float R = static_cast<float>(MajorM * NexaRender::kMetresToCm), r = static_cast<float>(MinorM * NexaRender::kMetresToCm);
	TArray<FVector> Vertices; TArray<int32> Triangles; TArray<FVector> Normals; TArray<FVector2D> UV; TArray<FLinearColor> Colors; TArray<FProcMeshTangent> Tangents;
	for (int32 i = 0; i <= Segments; ++i)
	{
		const float U = 2.f * PI * i / Segments; const FVector Center(R * FMath::Cos(U), R * FMath::Sin(U), 0.f); const FVector Radial = Center.GetSafeNormal();
		for (int32 j = 0; j <= Rings; ++j)
		{
			const float V = 2.f * PI * j / Rings;
			const FVector N = Radial * FMath::Cos(V) + FVector(0, 0, 1) * FMath::Sin(V);
			Vertices.Add(Center + N * r); Normals.Add(N); UV.Add(FVector2D(static_cast<float>(i) / Segments, static_cast<float>(j) / Rings)); Colors.Add(FLinearColor::White); Tangents.Add(FProcMeshTangent(-Radial.Y, Radial.X, 0.f));
		}
	}
	for (int32 i = 0; i < Segments; ++i) for (int32 j = 0; j < Rings; ++j)
	{
		const int32 A = i * (Rings + 1) + j, B = A + Rings + 1;
		Triangles.Append({ A, B, A + 1, B, B + 1, A + 1 });
	}
	Proc->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, UV, Colors, Tangents, true);
}

// How a named material behaves as a surface: metal is smooth and reflective, wood and paint are matte, glass and
// polished stone sit between. Anything unnamed is matte, which is the safer guess for a thing a person just made.
static void SurfaceOf(const FString& Name, float& OutRoughness, float& OutMetallic, float& OutSpecular)
{
	const FString N = Name.ToLower();
	OutRoughness = 0.85f; OutMetallic = 0.f; OutSpecular = 0.05f;
	auto Set = [&](float R, float M, float S) { OutRoughness = R; OutMetallic = M; OutSpecular = S; };
	if (N.Contains(TEXT("steel")) || N.Contains(TEXT("iron")) || N.Contains(TEXT("metal")) || N.Contains(TEXT("aluminium")) ||
		N.Contains(TEXT("brass")) || N.Contains(TEXT("copper")) || N.Contains(TEXT("titanium")) || N.Contains(TEXT("silver")) ||
		N.Contains(TEXT("gold")) || N.Contains(TEXT("chrome"))) Set(0.35f, 0.35f, 0.5f);   // never fully metallic: this rig has no reflections to
		                                                                                          // show, and a metallic-1 surface rendered pitch black
		                                                                                          // (the cast-iron block of 2026-09-12, the steel roof of 09-13)
	else if (N.Contains(TEXT("glass"))) Set(0.05f, 0.f, 0.5f);
	else if (N.Contains(TEXT("marble")) || N.Contains(TEXT("polished"))) Set(0.25f, 0.f, 0.4f);
	else if (N.Contains(TEXT("plastic"))) Set(0.55f, 0.f, 0.3f);
	else if (N.Contains(TEXT("leather")) || N.Contains(TEXT("fabric")) || N.Contains(TEXT("rubber")) || N.Contains(TEXT("concrete")) ||
			 N.Contains(TEXT("stone")) || N.Contains(TEXT("brick")) || N.Contains(TEXT("bone"))) Set(0.92f, 0.f, 0.03f);
}

void ANexaEntityActor::ApplyColor()
{
	if (!Material) return;
	const FLinearColor C = bHighlighted ? FLinearColor(1.0f, 0.85f, 0.1f, 1.0f) : (bCoarse ? FLinearColor(0.55f, 0.55f, 0.6f, 1.0f) : BaseColor);
	if (C == LastColor && MaterialName == LastMaterialName) return;
	LastColor = C;
	LastMaterialName = MaterialName;
	Material->SetVectorParameterValue(TEXT("Color"), C);
	// a highlighted or still-coarse part is drawn matte, so the reason it looks different is its colour, not a sheen
	float Roughness = 0.85f, Metallic = 0.f, Specular = 0.05f;
	if (!bHighlighted && !bCoarse) SurfaceOf(MaterialName, Roughness, Metallic, Specular);
	Material->SetScalarParameterValue(TEXT("Roughness"), Roughness);
	Material->SetScalarParameterValue(TEXT("Metallic"), Metallic);
	Material->SetScalarParameterValue(TEXT("Specular"), Specular);
}

void ANexaEntityActor::ApplyDynamic(const FTransform& Offset)
{
	// The offset is in the part's own frame: a turn about its own axes, a shift along them. The base transform carries
	// the part's geometry scale (a 3 cm seat is a unit cylinder scaled by 0.03), so the offset must never pass through
	// that scale: composing it as a child transform once shrank a 30 cm lift to 0.9 cm. Rotation and translation are
	// composed explicitly, in metres-to-centimetres, unscaled.
	LastDynamic = Offset;
	FTransform T = BaseTransform;
	T.SetRotation(BaseTransform.GetRotation() * Offset.GetRotation());
	T.SetTranslation(BaseTransform.GetTranslation() + BaseTransform.GetRotation().RotateVector(Offset.GetTranslation()) + ExplodeOffsetCm);
	// N9: a piece part-way through its build stands on its base at a fraction of its height (the unit mesh is 100 cm,
	// the base scale is its size in metres), so walls grow upward and a slab thickens from the floor
	if (BuiltFraction < 1.0 - 1e-6)
	{
		const FVector S = BaseTransform.GetScale3D();
		const float F = FMath::Max(0.001f, static_cast<float>(BuiltFraction));
		T.SetScale3D(FVector(S.X, S.Y, S.Z * F));
		T.SetTranslation(T.GetTranslation() - T.GetRotation().RotateVector(FVector(0.f, 0.f, S.Z * 100.f * (1.f - F) * 0.5f)));
	}
	SetActorTransform(T);
}

void ANexaEntityActor::SetExplodeOffset(const FVector& OffsetCm)
{
	if (ExplodeOffsetCm.Equals(OffsetCm, 0.01f)) return;
	ExplodeOffsetCm = OffsetCm;
	ApplyDynamic(LastDynamic);
}

FString ANexaEntityActor::DescribeMaterial() const
{
	FString Out = FString::Printf(TEXT("asked=%s made-of=%s coarse=%d"), *BaseColor.ToString(), *MaterialName, bCoarse ? 1 : 0);
	if (!Material) return Out + TEXT(" material=none");
	TArray<FMaterialParameterInfo> Infos; TArray<FGuid> Ids;
	Material->GetAllVectorParameterInfo(Infos, Ids);
	Out += TEXT(" params=");
	for (const FMaterialParameterInfo& I : Infos) Out += I.Name.ToString() + TEXT(",");
	FLinearColor Current;
	if (Material->GetVectorParameterValue(TEXT("Color"), Current)) Out += TEXT(" Color=") + Current.ToString();
	if (Mesh)
	{
		Out += FString::Printf(TEXT(" mesh=%s slots=%d"), *GetNameSafe(Mesh->GetStaticMesh()), Mesh->GetNumMaterials());
		for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
			Out += FString::Printf(TEXT(" [%d]=%s"), Slot, *GetNameSafe(Mesh->GetMaterial(Slot)));
	}
	return Out;
}

void ANexaEntityActor::SetHighlighted(bool bOn) { bHighlighted = bOn; ApplyColor(); }
void ANexaEntityActor::SetIsolationVisible(bool bVisible) { bIsolationVisible = bVisible; RefreshVisibility(); }

// N9: a piece not yet built is not drawn; one being built rises from its base; the two reasons to hide never fight
void ANexaEntityActor::SetBuilt(double Fraction)
{
	const double F = FMath::Clamp(Fraction, 0.0, 1.0);
	if (FMath::IsNearlyEqual(F, BuiltFraction, 1e-6)) return;
	BuiltFraction = F;
	RefreshVisibility();
	ApplyDynamic(LastDynamic);
}

void ANexaEntityActor::RefreshVisibility() { SetActorHiddenInGame(!(bIsolationVisible && BuiltFraction > 0.001)); }
