#include "NexaEntityActor.h"
#include "NexaLog.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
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

// Inside the home (2026-10-27): the plugin's own translucent material (Content/M_NexaGlass, written by the same tool)
// exposes Color and Opacity, so the shell can be seen through. There is no engine fallback that is translucent: when
// it is missing, seeing inside still hides nothing and the log says so once, so a package without it cannot pass quietly.
static bool GGlassLogged = false;
static UMaterialInterface* GlassMaterial()
{
	// Held for the whole run (2026-11-04, the live run of the owner's words): the cache was weak and the load was tried only
	// once, so when every piece drawn as glass had gone - a draft redrawn, or approved and built - the engine's collector
	// could take the material (the app runs with -game, where a loaded asset is not kept for its own sake), and from then on
	// no piece could be glass: Inside on the built house had 15 walls facing the viewer and none of them glass. Rooted, it
	// stays; if it is ever gone all the same, it is loaded again. Only an asset that is not there at all is given up on.
	static TWeakObjectPtr<UMaterialInterface> Cache;
	static bool Missing = false;
	if (Cache.IsValid()) return Cache.Get();
	if (Missing) return nullptr;
	UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/NexaProjection/M_NexaGlass.M_NexaGlass"));
	if (!GGlassLogged)
	{
		GGlassLogged = true;
		if (M) NEXA_UE_LOG(Display, TEXT("NexaGlass: using the plugin's own translucent material, so the shell can be seen through"));
		else NEXA_UE_LOG(Warning, TEXT("NexaGlass: MISSING - /NexaProjection/M_NexaGlass is not there, so 'Inside' cannot make the walls glass"));
	}
	else if (M) NEXA_UE_LOG(Warning, TEXT("NexaGlass: the translucent material had been released and is loaded again"));
	if (!M) { Missing = true; return nullptr; }
	M->AddToRoot();
	Cache = M;
	return M;
}

bool ANexaEntityActor::GlassMaterialAvailable() { return GlassMaterial() != nullptr; }

// The material's own picture (2026-11-05, the owner's reference 3): the plugin's textured material (Content/M_NexaTextured,
// written by the same tool) takes a colour, a normal and a roughness map, a tiling, a quarter turn and a tint. Rooted and
// kept like the glass. Missing, every material word keeps its flat finish colour and the log says so once.
static bool GTexturedLogged = false;
static UMaterialInterface* TexturedMaterial()
{
	static TWeakObjectPtr<UMaterialInterface> Cache;
	static bool Missing = false;
	if (Cache.IsValid()) return Cache.Get();
	if (Missing) return nullptr;
	UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/NexaProjection/M_NexaTextured.M_NexaTextured"));
	if (!GTexturedLogged)
	{
		GTexturedLogged = true;
		if (M) NEXA_UE_LOG(Display, TEXT("NexaTexture: using the plugin's textured material, so a material word with a picture on this machine shows it"));
		else NEXA_UE_LOG(Warning, TEXT("NexaTexture: MISSING - /NexaProjection/M_NexaTextured is not there, so every material keeps its flat colour"));
	}
	if (!M) { Missing = true; return nullptr; }
	M->AddToRoot();
	Cache = M;
	return M;
}

bool ANexaEntityActor::TexturedMaterialAvailable() { return TexturedMaterial() != nullptr; }

// A picture file read from disk once and kept for the run (a CC0 set under the NEXA-4 folder, named by textures-v1.json). A
// colour map is read as colour (sRGB); a normal or roughness map as plain numbers. A file that cannot be read is said once.
static UTexture2D* TextureFromDisk(const FString& Path, bool bColour)
{
	static TMap<FString, TWeakObjectPtr<UTexture2D>> Cache;
	static TSet<FString> Failed;
	if (Path.IsEmpty()) return nullptr;
	if (TWeakObjectPtr<UTexture2D>* Found = Cache.Find(Path)) if (Found->IsValid()) return Found->Get();
	if (Failed.Contains(Path)) return nullptr;
	UTexture2D* T = FImageUtils::ImportFileAsTexture2D(Path);
	if (!T) { Failed.Add(Path); NEXA_UE_LOG(Warning, TEXT("NexaTexture: could not read %s"), *Path); return nullptr; }
	// the format said outright, never left to the import's defaults (2026-11-06: the textured surfaces drew three to four
	// times darker than the flat ones whatever the normal map did): a colour map is sRGB colour; a normal map is a normal
	// map (linear, its own compression); a roughness map is plain numbers
	T->SRGB = bColour;
	T->CompressionSettings = bColour ? TC_Default : (Path.Contains(TEXT("Normal")) ? TC_Normalmap : TC_Masks);
	T->MipGenSettings = TMGS_FromTextureGroup;
	T->UpdateResource();
	NEXA_UE_LOG(Display, TEXT("NexaTexture: %s as %s, sRGB %d, format %d"), *FPaths::GetCleanFilename(Path), bColour ? TEXT("colour") : (Path.Contains(TEXT("Normal")) ? TEXT("normal") : TEXT("mask")), T->SRGB ? 1 : 0, T->GetPixelFormat());
	T->AddToRoot();
	Cache.Add(Path, T);
	NEXA_UE_LOG(Display, TEXT("NexaTexture: read %s (%d x %d)"), *Path, T->GetSizeX(), T->GetSizeY());
	return T;
}

