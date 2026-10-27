// nexa::creation — progressive synthesis: a creation plan becomes world content in stages, coarse first.
//
// Three rules hold throughout and are what the stages are shaped around:
//   1. Identity is created once. A part gets its id in the stage that creates it and keeps that id for ever; later
//      stages only add to it or change its properties. Refinement never deletes and re-adds.
//   2. The person outranks the machine. Anything they changed while generation was still running is protected, and
//      a later stage skips it instead of overwriting it.
//   3. A failed stage costs only that stage. Each stage is one transaction, so a failure leaves everything already
//      built untouched, records why, and the run can be resumed from the recorded state.
//
// Creation hands change sets to a sink and never mentions the runtime kernel, so the same synthesiser drives a plain
// transaction log in a test and a live kernel in the application.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "nexa/foundation/errors.hpp"
#include "nexa/foundation/logger.hpp"
#include "nexa/foundation/ids.hpp"
#include "nexa/foundation/properties.hpp"
#include "nexa/foundation/serialization.hpp"
#include "nexa/foundation/units.hpp"
#include "nexa/creation/construction_schedule.hpp"
#include "nexa/creation/plan_diff.hpp"
#include "nexa/planning/plan.hpp"
#include "nexa/world/origin.hpp"
#include "nexa/transactions/changeset.hpp"
#include "nexa/transactions/transaction_log.hpp"

namespace nexa::creation {

using nexa::foundation::Id;
using nexa::foundation::Json;
using nexa::foundation::kNoId;
using nexa::foundation::PropertyBag;
using nexa::planning::CreationPlan;
using nexa::planning::PlanProgress;
using nexa::transactions::AppliedChange;
using nexa::transactions::ChangeOp;
using nexa::transactions::WorldChangeSet;

enum class Stage {
  Bounding,        // 1. something visible immediately: one coarse box per top-level thing
  Systems,         // 2. major systems and assemblies, the direct children of a top-level thing
  SemanticParts,   // 3. the remaining named parts, and the links between them
  Geometry,        // 4. real shapes replace the coarse boxes
  Materials,       // 5. materials
  Constraints,     // 6. limits on what values are allowed
  Behaviour,       // 7. motion as a function of time
  TimeModel,       // 8. the state variables that behaviour drives, and their starting values
  Detail           // 9. remaining detail properties
};

inline const char* stageName(Stage s) {
  switch (s) {
    case Stage::Bounding: return "bounding";
    case Stage::Systems: return "systems";
    case Stage::SemanticParts: return "semantic-parts";
    case Stage::Geometry: return "geometry";
    case Stage::Materials: return "materials";
    case Stage::Constraints: return "constraints";
    case Stage::Behaviour: return "behaviour";
    case Stage::TimeModel: return "time-model";
    default: return "detail";
  }
}

inline const std::vector<Stage>& allStages() {
  static const std::vector<Stage> v = {Stage::Bounding, Stage::Systems, Stage::SemanticParts, Stage::Geometry,
                                       Stage::Materials, Stage::Constraints, Stage::Behaviour, Stage::TimeModel,
                                       Stage::Detail};
  return v;
}

struct StageOutcome {
  Stage stage = Stage::Bounding;
  bool ok = false;
  bool skipped_empty = false;          // the plan asked for nothing at this stage
  std::string error_code, detail;
  std::size_t created = 0, updated = 0, protected_skipped = 0;
};

// Where change sets go.
class IWorldSink {
 public:
  virtual ~IWorldSink() = default;
  virtual nexa::foundation::Result<AppliedChange> submit(const WorldChangeSet& changes) = 0;
  /** The world the sink writes into, when it can show it: a regeneration (N8) reads it to tell a component to change
   *  from one to add. Null when the sink cannot; a component is then added, as a fresh build adds it. */
  virtual const nexa::world::World* view() const { return nullptr; }
};

// Properties the person changed while generation was still running, named the way constraints name values:
// "component:geometry.x", "state.rpm", "frame.position.x".
class UserEdits {
 public:
  void record(Id entity, std::string path) { paths_.insert({entity, std::move(path)}); }
  bool isProtected(Id entity, const std::string& path) const { return paths_.count({entity, path}) != 0; }
  std::size_t size() const { return paths_.size(); }
  void clear() { paths_.clear(); }

 private:
  std::set<std::pair<Id, std::string>> paths_;
};

// Everything needed to carry on where a run stopped.
struct SynthesisState {
  std::map<std::string, Id> ids;        // plan key -> entity id
  std::set<std::string> relations_done; // "source|type|target" for links already written
  PlanProgress progress;
  std::vector<StageOutcome> outcomes;
  std::size_t next_stage = 0;
  bool failed = false;
  std::string failure_code;

  bool done() const { return next_stage >= allStages().size(); }
  bool created(const std::string& key) const { return ids.count(key) != 0; }

  Json toJson() const {
    Json ids_json = Json::object();
    for (const auto& [k, v] : ids) ids_json[k] = v;
    Json stages = Json::array();
    for (const auto& o : outcomes)
      stages.push_back({{"stage", stageName(o.stage)}, {"ok", o.ok}, {"skipped_empty", o.skipped_empty},
                        {"error_code", o.error_code}, {"created", o.created}, {"updated", o.updated},
                        {"protected_skipped", o.protected_skipped}});
    return Json{{"ids", ids_json}, {"relations_done", relations_done}, {"progress", progress.toJson()},
                {"stages", stages}, {"next_stage", next_stage}, {"failed", failed}, {"failure_code", failure_code}};
  }

