// nexa::creation - the difference between two creation plans (N8, step 1; N8-ENGINEERING-PLAN-2026-10-03).
//
// A change to the understanding gives a new plan. Until N8 the whole world was thrown away and the new plan built from
// nothing: every piece a new entity, so the selection, the camera and "only this" had to be kept by name, and the
// person could not be told what would change before it did. This file says, for two plans, exactly which planned
// entities are added, removed, changed (and in what) or unchanged. It reads plans only: no world, no kernel, no thread
// of its own, so it can run wherever the plans are and be tested on its own. Applying a diff is `Regeneration`
// (synthesis.hpp); saying it in a person's words is the application's.
#pragma once

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "nexa/foundation/math.hpp"
#include "nexa/foundation/serialization.hpp"
#include "nexa/planning/plan.hpp"

namespace nexa::creation {

using nexa::foundation::Json;

struct PlanDiff {
  /** One planned entity that exists in both plans and differs. `paths` names what differs, in a fixed order. */
  struct Change {
    std::string key;
    std::vector<std::string> paths;   // among "name", "parent", "type", "geometry", "material", "placement", "state", "detail", "construction" (its slot in the build, N9)
    bool has(const char* path) const { return std::find(paths.begin(), paths.end(), path) != paths.end(); }
  };
  std::vector<std::string> added;      // keys in the new plan only, in the new plan's order
  std::vector<std::string> removed;    // keys in the old plan only, in the old plan's order
  std::vector<Change> changed;         // keys in both, differing, in the new plan's order
  std::vector<std::string> unchanged;  // keys in both, equal, in the new plan's order
  // Keys whose own placement is written differently but whose place in the world is the same, because a parent's
  // placement changed and theirs changed with it. Nothing the person would see: they are unchanged to them, and the
  // new placement is still written so the world stays right. (A provider that centres a container on its contents
  // produces these on every change of size.)
  std::vector<std::string> repositioned;
  bool relations_changed = false;      // the set of planned relations (source|type|target) differs
  bool behaviours_or_time_changed = false;   // behaviours, constraints, dependencies or the timeline differ

  /** Nothing a person would see changes. */
  bool empty() const { return added.empty() && removed.empty() && changed.empty() && !relations_changed && !behaviours_or_time_changed; }
  /** Nothing in the world needs writing at all. */
  bool needsNoOps() const { return empty() && repositioned.empty(); }
  std::size_t touched() const { return added.size() + removed.size() + changed.size(); }
  bool isChanged(const std::string& key) const { return std::any_of(changed.begin(), changed.end(), [&](const Change& c) { return c.key == key; }); }

