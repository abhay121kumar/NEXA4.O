#pragma once

#include <algorithm>
#include <map>
#include <string>
#include <vector>

#include "nexa/foundation/math.hpp"
#include "nexa/foundation/serialization.hpp"

namespace nexa::planning {
using nexa::foundation::Json;
/** The plan component a builder writes on each entity it raises on a level: that level's part id (an id, read by code that
 *  must know where a part stands as built - the change words, a floor added on top). Named here, once. */
inline constexpr const char* kOnLevelComponent = "on_storey";
struct PlannedEntity { std::string key, name, semantic_type, parent_key; Json components = Json::object(); };

namespace plan_frames {
/** A planned placement as a transform: {x, y, z, rotation: [rx, ry, rz]} in the parent's frame (as the synthesiser reads it).
 *  Here since 2026-10-31 (checkpoint G: the planning service measures a plan against the plot, and may not include creation);
 *  creation's plan_diff_detail forwards to it - one implementation. */
inline nexa::foundation::Transform localOf(const PlannedEntity& e) {
  nexa::foundation::Transform t;
  if (!e.components.is_object() || !e.components.contains("placement") || !e.components.at("placement").is_object()) return t;
  const Json& p = e.components.at("placement");
  t.position.x = p.value("x", 0.0); t.position.y = p.value("y", 0.0); t.position.z = p.value("z", 0.0);
  if (p.contains("rotation") && p.at("rotation").is_array() && p.at("rotation").size() == 3)
    t.rotation_deg = {p.at("rotation")[0].get<double>(), p.at("rotation")[1].get<double>(), p.at("rotation")[2].get<double>()};
  return t;
}
/** Where a planned entity stands in the world: its placement composed up its parents' (the plan's own frame tree). */
inline nexa::foundation::Transform worldOf(const std::map<std::string, const PlannedEntity*>& byKey, const std::string& key, int guard = 0) {
  const auto it = byKey.find(key);
  if (it == byKey.end() || guard > 64) return {};
  const nexa::foundation::Transform mine = localOf(*it->second);
  if (it->second->parent_key.empty()) return mine;
  return worldOf(byKey, it->second->parent_key, guard + 1).compose(mine);
}
}  // namespace plan_frames
struct PlannedRelation { std::string type, source_key, target_key; Json properties = Json::object(); };
struct CreationPlan {
  std::string schema = "nexa.creation-plan.v1", purpose, strategy, provider_id;
  int revision = 1;   // which build of the plan this is (N3: every entity's origin records it; a rebuild is a new revision)
  std::vector<PlannedEntity> entities;
  std::vector<PlannedRelation> relations;
  Json behaviours = Json::array(), constraints = Json::array(), timeline = Json::object();
  // How one value drives another: [{"source_key","source_path","dependent_key","dependent_path","factor","offset"}].
  // This is what makes "make it taller" move the seat and lengthen the legs in one change.
  Json dependencies = Json::array();
  Json solver_report = Json::object();   // N6: the constraint solver's report (constraints, trade-offs, complete), when a solver ran
  Json layout_proposals = Json::array(); // L1: what a learned layout proposer offered per band and what became of it; written only when there are some
  // What the provider chose that nobody said, each as a layer the person can change, with its reason (2026-10-22: assume,
  // build, then say what was assumed and why): ConstructionPlan::assumed, carried here. Written only when there are some.
  Json assumed = Json::array();
  // The needs this plan meets only by the person's word - what they took away met them (CompletenessGate::waived, carried
  // here so the change that took it can say so; 2026-10-23). Written only when there are some.
  Json unmet = Json::array();
  // What the planned thing is made of, measured on this plan by its provider (2026-11-08, the owner's price list of everything
  // bought: nexa/creation/procedural/quantities.hpp): read by the bill of materials. Written only when there are some.
  Json quantities = Json::object();
  std::vector<std::string> assumptions, limitations;
  std::vector<std::string> validate() const {
    std::vector<std::string> errors, keys;
    if (schema != "nexa.creation-plan.v1") errors.push_back("UNSUPPORTED_PLAN_SCHEMA");
    if (purpose.empty()) errors.push_back("MISSING_PLAN_PURPOSE");
    if (strategy.empty()) errors.push_back("MISSING_CREATION_STRATEGY");
    if (provider_id.empty()) errors.push_back("MISSING_PROVIDER_ID");
    for (const auto& e : entities) {
      if (e.key.empty() || e.name.empty() || e.semantic_type.empty()) errors.push_back("INVALID_PLANNED_ENTITY");
      if (std::find(keys.begin(), keys.end(), e.key) != keys.end()) errors.push_back("DUPLICATE_PLANNED_ENTITY_KEY " + e.key);
      keys.push_back(e.key);
    }
    auto exists = [&keys](const std::string& k) { return std::find(keys.begin(), keys.end(), k) != keys.end(); };
    for (const auto& e : entities) if (!e.parent_key.empty() && !exists(e.parent_key)) errors.push_back("MISSING_PLANNED_PARENT");
    for (const auto& r : relations) if (!exists(r.source_key) || !exists(r.target_key)) errors.push_back("DANGLING_PLANNED_RELATION");
    return errors;
  }