// A one-pixel picture of one value, made once and kept for the run (2026-11-15): a surface picture cut from a camera photo
// comes with no bumps and no shine picture, and the textured material would otherwise read the engine's default picture as
// its bumps. Plain numbers (no sRGB), as the bumps and shine pictures read from disk are.
static UTexture2D* FlatTexture(const FColor& Value)
{
	static TMap<uint32, TWeakObjectPtr<UTexture2D>> Cache;
	const uint32 Packed = Value.ToPackedARGB();
	if (TWeakObjectPtr<UTexture2D>* Found = Cache.Find(Packed)) if (Found->IsValid()) return Found->Get();
	UTexture2D* T = UTexture2D::CreateTransient(1, 1, PF_B8G8R8A8);
	if (!T || !T->GetPlatformData() || T->GetPlatformData()->Mips.Num() == 0) return nullptr;
	T->SRGB = false;
	FTexture2DMipMap& Mip = T->GetPlatformData()->Mips[0];
	FMemory::Memcpy(Mip.BulkData.Lock(LOCK_READ_WRITE), &Value, sizeof(FColor));
	Mip.BulkData.Unlock();
	T->UpdateResource();
	T->AddToRoot();
	Cache.Add(Packed, T);
	return T;
}

// The textured surface for a layer and a word (NexaRender::TextureSetFor), repeated at its real size: the engine cube maps
// 0..1 across each face, so the repeat is the face's extent over the set's size. An upright piece (a wall, a board) takes
// its largest horizontal extent and its height; a piece lying flat (a floor finish, a roof deck, a lawn: its height is its
// smallest extent) takes its two horizontal extents, so its top shows the picture at its real size (2026-11-15: until then
// a floor would have shown one sliver of the picture stretched along it). The thin edges stretch a little, which is not
// seen. Nothing when no set agrees.
UMaterialInstanceDynamic* ANexaEntityActor::SurfaceFor(UObject* Outer, const FString& LayerWord, const FString& Word, const FTransform& Placement, const FLinearColor* OwnColour, UMaterialInstanceDynamic* Reuse, const FVector& FacesOut)
{
	const NexaRender::FTextureSet* Set = NexaRender::TextureSetFor(LayerWord, Word);
	// which picture each kind of piece shows is said once in the log, and so is a kind that keeps its flat colour (2026-11-15)
	static TSet<FString> Told;
	const FString Kind = LayerWord + TEXT("|") + Word.ToLower();
	if (!Told.Contains(Kind))
	{
		Told.Add(Kind);
		if (Set) NEXA_UE_LOG(Display, TEXT("NexaTexture: a piece of the layer '%s' made of '%s' shows the surface picture '%s' of %s (%s), one repeat %.0f cm%s"), *LayerWord, *Word, *Set->Material, *Set->Part, *Set->SetId, Set->SizeCm, OwnColour ? TEXT(", in the piece's own colour") : TEXT(", in the photo's own colour"));
		else NEXA_UE_LOG(Display, TEXT("NexaTexture: a piece of the layer '%s' made of '%s' has no surface picture and keeps its flat colour"), *LayerWord, *Word);
	}
	if (!Set) return nullptr;
	UMaterialInterface* Base = TexturedMaterial();
	if (!Base) return nullptr;
	UTexture2D* C = TextureFromDisk(Set->ColorPath, true);
	if (!C) return nullptr;
	UTexture2D* N = TextureFromDisk(Set->NormalPath, false);
	UTexture2D* R = TextureFromDisk(Set->RoughnessPath, false);
	if (!N) N = FlatTexture(FColor(128, 128, 255, 255));   // no bumps: straight out of the surface
	if (!R) R = FlatTexture(FColor(255, 255, 255, 255));   // no shine picture: the one roughness below, everywhere
	UMaterialInstanceDynamic* Made = Reuse ? Reuse : UMaterialInstanceDynamic::Create(Base, Outer);
	if (!Made) return nullptr;
	Made->SetTextureParameterValue(TEXT("ColorMap"), C);
	if (N) Made->SetTextureParameterValue(TEXT("NormalMap"), N);
	if (R) Made->SetTextureParameterValue(TEXT("RoughnessMap"), R);
	const FVector S = Placement.GetScale3D() * 100.0;   // the piece's size in centimetres (the unit mesh is 100 cm)
	const float Size = FMath::Max(Set->SizeCm, 1.f);
	const bool bLiesFlat = S.Z < S.X && S.Z < S.Y;
	const float U = static_cast<float>(bLiesFlat ? S.X : FMath::Max(S.X, S.Y)) / Size, V = static_cast<float>(bLiesFlat ? S.Y : S.Z) / Size;
	Made->SetVectorParameterValue(TEXT("Tiling"), FLinearColor(FMath::Max(U, 0.01f), FMath::Max(V, 0.01f), 0.f, 0.f));
	Made->SetScalarParameterValue(TEXT("SwapUV"), Set->bTurnQuarter ? 1.f : 0.f);
	// pieces side by side continue one picture: the offset, in repeats, puts the picture where the piece stands, so a
	// board shows the strip of the picture that falls on it (2026-11-06). On the engine cube's upright faces the picture
	// is upright: it runs DOWN from the piece's top, and along the piece's x on the face that looks along its own -y
	// (the outside face of a wall's pieces: the boards of 2026-11-06 met with the start at their left end), so against
	// the piece's x on the face that looks along +y. So an upright piece's picture starts at its top (until 2026-11-15
	// at its foot: panels of different heights round a window showed planks that did not meet), and, when the face
	// seen from outside is the +y one, at the piece's far end. For a piece lying flat: where its left and its back
	// edges stand along its own two horizontal axes
	FLinearColor Offset(0.f, 0.f, 0.f, 0.f);
	if (Set->bContinuous)
	{
		const FVector Right = Placement.GetRotation().RotateVector(FVector::ForwardVector);   // the cube's x, along the run
		const FVector Left = Placement.GetTranslation() - Right * static_cast<float>(S.X) * 0.5f;
		const FVector Across = Placement.GetRotation().RotateVector(FVector::RightVector);     // the cube's y
		const bool bSeenFromBehind = !bLiesFlat && FVector::DotProduct(FacesOut, Across) > 0.5;   // the face looking along +y is the one seen
		const float AlongCm = bSeenFromBehind ? -static_cast<float>(FVector::DotProduct(Left, Right) + S.X) : static_cast<float>(FVector::DotProduct(Left, Right));
		const float FootCm = bLiesFlat ? static_cast<float>(FVector::DotProduct(Placement.GetTranslation(), Across) - S.Y * 0.5)
		                               : -static_cast<float>(Placement.GetTranslation().Z + S.Z * 0.5);
		const float OffU = FMath::Fmod(AlongCm / Size, 1.f), OffV = FMath::Fmod(FootCm / Size, 1.f);
		Offset = Set->bTurnQuarter ? FLinearColor(OffV, OffU, 0.f, 0.f) : FLinearColor(OffU, OffV, 0.f, 0.f);
	}
	Made->SetVectorParameterValue(TEXT("Offset"), Offset);
	// a piece that keeps its own colour (a finish's shade, a person's paint, the look's lawn) takes the picture's light and
	// dark only: the picture greyed, times the colour over the picture's own mean brightness, so the piece is as bright as
	// its colour says
	const bool bOwnColour = OwnColour && Set->MeanGrey > 0.001f;
	const float Grey = FMath::Max(Set->MeanGrey, 0.001f);
	const FLinearColor Shade = bOwnColour ? FLinearColor(OwnColour->R / Grey, OwnColour->G / Grey, OwnColour->B / Grey, 1.f) : Set->Tint;
	Made->SetVectorParameterValue(TEXT("Color"), Shade);
	Made->SetScalarParameterValue(TEXT("Desaturate"), bOwnColour ? 1.f : Set->Desaturate);
	Made->SetScalarParameterValue(TEXT("Roughness"), Set->RoughnessPath.IsEmpty() ? 0.85f : 1.f);
	Made->SetScalarParameterValue(TEXT("Specular"), 0.1f);
	return Made;
}