  static SynthesisState fromJson(const Json& j) {
    SynthesisState s;
    if (j.contains("ids") && j.at("ids").is_object())
      for (auto it = j.at("ids").begin(); it != j.at("ids").end(); ++it) s.ids[it.key()] = it.value().get<Id>();
    if (j.contains("relations_done") && j.at("relations_done").is_array())
      for (const auto& t : j.at("relations_done")) s.relations_done.insert(t.get<std::string>());
    if (j.contains("progress")) s.progress = PlanProgress::fromJson(j.at("progress"));
    s.next_stage = j.value("next_stage", std::size_t{0});
    s.failed = j.value("failed", false);
    s.failure_code = j.value("failure_code", std::string{});
    return s;
  }
};

class Synthesiser {
 public:
  Synthesiser(const CreationPlan& plan, IWorldSink& sink, const UserEdits& edits)
      : plan_(plan), sink_(sink), edits_(edits) {}

  /**
   * N8: build only these plan keys (and the planned links between any parts that have identity). A regeneration
   * creates the pieces a new plan adds this way, through the same stages a fresh build uses, while the pieces that
   * already exist are left alone - re-applying their geometry would touch every actor on screen for nothing.
   */
  Synthesiser& restrictTo(std::set<std::string> keys) { only_ = std::move(keys); restricted_ = true; return *this; }

  /**
   * N8: the pieces that exist and changed in the plan, changed in place: the name, the parent, the placement, the
   * geometry, the material, the state and the detail, each only where the diff says it differs. A piece whose new
   * parent has no identity yet (it is added by this very plan) is returned in `deferredParents`, to be reparented once
   * the additions exist. Appends to `changes`; submits nothing.
   */
  void applyChanges(const SynthesisState& state, const PlanDiff& diff, WorldChangeSet& changes, StageOutcome& out,
                    std::vector<std::string>& deferredParents) const {
    const nexa::world::World* w = sink_.view();
    auto has = [&](Id id, const char* type) { return w && w->hasEntity(id) && !w->componentsOf(id, type).empty(); };
    for (const auto& c : diff.changed) {
      const auto it = state.ids.find(c.key);
      if (it == state.ids.end()) continue;
      const Id id = it->second;
      const nexa::planning::PlannedEntity* e = nullptr;
      for (const auto& p : plan_.entities) if (p.key == c.key) { e = &p; break; }
      if (!e) continue;
      if (c.has("name")) { changes.ops.push_back(nexa::transactions::ops::rename(id, e->name)); out.updated++; }
      if (c.has("parent")) {
        const auto parent = state.ids.find(e->parent_key);
        if (e->parent_key.empty()) { changes.ops.push_back(nexa::transactions::ops::reparent(id, kNoId)); out.updated++; }
        else if (parent != state.ids.end()) { changes.ops.push_back(nexa::transactions::ops::reparent(id, parent->second)); out.updated++; }
        else deferredParents.push_back(c.key);
      }
      if (c.has("placement")) { changes.ops.push_back(nexa::transactions::ops::setLocalTransform(id, placementOf(e->components))); out.updated++; }
      for (const char* type : {"geometry", "material", "detail"}) {
        if (!c.has(type)) continue;
        const Json* props = componentOf(*e, type);
        if (props) applyComponent(type, id, *props, has(id, type), changes, out);
        else if (has(id, type)) { changes.ops.push_back(nexa::transactions::ops::removeComponentByType(id, type)); out.updated++; }
      }
      if (c.has("state")) { stateOps(*e, id, changes); out.updated++; }
      // N9: a piece whose slot in the build moved gets its `built` keyframes written again, so the later stages follow a change
      if (c.has("construction")) {
        // only keyframes that exist are removed: a piece with none ("remove 1 window on the first floor at the back",
        // 2026-10-19) failed the whole change with "no keyframes for entity 48" though there was nothing to remove
        const bool hasBuilt = w && std::any_of(w->timeline().keys.begin(), w->timeline().keys.end(), [&](const nexa::world::Keyframe& k) { return k.target == id && k.var == "built"; });
        if (hasBuilt) changes.ops.push_back(nexa::transactions::ops::removeKeyframes(id, "built"));
        if (const Json* slot = componentOf(*e, "construction"))
          for (const auto& [t, v] : builtKeysOf(*slot)) changes.ops.push_back(nexa::transactions::ops::addKeyframe(id, t, "built", nexa::foundation::Property{v}));
        out.updated++;
      }
    }
    // the pieces that only moved with a parent: their new placement in the parent's frame, so they stand where they did
    for (const auto& key : diff.repositioned) {
      const auto it = state.ids.find(key);
      if (it == state.ids.end()) continue;
      for (const auto& p : plan_.entities) if (p.key == key) { changes.ops.push_back(nexa::transactions::ops::setLocalTransform(it->second, placementOf(p.components))); out.updated++; break; }
    }
  }

