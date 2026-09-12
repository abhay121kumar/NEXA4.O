// nexa::application::mapping — from an understanding to a coarse primitive visualisation of it.
//
// This is the application's mapper between two contracts it owns the conversion of: the knowledge module's validated
// physical graph (what a model claimed and what held) and the planning module's CreationPlan (what the creation
// module will build). Knowledge never learns about plans; creation never learns about graphs, assessments or model
// vocabulary. What comes out is NOT actual geometry of the thing: it is one primitive per part, sized from stated
// dimensions or an admitted default, placed by hierarchy and adjusted by relationships. A recognisable thing needs
// typed geometric roles and a spatial plan, which come later in the pipeline; this mapper is the coarse first picture.
//
// The validated physical graph carries everything a first visible world needs: every part with its nearest primitive
// shape, its parent, its material, the sizes a model estimated, the relationships between parts and the motions a
// thing goes through. This turns that graph into a CreationPlan the existing Synthesiser builds, stage by stage, into
// the same kernel the stool is built into - so every part is an entity a person can click, name, change, save and
// bring back, and a second sentence can change one of them.
//
// This is tier three of the roadmap's cascade, assembly from primitives, and the first generic geometry path: no
// template, no per-category code, and nothing invented that the graph did not say. Rules:
//
//   - one entity per system (a container that hides once its parts exist), one per part, all under the thing itself;
//   - a part's parent is the graph's parent when it named one, else its system;
//   - a part's shape is its nearest primitive; its size comes from a dimension the graph carries for it, else a coarse
//     default derived from the thing's own scale, and the plan says so in its assumptions;
//   - parts are placed by hierarchy - children arranged around their parent - and adjusted by relationships: what
//     slides in something sits inside it, what rotates about something shares its axis, what something contains sits
//     inside it;
//   - motions become the runtime's behaviours; the cycle becomes the timeline's named states;
//   - every unsupported capability is written into the plan's limitations, and the plan carries the assessment summary
//     so the world never looks more certain than the understanding was.
//
// Coarse is the point. Correct is the graph's job, and the assessment says how far that got.
#pragma once

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

#include "nexa/creation/templates.hpp"
#include "nexa/knowledge/graph.hpp"
#include "nexa/knowledge/validator.hpp"
#include "nexa/planning/plan.hpp"