// The surface picture of this piece, made once per piece: of its layer and its word, in its own colour when it keeps its shade.
void ANexaEntityActor::ApplyTexture()
{
	if (bCoarse || !Mesh) return;
	Textured = SurfaceFor(this, Layer, PictureWord, BaseTransform, bKeepsItsShade ? &BaseColor : nullptr, Textured, Outward);
}

void ANexaEntityActor::Configure(const NexaRender::FRenderItem& Item, bool bAsCoarse)
{
	EntityId = Item.Entity; EntityName = Item.Name; bCoarse = bAsCoarse; BaseColor = Item.Color; MaterialName = Item.MadeOf;
	Layer = bAsCoarse ? FString() : Item.Layer; System = Item.System; FlowStepM = Item.FlowStepM; FlowLengthM = Item.FlowLengthM;
	bSeeThrough = !bAsCoarse && Item.bSeeThrough;   // the facade section's glass (2026-11-05)
	PictureWord = Item.PictureWord; bKeepsItsShade = Item.bKeepsItsShade;   // the surface picture (2026-11-15)
	SpinDegPerS = bAsCoarse ? 0.0 : Item.SpinDegPerS; SpinPivotCm = Item.SpinPivotCm; Outward = Item.Outward;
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
	ApplyTexture();   // the material's own picture, when it has one on this machine (2026-11-05)
	UpdateFacing();   // the piece may stand elsewhere now
	ApplyMaterialChoice();
	ApplyLamp();
	ApplyFloorCut();   // a refined piece knows its layer only now: the floor view and the shadow are decided again
	ApplyShadow();
}