  // Runs the next stage that has not run.
  //
  // A stage is made of one or two transactions, each atomic. Two are needed where the second depends on identity the
  // first creates: a link between two parts cannot be written until both parts have ids. A stage that stops part way
  // is not marked done, and re-running it repeats nothing, because both steps skip what already exists.
  StageOutcome runNext(SynthesisState& state) const {
    StageOutcome out;
    if (state.done()) { out.ok = true; out.skipped_empty = true; return out; }
    const Stage stage = allStages()[state.next_stage];
    out.stage = stage;

    WorldChangeSet changes;
    changes.description = std::string("synthesis: ") + stageName(stage);
    std::vector<std::string> creating;                 // plan keys created by this stage, in op order
    // A plan can be malformed: it may come from a language model. A bad plan is a rejected stage, never a crash.
    try {
      build(stage, state, changes, creating, out);
    } catch (const std::exception& e) {
      return recordFailure(state, out, "INVALID_PLAN_CONTENT", e.what(), creating);
    }

    bool didAnything = false;
    if (!changes.ops.empty()) {
      auto applied = sink_.submit(changes);
      if (!applied.ok()) return recordFailure(state, out, applied.error().code, applied.error().detail, creating);
      // Created entity ids come back in op order, so plan keys bind to real identity here and never move again.
      const auto& made = applied.value().created_entities;
      for (std::size_t i = 0; i < creating.size() && i < made.size(); ++i) {
        state.ids[creating[i]] = made[i];
        state.progress.created_keys.push_back(creating[i]);
      }
      out.created += made.size();
      didAnything = true;
    }

    // starting values for parts that got identity in this stage: a second transaction, because a value cannot be
    // set on an id that does not exist until the first transaction lands
    if (stage == Stage::Bounding || stage == Stage::Systems || stage == Stage::SemanticParts) {
      WorldChangeSet initial;
      initial.description = "synthesis: starting values";
      for (const auto& key : creating) {
        auto id = state.ids.find(key);
        if (id == state.ids.end()) continue;
        for (const auto& e : plan_.entities) if (e.key == key) stateOps(e, id->second, initial);
      }
      if (!initial.ops.empty()) {
        auto applied = sink_.submit(initial);
        if (!applied.ok()) return recordFailure(state, out, applied.error().code, applied.error().detail, {});
        out.updated += initial.ops.size();
        didAnything = true;
      }
    }

    if (stage == Stage::SemanticParts) {
      WorldChangeSet links;
      links.description = "synthesis: links between parts";
      std::vector<std::string> tags;
      for (const auto& r : plan_.relations) {
        const std::string tag = r.source_key + "|" + r.type + "|" + r.target_key;
        if (state.relations_done.count(tag)) continue;
        auto a = state.ids.find(r.source_key), b = state.ids.find(r.target_key);
        if (a == state.ids.end() || b == state.ids.end()) continue;
        links.ops.push_back(nexa::transactions::ops::addRelation(nexa::world::RelationType::Custom, a->second, b->second, {{"kind", r.type}}));
        tags.push_back(tag);
      }
      if (!links.ops.empty()) {
        auto applied = sink_.submit(links);
        if (!applied.ok()) return recordFailure(state, out, applied.error().code, applied.error().detail, {});
        for (const auto& tag : tags) state.relations_done.insert(tag);
        out.updated += tags.size();
        didAnything = true;
      }
    }

    out.ok = true;
    out.skipped_empty = !didAnything;
    state.failed = false; state.failure_code.clear();
    state.outcomes.push_back(out);
    state.progress.steps_completed++;
    // Deeper parts wait for their parents' identity: the parts stage runs again while something was created and
    // parts remain. A round that created nothing advances regardless, so a plan can never spin here.
    if (stage == Stage::SemanticParts && didAnything && partsRemain(state)) return out;
    state.next_stage++;
    return out;
  }

  // Runs every remaining stage, stopping at the first failure so nothing built is put at risk.
  std::vector<StageOutcome> runAll(SynthesisState& state) const {
    std::vector<StageOutcome> results;
    while (!state.done()) {
      StageOutcome o = runNext(state);
      if (o.ok) NEXA_LOG_INFO(std::string("Synthesis stage '") + stageName(o.stage) + "' done : " + std::to_string(o.created) + " entities created, " + std::to_string(o.updated) + " updated"
                              + (o.skipped_empty ? " (the plan asked for nothing here)" : ""));
      else NEXA_LOG_ERROR(std::string("Synthesis stage '") + stageName(o.stage) + "' FAILED : " + o.error_code + " - " + o.detail);
      results.push_back(o);
      if (!o.ok) break;
    }
    return results;
  }

 private:
  StageOutcome& recordFailure(SynthesisState& state, StageOutcome& out, std::string code, std::string detail,
                              const std::vector<std::string>& attempted) const {
    out.ok = false; out.error_code = std::move(code); out.detail = std::move(detail);
    state.outcomes.push_back(out);
    state.failed = true; state.failure_code = out.error_code;
    for (const auto& key : attempted) state.progress.failed_keys.push_back(key);
    return out;                                        // next_stage is not advanced: the stage can be retried
  }

  // ---- plan shape helpers. Structural only: nothing here asks what kind of thing is being built.

  bool isRoot(const nexa::planning::PlannedEntity& e) const { return e.parent_key.empty(); }
  bool wanted(const std::string& key) const { return !restricted_ || only_.count(key) != 0; }
  bool partsRemain(const SynthesisState& state) const {
    for (const auto& e : plan_.entities) if (!isRoot(e) && wanted(e.key) && !state.created(e.key)) return true;
    return false;
  }