namespace nexa::application::mapping {

using nexa::foundation::Json;

using nexa::creation::box; using nexa::creation::cylinder; using nexa::creation::torus; using nexa::creation::material;
using nexa::creation::placement; using nexa::creation::namedState; using nexa::creation::keyframe; using nexa::creation::colourFor;

struct GraphSynthesisOptions {
  double default_scale_m = 1.0;      // the thing's overall size when the graph carries no size at all
  double default_cycle_s = 4.0;      // one operating cycle when the graph names none
  double hinge_open_deg = 60.0;      // how far an open_close part swings when no amount is given
};

namespace graph_detail {
using nexa::knowledge::Measure;
using nexa::knowledge::PhysicalGraph;
using nexa::knowledge::PhysicalPart;
using nexa::knowledge::Shape;


/** A length-like size the graph carries for a part, in metres; 0 when it carries none of the kind asked for. */
inline double sizeOf(const PhysicalGraph& g, const std::string& part, std::initializer_list<Measure> kinds) {
  for (Measure k : kinds)
    for (const auto& d : g.dimensions)
      if (d.part == part && d.measure == k && std::isfinite(d.value) && d.value > 0.0) return d.si();
  return 0.0;
}

/** The thing's own scale: its largest stated length-like size, else the default. */
inline double scaleOf(const PhysicalGraph& g, double fallback) {
  double s = 0.0;
  for (const auto& d : g.dimensions)
    if (d.measure != Measure::Mass && d.measure != Measure::Angle && std::isfinite(d.value) && d.value > 0.0) s = std::max(s, d.si());
  return s > 0.0 ? s : fallback;
}

inline int depthOf(const PhysicalGraph& g, const PhysicalPart& p) {
  int depth = 0; std::string at = p.parent;
  for (int guard = 0; guard < 32 && !at.empty(); ++guard) { const PhysicalPart* up = g.part(at); if (!up) break; at = up->parent; ++depth; }
  return depth;
}

/** Geometry for a part from its nearest primitive and whatever sizes the graph carries; `coarse` when a default filled in. */
inline Json geometryFor(const PhysicalGraph& g, const PhysicalPart& p, double partScale, bool& coarse) {
  using M = Measure;
  const double along = sizeOf(g, p.id, {M::Length, M::Height, M::Stroke});
  const double across = sizeOf(g, p.id, {M::Diameter, M::Bore, M::Width});
  const double radius = sizeOf(g, p.id, {M::Radius});
  const double thick = sizeOf(g, p.id, {M::Thickness});
  coarse = false;
  auto orv = [&](double v, double fallback) { if (v > 0.0) return v; coarse = true; return fallback; };
  switch (p.shape) {
    case Shape::Cylinder: case Shape::Tube: case Shape::Cone:
      return cylinder(radius > 0.0 ? radius : orv(across, partScale * 0.3) / 2.0, orv(along, partScale));
    case Shape::Rod:
      return cylinder(radius > 0.0 ? radius : orv(across, partScale * 0.12) / 2.0, orv(along, partScale * 1.5));
    case Shape::Disc:
      return cylinder(radius > 0.0 ? radius : orv(across, partScale) / 2.0, orv(thick, partScale * 0.08));
    case Shape::Sphere: {
      const double r = radius > 0.0 ? radius : orv(across, partScale * 0.5) / 2.0;
      return Json{{"primitive", "sphere"}, {"radius", r}};
    }
    case Shape::Torus:
      return torus(radius > 0.0 ? radius : orv(across, partScale) / 2.0, orv(thick, partScale * 0.08));
    case Shape::Plate:
      return box(orv(along, partScale), orv(across, partScale * 0.7), orv(thick, partScale * 0.05));
    case Shape::Box: case Shape::Profile: case Shape::Unknown: default:
      return box(orv(along, partScale), orv(across, partScale * 0.6), orv(thick > 0.0 ? thick : sizeOf(g, p.id, {M::Height}), partScale * 0.6));
  }
}

/** The largest extent of a geometry, for spacing parts so they do not sit inside one another. */
inline double extentOf(const Json& geometry) {
  double e = 0.0;
  for (const char* k : {"x", "y", "z", "height", "major_radius"}) if (geometry.contains(k) && geometry.at(k).is_number()) e = std::max(e, geometry.at(k).get<double>());
  for (const char* k : {"radius", "minor_radius"}) if (geometry.contains(k) && geometry.at(k).is_number()) e = std::max(e, 2.0 * geometry.at(k).get<double>());
  return e > 0.0 ? e : 0.1;
}

inline std::string systemKey(const std::string& systemId) { return "system:" + systemId; }
}  // namespace graph_detail

/**
 * The plan. Deterministic: the same graph always yields the same plan, so a world can be rebuilt from its saved
 * understanding and compared. Never throws on a strange graph; what cannot be placed is placed coarsely and said.
 */
inline nexa::planning::CreationPlan planFromGraph(const nexa::knowledge::ValidatedPhysicalGraph& understanding,
                                                  const GraphSynthesisOptions& options = {}) {
  using namespace graph_detail;
  using nexa::planning::CreationPlan;
  using nexa::planning::PlannedEntity;
  const nexa::knowledge::PhysicalGraph& g = understanding.graph;
  CreationPlan plan;
  plan.purpose = g.purpose.empty() ? "a coarse arrangement of " + (g.subject.empty() ? g.requested_subject : g.subject) : g.purpose;
  plan.strategy = "assembly from primitives placed by hierarchy and relationships, sizes from the understanding where it gave them";
  plan.provider_id = "graph-synthesis";

  const double S = scaleOf(g, options.default_scale_m);
  const std::string subject = g.subject.empty() ? g.requested_subject : g.subject;
  const std::string rootType = "understood." + nexa::knowledge::detail::slugify(subject.empty() ? "thing" : subject);

  // ---- the thing itself, then one container per system
  plan.entities.push_back({"root", subject.empty() ? "thing" : subject, rootType, "",
                           Json{{"bounding", {{"x", S * 1.2}, {"y", S * 1.2}, {"z", S * 1.2}}}, {"state", {{"scale_m", S}}}}});
  for (const auto& s : g.systems)
    plan.entities.push_back({systemKey(s.id), s.name, "understood.system", "root", Json{{"bounding", {{"x", S}, {"y", S}, {"z", S}}}}});

  // ---- one entity per part: parent, shape, size, material
  std::map<std::string, Json> geometryOf;          // part id -> geometry, for placement
  std::map<std::string, std::string> parentKeyOf;  // part id -> entity key of its parent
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
    Json components{{"geometry", geometry}, {"material", material(p.material.empty() ? "plain" : p.material)},
                    {"state", Json::object()}};
    if (p.count > 1) components["state"]["count"] = p.count;
    plan.entities.push_back({p.id, p.name, "understood.part", parentKey, components});
  }