// Whether the viewer is on a piece's outward side: outward · (viewpoint − piece) > 0. A small band either side of zero
// keeps a wall seen edge-on from flickering as the camera turns. With no viewpoint yet, everything faces.
void ANexaEntityActor::UpdateFacing()
{
	if (Outward.IsNearlyZero() || !bHasViewPoint) { bFacing = true; return; }
	const FVector ToViewer = ViewPointCm - BaseTransform.GetTranslation();
	const double Along = FVector::DotProduct(Outward, ToViewer) / FMath::Max(ToViewer.Size(), 1.0);
	if (Along > 0.06) bFacing = true;
	else if (Along < -0.06) bFacing = false;
}

// How the view draws this piece while looking inside (the second pass, 2026-10-28): what stands between the viewer and
// the inside is taken out of the way. A slab is lifted away; the roof's deck and coverings (looking up) are lifted away
// when the viewer is above them; a wall or a gable (looking out sideways) is glass when the viewer is on its outward
// side; the old shell layer is glass; a partition, a far wall, the structure and everything inside stay as they are.
// The selected piece keeps its highlight whatever it is.
ENexaViewDraw ANexaEntityActor::ViewDraw() const
{
	// a proposed change (2026-10-30) is glass, green or red, while looking inside; in the real view it is solid in its own
	// material with a tint of the same colour (ApplyColor), so the view the person chose is never overridden by a mark
	// (2026-10-31, the owner's run of 09:15: the whole house was green glass with Real View selected)
	if (Mark == ENexaProposalMark::Replaced) return ENexaViewDraw::Lifted;   // its new form is drawn in its place
	// the facade section's glass (2026-11-05, the owner's reference 3): seen through in every view, so the lit room shows
	// behind it as in the picture; a highlighted or marked pane shows its highlight or its mark as any piece does
	if (bSeeThrough && !bHighlighted && !bCoarse && Mark == ENexaProposalMark::None) return ENexaViewDraw::Glass;
	// a floor at a time (2026-11-04, NEXA-3's dollhouse): the walls are cut low instead of turned to glass, so what stands is
	// drawn solid; a proposal's mark shows as its tint, as in the real view
	if (bFloorView) return ENexaViewDraw::Solid;
	if (Mark != ENexaProposalMark::None) return bSeeInside ? ENexaViewDraw::Glass : ENexaViewDraw::Solid;
	if (!bSeeInside || bHighlighted || bCoarse) return ENexaViewDraw::Solid;
	if (Layer == TEXT("slab")) return ENexaViewDraw::Lifted;
	if (Layer == TEXT("shell")) return ENexaViewDraw::Glass;
	if (Layer == TEXT("roof")) return !bFacing ? ENexaViewDraw::Solid : Outward.Z > 0.5 ? ENexaViewDraw::Lifted : ENexaViewDraw::Glass;
	if (Layer == TEXT("wall")) return bFacing ? ENexaViewDraw::Glass : ENexaViewDraw::Solid;
	return ENexaViewDraw::Solid;
}

void ANexaEntityActor::SetViewPoint(const FVector& PointCm)
{
	ViewPointCm = PointCm; bHasViewPoint = true;
	if (Outward.IsNearlyZero()) return;   // nothing to decide for a piece with no outside
	const bool Was = bFacing;
	UpdateFacing();
	if (Was != bFacing && bSeeInside) ApplyMaterialChoice();
}