  int depth(const std::string& key, int guard = 0) const {
    if (guard > 64) return guard;
    for (const auto& e : plan_.entities)
      if (e.key == key) return e.parent_key.empty() ? 0 : 1 + depth(e.parent_key, guard + 1);
    return 0;
  }

  // Plans are written in plain JSON, the way a capability provider or a language model naturally emits them:
  // {"primitive": "box", "x": 0.5}. The stored property form is tagged, {"t": "double", "v": 0.5}, and decoding one
  // as the other throws. Both are accepted here, plus {"value": 0.5, "unit": "m"} for a measurement.
  static nexa::foundation::Property plainToProperty(const Json& v) {
    if (v.is_boolean()) return nexa::foundation::Property{v.get<bool>()};
    if (v.is_number_integer()) return nexa::foundation::Property{v.get<std::int64_t>()};
    if (v.is_number()) return nexa::foundation::Property{v.get<double>()};
    if (v.is_string()) return nexa::foundation::Property{v.get<std::string>()};
    if (v.is_object() && v.contains("t") && v.contains("v")) return nexa::foundation::propertyFromJson(v);
    if (v.is_object() && v.contains("value") && v.at("value").is_number()) {
      const double n = v.at("value").get<double>();
      const std::string unit = v.value("unit", std::string("m"));
      if (unit == "m" || unit == "metre" || unit == "metres") return nexa::foundation::Property{nexa::foundation::metres(n)};
      if (unit == "mm") return nexa::foundation::Property{nexa::foundation::millimetres(n)};
      if (unit == "deg" || unit == "degrees") return nexa::foundation::Property{nexa::foundation::degrees(n)};
      if (unit == "s" || unit == "seconds") return nexa::foundation::Property{nexa::foundation::seconds(n)};
      if (unit == "kg") return nexa::foundation::Property{nexa::foundation::kilograms(n)};
      return nexa::foundation::Property{n};
    }
    if (v.is_array() && v.size() == 3 && v[0].is_number() && v[1].is_number() && v[2].is_number())
      return nexa::foundation::Property{nexa::foundation::Vec3{v[0].get<double>(), v[1].get<double>(), v[2].get<double>()}};
    return nexa::foundation::Property{v};   // other nested objects and arrays are preserved as they are
  }

  static PropertyBag bagFrom(const Json& j) {
    PropertyBag b;
    if (!j.is_object()) return b;
    for (auto it = j.begin(); it != j.end(); ++it) b.set(it.key(), plainToProperty(it.value()));
    return b;
  }

  // The components an entity is born with: the coarse stand-in, and (N3) its origin record with this plan's revision
  std::vector<std::pair<std::string, PropertyBag>> initialComponents(const nexa::planning::PlannedEntity& e) const {
    // An entity whose solid lives in OTHER entities says so ("stand_in": false) and is born without a stand-in: its
    // stand-in would never be retired, because it has no children of its own to retire it (2026-10-02: a part making
    // every floor, whose slabs belong to each floor, stood over the home as an 8 m block). Opt-in; nothing else changes.
    const bool noStandIn = e.components.is_object() && e.components.contains("stand_in") && e.components.at("stand_in").is_boolean() && !e.components.at("stand_in").get<bool>();
    std::vector<std::pair<std::string, PropertyBag>> out;
    if (!noStandIn) out.push_back({"geometry", coarseBox(e.components)});
    if (e.components.is_object() && e.components.contains("origin"))
      if (auto r = nexa::world::OriginRecord::fromJson(e.components.at("origin"))) { r->generation_revision = plan_.revision; out.push_back({nexa::world::OriginRecord::kComponentType, r->toProps()}); }
    return out;
  }

  bool hasPlannedChildren(const std::string& key) const {
    for (const auto& e : plan_.entities) if (e.parent_key == key) return true;
    return false;
  }

  bool anyChildCreated(const std::string& key, const SynthesisState& state) const {
    for (const auto& e : plan_.entities) if (e.parent_key == key && state.created(e.key)) return true;
    return false;
  }

  // Where the plan says to put a part, and how it is turned. Absent means the parent's origin, unturned.
  // placement: {"x","y","z"} metres, optional "rotation": [x, y, z] degrees (applied x, then y, then z, world axes)
  static nexa::foundation::Transform placementOf(const Json& components) {
    nexa::foundation::Transform t;
    if (!components.is_object() || !components.contains("placement") || !components.at("placement").is_object()) return t;
    const Json& p = components.at("placement");
    t.position.x = p.value("x", 0.0); t.position.y = p.value("y", 0.0); t.position.z = p.value("z", 0.0);
    if (p.contains("rotation") && p.at("rotation").is_array() && p.at("rotation").size() == 3) {
      t.rotation_deg.x = p.at("rotation")[0].get<double>();
      t.rotation_deg.y = p.at("rotation")[1].get<double>();
      t.rotation_deg.z = p.at("rotation")[2].get<double>();
    }
    return t;
  }

  // Starting values a part carries from the plan: components["state"] = {"height_m": 0.45}
  static void stateOps(const nexa::planning::PlannedEntity& e, Id id, WorldChangeSet& changes) {
    if (!e.components.is_object() || !e.components.contains("state") || !e.components.at("state").is_object()) return;
    for (auto it = e.components.at("state").begin(); it != e.components.at("state").end(); ++it)
      changes.ops.push_back(nexa::transactions::ops::setState(id, it.key(), plainToProperty(it.value())));
  }

