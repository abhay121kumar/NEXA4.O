// nexa::world — the universal 4D world model (data, validation, frames, numeric paths, canonical serialization,
// snapshots, migration on load, record fragments for O(touched) transactions). Logic that USES the world
// (behaviour evaluation, constraint evaluation, transactions, runtime) lives in its own module; the world depends
// only on foundation.
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "nexa/foundation/ids.hpp"
#include "nexa/foundation/properties.hpp"
#include "nexa/foundation/serialization.hpp"
#include "nexa/world/behaviour_data.hpp"
#include "nexa/world/component.hpp"
#include "nexa/world/constraint_data.hpp"
#include "nexa/world/dependency_data.hpp"
#include "nexa/world/entity.hpp"
#include "nexa/world/migration.hpp"
#include "nexa/world/relation.hpp"

namespace nexa::world {

using foundation::IdGenerator; using foundation::Quantity; using foundation::Vec3; using foundation::Unit;
using foundation::canonicalDump; using foundation::fnv1a64; using foundation::propertyNumber;
using foundation::transformToJson; using foundation::transformFromJson; using foundation::vec3ToJson; using foundation::vec3FromJson;
using foundation::propertyToJson; using foundation::propertyFromJson; using foundation::propertyTag;

struct Problem { std::string code; std::string detail; };

class World;
struct WorldSnapshot {
  std::shared_ptr<const World> world;
  std::uint64_t content_hash = 0;
  std::uint64_t transaction_number = 0;
};

class World {
 public:
  static constexpr const char* kFormat = "nexa-world-v3";   // v3 (N3): every entity carries an origin component
  static constexpr std::uint32_t kSchemaVersion = 3;
  struct Meta { std::uint64_t transaction_number = 0; };

  explicit World(std::string name = "world") : name_(std::move(name)) {}

  const std::string& name() const { return name_; }
  Meta& meta() { return meta_; }
  const Meta& meta() const { return meta_; }
  Id peekNextId() const { return ids_.next; }
  void setNextId(Id next) { ids_.next = next; }

  // ---------------- construction
  Id addEntity(std::string name, std::string category, Id parent = kNoId) {
    Entity e; e.id = ids_.allocate(); e.name = std::move(name); e.category = std::move(category); e.parent = parent;
    if (parent != kNoId) { auto it = entities_.find(parent); if (it != entities_.end()) it->second.children.push_back(e.id); }
    Id id = e.id; entities_.emplace(id, std::move(e)); return id;
  }
  Id addComponent(Id owner, std::string type, PropertyBag props = {}, Json extra = Json::object()) {
    Component c; c.id = ids_.allocate(); c.owner = owner; c.type = std::move(type); c.props = std::move(props); c.extra = std::move(extra);
    auto it = entities_.find(owner); if (it != entities_.end()) it->second.components.push_back(c.id);
    Id id = c.id; components_.emplace(id, std::move(c)); return id;
  }
  Id addRelation(RelationType type, Id from, Id to, std::map<std::string, std::string> attrs = {}, std::string custom_type = {}) {
    Relation r; r.id = ids_.allocate(); r.type = type; r.from = from; r.to = to; r.attrs = std::move(attrs); r.custom_type = std::move(custom_type);
    Id id = r.id; relations_.emplace(id, std::move(r)); return id;
  }
  Id addBehaviour(Id target, BehaviourType type, std::string state_var, std::map<std::string, double> params) {
    Behaviour b; b.id = ids_.allocate(); b.target = target; b.type = type; b.state_var = std::move(state_var); b.params = std::move(params);
    Id id = b.id; behaviours_.emplace(id, std::move(b)); return id;
  }
  Id addConstraint(Constraint c) { c.id = ids_.allocate(); Id id = c.id; constraints_.emplace(id, std::move(c)); return id; }
  Id addDependency(DependencyRule r) { r.id = ids_.allocate(); Id id = r.id; dependencies_.emplace(id, std::move(r)); return id; }
  void addKeyframe(double t, Id target, std::string var, Property value) { timeline_.keys.push_back(Keyframe{t, target, std::move(var), std::move(value)}); }
  void addEvent(Event e) { timeline_.events.push_back(std::move(e)); }
  void setDuration(double s) { timeline_.duration_s = s; }
  void setConstraintEnabled(Id id, bool on) { auto it = constraints_.find(id); if (it != constraints_.end()) it->second.enabled = on; }
  void setBehaviourEnabled(Id id, bool on) { auto it = behaviours_.find(id); if (it != behaviours_.end()) it->second.enabled = on; }
  void setDependencyEnabled(Id id, bool on) { auto it = dependencies_.find(id); if (it != dependencies_.end()) it->second.enabled = on; }

