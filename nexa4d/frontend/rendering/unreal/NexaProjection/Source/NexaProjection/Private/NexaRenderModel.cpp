#include "NexaRenderModel.h"

#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>

#include "nexa/creation/templates.hpp"   // the finish catalogue (2026-10-31): the surface a piece shows by what it is for
#include "nexa/foundation/serialization.hpp"   // the texture sets (2026-11-05): read from textures-v1.json
#include "nexa/planning/vocabulary.hpp"        // how a word answers to another, plurals either way (the surface pictures, 2026-11-15)

namespace
{
	// The finish by layer (2026-10-31, the owner's run of 09:15): an outer wall is plastered and painted whatever the model
	// says it is built of (this duplex's walls were "metal"), an inner wall painted, a pitched roof covered - unless the
	// material is its own finish, or the person painted the piece (colour_name). The material's name stays what it is; the
	// colour shown is the finish's, and the account says both.
	// The surface picture (2026-11-15): the piece shows the picture of its finish, else of what it is built of; a finish's
	// shade and a person's paint are colours laid over the material, so such a piece keeps its own colour and the picture
	// gives its light and dark. `BuiltOf` is the material's own name, before a paint took its place in MadeOf.
	void ApplyLayerFinish(NexaRender::FRenderItem& Item, const FString& BuiltOf, bool bPainted)
	{
		Item.PictureWord = BuiltOf;
		Item.bKeepsItsShade = bPainted;
		if (Item.Layer.IsEmpty()) return;
		const nexa::creation::LayerFinish* F = nexa::creation::layerFinishOf(std::string(TCHAR_TO_UTF8(*Item.Layer)), std::string(TCHAR_TO_UTF8(*BuiltOf.ToLower())));
		if (!F || F->colour.size() != 3) return;
		Item.PictureWord = UTF8_TO_TCHAR(F->finish.c_str());
		Item.bKeepsItsShade = true;
		if (bPainted) return;   // the person's paint keeps its colour and behaves like paint, over the finish's picture
		Item.Color = FLinearColor(static_cast<float>(F->colour[0]), static_cast<float>(F->colour[1]), static_cast<float>(F->colour[2]), 1.0f);
		Item.MadeOf = UTF8_TO_TCHAR(F->finish.c_str());   // "painted plaster", "clay roofing tile": how the surface behaves
	}
}

namespace NexaRender
{
	// The world composes rotations as a quaternion (x, then y, then z, about world axes). Unreal's rotator uses its own
	// sign conventions for pitch and roll, and going through it turned tilted parts the opposite way. The quaternion
	// mathematics is the same on both sides, so the quaternion itself is handed over and nothing is reinterpreted.
	static FQuat ToUnrealQuat(const nexa::foundation::Quat& Q)
	{
		return FQuat(static_cast<float>(Q.x), static_cast<float>(Q.y), static_cast<float>(Q.z), static_cast<float>(Q.w)).GetNormalized();
	}

	FTransform ToUnreal(const nexa::foundation::Transform& T)
	{
		const FVector Pos(T.position.x * kMetresToCm, T.position.y * kMetresToCm, T.position.z * kMetresToCm);
		const FVector Scl(T.scale.x, T.scale.y, T.scale.z);
		return FTransform(ToUnrealQuat(T.rotationQuat()), Pos, Scl);
	}

	static double Dim(const nexa::foundation::PropertyBag& P, const char* Key, double Default)
	{
		if (const auto* Q = P.get<nexa::foundation::Quantity>(Key)) return Q->value;
		if (const auto* D = P.get<double>(Key)) return *D;
		return Default;
	}

