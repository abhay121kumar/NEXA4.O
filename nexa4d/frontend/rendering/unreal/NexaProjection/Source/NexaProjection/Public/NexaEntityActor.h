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

/** How the view draws a piece while looking inside: as it is, as glass, or lifted away (not drawn). */
enum class ENexaViewDraw : uint8 { Solid, Glass, Lifted };

/** A proposed change drawn over the design that stands (2026-10-30, the owner's requirement): a piece the proposal would add
 *  (green, an actor of its own with no entity), one of the standing pieces it would take away (red), or a standing piece a
 *  new piece of the proposal takes the place of (Replaced: not drawn while the proposal is, 2026-11-04 - the owner's run of
 *  2026-10-31 17:49: a wall rebuilt around two new windows was drawn twice, red and green in one place, and the house looked
 *  blurred). View only: nothing here reaches the world, and the mark goes when the proposal is approved or rejected. */
enum class ENexaProposalMark : uint8 { None, Added, Removed, Replaced };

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
	FString DescribeView() const;       // diagnostic: what decides how the inside view draws this piece (2026-11-04)

	// Inside the home (2026-10-27), all view only - nothing here reaches the world:
	//   see inside   a shell piece (a wall, a slab, the roof, a door, a window) is drawn as glass; everything else stays solid
	//   flow         a service piece glows where the flow is: a bead travels from the source along the route, by the
	//                piece's flow step; `Seconds` is the view's own clock
	//   turning      a piece with a rate turns about its pivot (a fan's blade)
	void SetSeeInside(bool bOn);
	bool IsSeeInside() const { return bSeeInside; }
	// the second pass (2026-10-28): the envelope is a wall, a partition, the roof, a slab (or the old shell layer). While
	// inside, what stands between the viewer and the inside is taken out of the way: a slab, and the roof seen from
	// above, are LIFTED AWAY (not drawn; the rafters and the room floors stay); a wall or a gable on the viewer's side is
	// one layer of faint glass, so the shell's outline stays; a partition and a far wall are never touched, so every room
	// has a back. Lifted rather than glass for the horizontal pieces because a lit glass layer adds about 17 levels of
	// white to whatever lies behind it, and from above a room was seen through four of them (measured 2026-10-28 11:59).
	bool IsEnvelope() const { return Layer == TEXT("wall") || Layer == TEXT("roof") || Layer == TEXT("slab") || Layer == TEXT("partition") || Layer == TEXT("shell"); }
	bool IsService() const { return Layer == TEXT("service"); }
	bool IsLamp() const { return MaterialName == TEXT("lamp"); }   // a light's plate: lit while looking inside
	bool IsLit() const { return bLit; }
	const FString& MadeOf() const { return MaterialName; }
	bool Turns() const { return SpinDegPerS != 0.0; }
	void SetViewPoint(const FVector& PointCm);   // where the viewer is; decides which envelope pieces are glass
	bool FacesViewPoint() const { return bFacing; }
	const FVector& OutwardDir() const { return Outward; }
	void ApplyFlow(double Seconds);      // the glow for this moment; a no-op for a piece that is not a service
	void ApplyTurning(double Seconds);   // the turn for this moment; a no-op for a piece that does not turn
	bool UsingGlass() const { return bGlassApplied; }
	bool LiftedByView() const { return bLifted; }   // not drawn while inside: a slab, the roof from above
	void SetProposalMark(ENexaProposalMark InMark);   // drawn as the proposal's glass while marked (view only)
	ENexaProposalMark ProposalMark() const { return Mark; }
	const FString& LayerName() const { return Layer; }
	static bool GlassMaterialAvailable();   // the plugin's own translucent material is there (a package missing it cannot see inside)
	static bool TexturedMaterialAvailable();   // the plugin's textured material is there (2026-11-05): a material word with a set on disk shows its picture
	bool UsingTexture() const { return Textured != nullptr; }
	/** The surface picture a box-shaped piece shows, as a material ready to put on it (2026-11-15): the set the texture
	 *  list gives for the layer and the word (NexaRender::TextureSetFor), repeated at its real size over a box placed so
	 *  (its scale times 100 cm is its size). `OwnColour`: the piece keeps this colour and takes only the picture's light
	 *  and dark; null: the photo's own colour. `Reuse`: the piece's material from before, set again rather than made anew.
	 *  Null when no set agrees or the textured material is missing. One function for a piece of a built thing and for
	 *  what stands outdoors (the lawn, the road), so both are drawn the same way. `FacesOut`: which way the piece looks
	 *  out of the thing it belongs to (zero when it has no outside): the face seen from there is the one whose picture
	 *  must run on from the piece beside it. */
	static UMaterialInstanceDynamic* SurfaceFor(UObject* Outer, const FString& LayerWord, const FString& Word, const FTransform& Placement, const FLinearColor* OwnColour, UMaterialInstanceDynamic* Reuse = nullptr, const FVector& FacesOut = FVector::ZeroVector);
	bool SeeThrough() const { return bSeeThrough; }   // the facade section's glass: seen through in every view (2026-11-05)
	// The look of a building (2026-11-04, the owner's request, copied from NEXA-3's web viewer), all view only:
	//   a floor at a time  while on, the piece is drawn solid; a wall of the shown storey is cut at the plane above its floor
	//                      (outer walls at OuterCm, partitions at InnerCm - NEXA-3's dollhouse cuts, 1400 and 1150 mm), and a
	//                      piece standing wholly above that plane is lifted away (the storeys above, the roof)
	//   night              a lamp is lit in every view, as it is while looking inside
	//   sun shadows        the envelope of a house (walls, roof, slabs, the structure) casts the sun's shadow; small pieces never do
	void SetFloorCut(bool bOn, float OuterCm, float InnerCm);
	bool CutAwayByFloor() const { return bCutAway; }
	bool InFloorView() const { return bFloorView; }
	void SetNight(bool bOn);
	void SetSunShadows(bool bOn);
	bool CastsSunShadow() const;
	FBox BaseBoundsCm() const;   // the piece where it was placed, before any view clips, lifts or explodes it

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
	// inside the home (2026-10-27): what the piece is in the view, and the materials it is drawn with
	FString Layer, System;
	double FlowStepM = 0.0, FlowLengthM = 0.0, SpinDegPerS = 0.0;
	FVector SpinPivotCm = FVector::ZeroVector;
	double AmbientYawDeg = 0.0;               // the turn applied now (view only)
	bool bSeeInside = false, bGlassApplied = false;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Glass;   // made on first use, kept
	// the material's own picture (2026-11-05, the owner's reference 3): the textured material with the set's colour, normal and
	// roughness, made when the material word has a set on this machine; the flat surface stays for highlighting and as the fallback
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Textured;
	bool bSeeThrough = false;
	// the surface picture (2026-11-15): the word whose picture this piece shows, and whether it keeps its own colour over
	// the picture (NexaRender::FRenderItem says how each is decided)
	FString PictureWord;
	bool bKeepsItsShade = false;
	void ApplyTexture();                      // the picture for this piece's layer and word, if any, repeated at its real size
	float LastGlow = -1.f;
	void ApplyMaterialChoice();               // the surface or the glass, by the view, the layer and the viewpoint
	// the second pass (2026-10-28)
	FVector Outward = FVector::ZeroVector;    // which way the piece looks out of the thing; zero when it has no outside
	FVector ViewPointCm = FVector::ZeroVector;
	bool bHasViewPoint = false;
	bool bFacing = true;                      // the viewer is on this piece's outward side (so until a viewpoint says otherwise)
	bool bLit = false;                        // a lamp's glow is on
	bool bLitForNight = false;                // the glow is the night's (much brighter than the inside view's by day)
	bool bLifted = false;                     // lifted away by the view: not drawn
	ENexaProposalMark Mark = ENexaProposalMark::None;   // a proposed change drawn over the design that stands (2026-10-30)
	// the look of a building (2026-11-04): see SetFloorCut, SetNight, SetSunShadows
	bool bFloorView = false, bCutAway = false, bNight = false, bSunShadows = false;
	float FloorCutOuterCm = 0.f, FloorCutInnerCm = 0.f;
	float CutTopCm = TNumericLimits<float>::Max();   // the height this piece is cut at in the floor view; none when Max
	void ApplyFloorCut();                     // the cut and the lift for this piece, from its own layer and where it stands
	void ApplyShadow();                       // whether this piece casts the sun's shadow, from its layer
	void UpdateFacing();                      // bFacing from the outward and the viewpoint, with a band against flicker
	ENexaViewDraw ViewDraw() const;           // the rule above IsEnvelope
	void ApplyLamp();                         // a lamp glows while inside, black in the real view
};