  // ---------------- removal (cascading). Returns every id removed.
  std::vector<Id> removeEntityCascade(Id target) {
    std::vector<Id> removed;
    if (!entities_.count(target)) return removed;
    std::vector<Id> subtree = descendants(target); subtree.push_back(target);
    std::set<Id> gone(subtree.begin(), subtree.end());
    for (Id e : subtree) for (Id c : entities_[e].components) { components_.erase(c); removed.push_back(c); }
    for (auto it = relations_.begin(); it != relations_.end();) { if (gone.count(it->second.from) || gone.count(it->second.to)) { removed.push_back(it->first); it = relations_.erase(it); } else ++it; }
    for (auto it = behaviours_.begin(); it != behaviours_.end();) { if (gone.count(it->second.target)) { removed.push_back(it->first); it = behaviours_.erase(it); } else ++it; }
    for (auto it = constraints_.begin(); it != constraints_.end();) { if (gone.count(it->second.entity_a) || (it->second.entity_b != kNoId && gone.count(it->second.entity_b))) { removed.push_back(it->first); it = constraints_.erase(it); } else ++it; }
    for (auto it = dependencies_.begin(); it != dependencies_.end();) { if (gone.count(it->second.source_entity) || gone.count(it->second.dependent_entity)) { removed.push_back(it->first); it = dependencies_.erase(it); } else ++it; }
    timeline_.keys.erase(std::remove_if(timeline_.keys.begin(), timeline_.keys.end(), [&](const Keyframe& k) { return gone.count(k.target) != 0; }), timeline_.keys.end());
    timeline_.events.erase(std::remove_if(timeline_.events.begin(), timeline_.events.end(), [&](const Event& e) { return gone.count(e.target) != 0; }), timeline_.events.end());
    Id parent = entities_[target].parent;
    if (parent != kNoId) { auto pt = entities_.find(parent); if (pt != entities_.end()) { auto& ch = pt->second.children; ch.erase(std::remove(ch.begin(), ch.end(), target), ch.end()); } }
    for (Id e : subtree) { entities_.erase(e); removed.push_back(e); }
    return removed;
  }
  bool removeEntity(Id id) { return !removeEntityCascade(id).empty(); }
  bool removeComponent(Id id) {
    auto it = components_.find(id); if (it == components_.end()) return false;
    auto ot = entities_.find(it->second.owner); if (ot != entities_.end()) { auto& v = ot->second.components; v.erase(std::remove(v.begin(), v.end(), id), v.end()); }
    components_.erase(it); return true;
  }
  bool removeRelation(Id id) { return relations_.erase(id) != 0; }
  bool removeBehaviour(Id id) { return behaviours_.erase(id) != 0; }
  bool removeConstraint(Id id) { return constraints_.erase(id) != 0; }
  bool removeDependency(Id id) { return dependencies_.erase(id) != 0; }

  // raw record erasure (no cascade, no bookkeeping) — used by transactions for undo/redo of created records
  void eraseEntityRecord(Id id) { entities_.erase(id); }
  void eraseComponentRecord(Id id) { components_.erase(id); }
  void eraseRelationRecord(Id id) { relations_.erase(id); }
  void eraseBehaviourRecord(Id id) { behaviours_.erase(id); }
  void eraseConstraintRecord(Id id) { constraints_.erase(id); }
  void eraseDependencyRecord(Id id) { dependencies_.erase(id); }