// Diagnostic (2026-11-04, the live run of the owner's words: Inside on a flat-roofed draft drew no wall as glass, where the
// same plan replayed off the engine has ten facing the viewer): everything ViewDraw reads, for the log. Changes nothing.
FString ANexaEntityActor::DescribeView() const
{
	const FVector At = BaseTransform.GetTranslation();
	return FString::Printf(TEXT("%s: layer=%s outward=(%.2f, %.2f, %.2f) at=(%.0f, %.0f, %.0f) cm viewpoint=%s(%.0f, %.0f, %.0f) facing=%d inside=%d highlighted=%d coarse=%d mark=%d glass=%d lifted=%d"),
		*EntityName, *Layer, Outward.X, Outward.Y, Outward.Z, At.X, At.Y, At.Z, bHasViewPoint ? TEXT("") : TEXT("none "), ViewPointCm.X, ViewPointCm.Y, ViewPointCm.Z,
		bFacing ? 1 : 0, bSeeInside ? 1 : 0, bHighlighted ? 1 : 0, bCoarse ? 1 : 0, static_cast<int32>(Mark), bGlassApplied ? 1 : 0, bLifted ? 1 : 0);
}

// The surface, the glass, or nothing: by ViewDraw. The material instance is kept once made; the mesh's slots are
// pointed at one or the other; a lifted piece is simply not drawn (RefreshVisibility) and comes back as it was.
void ANexaEntityActor::ApplyMaterialChoice()
{
	const ENexaViewDraw Draw = ViewDraw();
	const bool Lift = Draw == ENexaViewDraw::Lifted;
	if (Lift != bLifted) { bLifted = Lift; RefreshVisibility(); }
	const bool WantGlass = Draw == ENexaViewDraw::Glass;
	if (WantGlass && !Glass)
	{
		if (UMaterialInterface* Base = GlassMaterial()) Glass = UMaterialInstanceDynamic::Create(Base, this);
	}
	UMaterialInstanceDynamic* GlassPtr = Glass.Get();
	// the solid surface is the material's own picture when it has one (2026-11-05); a highlighted piece shows the highlight's
	// plain colour as every piece does
	UMaterialInstanceDynamic* Solid = (Textured && !bHighlighted && !bCoarse) ? Textured.Get() : Material.Get();
	UMaterialInstanceDynamic* Use = WantGlass && GlassPtr ? GlassPtr : Solid;
	if (!Use) return;
	const bool AsGlass = (Use == GlassPtr);
	if (AsGlass && Mark != ENexaProposalMark::None)
	{
		// a proposed change (2026-10-30): green for what it would add, red for what it would take away or change, strong
		// enough to read against the solid house around it; the design that stands keeps its own surfaces
		GlassPtr->SetVectorParameterValue(TEXT("Color"), Mark == ENexaProposalMark::Added ? FLinearColor(0.20f, 0.78f, 0.38f, 1.f) : FLinearColor(0.92f, 0.28f, 0.24f, 1.f));
		GlassPtr->SetScalarParameterValue(TEXT("Opacity"), 0.45f);
	}
	else if (AsGlass && bSeeThrough && !bSeeInside)
	{
		// the facade section's glass seen from outside (2026-11-05): a pane of real glass, a cool tint at a third, so the room
		// and its light show behind it and the pane still reads as a pane
		// darker and clearer than the first try (2026-11-06, the owner's review: the glass read as almost opaque): a fifth of a
		// cool grey, so the room and its light show and the pane still reads as a pane; the material's own screen reflections
		// give the sky back where the picture has it
		GlassPtr->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.40f, 0.47f, 0.55f, 1.f));
		GlassPtr->SetScalarParameterValue(TEXT("Opacity"), 0.22f);
		GlassPtr->SetScalarParameterValue(TEXT("Roughness"), 0.08f);
	}
	else if (AsGlass)
	{
		// a cool tint, not the piece's own colour (white glass over a white room is invisible, 2026-10-27), at ten percent:
		// a lit glass layer adds about 17 levels of white at 14 percent over what lies behind it (measured 2026-10-28), so
		// one layer, the near wall, is all a room is ever seen through; the horizontal pieces are lifted away instead
		GlassPtr->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.58f, 0.68f, 0.80f, 1.f));
		GlassPtr->SetScalarParameterValue(TEXT("Opacity"), 0.10f);
	}
	const bool Changed = AsGlass != bGlassApplied;
	bGlassApplied = AsGlass;
	if (!Changed && Mesh && Mesh->GetMaterial(0) == Use) return;
	const int32 Slots = FMath::Max(Mesh ? Mesh->GetNumMaterials() : 1, 1);
	for (int32 Slot = 0; Slot < Slots; ++Slot) if (Mesh) Mesh->SetMaterial(Slot, Use);
	if (Proc) Proc->SetMaterial(0, Use);
}