  // A coarse stand-in so there is something to look at before real geometry exists.
  static PropertyBag coarseBox(const Json& components) {
    PropertyBag b;
    double x = 1.0, y = 1.0, z = 1.0;
    if (components.is_object() && components.contains("bounding") && components.at("bounding").is_object()) {
      const Json& bb = components.at("bounding");
      x = bb.value("x", 1.0); y = bb.value("y", 1.0); z = bb.value("z", 1.0);
    }
    b.set("primitive", std::string("box"));
    b.set("x", nexa::foundation::metres(x));
    b.set("y", nexa::foundation::metres(y));
    b.set("z", nexa::foundation::metres(z));
    b.set("coarse", true);
    return b;
  }

  // The starting value the plan gave for a state variable: the part's own planned state first, then any behaviour
  // that declares one, else zero. Overwriting a planned value with zero here once tripped the limit being added.
  double initialFor(const std::string& target_key, const std::string& var) const {
    for (const auto& e : plan_.entities)
      if (e.key == target_key && e.components.is_object() && e.components.contains("state") && e.components.at("state").is_object() &&
          e.components.at("state").contains(var) && e.components.at("state").at(var).is_number())
        return e.components.at("state").at(var).get<double>();
    if (!plan_.behaviours.is_array()) return 0.0;
    for (const Json& b : plan_.behaviours) {
      if (!b.is_object()) continue;
      if (b.value("target_key", std::string{}) == target_key && b.value("state_var", std::string{}) == var)
        return b.value("initial", 0.0);
    }
    return 0.0;
  }

  const Json* componentOf(const nexa::planning::PlannedEntity& e, const char* type) const {
    if (!e.components.is_object() || !e.components.contains(type)) return nullptr;
    const Json& c = e.components.at(type);
    return c.is_object() ? &c : nullptr;
  }

  // Adds or refines one component, honouring protected properties. Returns ops appended.
  void applyComponent(const std::string& type, Id entity, const Json& props, bool entityHadIt,
                      WorldChangeSet& changes, StageOutcome& out) const {
    PropertyBag bag = bagFrom(props);
    PropertyBag allowed;
    for (const auto& [key, value] : bag.items()) {
      const std::string path = "component:" + type + "." + key;
      if (edits_.isProtected(entity, path)) { out.protected_skipped++; continue; }
      allowed.set(key, value);
    }
    if (allowed.empty()) return;
    if (entityHadIt) {
      // the component already exists (a coarse stand-in): change its properties, keeping the same component, and
      // erase what the stand-in carried that the real shape does not (a cylinder has no width, depth or height box)
      for (const auto& [key, value] : allowed.items())
        changes.ops.push_back(nexa::transactions::ops::setComponentPropertyByType(entity, type, key, value));
      for (const char* stale : {"coarse", "x", "y", "z", "radius", "height", "major_radius", "minor_radius"})
        if (!allowed.has(stale) && !edits_.isProtected(entity, "component:" + type + "." + stale))
          changes.ops.push_back(nexa::transactions::ops::eraseComponentPropertyByType(entity, type, stale));
      out.updated++;
    } else {
      changes.ops.push_back(nexa::transactions::ops::addComponent(entity, type, allowed));
      out.updated++;
    }
  }