  // ---------------- access
  bool hasEntity(Id id) const { return entities_.count(id) != 0; }
  bool hasComponent(Id id) const { return components_.count(id) != 0; }
  Entity& entity(Id id) { auto it = entities_.find(id); if (it == entities_.end()) throw std::out_of_range("no entity " + std::to_string(id)); return it->second; }
  const Entity& entity(Id id) const { auto it = entities_.find(id); if (it == entities_.end()) throw std::out_of_range("no entity " + std::to_string(id)); return it->second; }
  Component& component(Id id) { auto it = components_.find(id); if (it == components_.end()) throw std::out_of_range("no component " + std::to_string(id)); return it->second; }
  const Component& component(Id id) const { auto it = components_.find(id); if (it == components_.end()) throw std::out_of_range("no component " + std::to_string(id)); return it->second; }
  const std::map<Id, Entity>& entities() const { return entities_; }
  const std::map<Id, Component>& components() const { return components_; }
  const std::map<Id, Relation>& relations() const { return relations_; }
  const std::map<Id, Behaviour>& behaviours() const { return behaviours_; }
  // Behaviour is what makes the world four-dimensional, so it has to be changeable, not only addable and removable:
  // "run this engine faster" must be able to reach an existing motion. Added in Phase 8.
  Behaviour& behaviour(Id id) { auto it = behaviours_.find(id); if (it == behaviours_.end()) throw std::out_of_range("no behaviour " + std::to_string(id)); return it->second; }
  const Behaviour& behaviour(Id id) const { auto it = behaviours_.find(id); if (it == behaviours_.end()) throw std::out_of_range("no behaviour " + std::to_string(id)); return it->second; }
  bool hasBehaviour(Id id) const { return behaviours_.count(id) != 0; }
  // Keyframes and events for one target, so a change can replace a thing's future without disturbing anything else.
  std::size_t removeKeyframesFor(Id target, const std::string& var = {}) {
    const std::size_t before = timeline_.keys.size();
    timeline_.keys.erase(std::remove_if(timeline_.keys.begin(), timeline_.keys.end(),
                                        [&](const Keyframe& k) { return k.target == target && (var.empty() || k.var == var); }),
                         timeline_.keys.end());
    return before - timeline_.keys.size();
  }
  const std::map<Id, Constraint>& constraints() const { return constraints_; }
  const std::map<Id, DependencyRule>& dependencies() const { return dependencies_; }
  const Timeline& timeline() const { return timeline_; }
  Timeline& timeline() { return timeline_; }

  std::vector<Id> roots() const { std::vector<Id> r; for (auto& [id, e] : entities_) if (e.parent == kNoId) r.push_back(id); return r; }
  int depth(Id id) const {
    int d = 0; std::set<Id> seen; Id cur = id;
    while (true) {
      auto it = entities_.find(cur); if (it == entities_.end() || it->second.parent == kNoId) return d;
      if (!seen.insert(cur).second) return -1;
      cur = it->second.parent; ++d;
      if (d > static_cast<int>(entities_.size()) + 1) return -1;
    }
  }
  std::vector<Id> descendants(Id id) const {
    std::vector<Id> out; std::set<Id> seen; std::vector<Id> stack;
    auto it = entities_.find(id); if (it == entities_.end()) return out;
    for (Id c : it->second.children) stack.push_back(c);
    while (!stack.empty()) {
      Id c = stack.back(); stack.pop_back();
      if (!seen.insert(c).second) continue;
      out.push_back(c);
      auto ct = entities_.find(c); if (ct == entities_.end()) continue;
      for (Id g : ct->second.children) stack.push_back(g);
    }
    return out;
  }
  std::vector<Id> componentsOf(Id entity, const std::string& type = {}) const {
    std::vector<Id> out; auto it = entities_.find(entity); if (it == entities_.end()) return out;
    for (Id c : it->second.components) { auto ct = components_.find(c); if (ct != components_.end() && (type.empty() || ct->second.type == type)) out.push_back(c); }
    return out;
  }
  bool timelineReferences(const std::set<Id>& ids) const {
    for (auto& k : timeline_.keys) if (ids.count(k.target)) return true;
    for (auto& e : timeline_.events) if (ids.count(e.target)) return true;
    return false;
  }

  // ---------------- frames
  Transform worldTransform(Id id) const {
    std::vector<Id> chain; std::set<Id> seen; Id cur = id;
    while (cur != kNoId && entities_.count(cur) && seen.insert(cur).second) { chain.push_back(cur); cur = entities_.at(cur).parent; }
    Transform t = Transform::identity();
    for (auto it = chain.rbegin(); it != chain.rend(); ++it) t = t.compose(entities_.at(*it).local);
    return t;
  }