	static FRenderItem BaseItem(const nexa::world::World& World, uint64 Entity)
	{
		FRenderItem Item; Item.Entity = Entity;
		if (!World.hasEntity(Entity)) return Item;
		const nexa::world::Entity& E = World.entity(Entity);
		Item.Name = UTF8_TO_TCHAR(E.name.c_str());
		Item.Category = UTF8_TO_TCHAR(E.category.c_str());
		nexa::foundation::Transform WorldT = World.worldTransform(Entity);
		auto Geoms = World.componentsOf(Entity, "geometry");
		if (Geoms.empty()) return Item;
		Item.bHasGeometry = true;
		const nexa::world::Component& G = World.component(Geoms[0]);
		// geometry offset (from the v1 migration or authored): compose into the placement
		nexa::foundation::Transform Offset;
		if (const auto* O = G.props.get<nexa::foundation::Vec3>("offset")) Offset.position = *O;
		if (const auto* R = G.props.get<nexa::foundation::Vec3>("offset_rotation_deg")) Offset.rotation_deg = *R;
		if (const auto* S = G.props.get<nexa::foundation::Vec3>("offset_scale")) Offset.scale = *S;
		Item.Transform = ToUnreal(WorldT.compose(Offset));
		FString Prim = G.props.get<std::string>("primitive") ? FString(UTF8_TO_TCHAR(G.props.get<std::string>("primitive")->c_str())).ToLower() : TEXT("");
		if (Prim == TEXT("box")) { Item.Primitive = EPrimitive::Box; Item.Scale = FVector(Dim(G.props, "x", 0.1), Dim(G.props, "y", 0.1), Dim(G.props, "z", 0.1)); }
		else if (Prim == TEXT("cylinder")) { const double R = Dim(G.props, "radius", 0.05), H = Dim(G.props, "height", 0.1); Item.Primitive = EPrimitive::Cylinder; Item.Scale = FVector(2 * R, 2 * R, H); }
		else if (Prim == TEXT("capsule")) { const double R = Dim(G.props, "radius", 0.05), H = Dim(G.props, "height", 0.1); Item.Primitive = EPrimitive::Capsule; Item.Scale = FVector(2 * R, 2 * R, H); }
		else if (Prim == TEXT("sphere")) { const double R = Dim(G.props, "radius", 0.05); Item.Primitive = EPrimitive::Sphere; Item.Scale = FVector(2 * R); }
		else if (Prim == TEXT("torus")) { Item.Primitive = EPrimitive::Torus; Item.TorusMajorM = Dim(G.props, "major_radius", 0.1); Item.TorusMinorM = Dim(G.props, "minor_radius", 0.01); Item.Scale = FVector::OneVector; }
		else if (Prim == TEXT("plane")) { Item.Primitive = EPrimitive::Plane; Item.Scale = FVector(Dim(G.props, "x", 1.0), Dim(G.props, "y", 1.0), 1.0); }
		else { Item.Primitive = EPrimitive::Proxy; Item.Scale = FVector(0.1); }
		auto Mats = World.componentsOf(Entity, "material");
		FString BuiltOf;   // what the piece is made of, whatever it is painted with (the surface picture's word, 2026-11-15)
		if (!Mats.empty())
		{
			const nexa::world::Component& M = World.component(Mats[0]);
			if (const auto* C = M.props.get<nexa::foundation::Vec3>("color")) Item.Color = FLinearColor(static_cast<float>(C->x), static_cast<float>(C->y), static_cast<float>(C->z), 1.0f);
			if (const auto* N = M.props.get<std::string>("name")) Item.MadeOf = UTF8_TO_TCHAR(N->c_str());
			BuiltOf = Item.MadeOf;
			// a painted surface behaves like paint, whatever it is made of underneath
			if (const auto* Painted = M.props.get<std::string>("colour_name")) Item.MadeOf = TEXT("paint");
		}
		// inside the home (2026-10-27): which layer the piece belongs to, and the flow and the turning the view shows
		auto Details = World.componentsOf(Entity, "detail");
		if (!Details.empty())
		{
			const nexa::world::Component& D = World.component(Details[0]);
			if (const auto* L = D.props.get<std::string>("layer")) Item.Layer = UTF8_TO_TCHAR(L->c_str());
			if (const auto* S = D.props.get<std::string>("system")) Item.System = UTF8_TO_TCHAR(S->c_str());
			Item.FlowStepM = Dim(D.props, "flow_step", 0.0);
			Item.FlowLengthM = Dim(D.props, "flow_length", 0.0);
			Item.SpinDegPerS = Dim(D.props, "spin_deg_per_s", 0.0);
			if (const auto* P = D.props.get<nexa::foundation::Vec3>("spin_pivot")) Item.SpinPivotCm = FVector(P->x * kMetresToCm, P->y * kMetresToCm, P->z * kMetresToCm);
			if (const auto* O = D.props.get<nexa::foundation::Vec3>("outward")) Item.Outward = FVector(O->x, O->y, O->z);   // a direction: no unit change
			Item.bSeeThrough = Dim(D.props, "see_through", 0.0) > 0.5;   // the facade section's glass (2026-11-05)
		}
		ApplyLayerFinish(Item, BuiltOf, Item.MadeOf == TEXT("paint"));
		return Item;
	}

