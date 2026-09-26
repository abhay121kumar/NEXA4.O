// nexa::creation — the primitive-concept provider: a coarse primitive visualisation of a physical system plan.
//
// This is a construction capability of the lowest quality: one primitive per part, sized from stated sizes or an
// admitted default, placed by hierarchy and adjusted by relationships. It is what NEXA yields when no better
// capability covers a plan's requirements, and the registry says so (Partial, degraded output kind). What comes out is
// NOT actual geometry of the thing.
//
// Rules:
//   - one entity per system (a container that hides once its parts exist), one per part, all under the thing itself;
//   - a part's parent is the plan's parent when it named one, else its system;
//   - a part's shape is its nearest primitive; its size comes from a size the plan carries for it, else a coarse
//     default derived from the thing's own scale, and the plan says so in its assumptions;
//   - parts are placed by hierarchy - children arranged around their parent - and adjusted by relationships: what
//     slides in something sits inside it, what rotates about something shares its axis, what something contains sits
//     inside it, what is above something stands on it, and what something SUPPORTS sits on top of it, centred;
//   - a counted part (four legs) is a container with one generated piece per instance under it; where the part
//     carries something, its pieces stand spread under that something's footprint, else in a ring of their own;
//   - behaviours are not this provider's business: a behaviour provider adds them afterwards.
//
// Its completeness gate (vertical slice, 2026-09-25) judges the UNDERSTANDING for exactly this scope: a size for every
// part, and how each part joins the rest. A provider default is not a size the understanding had. Nothing here knows
// what the thing is; a stool and an engine are judged by the same three questions.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "nexa/creation/templates.hpp"
#include "nexa/planning/capability.hpp"
#include "nexa/planning/physical_system_plan.hpp"
#include "nexa/planning/vocabulary.hpp"
#include "nexa/world/origin.hpp"