  // ---------------- numeric paths
  // "state.<key>" | "component:<type>.<key>" | "component.<id>.<key>" | "frame.position.x|y|z" | "frame.rotation_deg.*" | "frame.scale.*"
  std::optional<std::string> normalizePath(Id entity, const std::string& path) const {
    if (path.rfind("component:", 0) == 0) {
      auto dot = path.find('.', 10); if (dot == std::string::npos) return std::nullopt;
      std::string type = path.substr(10, dot - 10); auto cs = componentsOf(entity, type); if (cs.empty()) return std::nullopt;
      return "component." + std::to_string(cs[0]) + path.substr(dot);
    }
    return path;
  }
  // which component (if any) a normalized path addresses
  std::optional<Id> pathComponent(Id entity, const std::string& rawPath) const {
    auto np = normalizePath(entity, rawPath); if (!np || np->rfind("component.", 0) != 0) return std::nullopt;
    auto dot = np->find('.', 10); if (dot == std::string::npos) return std::nullopt;
    return static_cast<Id>(std::stoull(np->substr(10, dot - 10)));
  }
  std::optional<double> readNumber(Id entity, const std::string& rawPath) const {
    auto np = normalizePath(entity, rawPath); if (!np) return std::nullopt; const std::string& path = *np;
    auto et = entities_.find(entity); if (et == entities_.end()) return std::nullopt;
    double v = 0.0;
    if (path.rfind("state.", 0) == 0) { const Property* p = et->second.state.find(path.substr(6)); if (!p || !propertyNumber(*p, v)) return std::nullopt; return v; }
    if (path.rfind("component.", 0) == 0) {
      auto dot = path.find('.', 10); if (dot == std::string::npos) return std::nullopt;
      Id cid = std::stoull(path.substr(10, dot - 10)); auto ct = components_.find(cid); if (ct == components_.end() || ct->second.owner != entity) return std::nullopt;
      const Property* p = ct->second.props.find(path.substr(dot + 1)); if (!p || !propertyNumber(*p, v)) return std::nullopt; return v;
    }
    if (path.rfind("frame.", 0) == 0) { const double* d = frameField(et->second.local, path.substr(6)); if (!d) return std::nullopt; return *d; }
    return std::nullopt;
  }
  bool writeNumber(Id entity, const std::string& rawPath, double value) {
    auto np = normalizePath(entity, rawPath); if (!np) return false; const std::string& path = *np;
    auto et = entities_.find(entity); if (et == entities_.end()) return false;
    if (path.rfind("state.", 0) == 0) { return writeProp(et->second.state, path.substr(6), value, true); }
    if (path.rfind("component.", 0) == 0) {
      auto dot = path.find('.', 10); if (dot == std::string::npos) return false;
      Id cid = std::stoull(path.substr(10, dot - 10)); auto ct = components_.find(cid); if (ct == components_.end() || ct->second.owner != entity) return false;
      return writeProp(ct->second.props, path.substr(dot + 1), value, false);
    }
    if (path.rfind("frame.", 0) == 0) { double* d = frameField(et->second.local, path.substr(6)); if (!d) return false; *d = value; return true; }
    return false;
  }

  // ---------------- validation
  std::vector<Problem> validate(const ComponentSchemaRegistry& registry = ComponentSchemaRegistry::builtin()) const {
    std::set<Id> all;
    for (auto& [id, e] : entities_) all.insert(id);
    for (auto& [id, c] : components_) all.insert(id);
    for (auto& [id, r] : relations_) all.insert(id);
    for (auto& [id, b] : behaviours_) all.insert(id);
    for (auto& [id, c] : constraints_) all.insert(id);
    for (auto& [id, d] : dependencies_) all.insert(id);
    std::vector<Problem> out = validateSubset(all, true, registry);
    for (auto& k : timeline_.keys) {
      if (!entities_.count(k.target)) out.push_back({"KEYFRAME_DANGLING", k.var});
      if (k.t < 0.0 || k.t > timeline_.duration_s) out.push_back({"KEYFRAME_OUT_OF_RANGE", k.var});
    }
    for (auto& e : timeline_.events) if (e.target != kNoId && !entities_.count(e.target)) out.push_back({"EVENT_DANGLING", e.type});
    return out;
  }