  // ---- placement: children arranged around their parent; siblings related by motion share an axis or a place
  std::map<std::string, std::vector<std::string>> childrenOf;
  for (const auto& p : g.parts) childrenOf[parentKeyOf[p.id]].push_back(p.id);
  std::map<std::string, Json> placeOf;
  for (auto& [parentKey, kids] : childrenOf) {
    // parts under a system container are laid out as if under the root, spread around it
    double biggest = 0.0;
    for (const auto& id : kids) biggest = std::max(biggest, extentOf(geometryOf[id]));
    const double ring = kids.size() == 1 ? 0.0 : std::max(biggest * 0.9, biggest * kids.size() / (2.0 * nexa::creation::kPi) * 1.3);
    for (std::size_t i = 0; i < kids.size(); ++i) {
      const double a = 2.0 * nexa::creation::kPi * i / kids.size();
      placeOf[kids[i]] = placement(ring * std::cos(a), ring * std::sin(a), 0.0);
    }
  }
  // system containers themselves sit around the root
  {
    std::vector<std::string> systems; for (const auto& s : g.systems) systems.push_back(systemKey(s.id));
    const double ring = systems.size() <= 1 ? 0.0 : S * 0.8;
    for (std::size_t i = 0; i < systems.size(); ++i) {
      const double a = 2.0 * nexa::creation::kPi * i / systems.size();
      placeOf[systems[i]] = placement(ring * std::cos(a), ring * std::sin(a), 0.0);
    }
  }
  for (const auto& r : g.relationships) {
    if (!g.part(r.from) || !g.part(r.to)) continue;
    if (parentKeyOf[r.from] != parentKeyOf[r.to]) continue;   // only siblings share a frame
    using RT = nexa::knowledge::RelationType;
    if (r.type == RT::SlidesIn) placeOf[r.from] = placeOf[r.to];                                   // inside it
    else if (r.type == RT::Contains) placeOf[r.to] = placeOf[r.from];                              // inside it
    else if (r.type == RT::RotatesAbout) { placeOf[r.from]["x"] = placeOf[r.to]["x"]; placeOf[r.from]["y"] = placeOf[r.to]["y"]; }   // same axis
    else if (r.type == RT::Above) { placeOf[r.from]["x"] = placeOf[r.to]["x"]; placeOf[r.from]["y"] = placeOf[r.to]["y"]; placeOf[r.from]["z"] = placeOf[r.to].value("z", 0.0) + extentOf(geometryOf[r.to]); }
    else if (r.type == RT::Below) { placeOf[r.from]["x"] = placeOf[r.to]["x"]; placeOf[r.from]["y"] = placeOf[r.to]["y"]; placeOf[r.from]["z"] = placeOf[r.to].value("z", 0.0) - extentOf(geometryOf[r.from]); }
  }
  for (auto& e : plan.entities) {
    auto it = placeOf.find(e.key);
    if (it != placeOf.end()) e.components["placement"] = it->second;
  }

