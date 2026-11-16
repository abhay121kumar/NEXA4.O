// World -> render representation. Pure functions over the kernel's world; no actors, no UObjects.
// This is the adapter boundary: the world knows nothing about Unreal, and Unreal learns about the world only
// through FRenderItem. Units: world metres -> Unreal centimetres.
#pragma once

#include "CoreMinimal.h"

#include "nexa/planning/plan.hpp"
#include "nexa/runtime/kernel.hpp"

namespace NexaRender
{
	enum class EPrimitive : uint8 { Box, Cylinder, Sphere, Capsule, Torus, Plane, Proxy };

	struct FRenderItem
	{
		uint64 Entity = 0;
		FString Name;
		FString Category;
		bool bHasGeometry = false;
		EPrimitive Primitive = EPrimitive::Proxy;
		FVector Scale = FVector::OneVector;     // scale applied to a 1 m (100 cm) unit mesh
		FTransform Transform;                     // world placement, centimetres
		FLinearColor Color = FLinearColor(0.72f, 0.72f, 0.72f, 1.0f);
		FString MadeOf;                           // the material's name, which decides how the surface behaves
		double TorusMajorM = 0.0, TorusMinorM = 0.0;
		// Inside the home (2026-10-27): the piece's `detail` component, as the view reads it. Layer: "shell" (walls, slabs,
		// roof, openings: can be seen through), "structure", "room", "fitting", "person", "service" (a pipe or a cable:
		// pulses from its source along its route). A blade that turns carries its rate and the pivot it turns on.
		FString Layer;
		FString System;                           // "water_supply" | "drainage" | "electricity" for a service piece
		double FlowStepM = 0.0, FlowLengthM = 0.0; // how far along its route the piece begins, and how long it is
		double SpinDegPerS = 0.0;                 // ambient turning, view only; 0 for a piece that does not turn
		FVector SpinPivotCm = FVector::ZeroVector; // the world point it turns about
		// the second pass (2026-10-28): which way an envelope piece looks out of the thing (a wall its run's outward, the
		// roof up), so the view draws as glass only what stands between the viewer and the inside; zero when it has no outside
		FVector Outward = FVector::ZeroVector;
		// the facade section's glass (2026-11-05, reference 3): seen through in every view, so the lit room shows behind it
		bool bSeeThrough = false;
		// the surface picture (2026-11-15, the owner: "nexa need to use for real photo frame generation and used in 4d"): the
		// word whose picture the piece shows - its finish, else what it is made of; under a person's paint, what was painted -
		// and whether the piece keeps its own colour over the picture (a finish's shade or a paint: the picture then gives
		// only its light and dark; a material that is its own finish shows the photo's own colour)
		FString PictureWord;
		bool bKeepsItsShade = false;
	};

	constexpr double kMetresToCm = 100.0;

	NEXAPROJECTION_API FTransform ToUnreal(const nexa::foundation::Transform& T);
	NEXAPROJECTION_API FRenderItem BuildItem(const nexa::world::World& World, uint64 Entity);           // final representation
	NEXAPROJECTION_API FRenderItem BuildCoarse(const nexa::world::World& World, uint64 Entity);         // bounding-box proxy for progressive display
	NEXAPROJECTION_API FTransform DynamicOffset(const nexa::foundation::PropertyBag& Vars);             // *_deg -> yaw, *_m -> vertical offset
	NEXAPROJECTION_API double DynamicBuilt(const nexa::foundation::PropertyBag& Vars);                   // `built` 0..1: how much of the piece stands at this time (N9); 1 when the piece has no build story
	NEXAPROJECTION_API FBox WorldBounds(const nexa::world::World& World);                                // for camera framing, centimetres
	// A piece of a PLAN, not of the world (2026-10-30: a proposal is drawn over the design that stands before anything is
	// built): its shape from the plan's geometry, placed at `WorldT` (the plan's own placements composed up its parents).
	// No entity: Entity is 0, and bHasGeometry is false when the plan gives it no shape.
	NEXAPROJECTION_API FRenderItem BuildPlanItem(const nexa::planning::PlannedEntity& E, const nexa::foundation::Transform& WorldT);

	/** A texture set a material word is drawn with (2026-11-05, the owner's reference 3; textures-v1.json): the picture files
	 *  on this machine, the size one repeat covers, a tint the colour is multiplied by, and whether the picture is turned a
	 *  quarter so its grain runs up. A word with no set keeps its flat finish colour. Since 2026-11-15 a set is a surface
	 *  picture made from a real camera photo of one part (Part, a folder of resources/pictures such as "parts/walls"), and
	 *  the file's "drawn_from" says which layers are drawn from which part; a set with no part is for any layer. */
	struct FTextureSet
	{
		FString Material, SetId, ColorPath, NormalPath, RoughnessPath;
		FString Part, Style;      // the picture folder the set was made for, and its style folder (may be empty)
		FString Named;            // what the photo's own file name says it shows ("flat concrete roof terrace"; may be empty)
		float MeanGrey = 0.f;     // the picture's mean brightness, measured by the tool that made it; 0 when not given
		float SizeCm = 100.f;
		FLinearColor Tint = FLinearColor::White;
		float Desaturate = 0.f;   // 0 the picture's own colour, 1 grey (a tan stone set standing in for a grey one)
		bool bTurnQuarter = false;
		bool bContinuous = false;  // pieces side by side continue one picture (the boards of a clad wall), by where each stands
	};
	NEXAPROJECTION_API FString LoadTextureCatalogue(const FString& JsonPath);   // reads the file once; returns what is wrong or missing, or empty
	// The set a piece of this layer shows for this word: among the sets of the part the layer is drawn from, the one whose
	// material and the word agree word for word (plurals either way), else the one that holds every word of the other with
	// the fewest words apart ("brick" is shown by "red brick"); else the one whose photo's own name holds every word asked (a
	// roof of "concrete" is shown by the photo named "flat concrete roof terrace", filed under the roof's kind, "flat"); none
	// when no set agrees. A set with no part needs the same words.
	NEXAPROJECTION_API const FTextureSet* TextureSetFor(const FString& Layer, const FString& Word);
	NEXAPROJECTION_API int32 TextureSetCount();
}