  // validate only the given ids (each looked up in whichever store holds it); O(touched)
  std::vector<Problem> validateSubset(const std::set<Id>& ids, bool checkDependencyCycle, const ComponentSchemaRegistry& registry = ComponentSchemaRegistry::builtin()) const {
    std::vector<Problem> out;
    for (Id id : ids) {
      if (auto et = entities_.find(id); et != entities_.end()) {
        const Entity& e = et->second;
        if (e.parent != kNoId && !entities_.count(e.parent)) out.push_back({"DANGLING_PARENT", e.name});
        for (Id c : e.children) { auto ct = entities_.find(c); if (ct == entities_.end()) out.push_back({"DANGLING_CHILD", e.name}); else if (ct->second.parent != id) out.push_back({"CHILD_PARENT_MISMATCH", e.name}); }
        if (depth(id) < 0) out.push_back({"HIERARCHY_CYCLE", e.name});
        for (Id c : e.components) { auto ct = components_.find(c); if (ct == components_.end()) out.push_back({"COMPONENT_MISSING", e.name}); else if (ct->second.owner != id) out.push_back({"COMPONENT_OWNER_MISMATCH", e.name}); }
        continue;
      }
      if (auto ct = components_.find(id); ct != components_.end()) {
        const Component& c = ct->second;
        if (!entities_.count(c.owner)) out.push_back({"COMPONENT_OWNER_MISSING", c.type});
        const ComponentSchema* s = registry.find(c.type);
        if (!s) { out.push_back({"UNKNOWN_COMPONENT_TYPE", c.type}); continue; }
        for (auto& [key, tag] : s->required) { const Property* p = c.props.find(key); if (!p || propertyTag(*p) != tag) out.push_back({"COMPONENT_SCHEMA_VIOLATION", c.type + "." + key}); }
        if (c.type == "geometry") for (auto& [k, v] : c.props.items()) if (auto* q = std::get_if<Quantity>(&v)) if (!(q->value > 0.0) || !std::isfinite(q->value)) out.push_back({"GEOMETRY_NONPOSITIVE_DIM", k});
        continue;
      }
      if (auto rt = relations_.find(id); rt != relations_.end()) {
        const Relation& r = rt->second;
        if (!entities_.count(r.from) || !entities_.count(r.to)) out.push_back({"RELATION_DANGLING", std::to_string(id)});
        if (r.from == r.to) out.push_back({"RELATION_SELF", std::to_string(id)});
        continue;
      }
      if (auto bt = behaviours_.find(id); bt != behaviours_.end()) {
        const Behaviour& b = bt->second;
        if (!entities_.count(b.target)) out.push_back({"BEHAVIOUR_DANGLING", std::to_string(id)});
        if (b.state_var.empty()) out.push_back({"BEHAVIOUR_NO_STATE_VAR", std::to_string(id)});
        auto need = [&](const char* k) { if (!b.params.count(k)) out.push_back({"BEHAVIOUR_PARAM_MISSING", std::to_string(id) + "." + k}); };
        auto positive = [&](const char* k) { auto it = b.params.find(k); if (it != b.params.end() && !(it->second > 0.0)) out.push_back({"BEHAVIOUR_PARAM_NONPOSITIVE", std::to_string(id) + "." + k}); };
        switch (b.type) {
          case BehaviourType::Rotate: need("rate_deg_per_s"); break;
          case BehaviourType::Oscillate: need("amplitude"); need("period_s"); positive("period_s"); break;
          case BehaviourType::Hinge: need("min_deg"); need("max_deg"); need("period_s"); positive("period_s"); break;
          case BehaviourType::Cycle: need("phases"); need("period_s"); positive("phases"); positive("period_s"); break;
        }
        continue;
      }
      if (auto kt = constraints_.find(id); kt != constraints_.end()) {
        const Constraint& c = kt->second;
        if (!entities_.count(c.entity_a) || (c.type == ConstraintType::Equal && !entities_.count(c.entity_b))) out.push_back({"CONSTRAINT_DANGLING", std::to_string(id)});
        continue;
      }
      if (auto dt = dependencies_.find(id); dt != dependencies_.end()) {
        const DependencyRule& d = dt->second;
        if (!entities_.count(d.source_entity) || !entities_.count(d.dependent_entity)) out.push_back({"DEPENDENCY_DANGLING", std::to_string(id)});
        continue;
      }
    }
    if (checkDependencyCycle && dependencyCycle()) out.push_back({"DEPENDENCY_CYCLE", "dependency rules form a cycle"});
    return out;
  }

  bool dependencyCycle() const {
    std::map<std::string, std::vector<std::string>> adj;
    for (auto& [id, d] : dependencies_) {
      if (!d.enabled) continue;
      auto s = normalizePath(d.source_entity, d.source_path), t = normalizePath(d.dependent_entity, d.dependent_path);
      std::string sk = std::to_string(d.source_entity) + "|" + (s ? *s : d.source_path), tk = std::to_string(d.dependent_entity) + "|" + (t ? *t : d.dependent_path);
      adj[sk].push_back(tk); adj[tk];
    }
    std::map<std::string, int> color;
    std::function<bool(const std::string&)> dfs = [&](const std::string& n) {
      color[n] = 1;
      for (auto& m : adj[n]) { if (color[m] == 1) return true; if (color[m] == 0 && dfs(m)) return true; }
      color[n] = 2; return false;
    };
    for (auto& [n, _] : adj) if (color[n] == 0 && dfs(n)) return true;
    return false;
  }