void ANexaEntityActor::SetProposalMark(ENexaProposalMark InMark)
{
	if (Mark == InMark) return;
	Mark = InMark;
	ApplyMaterialChoice();
	ApplyColor();   // the solid surface's tint follows the mark too (2026-10-31)
}

void ANexaEntityActor::SetSeeInside(bool bOn)
{
	if (bSeeInside == bOn) return;
	bSeeInside = bOn;
	ApplyMaterialChoice();
	ApplyLamp();
	if (!bOn && Material && LastGlow > 0.f) { Material->SetVectorParameterValue(TEXT("Emissive"), FLinearColor::Black); LastGlow = 0.f; }
	// back in the real view a blade stands where the world puts it, so the screen matches a fresh projection exactly
	if (!bOn && Turns() && AmbientYawDeg != 0.0) { AmbientYawDeg = 0.0; ApplyDynamic(LastDynamic); }
}

// A light is on while looking inside (the second pass, 2026-10-28): its plate glows warm through the surface material's
// Emissive input, and is black again in the real view or while it is the selected piece. View only; a service piece's
// glow (below) uses the same input and is never a lamp.
void ANexaEntityActor::ApplyLamp()
{
	// a window's pane at night (2026-11-04): NEXA-3's lit bulbs are seen through its glass from outside; NEXA's panes are solid,
	// so at night a pane in a wall glows with the warm light of the room behind it, and the house reads as lived in
	const bool bWindow = Layer == TEXT("wall") && MaterialName.Contains(TEXT("glass"));
	if (!Material || bCoarse || (!IsLamp() && !bWindow)) return;
	const bool On = IsLamp() ? (bSeeInside || bNight) && !bHighlighted   // at night the lamps are lit in every view (2026-11-04)
	                         : bNight && !bHighlighted;
	if (On == bLit && bNight == bLitForNight) return;
	bLit = On; bLitForNight = bNight;
	// by day the warm glow of the inside view; at night a lamp shines as one does in the dark: fifty times that, so a plate
	// reads as a lit lamp under the night's exposure, as NEXA-3's lit bulbs do (2026-11-04: at the daytime glow, the night's
	// pictures showed no lamp at all); a pane glows a quarter as bright as the lamp behind it
	const float Glow = IsLamp() ? (bNight ? 50.f : 1.f) : 12.f;
	Material->SetVectorParameterValue(TEXT("Emissive"), On ? FLinearColor(1.6f * Glow, 1.35f * Glow, 0.95f * Glow, 1.f) : FLinearColor::Black);
	// a pane seen through (2026-11-05) is drawn with the glass, which carries the same glow at a third: the room's light is
	// seen through it as well as on it
	// three times the pane's glow, because the glass is a fifth opaque and the glow shows through it by that fifth (2026-11-06:
	// at evening the first pictures showed no warmth behind the glass at all)
	if (Glass && bSeeThrough) Glass->SetVectorParameterValue(TEXT("Emissive"), On ? FLinearColor(1.6f * Glow, 1.25f * Glow, 0.8f * Glow, 1.f) : FLinearColor::Black);
}

// A bead of light travels from the source along the route at about a metre a second, one every few metres; a piece
// glows by how near the bead is to its middle. Drawn through the surface material's Emissive input, so the piece's
// own colour stays what it is made of and the glow is only ever seen when the view asks for it.
void ANexaEntityActor::ApplyFlow(double Seconds)
{
	if (!IsService() || !Material || !bSeeInside) return;
	const double Speed = 1.0, Wave = 3.0;
	const double Middle = FlowStepM + FlowLengthM / 2.0;
	const double Phase = (Middle - Seconds * Speed) / Wave;
	const double Near = 0.5 * (1.0 + FMath::Cos(2.0 * PI * Phase));
	const float Glow = static_cast<float>(FMath::Pow(Near, 6.0)) * 2.5f;
	if (FMath::Abs(Glow - LastGlow) < 0.03f) return;
	LastGlow = Glow;
	Material->SetVectorParameterValue(TEXT("Emissive"), FLinearColor(BaseColor.R * Glow, BaseColor.G * Glow, BaseColor.B * Glow, 1.f));
}

