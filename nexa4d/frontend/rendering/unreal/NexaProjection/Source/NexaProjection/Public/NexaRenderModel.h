// World -> render representation. Pure functions over the kernel's world; no actors, no UObjects.
// This is the adapter boundary: the world knows nothing about Unreal, and Unreal learns about the world only
// through FRenderItem. Units: world metres -> Unreal centimetres.
#pragma once

#include "CoreMinimal.h"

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
	};

	constexpr double kMetresToCm = 100.0;

	NEXAPROJECTION_API FTransform ToUnreal(const nexa::foundation::Transform& T);
	NEXAPROJECTION_API FRenderItem BuildItem(const nexa::world::World& World, uint64 Entity);           // final representation
	NEXAPROJECTION_API FRenderItem BuildCoarse(const nexa::world::World& World, uint64 Entity);         // bounding-box proxy for progressive display
	NEXAPROJECTION_API FTransform DynamicOffset(const nexa::foundation::PropertyBag& Vars);             // *_deg -> yaw, *_m -> vertical offset
	NEXAPROJECTION_API double DynamicBuilt(const nexa::foundation::PropertyBag& Vars);                   // `built` 0..1: how much of the piece stands at this time (N9); 1 when the piece has no build story
	NEXAPROJECTION_API FBox WorldBounds(const nexa::world::World& World);                                // for camera framing, centimetres
}