  // ---------------- record (de)serialization (public: transactions build fragments from these)
  static Json entityToJson(const Entity& e) {
    Json j; j["id"] = e.id; j["name"] = e.name; j["category"] = e.category; j["parent"] = e.parent; j["children"] = e.children;
    j["local"] = transformToJson(e.local); j["components"] = e.components; j["state"] = e.state.toJson(); j["tags"] = e.tags; return j;
  }
  static Entity entityFromJson(const Json& j) {
    Entity e; e.id = j.at("id").get<Id>(); e.name = j.at("name").get<std::string>(); e.category = j.at("category").get<std::string>(); e.parent = j.at("parent").get<Id>();
    e.children = j.at("children").get<std::vector<Id>>(); e.local = transformFromJson(j.at("local")); e.components = j.value("components", std::vector<Id>{});
    e.state = PropertyBag::fromJson(j.at("state")); e.tags = j.at("tags").get<std::vector<std::string>>(); return e;
  }
  static Json componentToJson(const Component& c) {
    Json j; for (auto it = c.unknown_fields.begin(); it != c.unknown_fields.end(); ++it) j[it.key()] = it.value();
    j["id"] = c.id; j["owner"] = c.owner; j["type"] = c.type; j["schema_version"] = c.schema_version; j["props"] = c.props.toJson(); j["extra"] = c.extra; return j;
  }
  static Component componentFromJson(const Json& j) {
    Component c; c.id = j.at("id").get<Id>(); c.owner = j.at("owner").get<Id>(); c.type = j.at("type").get<std::string>(); c.schema_version = j.value("schema_version", 1u);
    c.props = PropertyBag::fromJson(j.at("props")); c.extra = j.value("extra", Json::object());
    static const std::set<std::string> known = {"id", "owner", "type", "schema_version", "props", "extra"};
    for (auto it = j.begin(); it != j.end(); ++it) if (!known.count(it.key())) c.unknown_fields[it.key()] = it.value();
    return c;
  }
  static Json relationToJson(const Relation& r) { Json j; j["id"] = r.id; j["type"] = relationTypeName(r.type); j["custom_type"] = r.custom_type; j["from"] = r.from; j["to"] = r.to; j["attrs"] = r.attrs; return j; }
  static Relation relationFromJson(const Json& j) {
    Relation r; r.id = j.at("id").get<Id>(); r.type = relationTypeFromName(j.at("type").get<std::string>()); r.custom_type = j.value("custom_type", std::string{}); r.from = j.at("from").get<Id>(); r.to = j.at("to").get<Id>();
    r.attrs = j.at("attrs").get<std::map<std::string, std::string>>(); return r;
  }
  static Json behaviourToJson(const Behaviour& b) { Json j; j["id"] = b.id; j["target"] = b.target; j["type"] = behaviourTypeName(b.type); j["state_var"] = b.state_var; j["params"] = b.params; j["enabled"] = b.enabled; return j; }
  static Behaviour behaviourFromJson(const Json& j) {
    Behaviour b; b.id = j.at("id").get<Id>(); b.target = j.at("target").get<Id>(); b.type = behaviourTypeFromName(j.at("type").get<std::string>()); b.state_var = j.at("state_var").get<std::string>();
    b.params = j.at("params").get<std::map<std::string, double>>(); b.enabled = j.at("enabled").get<bool>(); return b;
  }
  static Json constraintToJson(const Constraint& c) {
    Json j; j["id"] = c.id; j["type"] = constraintTypeName(c.type); j["entity_a"] = c.entity_a; j["path_a"] = c.path_a; j["entity_b"] = c.entity_b; j["path_b"] = c.path_b;
    j["min"] = std::isfinite(c.min) ? Json(c.min) : Json("-inf"); j["max"] = std::isfinite(c.max) ? Json(c.max) : Json("inf"); j["fixed"] = c.fixed; j["tolerance"] = c.tolerance; j["message"] = c.message; j["enabled"] = c.enabled; return j;
  }
  static Constraint constraintFromJson(const Json& j) {
    Constraint c; c.id = j.at("id").get<Id>(); c.type = constraintTypeFromName(j.at("type").get<std::string>()); c.entity_a = j.at("entity_a").get<Id>(); c.path_a = j.at("path_a").get<std::string>();
    c.entity_b = j.at("entity_b").get<Id>(); c.path_b = j.at("path_b").get<std::string>();
    c.min = j.at("min").is_string() ? -std::numeric_limits<double>::infinity() : j.at("min").get<double>(); c.max = j.at("max").is_string() ? std::numeric_limits<double>::infinity() : j.at("max").get<double>();
    c.fixed = j.at("fixed").get<double>(); c.tolerance = j.at("tolerance").get<double>(); c.message = j.at("message").get<std::string>(); c.enabled = j.at("enabled").get<bool>(); return c;
  }
  static Json dependencyToJson(const DependencyRule& d) { Json j; j["id"] = d.id; j["source_entity"] = d.source_entity; j["source_path"] = d.source_path; j["dependent_entity"] = d.dependent_entity; j["dependent_path"] = d.dependent_path; j["factor"] = d.factor; j["offset"] = d.offset; j["enabled"] = d.enabled; return j; }
  static DependencyRule dependencyFromJson(const Json& j) {
    DependencyRule d; d.id = j.at("id").get<Id>(); d.source_entity = j.at("source_entity").get<Id>(); d.source_path = j.at("source_path").get<std::string>(); d.dependent_entity = j.at("dependent_entity").get<Id>();
    d.dependent_path = j.at("dependent_path").get<std::string>(); d.factor = j.at("factor").get<double>(); d.offset = j.at("offset").get<double>(); d.enabled = j.at("enabled").get<bool>(); return d;
  }
  static Json timelineToJson(const Timeline& t) {
    Json tl; tl["duration_s"] = t.duration_s;
    Json keys = Json::array(); for (auto& k : t.keys) { Json kj; kj["t"] = k.t; kj["target"] = k.target; kj["var"] = k.var; kj["value"] = propertyToJson(k.value); keys.push_back(kj); } tl["keys"] = keys;
    Json evs = Json::array(); for (auto& e : t.events) { Json ej; ej["t"] = e.t; ej["type"] = e.type; ej["target"] = e.target; ej["payload"] = e.payload; evs.push_back(ej); } tl["events"] = evs;
    return tl;
  }
  static Timeline timelineFromJson(const Json& tl) {
    Timeline t; t.duration_s = tl.at("duration_s").get<double>();
    for (const Json& kj : tl.at("keys")) t.keys.push_back(Keyframe{kj.at("t").get<double>(), kj.at("target").get<Id>(), kj.at("var").get<std::string>(), propertyFromJson(kj.at("value"))});
    for (const Json& ej : tl.value("events", Json::array())) t.events.push_back(Event{ej.at("t").get<double>(), ej.at("type").get<std::string>(), ej.at("target").get<Id>(), ej.value("payload", Json::object())});
    return t;
  }