namespace nexa::creation {

struct PrimitiveConceptOptions {
  double default_scale_m = 1.0;      // the thing's overall size when the plan carries no size at all
};

namespace primitive_detail {
using nexa::planning::PhysicalSystemPlan;
using nexa::planning::SemanticPart;
using nexa::planning::SemanticSize;

inline int depthOf(const PhysicalSystemPlan& g, const SemanticPart& p) {
  int depth = 0; std::string at = p.parent;
  for (int guard = 0; guard < 32 && !at.empty(); ++guard) { const SemanticPart* up = g.part(at); if (!up) break; at = up->parent; ++depth; }
  return depth;
}

/** Geometry for a part from its nearest primitive and whatever sizes the plan carries; `coarse` when a default filled in. */
inline Json geometryFor(const PhysicalSystemPlan& g, const SemanticPart& p, double partScale, bool& coarse) {
  const double along = g.sizeOf(p.id, {"length", "height", "stroke"});
  const double across = g.sizeOf(p.id, {"diameter", "bore", "width"});
  const double radius = g.sizeOf(p.id, {"radius"});
  const double thick = g.sizeOf(p.id, {"thickness"});
  coarse = false;
  auto orv = [&](double v, double fallback) { if (v > 0.0) return v; coarse = true; return fallback; };
  const std::string& s = p.shape;
  if (s == "cylinder" || s == "tube" || s == "cone") return cylinder(radius > 0.0 ? radius : orv(across, partScale * 0.3) / 2.0, orv(along, partScale));
  if (s == "rod") return cylinder(radius > 0.0 ? radius : orv(across, partScale * 0.12) / 2.0, orv(along, partScale * 1.5));
  if (s == "disc") return cylinder(radius > 0.0 ? radius : orv(across, partScale) / 2.0, orv(thick, partScale * 0.08));
  if (s == "sphere") { const double r = radius > 0.0 ? radius : orv(across, partScale * 0.5) / 2.0; return Json{{"primitive", "sphere"}, {"radius", r}}; }
  if (s == "torus") return torus(radius > 0.0 ? radius : orv(across, partScale) / 2.0, orv(thick, partScale * 0.08));
  if (s == "plate") return box(orv(along, partScale), orv(across, partScale * 0.7), orv(thick, partScale * 0.05));
  return box(orv(along, partScale), orv(across, partScale * 0.6), orv(thick > 0.0 ? thick : g.sizeOf(p.id, {"height"}), partScale * 0.6));   // box, profile, unknown
}

/** The largest extent of a geometry, for spacing parts so they do not sit inside one another. */
inline double extentOf(const Json& geometry) {
  double e = 0.0;
  for (const char* k : {"x", "y", "z", "height", "major_radius"}) if (geometry.contains(k) && geometry.at(k).is_number()) e = std::max(e, geometry.at(k).get<double>());
  for (const char* k : {"radius", "minor_radius"}) if (geometry.contains(k) && geometry.at(k).is_number()) e = std::max(e, 2.0 * geometry.at(k).get<double>());
  return e > 0.0 ? e : 0.1;
}
inline double numberIn(const Json& g, const char* k) { return g.contains(k) && g.at(k).is_number() ? g.at(k).get<double>() : 0.0; }
/** Vertical extent along the primitive's own z: a box's z, a cylinder's height, a sphere's or torus' diameter. */
inline double heightOf(const Json& g) {
  if (numberIn(g, "z") > 0.0) return numberIn(g, "z");
  if (numberIn(g, "height") > 0.0) return numberIn(g, "height");
  if (numberIn(g, "minor_radius") > 0.0) return 2.0 * numberIn(g, "minor_radius");
  if (numberIn(g, "radius") > 0.0) return 2.0 * numberIn(g, "radius");
  return 0.1;
}
/** Half extents on the ground plane, for standing things within a footprint. */
inline std::pair<double, double> halfXY(const Json& g) {
  if (numberIn(g, "x") > 0.0 && numberIn(g, "y") > 0.0) return {numberIn(g, "x") / 2.0, numberIn(g, "y") / 2.0};
  if (numberIn(g, "major_radius") > 0.0) { const double r = numberIn(g, "major_radius") + numberIn(g, "minor_radius"); return {r, r}; }
  if (numberIn(g, "radius") > 0.0) return {numberIn(g, "radius"), numberIn(g, "radius")};
  return {0.05, 0.05};
}
/** The first size that counts as evidence of how big a part is: a length-like measure the understanding carries, never a provider default. */
inline const SemanticSize* principalSize(const SemanticPart& p) {
  for (const auto& s : p.sizes)
    if (s.measure != "mass" && s.measure != "angle" && s.provenance != "provider_default" && std::isfinite(s.si) && s.si > 0.0) return &s;
  return nullptr;
}
inline std::string metres(double v) { char buf[32]; std::snprintf(buf, sizeof buf, "%.3f", v); return buf; }
inline std::string systemKey(const std::string& systemId) { return "system:" + systemId; }
}  // namespace primitive_detail

class PrimitiveConceptProvider final : public nexa::planning::IConstructionProvider {
 public:
  explicit PrimitiveConceptProvider(PrimitiveConceptOptions options = {}) : options_(options) {}

  nexa::planning::CapabilityDescriptor describe() const override {
    nexa::planning::CapabilityDescriptor d;
    d.provider_id = "primitive-concept"; d.version = "2";
    d.features = {"one primitive per part", "placement by hierarchy", "adjustment by relationships", "counted parts as pieces", "what supports something stands under it"};
    d.provides = {"concept.part-entity/v1", "assembly.hierarchy/v1", "assembly.relation-adjustment/v1"};
    d.needs = {};
    d.roles = {"any"}; d.relations = {"slides_in", "contains", "rotates_about", "above", "below", "supports"};
    d.quality = 0.2; d.cost = 1.0;
    d.degraded_output_kind = "a primitive concept: one primitive per part placed by hierarchy, no construction";
    return d;
  }