  Json toJson() const {
    Json c = Json::array();
    for (const auto& x : changed) c.push_back(Json{{"key", x.key}, {"paths", x.paths}});
    return Json{{"added", added}, {"removed", removed}, {"changed", c}, {"unchanged", unchanged.size()}, {"repositioned", repositioned.size()},
                {"relations_changed", relations_changed}, {"behaviours_or_time_changed", behaviours_or_time_changed}};
  }
};

namespace plan_diff_detail {
/** A planned placement as a transform: {x, y, z, rotation: [rx, ry, rz]} in the parent's frame (as the synthesiser reads it). */
inline nexa::foundation::Transform localOf(const nexa::planning::PlannedEntity& e) {
  nexa::foundation::Transform t;
  if (!e.components.is_object() || !e.components.contains("placement") || !e.components.at("placement").is_object()) return t;
  const Json& p = e.components.at("placement");
  t.position.x = p.value("x", 0.0); t.position.y = p.value("y", 0.0); t.position.z = p.value("z", 0.0);
  if (p.contains("rotation") && p.at("rotation").is_array() && p.at("rotation").size() == 3)
    t.rotation_deg = {p.at("rotation")[0].get<double>(), p.at("rotation")[1].get<double>(), p.at("rotation")[2].get<double>()};
  return t;
}
/** Where a planned entity stands in the world: its placement composed up its parents' (the plan's own frame tree). */
inline nexa::foundation::Transform worldOf(const std::map<std::string, const nexa::planning::PlannedEntity*>& byKey, const std::string& key, int guard = 0) {
  const auto it = byKey.find(key);
  if (it == byKey.end() || guard > 64) return {};
  const nexa::foundation::Transform mine = localOf(*it->second);
  if (it->second->parent_key.empty()) return mine;
  return worldOf(byKey, it->second->parent_key, guard + 1).compose(mine);
}
inline bool samePose(const nexa::foundation::Transform& a, const nexa::foundation::Transform& b) {
  return nexa::foundation::approx(a.position, b.position, 1e-9) && nexa::foundation::approx(a.rotation_deg, b.rotation_deg, 1e-9) && nexa::foundation::approx(a.scale, b.scale, 1e-9);
}
inline const Json* componentOf(const nexa::planning::PlannedEntity& e, const char* type) {
  if (!e.components.is_object() || !e.components.contains(type)) return nullptr;
  return &e.components.at(type);
}
/** Two components are the same when both are absent or both present and equal as JSON (plans are deterministic). */
inline bool sameComponent(const nexa::planning::PlannedEntity& a, const nexa::planning::PlannedEntity& b, const char* type) {
  const Json* x = componentOf(a, type); const Json* y = componentOf(b, type);
  if (!x && !y) return true;
  if (!x || !y) return false;
  return *x == *y;
}
inline std::set<std::string> relationTags(const nexa::planning::CreationPlan& p) {
  std::set<std::string> out;
  for (const auto& r : p.relations) out.insert(r.source_key + "|" + r.type + "|" + r.target_key);
  return out;
}
}  // namespace plan_diff_detail

/** The difference from `before` to `after`, by plan key. Either plan may be empty (a first build, or a removal of all). */
inline PlanDiff diffPlans(const nexa::planning::CreationPlan& before, const nexa::planning::CreationPlan& after) {
  using namespace plan_diff_detail;
  PlanDiff d;
  std::map<std::string, const nexa::planning::PlannedEntity*> old, now;
  for (const auto& e : before.entities) old[e.key] = &e;
  for (const auto& e : after.entities) now[e.key] = &e;
  std::set<std::string> seen;
  for (const auto& e : after.entities) {
    seen.insert(e.key);
    const auto it = old.find(e.key);
    if (it == old.end()) { d.added.push_back(e.key); continue; }
    const auto& o = *it->second;
    PlanDiff::Change c; c.key = e.key;
    if (o.name != e.name) c.paths.push_back("name");
    if (o.parent_key != e.parent_key) c.paths.push_back("parent");
    if (o.semantic_type != e.semantic_type) c.paths.push_back("type");
    for (const char* type : {"geometry", "material", "state", "detail", "construction"})
      if (!sameComponent(o, e, type)) c.paths.push_back(type);
    // a placement counts as changed when the piece stands somewhere else in the WORLD; one written differently only
    // because a parent moved is "repositioned": nothing the person sees, still written
    bool repositionedOnly = false;
    if (!sameComponent(o, e, "placement")) {
      if (samePose(worldOf(old, e.key), worldOf(now, e.key))) repositionedOnly = true; else c.paths.push_back("placement");
    }
    if (c.paths.empty()) { d.unchanged.push_back(e.key); if (repositionedOnly) d.repositioned.push_back(e.key); }
    else d.changed.push_back(std::move(c));
  }
  for (const auto& e : before.entities) if (!seen.count(e.key)) d.removed.push_back(e.key);
  d.relations_changed = relationTags(before) != relationTags(after);
  d.behaviours_or_time_changed = before.behaviours != after.behaviours || before.constraints != after.constraints
                              || before.dependencies != after.dependencies || before.timeline != after.timeline;
  return d;
}

}  // namespace nexa::creation