	FRenderItem BuildItem(const nexa::world::World& World, uint64 Entity) { return BaseItem(World, Entity); }

	FRenderItem BuildCoarse(const nexa::world::World& World, uint64 Entity)
	{
		FRenderItem Item = BaseItem(World, Entity);
		if (!Item.bHasGeometry) return Item;
		FVector Extent;
		switch (Item.Primitive)
		{
			case EPrimitive::Box: Extent = Item.Scale; break;
			case EPrimitive::Cylinder: case EPrimitive::Capsule: Extent = Item.Scale; break;
			case EPrimitive::Sphere: Extent = Item.Scale; break;
			case EPrimitive::Torus: Extent = FVector(2 * (Item.TorusMajorM + Item.TorusMinorM), 2 * (Item.TorusMajorM + Item.TorusMinorM), 2 * Item.TorusMinorM); break;
			case EPrimitive::Plane: Extent = FVector(Item.Scale.X, Item.Scale.Y, 0.01); break;
			default: Extent = FVector(0.1); break;
		}
		Item.Primitive = EPrimitive::Proxy;
		Item.Scale = Extent;
		Item.Color = FLinearColor(0.55f, 0.55f, 0.6f, 1.0f);
		return Item;
	}

	// Time-driven state becomes a local offset by the name of the variable, so a template needs no renderer knowledge:
	//   *_x_m, *_y_m, *_z_m   translation along that axis, metres
	//   *_yaw_deg, *_pitch_deg, *_roll_deg   rotation about that axis
	//   *_m (anything else)   vertical translation;  *_deg (anything else)   yaw    (the original two, kept)
	FTransform DynamicOffset(const nexa::foundation::PropertyBag& Vars)
	{
		double Yaw = 0.0, Pitch = 0.0, Roll = 0.0, X = 0.0, Y = 0.0, Z = 0.0;
		auto Ends = [](const std::string& Key, const char* Suffix) { const std::size_t N = std::strlen(Suffix); return Key.size() > N && Key.compare(Key.size() - N, N, Suffix) == 0; };
		for (const auto& [Key, Value] : Vars.items())
		{
			double V = 0.0; if (!nexa::foundation::propertyNumber(Value, V)) continue;
			if (Ends(Key, "_x_m")) X += V * kMetresToCm;
			else if (Ends(Key, "_y_m")) Y += V * kMetresToCm;
			else if (Ends(Key, "_z_m")) Z += V * kMetresToCm;
			else if (Ends(Key, "_yaw_deg")) Yaw += V;
			else if (Ends(Key, "_pitch_deg")) Pitch += V;
			else if (Ends(Key, "_roll_deg")) Roll += V;
			else if (Ends(Key, "_deg")) Yaw += V;
			else if (Ends(Key, "_m")) Z += V * kMetresToCm;
		}
		nexa::foundation::Transform Spin; Spin.rotation_deg = { Roll, Pitch, Yaw };
		return FTransform(ToUnrealQuat(Spin.rotationQuat()), FVector(X, Y, Z), FVector::OneVector);
	}

	double DynamicBuilt(const nexa::foundation::PropertyBag& Vars)
	{
		const nexa::foundation::Property* V = Vars.find("built");
		double Built = 1.0;
		if (V && nexa::foundation::propertyNumber(*V, Built)) return FMath::Clamp(Built, 0.0, 1.0);
		return 1.0;
	}