  /**
   * The evidence gate for this capability's scope, and only this scope. Three questions, none about what the thing is:
   *   1. is there at least one understood part;
   *   2. does the understanding carry a size for every part (a provider default is not one);
   *   3. when there is more than one part, is it said how each joins the rest - a parent, or a relation to another
   *      part. A part with neither would be placed by this provider's own ring, which is an assumption, not a fact.
   * A size cannot be filled by a default PART, so this provider declares no completion slots: a missing size is an
   * open item a person settles by saying it, and admission refuses until then.
   */
  nexa::planning::CompletenessGate gate(const nexa::planning::PhysicalSystemPlan& g) const override {
    using namespace primitive_detail;
    nexa::planning::CompletenessGate out;
    out.scope = "coarse arrangement of sized, connected parts";
    auto present = [&](const std::string& what) { out.present.push_back(what); };
    auto missing = [&](const std::string& what, const std::string& id) { out.missing.push_back(what); out.missing_ids.push_back(id); };
    if (g.parts.empty()) missing("at least one understood part; the answer names none", "parts");
    else present(std::to_string(g.parts.size()) + " understood part(s)");
    for (const auto& p : g.parts) {
      if (const SemanticSize* s = principalSize(p)) present("a size for '" + p.name + "' (" + s->measure + " " + metres(s->si) + " m, " + s->provenance + ")");
      else missing("no size is known for '" + p.name + "'; say how big it is, for example: make the " + p.name + " 40 cm long", "size:" + p.id);
      if (g.parts.size() > 1) {
        bool joined = !p.parent.empty() && g.part(p.parent) != nullptr;
        for (const auto& r : g.relations) if ((r.from == p.id && g.part(r.to)) || (r.to == p.id && g.part(r.from))) joined = true;
        if (joined) present("how '" + p.name + "' joins the rest");
        else missing("how '" + p.name + "' joins the rest is not said; say what it rests on, is attached to or sits in", "join:" + p.id);
      }
    }
    out.passed = out.missing.empty();
    return out;
  }