  // A plan is a document, not a closure: it can be written out, read by a person, and picked up again later. Anything
  // that cannot survive this round trip cannot be resumed, so the round trip is the contract.
  Json toJson() const {
    Json e = Json::array();
    for (const auto& x : entities)
      e.push_back({{"key", x.key}, {"name", x.name}, {"semantic_type", x.semantic_type}, {"parent_key", x.parent_key}, {"components", x.components}});
    Json r = Json::array();
    for (const auto& x : relations)
      r.push_back({{"type", x.type}, {"source_key", x.source_key}, {"target_key", x.target_key}, {"properties", x.properties}});
    Json doc{{"schema", schema}, {"purpose", purpose}, {"strategy", strategy}, {"provider_id", provider_id}, {"revision", revision},
             {"entities", e}, {"relations", r}, {"behaviours", behaviours}, {"constraints", constraints},
             {"dependencies", dependencies}, {"timeline", timeline}, {"assumptions", assumptions}, {"limitations", limitations}, {"solver_report", solver_report}};
    if (assumed.is_array() && !assumed.empty()) doc["assumed"] = assumed;
    if (quantities.is_object() && !quantities.empty()) doc["quantities"] = quantities;
    return doc;
  }
  /** The document, with the layout proposals when there are any (kept apart so every plan written before L1 reads the same). */
  Json toJsonWithProposals() const { Json j = toJson(); if (!layout_proposals.empty()) j["layout_proposals"] = layout_proposals; return j; }

  static CreationPlan fromJson(const Json& j) {
    CreationPlan p;
    p.schema = j.value("schema", std::string{});
    p.purpose = j.value("purpose", std::string{});
    p.strategy = j.value("strategy", std::string{});
    p.provider_id = j.value("provider_id", std::string{});
    p.revision = j.value("revision", 1);
    if (j.contains("entities") && j.at("entities").is_array())
      for (const auto& x : j.at("entities"))
        p.entities.push_back({x.value("key", std::string{}), x.value("name", std::string{}),
                              x.value("semantic_type", std::string{}), x.value("parent_key", std::string{}),
                              x.contains("components") ? x.at("components") : Json::object()});
    if (j.contains("relations") && j.at("relations").is_array())
      for (const auto& x : j.at("relations"))
        p.relations.push_back({x.value("type", std::string{}), x.value("source_key", std::string{}),
                               x.value("target_key", std::string{}),
                               x.contains("properties") ? x.at("properties") : Json::object()});
    if (j.contains("behaviours")) p.behaviours = j.at("behaviours");
    if (j.contains("constraints")) p.constraints = j.at("constraints");
    if (j.contains("dependencies")) p.dependencies = j.at("dependencies");
    if (j.contains("timeline")) p.timeline = j.at("timeline");
    if (j.contains("solver_report")) p.solver_report = j.at("solver_report");
    if (j.contains("layout_proposals") && j.at("layout_proposals").is_array()) p.layout_proposals = j.at("layout_proposals");
    if (j.contains("assumed") && j.at("assumed").is_array()) p.assumed = j.at("assumed");
    if (j.contains("quantities") && j.at("quantities").is_object()) p.quantities = j.at("quantities");
    if (j.contains("assumptions") && j.at("assumptions").is_array()) p.assumptions = j.at("assumptions").get<std::vector<std::string>>();
    if (j.contains("limitations") && j.at("limitations").is_array()) p.limitations = j.at("limitations").get<std::vector<std::string>>();
    return p;
  }

  // What a person reads to decide whether the plan is what they meant. Ordinary words, one line per fact.
  std::vector<std::string> inspection() const {
    std::vector<std::string> lines;
    lines.push_back("Goal: " + purpose + ".");
    lines.push_back("How it will be built: " + strategy + ".");
    lines.push_back("Number of parts planned: " + std::to_string(entities.size()) + ".");
    for (const auto& x : entities) lines.push_back("  part: " + x.name + (x.parent_key.empty() ? "" : " inside " + x.parent_key));
    for (const auto& x : relations) lines.push_back("  link: " + x.source_key + " " + x.type + " " + x.target_key);
    for (const auto& a : assumptions) lines.push_back("assumed: " + a);
    for (const auto& l : limitations) lines.push_back("not possible yet: " + l);
    return lines;
  }
};

// Where a plan got to. Kept beside the plan rather than inside it, so a plan stays a description of the goal and the
// progress record stays a description of the work.
struct PlanProgress {
  std::size_t steps_completed = 0;
  std::vector<std::string> created_keys;
  std::vector<std::string> failed_keys;

  Json toJson() const {
    return Json{{"steps_completed", steps_completed}, {"created_keys", created_keys}, {"failed_keys", failed_keys}};
  }
  static PlanProgress fromJson(const Json& j) {
    PlanProgress p;
    p.steps_completed = j.value("steps_completed", std::size_t{0});
    if (j.contains("created_keys") && j.at("created_keys").is_array()) p.created_keys = j.at("created_keys").get<std::vector<std::string>>();
    if (j.contains("failed_keys") && j.at("failed_keys").is_array()) p.failed_keys = j.at("failed_keys").get<std::vector<std::string>>();
    return p;
  }
  // The remaining work: planned entities whose keys are not already created. Resuming never repeats finished work.
  std::vector<std::string> remainingKeys(const CreationPlan& plan) const {
    std::vector<std::string> out;
    for (const auto& e : plan.entities)
      if (std::find(created_keys.begin(), created_keys.end(), e.key) == created_keys.end()) out.push_back(e.key);
    return out;
  }
};
}  // namespace nexa::planning