	FBox WorldBounds(const nexa::world::World& World)
	{
		FBox Box(ForceInit);
		for (const auto& [Id, E] : World.entities())
		{
			FRenderItem Item = BaseItem(World, Id);
			if (!Item.bHasGeometry) continue;
			FVector Extent = Item.Scale;
			if (Item.Primitive == EPrimitive::Torus) Extent = FVector(2 * (Item.TorusMajorM + Item.TorusMinorM), 2 * (Item.TorusMajorM + Item.TorusMinorM), 2 * Item.TorusMinorM);
			const FVector Half = Extent * (0.5 * kMetresToCm);
			const FVector C = Item.Transform.GetLocation();
			Box += C - Half; Box += C + Half;
		}
		if (!Box.IsValid) Box = FBox(FVector(-100), FVector(100));
		return Box;
	}

	FRenderItem BuildPlanItem(const nexa::planning::PlannedEntity& E, const nexa::foundation::Transform& WorldT)
	{
		FRenderItem Item;
		Item.Name = UTF8_TO_TCHAR(E.name.c_str());
		if (!E.components.is_object() || !E.components.contains("geometry") || !E.components.at("geometry").is_object()) return Item;
		const nexa::foundation::Json& G = E.components.at("geometry");
		auto Size = [&G](const char* Key, double Default) { return G.contains(Key) && G.at(Key).is_number() ? G.at(Key).get<double>() : Default; };
		const FString Prim = FString(UTF8_TO_TCHAR(G.value("primitive", std::string()).c_str())).ToLower();
		Item.bHasGeometry = true;
		Item.Transform = ToUnreal(WorldT);
		if (Prim == TEXT("box")) { Item.Primitive = EPrimitive::Box; Item.Scale = FVector(Size("x", 0.1), Size("y", 0.1), Size("z", 0.1)); }
		else if (Prim == TEXT("cylinder")) { const double R = Size("radius", 0.05), H = Size("height", 0.1); Item.Primitive = EPrimitive::Cylinder; Item.Scale = FVector(2 * R, 2 * R, H); }
		else if (Prim == TEXT("capsule")) { const double R = Size("radius", 0.05), H = Size("height", 0.1); Item.Primitive = EPrimitive::Capsule; Item.Scale = FVector(2 * R, 2 * R, H); }
		else if (Prim == TEXT("sphere")) { const double R = Size("radius", 0.05); Item.Primitive = EPrimitive::Sphere; Item.Scale = FVector(2 * R); }
		else if (Prim == TEXT("plane")) { Item.Primitive = EPrimitive::Plane; Item.Scale = FVector(Size("x", 1.0), Size("y", 1.0), 1.0); }
		else { Item.Primitive = EPrimitive::Proxy; Item.Scale = FVector(Size("x", 0.1), Size("y", 0.1), Size("z", 0.1)); }
		// the piece's own material and its place in the view (2026-10-31, the owner's run of 09:15: a draft drawn from the plan
		// had no colour, no layer and no outward side, so it could only ever be glass, and Inside had nothing to lift away) -
		// read as BaseItem reads them off a built entity, so a draft looks as the house it would become
		FString BuiltOf;   // what the piece is made of, whatever it is painted with (the surface picture's word, 2026-11-15)
		if (E.components.contains("material") && E.components.at("material").is_object())
		{
			const nexa::foundation::Json& M = E.components.at("material");
			if (M.contains("color") && M.at("color").is_array() && M.at("color").size() == 3)
				Item.Color = FLinearColor(M.at("color")[0].get<float>(), M.at("color")[1].get<float>(), M.at("color")[2].get<float>(), 1.0f);
			if (M.contains("name") && M.at("name").is_string()) Item.MadeOf = UTF8_TO_TCHAR(M.at("name").get<std::string>().c_str());
			BuiltOf = Item.MadeOf;
			if (M.contains("colour_name")) Item.MadeOf = TEXT("paint");
		}
		if (E.components.contains("detail") && E.components.at("detail").is_object())
		{
			const nexa::foundation::Json& D = E.components.at("detail");
			Item.Layer = UTF8_TO_TCHAR(D.value("layer", std::string()).c_str());
			Item.System = UTF8_TO_TCHAR(D.value("system", std::string()).c_str());
			Item.FlowStepM = D.value("flow_step", 0.0); Item.FlowLengthM = D.value("flow_length", 0.0); Item.SpinDegPerS = D.value("spin_deg_per_s", 0.0);
			if (D.contains("spin_pivot") && D.at("spin_pivot").is_array() && D.at("spin_pivot").size() == 3)
				Item.SpinPivotCm = FVector(D.at("spin_pivot")[0].get<float>() * kMetresToCm, D.at("spin_pivot")[1].get<float>() * kMetresToCm, D.at("spin_pivot")[2].get<float>() * kMetresToCm);
			if (D.contains("outward") && D.at("outward").is_array() && D.at("outward").size() == 3)
				Item.Outward = FVector(D.at("outward")[0].get<float>(), D.at("outward")[1].get<float>(), D.at("outward")[2].get<float>());
			Item.bSeeThrough = D.value("see_through", 0.0) > 0.5;   // the facade section's glass (2026-11-05)
		}
		ApplyLayerFinish(Item, BuiltOf, Item.MadeOf == TEXT("paint"));
		return Item;
	}

