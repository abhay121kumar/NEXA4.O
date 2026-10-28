// nexa::creation — the construction schedule of a plan: when each piece is built, worked out from what carries what
// (N9, the home through time; plan docs/roadmap/N9-ENGINEERING-PLAN-2026-10-18.md).
//
// A plan says what stands and what it stands on. From that alone, and from each piece's height above the ground, the
// order a builder would follow is derived here, once, for any plan a construction provider returns:
//
//   prerequisites   a part is built after what supports it, what contains it, the wall it opens through, the storeys
//                   it connects and the one it stands above (the plan's own relations, by part key)
//   order           pieces from the bottom up, by the height of each piece's base; ties by prerequisite depth, then key
//   stages          bands of that order: the parts nothing carries (below the lowest storey), each storey's structure
//                   in elevation order, the parts above the top storey, then the openings and the parts laid out
//                   nowhere ("finish"). Named from the plan's own part and storey names and the plain role words a
//                   person is spoken to with; no kind of building is named in this file
//   time            "site" at t = 0 with nothing built, then one equal span per stage; every piece of a stage rises over
//                   that whole span: the state variable `built` goes 0 -> 1 between its two keyframes. A piece's slot
//                   is its stage's, never a share of it, so adding a piece to a stage (two more windows) moves no
//                   other piece's slot - the plan difference then names only what really changed (N8's P2)
//
// What it writes: a `construction` component on every drawn piece {stage, stage_name, start_s, end_s}, so the plan
// difference (N8) sees a changed slot as a changed component, and the plan's timeline (duration, one named state per
// stage, the `built` keyframes). The synthesiser's time-model stage writes these into the world as transactions, so
// scrubbing reads world state and the content hash never changes with time.
//
// Pure: a function of the plan alone; the same plan gives the same schedule. No thread, no lock, no world access.
#pragma once

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "nexa/foundation/serialization.hpp"
#include "nexa/planning/plan.hpp"
#include "nexa/planning/vocabulary.hpp"
#include "nexa/world/world.hpp"