  void build(Stage stage, const SynthesisState& state, WorldChangeSet& changes,
             std::vector<std::string>& creating, StageOutcome& out) const {
    switch (stage) {
      case Stage::Bounding:
        for (const auto& e : plan_.entities) {
          if (!isRoot(e) || state.created(e.key) || !wanted(e.key)) continue;
          ChangeOp op = nexa::transactions::ops::addEntityWith(e.name, e.semantic_type, kNoId, initialComponents(e));
          op.transform = placementOf(e.components);
          changes.ops.push_back(std::move(op));
          creating.push_back(e.key);
        }
        break;

      case Stage::Systems:
      case Stage::SemanticParts: {
        const bool wantDepthOne = (stage == Stage::Systems);
        // parents first, so a child never asks for an id that does not exist yet
        std::vector<const nexa::planning::PlannedEntity*> ordered;
        for (const auto& e : plan_.entities) {
          if (isRoot(e) || state.created(e.key) || !wanted(e.key)) continue;
          const bool depthOne = depth(e.key) == 1;
          if (depthOne != wantDepthOne) continue;
          ordered.push_back(&e);
        }
        std::stable_sort(ordered.begin(), ordered.end(),
                         [this](const nexa::planning::PlannedEntity* a, const nexa::planning::PlannedEntity* b) {
                           return depth(a->key) < depth(b->key);
                         });
        for (const auto* e : ordered) {
          // A part whose parent has no identity yet waits for the next round of this stage: ids come back only when
          // a transaction lands, so a grandchild can never be created in the same transaction as its parent.
          auto parent = state.ids.find(e->parent_key);
          if (parent == state.ids.end()) continue;
          const Id parentId = parent->second;
          ChangeOp op = nexa::transactions::ops::addEntityWith(e->name, e->semantic_type, parentId, initialComponents(*e));
          op.transform = placementOf(e->components);
          changes.ops.push_back(std::move(op));
          creating.push_back(e->key);
        }
        break;   // links are written after this stage's parts have identity, in runNext
      }

      case Stage::Geometry:
      case Stage::Materials: {
        const char* type = stage == Stage::Geometry ? "geometry" : "material";
        for (const auto& e : plan_.entities) {
          if (!wanted(e.key)) continue;
          auto it = state.ids.find(e.key);
          if (it == state.ids.end()) continue;
          const Json* props = componentOf(e, type);
          // A thing that holds other things and has no shape of its own is a container. Its coarse stand-in existed
          // only so there was something to see immediately; once its contents exist the stand-in hides them, so it
          // is retired here. Without this the first thing anyone sees of a finished world is a solid block.
          if (stage == Stage::Geometry && !props && hasPlannedChildren(e.key) && anyChildCreated(e.key, state)) {
            changes.ops.push_back(nexa::transactions::ops::removeComponentByType(it->second, "geometry"));
            out.updated++;
            continue;
          }
          if (!props) continue;
          // every entity was given a coarse geometry when it was created, so geometry refines and material is new
          applyComponent(type, it->second, *props, stage == Stage::Geometry, changes, out);
        }
        break;
      }

      case Stage::Constraints:
        if (plan_.constraints.is_array())
          for (const Json& c : plan_.constraints) {
            if (!c.is_object() || !wanted(c.value("entity_key", std::string{}))) continue;
            auto it = state.ids.find(c.value("entity_key", std::string{}));
            if (it == state.ids.end()) continue;
            nexa::world::Constraint k;
            k.type = nexa::world::constraintTypeFromName(c.value("type", std::string("Range")));
            k.entity_a = it->second;
            k.path_a = c.value("path", std::string{});
            if (c.contains("min")) k.min = c.at("min").get<double>();
            if (c.contains("max")) k.max = c.at("max").get<double>();
            if (c.contains("fixed")) k.fixed = c.at("fixed").get<double>();
            k.message = c.value("message", std::string{});
            if (k.path_a.empty()) continue;
            // A limit on a value that does not exist yet is a violation the moment it is added, which would reject
            // the whole stage. So the value it names is brought into existence first, at its planned starting value.
            if (k.path_a.rfind("state.", 0) == 0) {
              const std::string var = k.path_a.substr(6);
              const std::string statePath = "state." + var;
              if (!edits_.isProtected(it->second, statePath))
                changes.ops.push_back(nexa::transactions::ops::setState(it->second, var, initialFor(c.value("entity_key", std::string{}), var)));
            }
            changes.ops.push_back(nexa::transactions::ops::addConstraint(k));
          }
        if (plan_.dependencies.is_array())
          for (const Json& r : plan_.dependencies) {
            if (!r.is_object() || !(wanted(r.value("source_key", std::string{})) || wanted(r.value("dependent_key", std::string{})))) continue;
            auto src = state.ids.find(r.value("source_key", std::string{}));
            auto dep = state.ids.find(r.value("dependent_key", std::string{}));
            if (src == state.ids.end() || dep == state.ids.end()) continue;
            nexa::world::DependencyRule rule;
            rule.source_entity = src->second; rule.source_path = r.value("source_path", std::string{});
            rule.dependent_entity = dep->second; rule.dependent_path = r.value("dependent_path", std::string{});
            rule.factor = r.value("factor", 1.0); rule.offset = r.value("offset", 0.0);
            if (rule.source_path.empty() || rule.dependent_path.empty()) continue;
            changes.ops.push_back(nexa::transactions::ops::addDependency(rule));
            out.updated++;
          }
        break;

      case Stage::Behaviour:
        if (plan_.behaviours.is_array())
          for (const Json& b : plan_.behaviours) {
            if (!b.is_object() || !wanted(b.value("target_key", std::string{}))) continue;
            auto it = state.ids.find(b.value("target_key", std::string{}));
            if (it == state.ids.end()) continue;
            const std::string var = b.value("state_var", std::string{});
            if (var.empty()) continue;
            std::map<std::string, double> params;
            if (b.contains("params") && b.at("params").is_object())
              for (auto p = b.at("params").begin(); p != b.at("params").end(); ++p)
                if (p.value().is_number()) params[p.key()] = p.value().get<double>();
            changes.ops.push_back(nexa::transactions::ops::addBehaviour(
                it->second, nexa::world::behaviourTypeFromName(b.value("type", std::string("Rotate"))), var, params));
          }
        break;

      case Stage::TimeModel:
        // named states and the span of time they occupy, so the thing can be inspected at the moments that matter
        // (a restricted build - a regeneration - leaves the span and the states of the whole thing as they are)
        if (plan_.timeline.is_object()) {
          const double duration = plan_.timeline.value("duration_s", 0.0);
          if (duration > 0.0 && !restricted_) changes.ops.push_back(nexa::transactions::ops::setTimelineDuration(duration));
          if (plan_.timeline.contains("states") && plan_.timeline.at("states").is_array())
            for (const Json& s : plan_.timeline.at("states")) {
              if (!s.is_object() || !s.contains("name") || (restricted_ && !wanted(s.value("target_key", std::string{})))) continue;
              Id target = kNoId;
              if (s.contains("target_key")) {
                auto it = state.ids.find(s.at("target_key").get<std::string>());
                if (it != state.ids.end()) target = it->second;
              }
              changes.ops.push_back(nexa::transactions::ops::addNamedState(s.value("t", 0.0), s.at("name").get<std::string>(), target));
              out.updated++;
            }
          // keyframes: [{"target_key","t","var","value"}], the values a part's state passes through over time
          if (plan_.timeline.contains("keys") && plan_.timeline.at("keys").is_array())
            for (const Json& k : plan_.timeline.at("keys")) {
              if (!k.is_object() || !k.contains("target_key") || !k.contains("var") || !wanted(k.at("target_key").get<std::string>())) continue;
              auto it = state.ids.find(k.at("target_key").get<std::string>());
              if (it == state.ids.end()) continue;
              const std::string var = k.at("var").get<std::string>();
              if (edits_.isProtected(it->second, "state." + var)) { out.protected_skipped++; continue; }
              changes.ops.push_back(nexa::transactions::ops::addKeyframe(it->second, k.value("t", 0.0), var,
                                                                          plainToProperty(k.contains("value") ? k.at("value") : Json(0.0))));
              out.updated++;
            }
        }
        // the variables behaviour drives, with their starting values, so the world has a state at t = 0
        if (plan_.behaviours.is_array())
          for (const Json& b : plan_.behaviours) {
            if (!b.is_object() || !wanted(b.value("target_key", std::string{}))) continue;
            auto it = state.ids.find(b.value("target_key", std::string{}));
            if (it == state.ids.end()) continue;
            const std::string var = b.value("state_var", std::string{});
            if (var.empty()) continue;
            const std::string path = "state." + var;
            if (edits_.isProtected(it->second, path)) { out.protected_skipped++; continue; }
            changes.ops.push_back(nexa::transactions::ops::setState(it->second, var, b.value("initial", 0.0)));
            out.updated++;
          }
        break;

      case Stage::Detail:
        for (const auto& e : plan_.entities) {
          if (!wanted(e.key)) continue;
          auto it = state.ids.find(e.key);
          if (it == state.ids.end()) continue;
          const Json* props = componentOf(e, "detail");
          if (!props) continue;
          applyComponent("detail", it->second, *props, false, changes, out);
        }
        break;
    }
  }