	// ---- the texture sets (2026-11-05, the owner's reference 3): read once from textures-v1.json; each set's picture files are
	//      named relative to the file's own folder, and a set whose files are not on this machine is left out and said so, so a
	//      material word falls back to its flat finish colour and nothing is silently grey
	static TArray<FTextureSet> GTextureSets;
	static bool GTextureCatalogueLoaded = false;
	// which picture folder each layer's surface is drawn from (2026-11-15; the file's "drawn_from": wall -> parts/walls ...)
	static TMap<FString, FString> GDrawnFrom;

	FString LoadTextureCatalogue(const FString& JsonPath)
	{
		GTextureSets.Reset();
		GDrawnFrom.Reset();
		GTextureCatalogueLoaded = true;
		const std::filesystem::path File(TCHAR_TO_UTF8(*JsonPath));
		std::ifstream In(File);
		if (!In) return FString::Printf(TEXT("the texture file is not there: %s"), *JsonPath);
		nexa::foundation::Json Doc;
		try { Doc = nexa::foundation::Json::parse(In); } catch (const std::exception& E) { return FString::Printf(TEXT("the texture file could not be read: %s"), UTF8_TO_TCHAR(E.what())); }
		if (!Doc.is_object() || !Doc.contains("sets") || !Doc.at("sets").is_array()) return TEXT("the texture file has no 'sets' list");
		const std::filesystem::path Root = (File.parent_path() / Doc.value("folder", std::string("."))).lexically_normal();
		if (Doc.contains("drawn_from") && Doc.at("drawn_from").is_object())
			for (const auto& [LayerWord, PartFolder] : Doc.at("drawn_from").items())
				if (PartFolder.is_string()) GDrawnFrom.Add(UTF8_TO_TCHAR(LayerWord.c_str()), UTF8_TO_TCHAR(PartFolder.get<std::string>().c_str()));
		FString Missing;
		for (const auto& S : Doc.at("sets"))
		{
			if (!S.is_object() || !S.contains("material")) continue;
			FTextureSet T;
			T.Material = UTF8_TO_TCHAR(S.value("material", std::string()).c_str());
			T.SetId = UTF8_TO_TCHAR(S.value("set", std::string()).c_str());
			T.Part = UTF8_TO_TCHAR(S.value("part", std::string()).c_str());
			T.Style = UTF8_TO_TCHAR(S.value("style", std::string()).c_str());
			T.Named = UTF8_TO_TCHAR(S.value("named", std::string()).c_str());
			T.MeanGrey = static_cast<float>(S.value("mean_grey", 0.0));
			const std::filesystem::path Folder = Root / S.value("folder", std::string());
			auto PathOf = [&](const char* Key) { const std::string Name = S.value(Key, std::string()); return Name.empty() ? FString() : FString(UTF8_TO_TCHAR((Folder / Name).string().c_str())); };
			T.ColorPath = PathOf("color"); T.NormalPath = PathOf("normal"); T.RoughnessPath = PathOf("roughness");
			T.SizeCm = static_cast<float>(S.value("size_cm", 100.0));
			if (S.contains("tint") && S.at("tint").is_array() && S.at("tint").size() == 3) T.Tint = FLinearColor(S.at("tint")[0].get<float>(), S.at("tint")[1].get<float>(), S.at("tint")[2].get<float>(), 1.f);
			T.bTurnQuarter = S.value("turn_quarter", false);
			T.Desaturate = FMath::Clamp(static_cast<float>(S.value("desaturate", 0.0)), 0.f, 1.f);
			T.bContinuous = S.value("continuous", false);
			if (T.ColorPath.IsEmpty() || !std::filesystem::exists(std::filesystem::path(TCHAR_TO_UTF8(*T.ColorPath)))) { Missing += (Missing.IsEmpty() ? TEXT("") : TEXT(", ")) + T.Material + TEXT(" (") + T.SetId + TEXT(")"); continue; }
			if (!T.NormalPath.IsEmpty() && !std::filesystem::exists(std::filesystem::path(TCHAR_TO_UTF8(*T.NormalPath)))) T.NormalPath.Empty();
			if (!T.RoughnessPath.IsEmpty() && !std::filesystem::exists(std::filesystem::path(TCHAR_TO_UTF8(*T.RoughnessPath)))) T.RoughnessPath.Empty();
			GTextureSets.Add(T);
		}
		return Missing.IsEmpty() ? FString() : FString::Printf(TEXT("texture sets named but not on this machine, drawn in their flat colour instead: %s"), *Missing);
	}