void ANexaEntityActor::ApplyTurning(double Seconds)
{
	if (!Turns()) return;
	AmbientYawDeg = FMath::Fmod(Seconds * SpinDegPerS, 360.0);
	ApplyDynamic(LastDynamic);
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
	FLinearColor C = bHighlighted ? FLinearColor(1.0f, 0.85f, 0.1f, 1.0f) : (bCoarse ? FLinearColor(0.55f, 0.55f, 0.6f, 1.0f) : BaseColor);
	// a proposed change drawn solid (the real view): its own colour, leaning a third of the way to the proposal's green or
	// red, so what the proposal would add or change is still told from what stands
	if ((Mark == ENexaProposalMark::Added || Mark == ENexaProposalMark::Removed) && !bHighlighted)
	{
		const FLinearColor Tint = Mark == ENexaProposalMark::Added ? FLinearColor(0.20f, 0.78f, 0.38f, 1.f) : FLinearColor(0.92f, 0.28f, 0.24f, 1.f);
		C = FLinearColor(C.R * 0.65f + Tint.R * 0.35f, C.G * 0.65f + Tint.G * 0.35f, C.B * 0.65f + Tint.B * 0.35f, 1.f);
	}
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
	// a floor at a time (2026-11-04): an upright wall of the shown storey stands on its base up to the cut and no higher, as
	// a piece being built stands up to its fraction (only upright pieces are cut: ApplyFloorCut sets the height for no other)
	if (CutTopCm < TNumericLimits<float>::Max())
	{
		const FVector Sc = T.GetScale3D();
		const FQuat Rq = T.GetRotation();
		if (Rq.GetUpVector().Z > 0.999f)
		{
			const float Half = static_cast<float>(Sc.Z) * 50.f, Mid = static_cast<float>(T.GetTranslation().Z);
			const float Top = Mid + Half, Bottom = Mid - Half;
			if (Top > CutTopCm && CutTopCm > Bottom + 0.5f)
			{
				const float Kept = CutTopCm - Bottom;
				T.SetScale3D(FVector(Sc.X, Sc.Y, Sc.Z * Kept / (Top - Bottom)));
				FVector Pos = T.GetTranslation(); Pos.Z = Bottom + Kept * 0.5f; T.SetTranslation(Pos);
			}
		}
		else
		{
			// sloping along its own length (ApplyFloorCut, 2026-11-05): what stands above the cut is taken off its upper end and
			// its lower end stays where it is - the box's height is its length's rise plus its thickness across
			const FVector Ax = Rq.GetAxisX(), Ay = Rq.GetAxisY(), Az = Rq.GetAxisZ();
			const float HalfL = static_cast<float>(Sc.X) * 50.f;
			const float Across = static_cast<float>(FMath::Abs(Ay.Z) * Sc.Y * 50.0 + FMath::Abs(Az.Z) * Sc.Z * 50.0);   // half its height across its length
			const float Rise = static_cast<float>(FMath::Abs(Ax.Z));
			const float Mid = static_cast<float>(T.GetTranslation().Z), Bottom = Mid - Rise * HalfL - Across, Top = Mid + Rise * HalfL + Across;
			if (Rise > 0.01f && Top > CutTopCm && CutTopCm > Bottom + 0.5f)
			{
				const float Length = 2.f * HalfL, Kept = FMath::Clamp((CutTopCm - Bottom - 2.f * Across) / Rise, 1.f, Length);
				const FVector Downhill = Ax.Z > 0.0 ? -Ax : Ax;
				T.SetScale3D(FVector(Sc.X * Kept / Length, Sc.Y, Sc.Z));
				T.SetTranslation(T.GetTranslation() + Downhill * static_cast<double>((Length - Kept) * 0.5f));
			}
		}
	}
	// inside the home (2026-10-27): a piece that turns is swung about its pivot by the view's own angle (a fan's blade
	// about the hub); the pivot follows the explode offset so an exploded fan still turns about its own hub
	if (Turns() && AmbientYawDeg != 0.0)
	{
		const FQuat Q(FVector::UpVector, FMath::DegreesToRadians(static_cast<float>(AmbientYawDeg)));
		const FVector Pivot = SpinPivotCm + ExplodeOffsetCm;
		T.SetRotation(Q * T.GetRotation());
		T.SetTranslation(Pivot + Q.RotateVector(T.GetTranslation() - Pivot));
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

void ANexaEntityActor::SetHighlighted(bool bOn) { bHighlighted = bOn; ApplyColor(); ApplyMaterialChoice(); ApplyLamp(); }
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

// hidden when isolated away, not yet built, or lifted away by the inside view; the three reasons never fight. A piece
// lifted away is not there to click either: the pick traces the visibility channel whether an actor is hidden or
// not, so its collision goes with it and comes back with it; isolation keeps its own way, as before.
void ANexaEntityActor::RefreshVisibility()
{
	SetActorHiddenInGame(!(bIsolationVisible && BuiltFraction > 0.001) || bLifted || bCutAway);
	if (Mesh) Mesh->SetCollisionEnabled(bLifted || bCutAway ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryOnly);
}

// ---- the look of a building (2026-11-04, the owner's request, copied from NEXA-3's web viewer)

FBox ANexaEntityActor::BaseBoundsCm() const
{
	// the engine's basic shapes are 100 cm about their middle; the base transform carries the piece's size as scale
	if (Proc && Proc->IsVisible()) return GetComponentsBoundingBox(true);
	FBox Box(ForceInit);
	for (int32 i = 0; i < 8; ++i)
		Box += BaseTransform.TransformPosition(FVector(i & 1 ? 50.f : -50.f, i & 2 ? 50.f : -50.f, i & 4 ? 50.f : -50.f));
	return Box;
}

void ANexaEntityActor::SetFloorCut(bool bOn, float OuterCm, float InnerCm)
{
	if (bFloorView == bOn && FloorCutOuterCm == OuterCm && FloorCutInnerCm == InnerCm) return;
	const bool bWas = bFloorView;
	bFloorView = bOn; FloorCutOuterCm = OuterCm; FloorCutInnerCm = InnerCm;
	ApplyFloorCut();
	if (bWas != bFloorView) { ApplyMaterialChoice(); ApplyColor(); }
}

void ANexaEntityActor::ApplyFloorCut()
{
	const bool bWasCut = bCutAway;
	const float WasTop = CutTopCm;
	bCutAway = false; CutTopCm = TNumericLimits<float>::Max();
	if (bFloorView)
	{
		const FBox B = BaseBoundsCm();
		const float CutPlane = Layer == TEXT("partition") ? FloorCutInnerCm : FloorCutOuterCm;
		// what is cut where it crosses the plane: the walls, and (2026-11-05, the owner's review: a pipe or a cable riser stood
		// up through the cut from the floor below, and a stair rose through it) the services and the structure - a stair's
		// steps, its waist and its rails. Upright pieces stand up to the cut; a piece sloping along its own length and level
		// across it (a stair's waist, a handrail) is shortened from its upper end (ApplyDynamic)
		const bool bCuttable = !bCoarse && (Layer == TEXT("wall") || Layer == TEXT("partition") || Layer == TEXT("shell") || Layer == TEXT("service") || Layer == TEXT("structure"));
		const FQuat R = BaseTransform.GetRotation();
		const bool bUpright = R.GetUpVector().Z > 0.999f;
		const bool bSloping = FMath::Abs(R.GetAxisX().Z) > 0.05 && FMath::Abs(R.GetAxisY().Z) < 0.01;
		if (B.IsValid && static_cast<float>(B.Min.Z) >= CutPlane - 1.f) bCutAway = true;   // wholly above the cut: the storeys above, the roof
		else if (B.IsValid && static_cast<float>(B.Max.Z) > CutPlane && bCuttable && (bUpright || bSloping))
			CutTopCm = CutPlane;
	}
	if (bWasCut != bCutAway) RefreshVisibility();
	if (WasTop != CutTopCm) ApplyDynamic(LastDynamic);
}

void ANexaEntityActor::SetNight(bool bOn)
{
	if (bNight == bOn) return;
	bNight = bOn;
	ApplyLamp();
}

bool ANexaEntityActor::CastsSunShadow() const
{
	// what a person reads as the house's shadow: its envelope and its structure; the many small pieces inside (fittings,
	// pipes, people) never cast one - the shadow pass is the dominant cost on this machine (the constructor's note)
	return bSunShadows && !bCoarse && (Layer == TEXT("wall") || Layer == TEXT("roof") || Layer == TEXT("slab") || Layer == TEXT("partition")
	                                   || Layer == TEXT("structure") || Layer == TEXT("shell"));
}

void ANexaEntityActor::SetSunShadows(bool bOn)
{
	if (bSunShadows == bOn) return;
	bSunShadows = bOn;
	ApplyShadow();
}

void ANexaEntityActor::ApplyShadow()
{
	const bool bCast = CastsSunShadow();
	if (Mesh && Mesh->CastShadow != bCast) Mesh->SetCastShadow(bCast);
	if (Proc && Proc->CastShadow != bCast) Proc->SetCastShadow(bCast);
}