  // upsert a record fragment: {entities:[..], components:[..], relations:[..], behaviours:[..], constraints:[..], dependencies:[..], timeline?:{..}}
  void upsertFragment(const Json& f) {
    if (f.contains("entities")) for (const Json& ej : f.at("entities")) { Entity e = entityFromJson(ej); entities_[e.id] = std::move(e); }
    if (f.contains("components")) for (const Json& cj : f.at("components")) { Component c = componentFromJson(cj); components_[c.id] = std::move(c); }
    if (f.contains("relations")) for (const Json& rj : f.at("relations")) { Relation r = relationFromJson(rj); relations_[r.id] = std::move(r); }
    if (f.contains("behaviours")) for (const Json& bj : f.at("behaviours")) { Behaviour b = behaviourFromJson(bj); behaviours_[b.id] = std::move(b); }
    if (f.contains("constraints")) for (const Json& cj : f.at("constraints")) { Constraint c = constraintFromJson(cj); constraints_[c.id] = std::move(c); }
    if (f.contains("dependencies")) for (const Json& dj : f.at("dependencies")) { DependencyRule d = dependencyFromJson(dj); dependencies_[d.id] = std::move(d); }
    if (f.contains("timeline")) timeline_ = timelineFromJson(f.at("timeline"));
  }