	const FTextureSet* TextureSetFor(const FString& Layer, const FString& Word)
	{
		if (!GTextureCatalogueLoaded || Word.IsEmpty()) return nullptr;
		namespace voc = nexa::planning::vocabulary;
		const FString* DrawnPart = GDrawnFrom.Find(Layer);
		const std::string Asked(TCHAR_TO_UTF8(*Word));
		const std::size_t AskedCount = voc::wordsOf(Asked).size();
		const FTextureSet* Best = nullptr;
		std::size_t BestApart = 0;
		constexpr std::size_t kByNameApart = 1000;   // further apart than any two materials' words can be
		for (const FTextureSet& T : GTextureSets)
		{
			// a set made for a part is for the layers drawn from that part; a set with no part is for any layer
			if (!T.Part.IsEmpty() && (!DrawnPart || T.Part != *DrawnPart)) continue;
			const std::string Shown(TCHAR_TO_UTF8(*T.Material));
			const bool bAskedHoldsShown = voc::holdsAll(Asked, Shown), bShownHoldsAsked = voc::holdsAll(Shown, Asked);
			const bool bSameWords = bAskedHoldsShown && bShownHoldsAsked;
			// the photo's own name is asked last: a set filed under a kind that is not a material (a "flat" roof) is found
			// by what its photo is named, and always after a set whose material agrees
			const std::string NamedAs(TCHAR_TO_UTF8(*T.Named));
			const bool bByMaterial = bAskedHoldsShown || bShownHoldsAsked;
			const bool bByName = !bByMaterial && !T.Part.IsEmpty() && voc::holdsAll(NamedAs, Asked);
			if (T.Part.IsEmpty() ? !bSameWords : !(bByMaterial || bByName)) continue;
			const std::size_t ShownCount = bByName ? voc::wordsOf(NamedAs).size() : voc::wordsOf(Shown).size();
			const std::size_t Apart = bSameWords ? 0 : (bByName ? kByNameApart : 0) + (ShownCount > AskedCount ? ShownCount - AskedCount : AskedCount - ShownCount);
			if (!Best || Apart < BestApart) { Best = &T; BestApart = Apart; }
		}
		return Best;
	}

	int32 TextureSetCount() { return GTextureSets.Num(); }
}