  /** Deterministic: the same plan always yields the same result. Never throws on a strange plan; what cannot be placed is placed coarsely and said. */
  nexa::planning::PlanResult build(const nexa::planning::PhysicalSystemPlan& g) override {
    using namespace primitive_detail;
    using nexa::planning::CreationPlan;
    using nexa::planning::PlannedEntity;
    nexa::planning::PlanResult r;
    CreationPlan plan;
    plan.purpose = g.purpose.empty() ? "a coarse arrangement of " + g.subject : g.purpose;
    plan.strategy = "assembly from primitives placed by hierarchy and relationships, sizes from the understanding where it gave them";
    plan.provider_id = describe().provider_id;

    const double S = g.scale(options_.default_scale_m);
    const std::string subject = g.subject;
    const std::string rootType = g.subject_type.empty() ? "understood." + nexa::planning::vocabulary::slugify(subject.empty() ? "thing" : subject) : g.subject_type;

    // ---- the thing itself, then one container per system
    plan.entities.push_back({"root", subject.empty() ? "thing" : subject, rootType, "",
                             Json{{"bounding", {{"x", S * 1.2}, {"y", S * 1.2}, {"z", S * 1.2}}}, {"state", {{"scale_m", S}}}}});
    for (const auto& s : g.systems)
      plan.entities.push_back({systemKey(s.id), s.name, "understood.system", "root", Json{{"bounding", {{"x", S}, {"y", S}, {"z", S}}}}});

    // ---- one entity per part: parent, shape, size, material
    std::map<std::string, Json> geometryOf;
    std::map<std::string, std::string> parentKeyOf;
    int coarseCount = 0;
    for (const auto& p : g.parts) {
      const int depth = depthOf(g, p);
      const double partScale = S * 0.5 / std::pow(1.8, depth);
      bool coarse = false;
      Json geometry = geometryFor(g, p, partScale, coarse);
      if (coarse) { geometry["coarse"] = true; ++coarseCount; }
      geometryOf[p.id] = geometry;
      std::string parentKey = "root";
      if (!p.parent.empty() && g.part(p.parent)) parentKey = p.parent;
      else if (!p.system.empty() && g.system(p.system)) parentKey = systemKey(p.system);
      parentKeyOf[p.id] = parentKey;
      Json components{{"geometry", geometry}, {"material", material(p.material.empty() ? "plain" : p.material)}, {"state", Json::object()}};
      if (p.count > 1) components["state"]["count"] = p.count;
      plan.entities.push_back({p.id, p.name, "understood.part", parentKey, components});
    }

    // ---- placement: children arranged around their parent; siblings related by motion share an axis or a place
    std::map<std::string, std::vector<std::string>> childrenOf;
    for (const auto& p : g.parts) childrenOf[parentKeyOf[p.id]].push_back(p.id);
    std::map<std::string, Json> placeOf;
    for (auto& [parentKey, kids] : childrenOf) {
      double biggest = 0.0;
      for (const auto& id : kids) biggest = std::max(biggest, extentOf(geometryOf[id]));
      const double ring = kids.size() == 1 ? 0.0 : std::max(biggest * 0.9, biggest * kids.size() / (2.0 * kPi) * 1.3);
      for (std::size_t i = 0; i < kids.size(); ++i) {
        const double a = 2.0 * kPi * i / kids.size();
        placeOf[kids[i]] = placement(ring * std::cos(a), ring * std::sin(a), 0.0);
      }
    }
    {
      std::vector<std::string> systems; for (const auto& s : g.systems) systems.push_back(systemKey(s.id));
      const double ring = systems.size() <= 1 ? 0.0 : S * 0.8;
      for (std::size_t i = 0; i < systems.size(); ++i) {
        const double a = 2.0 * kPi * i / systems.size();
        placeOf[systems[i]] = placement(ring * std::cos(a), ring * std::sin(a), 0.0);
      }
    }
    for (const auto& rel : g.relations) {
      if (!g.part(rel.from) || !g.part(rel.to)) continue;
      if (parentKeyOf[rel.from] != parentKeyOf[rel.to]) continue;   // only siblings share a frame
      if (rel.type == "slides_in") placeOf[rel.from] = placeOf[rel.to];
      else if (rel.type == "contains") placeOf[rel.to] = placeOf[rel.from];
      else if (rel.type == "rotates_about") { placeOf[rel.from]["x"] = placeOf[rel.to]["x"]; placeOf[rel.from]["y"] = placeOf[rel.to]["y"]; }
      else if (rel.type == "above") { placeOf[rel.from]["x"] = placeOf[rel.to]["x"]; placeOf[rel.from]["y"] = placeOf[rel.to]["y"]; placeOf[rel.from]["z"] = placeOf[rel.to].value("z", 0.0) + extentOf(geometryOf[rel.to]); }
      else if (rel.type == "below") { placeOf[rel.from]["x"] = placeOf[rel.to]["x"]; placeOf[rel.from]["y"] = placeOf[rel.to]["y"]; placeOf[rel.from]["z"] = placeOf[rel.to].value("z", 0.0) - extentOf(geometryOf[rel.from]); }
    }
    // What supports something stands under it: the carried part sits on the carrier's top, centred over it. Run to a
    // fixed point so a chain (ground supports legs, legs support seat) stacks whatever order the answer listed it in.
    for (std::size_t round = 0; round < g.parts.size() + 1; ++round) {
      bool moved = false;
      for (const auto& rel : g.relations) {
        if (rel.type != "supports" || !g.part(rel.from) || !g.part(rel.to)) continue;
        if (parentKeyOf[rel.from] != parentKeyOf[rel.to]) continue;
        Json want = placement(placeOf[rel.from].value("x", 0.0), placeOf[rel.from].value("y", 0.0),
                              placeOf[rel.from].value("z", 0.0) + heightOf(geometryOf[rel.from]) / 2.0 + heightOf(geometryOf[rel.to]) / 2.0);
        if (placeOf[rel.to] != want) { placeOf[rel.to] = want; moved = true; }
      }
      if (!moved) break;
    }
    for (auto& e : plan.entities) { auto it = placeOf.find(e.key); if (it != placeOf.end()) e.components["placement"] = it->second; }

    // ---- a counted part: the part is a container, each instance a generated piece under it. Where the part carries
    //      something, its pieces stand spread under that something's footprint; else in a ring of their own. The count
    //      is the understanding's; the arrangement is this provider's, and the container's state says so.
    std::vector<PlannedEntity> pieces;
    for (const auto& p : g.parts) {
      if (p.count <= 1) continue;
      PlannedEntity* container = nullptr; for (auto& e : plan.entities) if (e.key == p.id) container = &e;
      if (!container) continue;
      const Json geometry = geometryOf[p.id];
      const auto [gx, gy] = halfXY(geometry);
      double hx = 0.0, hy = 0.0; bool underSomething = false;
      for (const auto& rel : g.relations)
        if (rel.type == "supports" && rel.from == p.id && g.part(rel.to)) { const auto [sx, sy] = halfXY(geometryOf[rel.to]); hx = std::max(sx * 0.8, gx); hy = std::max(sy * 0.8, gy); underSomething = true; break; }
      if (!underSomething) { const double e = extentOf(geometry); hx = hy = std::max(e * 0.9, e * p.count / (2.0 * kPi) * 1.3); }
      for (int k = 0; k < p.count; ++k) {
        const double a = 2.0 * kPi * k / p.count + (underSomething ? kPi / p.count : 0.0);
        PlannedEntity e; e.key = p.id + "#" + std::to_string(k + 1); e.name = p.name + " " + std::to_string(k + 1) + " of " + std::to_string(p.count);
        e.semantic_type = "understood.piece"; e.parent_key = p.id;
        e.components = Json{{"geometry", geometry}, {"material", material(p.material.empty() ? "plain" : p.material)}, {"state", Json::object()},
                            {"placement", placement(hx * std::cos(a), hy * std::sin(a), 0.0)}};
        pieces.push_back(std::move(e));
      }
      container->components.erase("geometry");   // no solid of its own: its pieces are the matter; synthesis retires the stand-in once they exist
      container->components["bounding"] = Json{{"x", 2.0 * (hx + gx)}, {"y", 2.0 * (hy + gy)}, {"z", heightOf(geometry)}};
      container->components["state"]["arranged_by"] = describe().provider_id + (underSomething ? ": spread under what it supports" : ": in a ring");
    }
    for (auto& e : pieces) plan.entities.push_back(std::move(e));

    // ---- relationships, as the world's links
    for (const auto& rel : g.relations) {
      if (!g.part(rel.from) || !g.part(rel.to)) continue;
      plan.relations.push_back({rel.type, rel.from, rel.to, Json{{"described_as", g.part(rel.from)->name + " " + rel.type + " " + g.part(rel.to)->name}, {"provenance", rel.provenance}, {"source", rel.source}}});
    }

    // the still world; a behaviour provider replaces this with the cycle when there is one
    plan.timeline = Json{{"duration_s", 1.0}, {"states", Json::array({namedState("as understood", 0.0)})}};

    // ---- what a person must know before trusting the picture
    plan.assumptions.push_back("This is a coarse arrangement from the understanding: each part is its nearest primitive, placed by hierarchy and by what slides in, contains, rotates about or supports what. Nothing here was measured.");
    if (coarseCount > 0) plan.assumptions.push_back(std::to_string(coarseCount) + " of " + std::to_string(g.parts.size()) + " parts have no stated size for some measure; those measures are shown at a default derived from the thing's scale");
    // N3: origins. The root is what the person asked for; a system container is the model's own grouping; a part is the
    // semantic part with the kind its provenance earns; a piece of a counted part is generated to realise that part.
    // This provider assumes no part.
    for (auto& e : plan.entities) {
      nexa::world::OriginRecord o; o.provider_id = describe().provider_id; o.provider_version = describe().version; o.origin_id = o.provider_id + "/" + e.key;
      if (e.key == "root") { o.kind = nexa::world::OriginKind::UserStated; o.semantic_entity_id = "root"; o.confidence = 1.0; }
      else if (e.key.rfind("system:", 0) == 0) { o.kind = nexa::world::OriginKind::ModelHypothesis; o.semantic_entity_id = e.key; o.confidence = 0.5; }
      else if (e.semantic_type == "understood.piece") { o.kind = nexa::world::OriginKind::GeneratedPiece; o.semantic_entity_id = e.key.substr(0, e.key.find('#')); o.confidence = nexa::world::OriginRecord::defaultConfidence(o.kind); }
      else { const auto* p = g.part(e.key); const std::string prov = p ? p->provenance : "unknown"; o.kind = nexa::world::OriginRecord::kindFromProvenance(prov); o.semantic_entity_id = e.key; o.confidence = nexa::world::OriginRecord::defaultConfidence(o.kind, prov); if (p && !p->claim_id.empty()) o.source_claim_ids.push_back(p->claim_id); }
      e.components["origin"] = o.toJson();
    }
    r.ok = true; r.plan = std::move(plan);
    return r;
  }

 private:
  PrimitiveConceptOptions options_;
};

}  // namespace nexa::creation