  // ---------------- canonical serialization (content excludes meta)
  Json canonicalContent() const {
    Json j; j["format"] = kFormat; j["schema_version"] = kSchemaVersion; j["name"] = name_; j["next_id"] = ids_.next;
    Json ents = Json::array(); for (auto& [id, e] : entities_) ents.push_back(entityToJson(e)); j["entities"] = ents;
    Json comps = Json::array(); for (auto& [id, c] : components_) comps.push_back(componentToJson(c)); j["components"] = comps;
    Json rels = Json::array(); for (auto& [id, r] : relations_) rels.push_back(relationToJson(r)); j["relations"] = rels;
    Json behs = Json::array(); for (auto& [id, b] : behaviours_) behs.push_back(behaviourToJson(b)); j["behaviours"] = behs;
    Json cons = Json::array(); for (auto& [id, c] : constraints_) cons.push_back(constraintToJson(c)); j["constraints"] = cons;
    Json deps = Json::array(); for (auto& [id, d] : dependencies_) deps.push_back(dependencyToJson(d)); j["dependencies"] = deps;
    j["timeline"] = timelineToJson(timeline_);
    return j;
  }
  std::string canonicalDump() const { return canonicalContent().dump(); }
  std::uint64_t contentHash() const { return fnv1a64(canonicalDump()); }
  std::string entityCanonical(Id id) const {
    Json j; j["entity"] = entityToJson(entity(id)); Json comps = Json::array(); for (Id c : componentsOf(id)) comps.push_back(componentToJson(component(c))); j["components"] = comps; return j.dump();
  }
  Json toJson() const { Json j = canonicalContent(); j["meta"] = Json{{"transaction_number", meta_.transaction_number}}; return j; }
  std::string dump() const { return toJson().dump(1); }

  static World fromJson(const Json& doc) { World w; w.loadContent(migration::migrateToCurrent(doc)); return w; }
  static World fromString(const std::string& text) { return fromJson(Json::parse(text)); }

  void loadContent(const Json& j) {
    if (j.at("format").get<std::string>() != kFormat) throw std::invalid_argument("expected " + std::string(kFormat));
    name_ = j.at("name").get<std::string>(); ids_.next = j.at("next_id").get<Id>();
    entities_.clear(); components_.clear(); relations_.clear(); behaviours_.clear(); constraints_.clear(); dependencies_.clear(); timeline_ = Timeline{};
    for (const Json& ej : j.at("entities")) { Entity e = entityFromJson(ej); entities_.emplace(e.id, std::move(e)); }
    for (const Json& cj : j.at("components")) { Component c = componentFromJson(cj); components_.emplace(c.id, std::move(c)); }
    for (const Json& rj : j.at("relations")) { Relation r = relationFromJson(rj); relations_.emplace(r.id, std::move(r)); }
    for (const Json& bj : j.at("behaviours")) { Behaviour b = behaviourFromJson(bj); behaviours_.emplace(b.id, std::move(b)); }
    for (const Json& cj : j.value("constraints", Json::array())) { Constraint c = constraintFromJson(cj); constraints_.emplace(c.id, std::move(c)); }
    for (const Json& dj : j.value("dependencies", Json::array())) { DependencyRule d = dependencyFromJson(dj); dependencies_.emplace(d.id, std::move(d)); }
    timeline_ = timelineFromJson(j.at("timeline"));
    if (j.contains("meta")) meta_.transaction_number = j.at("meta").value("transaction_number", std::uint64_t{0});
  }

  WorldSnapshot snapshot() const { WorldSnapshot s; s.world = std::make_shared<const World>(*this); s.content_hash = contentHash(); s.transaction_number = meta_.transaction_number; return s; }

 private:
  static double* frameField(Transform& t, const std::string& f) {
    Vec3* v = nullptr; std::string comp;
    if (f.rfind("position.", 0) == 0) { v = &t.position; comp = f.substr(9); } else if (f.rfind("rotation_deg.", 0) == 0) { v = &t.rotation_deg; comp = f.substr(13); } else if (f.rfind("scale.", 0) == 0) { v = &t.scale; comp = f.substr(6); }
    if (!v) return nullptr;
    if (comp == "x") return &v->x;
    if (comp == "y") return &v->y;
    if (comp == "z") return &v->z;
    return nullptr;
  }
  static const double* frameField(const Transform& t, const std::string& f) { return frameField(const_cast<Transform&>(t), f); }
  static bool writeProp(PropertyBag& bag, const std::string& key, double value, bool createIfMissing) {
    Property* p = bag.find(key);
    if (!p) { if (!createIfMissing) return false; bag.set(key, value); return true; }
    if (auto* d = std::get_if<double>(p)) { *d = value; return true; }
    if (auto* i = std::get_if<std::int64_t>(p)) { *i = static_cast<std::int64_t>(std::llround(value)); return true; }
    if (auto* q = std::get_if<Quantity>(p)) { q->value = value; return true; }
    return false;
  }

  std::string name_;
  Meta meta_;
  IdGenerator ids_;
  std::map<Id, Entity> entities_;
  std::map<Id, Component> components_;
  std::map<Id, Relation> relations_;
  std::map<Id, Behaviour> behaviours_;
  std::map<Id, Constraint> constraints_;
  std::map<Id, DependencyRule> dependencies_;
  Timeline timeline_;
};

}  // namespace nexa::world