namespace nexa::creation {

using nexa::foundation::Json;
using nexa::planning::CreationPlan;
using nexa::planning::PlannedEntity;

struct ConstructionStage {
  std::string name;
  double start_s = 0.0, end_s = 0.0;
  std::vector<std::string> keys;   // the drawn pieces built in this stage, in build order
};

struct ConstructionSchedule {
  std::vector<ConstructionStage> stages;   // in time order; the first ("site") has no pieces
  double duration_s = 0.0;
  std::size_t pieces = 0;                  // drawn pieces scheduled
  const ConstructionStage* stageAt(double t) const {
    const ConstructionStage* at = nullptr;
    for (const auto& s : stages) if (s.start_s <= t + 1e-9) at = &s;
    return at;
  }
};

namespace schedule_detail {
inline double num(const Json& j, const char* k, double dflt = 0.0) { return j.is_object() && j.contains(k) && j.at(k).is_number() ? j.at(k).get<double>() : dflt; }
inline bool drawn(const PlannedEntity& e) { return e.components.is_object() && e.components.contains("geometry") && e.components.at("geometry").is_object(); }
/** The understood part a piece realises (its origin record), else its own key. */
inline std::string partOf(const PlannedEntity& e) {
  if (e.components.is_object() && e.components.contains("origin") && e.components.at("origin").is_object()) {
    const std::string id = e.components.at("origin").value("semantic_entity_id", std::string());
    if (!id.empty()) return id;
  }
  return e.key;
}
}  // namespace schedule_detail

/** A plan that does not move on its own: no behaviour, no keyframes, at most the one "as understood" state. */
inline bool isStaticPlan(const CreationPlan& plan) {
  if (plan.behaviours.is_array() && !plan.behaviours.empty()) return false;
  if (!plan.timeline.is_object()) return true;
  if (plan.timeline.contains("keys") && plan.timeline.at("keys").is_array() && !plan.timeline.at("keys").empty()) return false;
  if (plan.timeline.contains("states") && plan.timeline.at("states").is_array() && plan.timeline.at("states").size() > 1) return false;
  return true;
}

/**
 * Derive the schedule and write it into `plan` (the `construction` components and the timeline). `secondsPerStage`:
 * the span of every stage; "site" takes a quarter of one. Returns what was derived, for the caller's words and tests.
 */
inline ConstructionSchedule scheduleConstruction(CreationPlan& plan, double secondsPerStage = 2.0) {
  using namespace schedule_detail;
  ConstructionSchedule out;
  std::map<std::string, const PlannedEntity*> byKey;
  for (const auto& e : plan.entities) byKey[e.key] = &e;

  // ---- the height of every piece's base, through its parents (every parent that has children here is unrotated)
  std::map<std::string, double> baseZ;
  std::function<double(const std::string&)> worldZ = [&](const std::string& key) -> double {
    double z = 0.0; std::string k = key; int guard = 0;
    while (!k.empty() && guard++ < 64) {
      const auto it = byKey.find(k); if (it == byKey.end()) break;
      const Json& c = it->second->components;
      if (c.is_object() && c.contains("placement")) z += num(c.at("placement"), "z");
      k = it->second->parent_key;
    }
    return z;
  };
  for (const auto& e : plan.entities)
    if (drawn(e)) baseZ[e.key] = worldZ(e.key) - num(e.components.at("geometry"), "z") / 2.0;

  // ---- prerequisites between parts, from the plan's relations
  std::map<std::string, std::set<std::string>> before;   // part -> the parts that must stand first
  std::set<std::string> openings;
  for (const auto& r : plan.relations) {
    if (r.type == "supports" || r.type == "contains") before[r.target_key].insert(r.source_key);
    else if (r.type == "opens_through") { before[r.source_key].insert(r.target_key); openings.insert(r.source_key); }
    else if (r.type == "connects" || r.type == "above") before[r.source_key].insert(r.target_key);
    else if (r.type == "below") before[r.target_key].insert(r.source_key);
  }
  std::map<std::string, int> depthMemo;
  std::function<int(const std::string&, std::set<std::string>&)> depth = [&](const std::string& part, std::set<std::string>& onPath) -> int {
    const auto m = depthMemo.find(part); if (m != depthMemo.end()) return m->second;
    if (!onPath.insert(part).second) return 0;   // a circle in the answer: broken here, deterministically
    int d = 0;
    const auto it = before.find(part);
    if (it != before.end()) for (const auto& p : it->second) if (p != part) d = std::max(d, depth(p, onPath) + 1);
    onPath.erase(part);
    depthMemo[part] = d;
    return d;
  };

  // ---- the storeys, by elevation: the entities that carry a storey height
  struct Storey { std::string key, name; double elevation, top; };
  std::vector<Storey> storeys;
  for (const auto& e : plan.entities)
    if (e.components.is_object() && e.components.contains("state") && e.components.at("state").is_object() && e.components.at("state").contains("storey_height_m")) {
      const double el = num(e.components.at("state"), "elevation_m"), h = num(e.components.at("state"), "storey_height_m");
      storeys.push_back({e.key, e.name, el, el + h});
    }
  std::stable_sort(storeys.begin(), storeys.end(), [](const Storey& a, const Storey& b) { return a.elevation < b.elevation; });
  const double tolerance = 0.3;   // a slab's thickness: a slab poured for a storey belongs to that storey's structure

  // ---- every drawn piece into its band. Inside the home (2026-10-27): a piece the provider marks as a service (a pipe,
  //      a cable) is laid after the structure stands and before the finish, unless it lies in the ground, where it is
  //      laid with the foundation; a piece marked as fit-out (a fitting, furniture, a person) comes with the finish.
  enum Band { Ground = 0, StoreyBand = 1, Above = 2, Services = 3, Finish = 4 };
  struct Placed { std::string key, part; Band band; int storey; double base; int depth; };
  std::vector<Placed> placed;
  for (const auto& e : plan.entities) {
    if (!drawn(e)) continue;
    const std::string part = partOf(e);
    std::set<std::string> path; const int d = depth(part, path);
    const double base = baseZ[e.key];
    const bool marker = e.components.contains("state") && e.components.at("state").is_object() && e.components.at("state").value("placed_inside", false);
    const std::string phase = e.components.contains("construction_hint") && e.components.at("construction_hint").is_object() ? e.components.at("construction_hint").value("phase", std::string()) : std::string();
    const bool inGround = !storeys.empty() && base < storeys.front().elevation - tolerance;
    Band band; int storey = -1;
    if (openings.count(part) || marker || phase == "fit_out") band = Finish;
    else if (phase == "services" && !inGround) band = Services;
    else if (storeys.empty()) { band = StoreyBand; storey = 0; }   // a thing without storeys (a stool): one structure stage
    else if (inGround) band = Ground;
    else if (base >= storeys.back().top - tolerance) band = Above;
    else {
      band = StoreyBand;
      for (std::size_t i = 0; i < storeys.size(); ++i) if (base >= storeys[i].elevation - tolerance) storey = static_cast<int>(i);
      if (storey < 0) storey = 0;
    }
    placed.push_back({e.key, part, band, storey, base, d});
  }
  std::stable_sort(placed.begin(), placed.end(), [](const Placed& a, const Placed& b) {
    if (a.band != b.band) return a.band < b.band;
    if (a.band == StoreyBand && a.storey != b.storey) return a.storey < b.storey;
    if (std::fabs(a.base - b.base) > 1e-6) return a.base < b.base;
    if (a.depth != b.depth) return a.depth < b.depth;
    return a.key < b.key;
  });

  // ---- the stages, named from the plan's own parts
  auto partName = [&](const std::string& part) { const auto it = byKey.find(part); return it == byKey.end() ? part : it->second->name; };
  // a band is named by its structure; a service laid in it (the mains in the ground with the foundation) does not
  // rename it, so the foundation stage keeps the foundation's name (inside the home, 2026-10-27)
  auto isService = [&](const std::string& key) { const auto it = byKey.find(key); return it != byKey.end() && it->second->components.contains("construction_hint") && it->second->components.at("construction_hint").is_object() && it->second->components.at("construction_hint").value("phase", std::string()) == "services"; };
  // a service piece is named by the system it belongs to (its parent, "Water supply (assumed)"), not by the storey it serves
  auto serviceName = [&](const std::string& key) { const auto it = byKey.find(key); const auto parent = it != byKey.end() ? byKey.find(it->second->parent_key) : byKey.end(); return parent != byKey.end() ? parent->second->name : partName(key); };
  auto namesOf = [&](const std::vector<const Placed*>& items) {
    std::vector<std::string> names;
    const bool anyStructure = std::any_of(items.begin(), items.end(), [&](const Placed* p) { return !isService(p->key); });
    for (const auto* p : items) {
      if (anyStructure && isService(p->key)) continue;
      const std::string n = isService(p->key) ? serviceName(p->key) : partName(p->part);
      if (std::find(names.begin(), names.end(), n) == names.end()) names.push_back(n);
    }
    std::string s;
    for (std::size_t i = 0; i < names.size(); ++i) s += (i == 0 ? "" : i + 1 == names.size() ? " and " : ", ") + names[i];
    return s;
  };
  std::vector<std::pair<std::string, std::vector<const Placed*>>> bands;
  for (const auto& p : placed) {
    std::string name;
    if (p.band == Ground) name = "ground";
    else if (p.band == StoreyBand) name = "storey:" + std::to_string(p.storey);
    else if (p.band == Above) name = "above";
    else if (p.band == Services) name = "services";
    else name = "finish";
    if (bands.empty() || bands.back().first != name) bands.push_back({name, {}});
    bands.back().second.push_back(&p);
  }
  out.stages.push_back({"site", 0.0, secondsPerStage / 4.0, {}});
  double t = secondsPerStage / 4.0;
  for (const auto& [tag, items] : bands) {
    ConstructionStage s;
    if (tag == "ground") s.name = namesOf(items);
    else if (tag.rfind("storey:", 0) == 0) {
      const std::size_t i = static_cast<std::size_t>(std::stoi(tag.substr(7)));
      s.name = i < storeys.size() ? storeys[i].name + " structure" : namesOf(items);   // without storeys the parts name the stage
    }
    else if (tag == "above") s.name = namesOf(items);
    else if (tag == "services") s.name = namesOf(items);   // "Water supply (assumed), Drainage (assumed) and Electricity (assumed)"
    else s.name = nexa::planning::vocabulary::plainRoleNoun("opening", true) + " and finish";
    s.start_s = t; s.end_s = t + secondsPerStage;
    for (const auto* p : items) s.keys.push_back(p->key);
    out.stages.push_back(s);
    t += secondsPerStage;
  }
  out.duration_s = t;
  out.pieces = placed.size();

  // ---- write it into the plan: components and timeline
  Json states = Json::array(), keys = Json::array();
  for (std::size_t i = 0; i < out.stages.size(); ++i) {
    const ConstructionStage& s = out.stages[i];
    states.push_back(Json{{"name", s.name}, {"t", s.start_s}});
    for (std::size_t k = 0; k < s.keys.size(); ++k) {
      const double a = s.start_s, b = s.end_s;   // the whole stage: see the note on time at the top
      for (auto& e : plan.entities)
        if (e.key == s.keys[k]) e.components["construction"] = Json{{"stage", i}, {"stage_name", s.name}, {"start_s", a}, {"end_s", b}};
      // from t = 0 the piece is not there (a key at 0 holds 0 until its slot begins), then it rises over its slot
      keys.push_back(Json{{"target_key", s.keys[k]}, {"t", 0.0}, {"var", "built"}, {"value", 0.0}});
      keys.push_back(Json{{"target_key", s.keys[k]}, {"t", a}, {"var", "built"}, {"value", 0.0}});
      keys.push_back(Json{{"target_key", s.keys[k]}, {"t", b}, {"var", "built"}, {"value", 1.0}});
    }
  }
  plan.timeline = Json{{"duration_s", out.duration_s}, {"states", states}, {"keys", keys}};
  return out;
}

/** The 4D gate: a built world tells a story over time - it moves by itself, or it is built stage by stage. A static
 *  world (no behaviour, no `built` keyframes, fewer than two named states) does not pass. */
inline bool hasConstructionStory(const nexa::world::World& w) {
  if (w.timeline().duration_s <= 0.0) return false;
  std::size_t states = 0; for (const auto& e : w.timeline().events) if (e.type == "state") ++states;
  if (states < 2) return false;
  if (!w.behaviours().empty()) return true;
  for (const auto& k : w.timeline().keys) if (k.var == "built") return true;
  return false;
}

/** The keyframes a piece's `construction` component asks for, as the synthesiser writes them (shared with regeneration). */
inline std::vector<std::pair<double, double>> builtKeysOf(const Json& construction) {
  if (!construction.is_object() || !construction.contains("start_s") || !construction.contains("end_s")) return {};
  return {{0.0, 0.0}, {schedule_detail::num(construction, "start_s"), 0.0}, {schedule_detail::num(construction, "end_s"), 1.0}};
}

}  // namespace nexa::creation