  // ---- relationships, as the world's links
  for (const auto& r : g.relationships) {
    if (!g.part(r.from) || !g.part(r.to)) continue;
    plan.relations.push_back({nexa::knowledge::name(r.type), r.from, r.to,
                              Json{{"described_as", g.part(r.from)->name + " " + std::string(nexa::knowledge::name(r.type)) + " " + g.part(r.to)->name},
                                   {"provenance", nexa::knowledge::name(r.provenance)}}});
  }

  // ---- motion: the graph's behaviours as the runtime's, the cycle as the timeline
  const double cycle_s = (g.cycle && g.cycle->duration_s > 0.0) ? g.cycle->duration_s : options.default_cycle_s;
  bool flowLeftOut = false;
  for (const auto& b : g.behaviours) {
    if (!g.part(b.part)) continue;
    const double period = (b.period_s && *b.period_s > 0.0) ? *b.period_s : cycle_s;
    const double phase = b.phase_fraction ? *b.phase_fraction * period : 0.0;
    using Mo = nexa::knowledge::Motion;
    const char* axis = b.axis == nexa::knowledge::Axis::X ? "x" : b.axis == nexa::knowledge::Axis::Y ? "y" : "z";
    switch (b.kind) {
      case Mo::Rotate:
        plan.behaviours.push_back(Json{{"target_key", b.part}, {"type", "Rotate"}, {"state_var", "spin_deg"}, {"initial", 0.0},
                                       {"params", {{"rate_deg_per_s", 360.0 / period}}}});
        break;
      case Mo::Translate: {
        const double amplitude = (b.amount && *b.amount > 0.0) ? *b.amount : extentOf(geometryOf[b.part]) * 0.25;
        plan.behaviours.push_back(Json{{"target_key", b.part}, {"type", "Oscillate"}, {"state_var", std::string("stroke_") + axis + "_m"}, {"initial", 0.0},
                                       {"params", {{"amplitude", amplitude}, {"period_s", period}, {"phase_s", phase}}}});
        break;
      }
      case Mo::OpenClose:
        plan.behaviours.push_back(Json{{"target_key", b.part}, {"type", "Hinge"}, {"state_var", "open_deg"}, {"initial", 0.0},
                                       {"params", {{"min_deg", 0.0}, {"max_deg", (b.amount && *b.amount > 0.0) ? *b.amount : options.hinge_open_deg}, {"period_s", period}}}});
        break;
      case Mo::StateChange:
        plan.behaviours.push_back(Json{{"target_key", b.part}, {"type", "Cycle"}, {"state_var", "phase"}, {"initial", 0.0},
                                       {"params", {{"phases", 2.0}, {"period_s", period}}}});
        break;
      default: flowLeftOut = true; break;
    }
  }
  plan.timeline["duration_s"] = cycle_s;
  plan.timeline["states"] = Json::array();
  if (g.cycle)
    for (const auto& s : g.cycle->stages) plan.timeline["states"].push_back(namedState(s.name, std::clamp(s.at_fraction, 0.0, 1.0) * cycle_s));
  else plan.timeline["states"].push_back(namedState("as understood", 0.0));

  // ---- what a person must know before trusting the picture
  plan.assumptions.push_back("This is a coarse arrangement from the understanding: each part is its nearest primitive, placed by hierarchy and by what slides in, contains or rotates about what. Nothing here was measured.");
  if (coarseCount > 0) plan.assumptions.push_back(std::to_string(coarseCount) + " of " + std::to_string(g.parts.size()) + " parts have no stated size and are shown at a default derived from the thing's scale");
  plan.assumptions.push_back("assessment: " + understanding.assessment.summary());
  for (const auto& cap : understanding.unsupported_capabilities) plan.limitations.push_back("building this properly needs '" + cap + "', which NEXA cannot do yet");
  if (flowLeftOut) plan.limitations.push_back("flow is not shown; only rotation, sliding, opening and state changes are");
  if (understanding.assessment.degraded) plan.limitations.push_back("part of the understanding could not be made to hold together and was left out; see its uncertainties");
  return plan;
}

}  // namespace nexa::application::mapping