  const CreationPlan& plan_;
  IWorldSink& sink_;
  const UserEdits& edits_;
  std::set<std::string> only_;   // see restrictTo
  bool restricted_ = false;
};

// ---------------------------------------------------------------------------------------------------------------
// N8: a change reaches the world as the difference between plans (N8-ENGINEERING-PLAN-2026-10-03, step 1).
//
// `state` is the synthesis state of a world built from `before` (its plan keys bound to entity ids). Afterwards it is
// the state of that world as if built from `after`: the pieces both plans share are the same entities (the selection,
// the camera and "only this" stay by themselves), changed ones were changed in place, removed ones removed, added ones
// created through the synthesiser's own stages. Every transaction applied is listed, so the whole change can be undone
// as one through the kernel's log - which restores ids and content exactly. Nothing here reads the world except to
// tell a component to change from one to add, and it runs wherever the sink does (the game thread in the Studio).
// ---------------------------------------------------------------------------------------------------------------
struct RegenerationOutcome {
  PlanDiff diff;
  bool ok = true;
  std::string error_code, detail;
  std::vector<std::uint64_t> transactions;   // every transaction this regeneration applied, in order
  std::size_t created = 0, updated = 0, removed = 0;
};

inline RegenerationOutcome regenerate(const CreationPlan& before, const CreationPlan& after, SynthesisState& state, IWorldSink& sink, const UserEdits& edits) {
  RegenerationOutcome out;
  out.diff = diffPlans(before, after);
  // a sink that remembers every transaction it applies, so the change is one thing to the log
  struct Recording final : IWorldSink {
    IWorldSink& inner; std::vector<std::uint64_t>& txs;
    Recording(IWorldSink& i, std::vector<std::uint64_t>& t) : inner(i), txs(t) {}
    nexa::foundation::Result<AppliedChange> submit(const WorldChangeSet& cs) override { auto r = inner.submit(cs); if (r.ok()) txs.push_back(r.value().transaction_number); return r; }
    const nexa::world::World* view() const override { return inner.view(); }
  } rec(sink, out.transactions);
  auto fail = [&](const std::string& code, const std::string& detail) { out.ok = false; out.error_code = code; out.detail = detail; return out; };

  // 1. what the new plan no longer has: the topmost removed pieces go (a removed parent takes what is under it), and the
  //    state forgets every removed key and every link that named one
  const std::set<std::string> removedKeys(out.diff.removed.begin(), out.diff.removed.end());
  if (!removedKeys.empty()) {
    std::map<std::string, std::string> parentOf; for (const auto& e : before.entities) parentOf[e.key] = e.parent_key;
    std::map<std::string, std::string> parentAfter; for (const auto& e : after.entities) parentAfter[e.key] = e.parent_key;
    WorldChangeSet cs; cs.description = "regeneration: pieces no longer planned";
    // A piece the new plan keeps whose old parent goes is moved out first - under its new parent when that already stands,
    // else to the top until step 4 puts it there - so removing the old parent does not take it along (2026-10-24: "remove
    // first floor" after "add 4 windows" kept window copies that had stood in the first floor's walls; removing those walls
    // removed them, and the change failed "TARGET_NOT_FOUND reparent")
    for (const auto& e : before.entities) {
      if (removedKeys.count(e.key) || !removedKeys.count(e.parent_key)) continue;
      const auto kept = state.ids.find(e.key);
      if (kept == state.ids.end()) continue;
      const auto np = parentAfter.find(e.key);
      const std::string newParent = np == parentAfter.end() ? std::string() : np->second;
      const auto standing = (!newParent.empty() && !removedKeys.count(newParent)) ? state.ids.find(newParent) : state.ids.end();
      cs.ops.push_back(nexa::transactions::ops::reparent(kept->second, standing != state.ids.end() ? standing->second : nexa::foundation::kNoId));
    }
    for (const auto& key : out.diff.removed) {
      const auto it = state.ids.find(key);
      if (it == state.ids.end() || removedKeys.count(parentOf[key])) continue;
      cs.ops.push_back(nexa::transactions::ops::removeEntity(it->second));
    }
    if (!cs.ops.empty()) { auto r = rec.submit(cs); if (!r.ok()) return fail(r.error().code, r.error().detail); out.removed += r.value().removed_entities.size(); }
    for (const auto& key : out.diff.removed) state.ids.erase(key);
    for (auto it = state.relations_done.begin(); it != state.relations_done.end();) {
      const std::string& tag = *it;   // "source|type|target"
      const std::string source = tag.substr(0, tag.find('|')), target = tag.substr(tag.rfind('|') + 1);
      if (removedKeys.count(source) || removedKeys.count(target)) it = state.relations_done.erase(it); else ++it;
    }
    auto& made = state.progress.created_keys;
    made.erase(std::remove_if(made.begin(), made.end(), [&](const std::string& k) { return removedKeys.count(k) != 0; }), made.end());
  }

  // 2. the pieces both plans have that changed: changed in place
  Synthesiser synth(after, rec, edits);
  std::vector<std::string> deferred;
  {
    WorldChangeSet cs; cs.description = "regeneration: pieces that changed"; StageOutcome so;
    synth.applyChanges(state, out.diff, cs, so, deferred);
    // N9: the span of the build follows the new plan (a restricted build leaves it otherwise)
    if (after.timeline.is_object() && before.timeline.is_object() && after.timeline.value("duration_s", 0.0) > 0.0
        && std::fabs(after.timeline.value("duration_s", 0.0) - before.timeline.value("duration_s", 0.0)) > 1e-9) {
      // a shorter build (its last stages taken away, 2026-10-19 "remove the walls"): the names of stages past its new end
      // go first, or the span could not shrink ("the duration would cut off content already placed in time")
      const double end = after.timeline.value("duration_s", 0.0);
      if (end < before.timeline.value("duration_s", 0.0)) cs.ops.push_back(nexa::transactions::ops::removeEventsAfter(end, "state"));
      cs.ops.push_back(nexa::transactions::ops::setTimelineDuration(end));
    }
    if (!cs.ops.empty()) { auto r = rec.submit(cs); if (!r.ok()) return fail(r.error().code, r.error().detail); out.updated += cs.ops.size(); }
  }

  // 3. the pieces the new plan adds, through the stages a fresh build uses, restricted to them (the link step also
  //    writes every planned relation not yet written, between new and old pieces alike)
  {
    synth.restrictTo(std::set<std::string>(out.diff.added.begin(), out.diff.added.end()));
    state.next_stage = 0;
    for (const auto& o : synth.runAll(state)) {
      if (!o.ok) return fail(o.error_code, o.detail);
      out.created += o.created; out.updated += o.updated;
    }
  }

  // 4. a changed piece whose new parent exists only now
  if (!deferred.empty()) {
    WorldChangeSet cs; cs.description = "regeneration: pieces moved under a new parent";
    for (const auto& key : deferred) {
      const nexa::planning::PlannedEntity* e = nullptr; for (const auto& p : after.entities) if (p.key == key) { e = &p; break; }
      const auto id = state.ids.find(key); const auto parent = e ? state.ids.find(e->parent_key) : state.ids.end();
      if (e && id != state.ids.end() && parent != state.ids.end()) cs.ops.push_back(nexa::transactions::ops::reparent(id->second, parent->second));
    }
    if (!cs.ops.empty()) { auto r = rec.submit(cs); if (!r.ok()) return fail(r.error().code, r.error().detail); out.updated += cs.ops.size(); }
  }

  // 5. planned links the new plan no longer has, between pieces that both plans keep
  if (out.diff.relations_changed && sink.view()) {
    std::set<std::string> keep; for (const auto& r : after.relations) keep.insert(r.source_key + "|" + r.type + "|" + r.target_key);
    const nexa::world::World& w = *sink.view();
    WorldChangeSet cs; cs.description = "regeneration: links no longer planned";
    for (auto it = state.relations_done.begin(); it != state.relations_done.end();) {
      if (keep.count(*it)) { ++it; continue; }
      const std::string source = it->substr(0, it->find('|')), target = it->substr(it->rfind('|') + 1);
      const auto a = state.ids.find(source), b = state.ids.find(target);
      if (a != state.ids.end() && b != state.ids.end())
        for (const auto& [rid, rel] : w.relations()) if (rel.type == nexa::world::RelationType::Custom && rel.from == a->second && rel.to == b->second) cs.ops.push_back(nexa::transactions::ops::removeRelation(rid));
      it = state.relations_done.erase(it);
    }
    if (!cs.ops.empty()) { auto r = rec.submit(cs); if (!r.ok()) return fail(r.error().code, r.error().detail); out.updated += cs.ops.size(); }
  }
  return out;
}

}  // namespace nexa::creation
