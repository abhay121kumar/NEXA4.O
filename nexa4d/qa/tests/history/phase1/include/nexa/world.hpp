// NexaWorld - Universal 4D world representation (Phase 1).
//
// One representation for any physical subject. It is internal: not CAD, not shown to the user.
// It holds the seven layers of the 4D definition:
//   geometry + semantic parts + relationships + behaviour + state + time + transformation
//
// Vocabulary mapping (plan -> code):
//   entity        Entity            any identifiable thing
//   component     Entity with parent   a part inside another entity
//   assembly      Entity with children a thing made of parts (the root is the whole)
//   relationship  Relation          spatial or functional link between two entities
//   geometry      Geometry          primitive/mesh/procedural description with dimensions in metres
//   material      Material          appearance and density
//   behaviour     Behaviour         how a state variable evolves with time
//   state         State             named variables per entity
//   timeline      Timeline          duration plus keyframes (state changes at a time)
//   transformation Transformation   a versioned edit with its affected set, undo/redo exact
//
// This header is DOMAIN-FREE by rule: it contains no category or subject words. A source scan in the
// proof suite enforces that; the suite's own fixture file is the scan's negative control.
// Header-only. C++20. Serialization via nlohmann/json (third_party/json.hpp).

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "json.hpp"

namespace nexa::world {

using Id = std::uint64_t;
inline constexpr Id kNoId = 0;
using Json = nlohmann::json;

// ------------------------------------------------------------------ basic value types
struct Vec3 {
  double x = 0.0, y = 0.0, z = 0.0;
  bool operator==(const Vec3&) const = default;
};

struct Transform {
  Vec3 position{};
  Vec3 rotation_deg{};
  Vec3 scale{1.0, 1.0, 1.0};
  bool operator==(const Transform&) const = default;
};

using Value = std::variant<bool, std::int64_t, double, std::string>;

// ------------------------------------------------------------------ geometry
enum class GeometryType { None, Box, Cylinder, Sphere, Capsule, Torus, Plane, MeshRef, Procedural };

struct Geometry {
  GeometryType type = GeometryType::None;
  std::map<std::string, double> dims;   // metres; keys depend on type (x,y,z | radius,height | radius | major_radius,minor_radius ...)
  std::string ref;                      // mesh asset id or procedure id for MeshRef / Procedural
  Transform local{};                    // placement relative to the parent entity

  static Geometry box(double x, double y, double z) { Geometry g; g.type = GeometryType::Box; g.dims = {{"x", x}, {"y", y}, {"z", z}}; return g; }
  static Geometry cylinder(double radius, double height) { Geometry g; g.type = GeometryType::Cylinder; g.dims = {{"radius", radius}, {"height", height}}; return g; }
  static Geometry sphere(double radius) { Geometry g; g.type = GeometryType::Sphere; g.dims = {{"radius", radius}}; return g; }
  static Geometry capsule(double radius, double height) { Geometry g; g.type = GeometryType::Capsule; g.dims = {{"radius", radius}, {"height", height}}; return g; }
  static Geometry torus(double major_radius, double minor_radius) { Geometry g; g.type = GeometryType::Torus; g.dims = {{"major_radius", major_radius}, {"minor_radius", minor_radius}}; return g; }
  static Geometry plane(double x, double y) { Geometry g; g.type = GeometryType::Plane; g.dims = {{"x", x}, {"y", y}}; return g; }
  static Geometry meshRef(std::string asset, double scale = 1.0) { Geometry g; g.type = GeometryType::MeshRef; g.ref = std::move(asset); g.dims = {{"scale", scale}}; return g; }
};

// ------------------------------------------------------------------ material
struct Material {
  std::string name;
  double r = 0.8, g = 0.8, b = 0.8;
  double roughness = 0.5, metallic = 0.0;
  double density_kg_m3 = 0.0;

  static Material named(std::string n, double r_, double g_, double b_, double density = 0.0, double roughness_ = 0.5, double metallic_ = 0.0) {
    Material m; m.name = std::move(n); m.r = r_; m.g = g_; m.b = b_; m.density_kg_m3 = density; m.roughness = roughness_; m.metallic = metallic_; return m;
  }
};

// ------------------------------------------------------------------ state
struct State {
  std::map<std::string, Value> vars;
};

// ------------------------------------------------------------------ relationships
enum class RelationType { PartOf, AttachedTo, Inside, Adjacent, Supports, Contains, Drives, ArticulatesAt, Custom };
enum class RelationFamily { Spatial, Functional };

inline RelationFamily familyOf(RelationType t) {
  switch (t) {
    case RelationType::PartOf: case RelationType::AttachedTo: case RelationType::Inside:
    case RelationType::Adjacent: case RelationType::Supports: case RelationType::Contains:
      return RelationFamily::Spatial;
    default:
      return RelationFamily::Functional;
  }
}

struct Relation {
  Id id = kNoId;
  RelationType type = RelationType::Custom;
  Id from = kNoId;
  Id to = kNoId;
  std::map<std::string, std::string> attrs;
};

// ------------------------------------------------------------------ behaviour (state as a function of time)
enum class BehaviourType { Rotate, Oscillate, Hinge, Cycle };
// Rotate    : params rate_deg_per_s                 -> var = fmod(rate * t, 360)
// Oscillate : params amplitude, period_s, [phase_s] -> var = amplitude * sin(2*pi*(t+phase)/period)
// Hinge     : params min_deg, max_deg, period_s     -> var = min + (max-min) * (0.5 - 0.5*cos(2*pi*t/period))
// Cycle     : params phases, period_s               -> var = int64( floor(t/period * phases) ) mod phases

struct Behaviour {
  Id id = kNoId;
  Id target = kNoId;
  BehaviourType type = BehaviourType::Rotate;
  std::string state_var;
  std::map<std::string, double> params;
  bool enabled = true;
};

// ------------------------------------------------------------------ timeline
struct Keyframe {
  double t = 0.0;
  Id target = kNoId;
  std::string var;
  Value value;
};

struct Timeline {
  double duration_s = 0.0;
  std::vector<Keyframe> keys;
};

// ------------------------------------------------------------------ entity
struct Entity {
  Id id = kNoId;
  std::string name;
  std::string category;          // free semantic label supplied by the creator of the world; the core never interprets it
  Id parent = kNoId;
  std::vector<Id> children;
  Geometry geometry;
  Material material;
  Transform transform{};
  State state;
  std::vector<std::string> tags;
};

// ------------------------------------------------------------------ transformation (versioned edit)
enum class TransformationType { SetDimension, SetStateVar, Rename, SetBehaviourParam, SetMaterialName, SetPosition, RemoveEntity };

struct Transformation {
  Id id = kNoId;
  TransformationType type = TransformationType::SetDimension;
  Id target = kNoId;
  std::string key;
  std::string description;
  std::vector<Id> affected;      // every id whose content changed or was removed
  bool ok = false;
  std::string error;
};

struct Problem {
  std::string code;
  std::string detail;
};

struct Snapshot {
  double t = 0.0;
  std::map<Id, State> states;    // base state + keyframes <= t + behaviour values at t
};

// ------------------------------------------------------------------ JSON helpers (internal)
namespace detail {

inline Json valueToJson(const Value& v) {
  Json j;
  switch (v.index()) {
    case 0: j["t"] = "bool";   j["v"] = std::get<bool>(v); break;
    case 1: j["t"] = "int";    j["v"] = std::get<std::int64_t>(v); break;
    case 2: j["t"] = "double"; j["v"] = std::get<double>(v); break;
    default: j["t"] = "string"; j["v"] = std::get<std::string>(v); break;
  }
  return j;
}
inline Value valueFromJson(const Json& j) {
  const std::string t = j.at("t").get<std::string>();
  if (t == "bool") return Value{j.at("v").get<bool>()};
  if (t == "int") return Value{j.at("v").get<std::int64_t>()};
  if (t == "double") return Value{j.at("v").get<double>()};
  return Value{j.at("v").get<std::string>()};
}
inline Json vec3ToJson(const Vec3& v) { return Json{{"x", v.x}, {"y", v.y}, {"z", v.z}}; }
inline Vec3 vec3FromJson(const Json& j) { return Vec3{j.at("x").get<double>(), j.at("y").get<double>(), j.at("z").get<double>()}; }
inline Json transformToJson(const Transform& t) { return Json{{"position", vec3ToJson(t.position)}, {"rotation_deg", vec3ToJson(t.rotation_deg)}, {"scale", vec3ToJson(t.scale)}}; }
inline Transform transformFromJson(const Json& j) { return Transform{vec3FromJson(j.at("position")), vec3FromJson(j.at("rotation_deg")), vec3FromJson(j.at("scale"))}; }

inline const char* geometryTypeName(GeometryType g) {
  switch (g) {
    case GeometryType::None: return "None"; case GeometryType::Box: return "Box"; case GeometryType::Cylinder: return "Cylinder";
    case GeometryType::Sphere: return "Sphere"; case GeometryType::Capsule: return "Capsule"; case GeometryType::Torus: return "Torus";
    case GeometryType::Plane: return "Plane"; case GeometryType::MeshRef: return "MeshRef"; default: return "Procedural";
  }
}
inline GeometryType geometryTypeFromName(const std::string& s) {
  static const std::map<std::string, GeometryType> m = {
    {"None", GeometryType::None}, {"Box", GeometryType::Box}, {"Cylinder", GeometryType::Cylinder}, {"Sphere", GeometryType::Sphere},
    {"Capsule", GeometryType::Capsule}, {"Torus", GeometryType::Torus}, {"Plane", GeometryType::Plane}, {"MeshRef", GeometryType::MeshRef},
    {"Procedural", GeometryType::Procedural}};
  auto it = m.find(s); if (it == m.end()) throw std::invalid_argument("unknown geometry type: " + s); return it->second;
}
inline const char* relationTypeName(RelationType r) {
  switch (r) {
    case RelationType::PartOf: return "PartOf"; case RelationType::AttachedTo: return "AttachedTo"; case RelationType::Inside: return "Inside";
    case RelationType::Adjacent: return "Adjacent"; case RelationType::Supports: return "Supports"; case RelationType::Contains: return "Contains";
    case RelationType::Drives: return "Drives"; case RelationType::ArticulatesAt: return "ArticulatesAt"; default: return "Custom";
  }
}
inline RelationType relationTypeFromName(const std::string& s) {
  static const std::map<std::string, RelationType> m = {
    {"PartOf", RelationType::PartOf}, {"AttachedTo", RelationType::AttachedTo}, {"Inside", RelationType::Inside}, {"Adjacent", RelationType::Adjacent},
    {"Supports", RelationType::Supports}, {"Contains", RelationType::Contains}, {"Drives", RelationType::Drives}, {"ArticulatesAt", RelationType::ArticulatesAt},
    {"Custom", RelationType::Custom}};
  auto it = m.find(s); if (it == m.end()) throw std::invalid_argument("unknown relation type: " + s); return it->second;
}
inline const char* behaviourTypeName(BehaviourType b) {
  switch (b) { case BehaviourType::Rotate: return "Rotate"; case BehaviourType::Oscillate: return "Oscillate"; case BehaviourType::Hinge: return "Hinge"; default: return "Cycle"; }
}
inline BehaviourType behaviourTypeFromName(const std::string& s) {
  static const std::map<std::string, BehaviourType> m = {{"Rotate", BehaviourType::Rotate}, {"Oscillate", BehaviourType::Oscillate}, {"Hinge", BehaviourType::Hinge}, {"Cycle", BehaviourType::Cycle}};
  auto it = m.find(s); if (it == m.end()) throw std::invalid_argument("unknown behaviour type: " + s); return it->second;
}
inline const char* transformationTypeName(TransformationType t) {
  switch (t) {
    case TransformationType::SetDimension: return "SetDimension"; case TransformationType::SetStateVar: return "SetStateVar"; case TransformationType::Rename: return "Rename";
    case TransformationType::SetBehaviourParam: return "SetBehaviourParam"; case TransformationType::SetMaterialName: return "SetMaterialName";
    case TransformationType::SetPosition: return "SetPosition"; default: return "RemoveEntity";
  }
}

constexpr double kTwoPi = 6.283185307179586476925286766559;

}  // namespace detail

// ------------------------------------------------------------------ the world
class World {
 public:
  explicit World(std::string name = "world") : name_(std::move(name)) {}

  const std::string& name() const { return name_; }

  // ---------------- construction (structure building; not versioned)
  Id addEntity(std::string name, std::string category, Id parent = kNoId) {
    Entity e; e.id = nextId_++; e.name = std::move(name); e.category = std::move(category); e.parent = parent;
    if (parent != kNoId) { auto it = entities_.find(parent); if (it != entities_.end()) it->second.children.push_back(e.id); }
    Id id = e.id; entities_.emplace(id, std::move(e)); return id;
  }
  Id addRelation(RelationType type, Id from, Id to, std::map<std::string, std::string> attrs = {}) {
    Relation r; r.id = nextId_++; r.type = type; r.from = from; r.to = to; r.attrs = std::move(attrs);
    Id id = r.id; relations_.emplace(id, std::move(r)); return id;   // dangling ids are allowed here and reported by validate()
  }
  Id addBehaviour(Id target, BehaviourType type, std::string state_var, std::map<std::string, double> params) {
    Behaviour b; b.id = nextId_++; b.target = target; b.type = type; b.state_var = std::move(state_var); b.params = std::move(params);
    Id id = b.id; behaviours_.emplace(id, std::move(b)); return id;
  }
  void setBehaviourEnabled(Id behaviour, bool enabled) { auto it = behaviours_.find(behaviour); if (it != behaviours_.end()) it->second.enabled = enabled; }
  void setDuration(double seconds) { timeline_.duration_s = seconds; }
  void addKeyframe(double t, Id target, std::string var, Value value) { timeline_.keys.push_back(Keyframe{t, target, std::move(var), std::move(value)}); }
  void clearKeyframes() { timeline_.keys.clear(); }

  // ---------------- access
  bool hasEntity(Id id) const { return entities_.count(id) != 0; }
  Entity& entity(Id id) { auto it = entities_.find(id); if (it == entities_.end()) throw std::out_of_range("no entity " + std::to_string(id)); return it->second; }
  const Entity& entity(Id id) const { auto it = entities_.find(id); if (it == entities_.end()) throw std::out_of_range("no entity " + std::to_string(id)); return it->second; }
  const std::map<Id, Entity>& entities() const { return entities_; }
  const std::map<Id, Relation>& relations() const { return relations_; }
  const std::map<Id, Behaviour>& behaviours() const { return behaviours_; }
  const Timeline& timeline() const { return timeline_; }

  std::vector<Id> roots() const { std::vector<Id> r; for (auto& [id, e] : entities_) if (e.parent == kNoId) r.push_back(id); return r; }

  // depth from the root along parent links; guarded against cycles (returns -1 if a cycle is met)
  int depth(Id id) const {
    int d = 0; std::set<Id> seen; Id cur = id;
    while (true) {
      auto it = entities_.find(cur); if (it == entities_.end()) return d;
      if (it->second.parent == kNoId) return d;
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

  // ---------------- time: state at t = base state, then keyframes <= t in time order, then behaviours
  Snapshot stateAt(double t) const {
    Snapshot s; s.t = t;
    for (auto& [id, e] : entities_) s.states[id] = e.state;
    std::vector<const Keyframe*> keys; for (auto& k : timeline_.keys) if (k.t <= t) keys.push_back(&k);
    std::stable_sort(keys.begin(), keys.end(), [](const Keyframe* a, const Keyframe* b) { return a->t < b->t; });
    for (const Keyframe* k : keys) s.states[k->target].vars[k->var] = k->value;
    for (auto& [id, b] : behaviours_) {
      if (!b.enabled) continue;
      auto p = [&](const char* k, double dflt) { auto it = b.params.find(k); return it == b.params.end() ? dflt : it->second; };
      Value v;
      switch (b.type) {
        case BehaviourType::Rotate: { double rate = p("rate_deg_per_s", 0.0); v = std::fmod(rate * t, 360.0); break; }
        case BehaviourType::Oscillate: { double a = p("amplitude", 0.0), per = p("period_s", 1.0), ph = p("phase_s", 0.0); v = (per > 0.0) ? a * std::sin(detail::kTwoPi * (t + ph) / per) : 0.0; break; }
        case BehaviourType::Hinge: { double lo = p("min_deg", 0.0), hi = p("max_deg", 0.0), per = p("period_s", 1.0); v = (per > 0.0) ? lo + (hi - lo) * (0.5 - 0.5 * std::cos(detail::kTwoPi * t / per)) : lo; break; }
        case BehaviourType::Cycle: { double phases = p("phases", 1.0), per = p("period_s", 1.0); std::int64_t n = static_cast<std::int64_t>(std::max(1.0, phases)); std::int64_t k = (per > 0.0) ? static_cast<std::int64_t>(std::floor(t / per * static_cast<double>(n))) : 0; v = static_cast<std::int64_t>(((k % n) + n) % n); break; }
      }
      s.states[b.target].vars[b.state_var] = v;
    }
    return s;
  }

  // ---------------- validation
  std::vector<Problem> validate() const {
    std::vector<Problem> out;
    for (auto& [id, e] : entities_) {
      if (e.parent != kNoId && !entities_.count(e.parent)) out.push_back({"DANGLING_PARENT", e.name});
      for (Id c : e.children) {
        auto ct = entities_.find(c);
        if (ct == entities_.end()) out.push_back({"DANGLING_CHILD", e.name + "->" + std::to_string(c)});
        else if (ct->second.parent != id) out.push_back({"CHILD_PARENT_MISMATCH", e.name + "->" + ct->second.name});
      }
      if (depth(id) < 0) out.push_back({"HIERARCHY_CYCLE", e.name});
      for (auto& [k, v] : e.geometry.dims) if (!(v > 0.0) || !std::isfinite(v)) out.push_back({"GEOMETRY_NONPOSITIVE_DIM", e.name + "." + k});
      if (e.geometry.type == GeometryType::MeshRef && e.geometry.ref.empty()) out.push_back({"GEOMETRY_MISSING_REF", e.name});
    }
    for (auto& [id, r] : relations_) {
      if (!entities_.count(r.from) || !entities_.count(r.to)) out.push_back({"RELATION_DANGLING", std::to_string(id)});
      if (r.from == r.to) out.push_back({"RELATION_SELF", std::to_string(id)});
    }
    for (auto& [id, b] : behaviours_) {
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
    }
    for (auto& k : timeline_.keys) {
      if (!entities_.count(k.target)) out.push_back({"KEYFRAME_DANGLING", k.var});
      if (k.t < 0.0 || k.t > timeline_.duration_s) out.push_back({"KEYFRAME_OUT_OF_RANGE", k.var});
    }
    return out;
  }

  // ---------------- serialization (content only; versions are not content)
  std::string toJson() const { return contentJson().dump(1); }
  std::string entityJson(Id id) const { return entityToJson(entity(id)).dump(1); }
  static World fromJson(const std::string& text) { World w; w.loadContent(Json::parse(text)); return w; }

  // ---------------- transformations (versioned; undo/redo byte-exact)
  Transformation apply(TransformationType type, Id target, std::string key, Value value, std::string description = {}) {
    Transformation tr; tr.type = type; tr.target = target; tr.key = key; tr.description = std::move(description);
    std::string before = toJson();
    try {
      switch (type) {
        case TransformationType::SetDimension: {
          Entity& e = entity(target); double d = std::get<double>(value);
          if (!e.geometry.dims.count(key)) throw std::invalid_argument("no dimension " + key);
          e.geometry.dims[key] = d; tr.affected = {target}; break;
        }
        case TransformationType::SetStateVar: { Entity& e = entity(target); e.state.vars[key] = value; tr.affected = {target}; break; }
        case TransformationType::Rename: { Entity& e = entity(target); e.name = std::get<std::string>(value); tr.affected = {target}; break; }
        case TransformationType::SetMaterialName: { Entity& e = entity(target); e.material.name = std::get<std::string>(value); tr.affected = {target}; break; }
        case TransformationType::SetPosition: {
          Entity& e = entity(target); double d = std::get<double>(value);
          if (key == "x") e.transform.position.x = d; else if (key == "y") e.transform.position.y = d; else if (key == "z") e.transform.position.z = d;
          else throw std::invalid_argument("position key must be x, y or z");
          tr.affected = {target}; break;
        }
        case TransformationType::SetBehaviourParam: {
          auto it = behaviours_.find(target); if (it == behaviours_.end()) throw std::out_of_range("no behaviour");
          it->second.params[key] = std::get<double>(value); tr.affected = {target, it->second.target}; break;
        }
        case TransformationType::RemoveEntity: throw std::invalid_argument("use removeEntity()");
      }
    } catch (const std::exception& ex) {
      tr.ok = false; tr.error = ex.what(); return tr;   // nothing changed, no version recorded
    }
    tr.ok = true; tr.id = nextId_++;
    recordVersion(tr, before);
    return tr;
  }

  Transformation removeEntity(Id target, std::string description = {}) {
    Transformation tr; tr.type = TransformationType::RemoveEntity; tr.target = target; tr.description = std::move(description);
    if (!entities_.count(target)) { tr.error = "no entity"; return tr; }
    std::string before = toJson();
    std::vector<Id> subtree = descendants(target); subtree.push_back(target);
    std::set<Id> gone(subtree.begin(), subtree.end());
    for (Id id : subtree) tr.affected.push_back(id);
    for (auto it = relations_.begin(); it != relations_.end();) {
      if (gone.count(it->second.from) || gone.count(it->second.to)) { tr.affected.push_back(it->first); it = relations_.erase(it); } else ++it;
    }
    for (auto it = behaviours_.begin(); it != behaviours_.end();) {
      if (gone.count(it->second.target)) { tr.affected.push_back(it->first); it = behaviours_.erase(it); } else ++it;
    }
    timeline_.keys.erase(std::remove_if(timeline_.keys.begin(), timeline_.keys.end(), [&](const Keyframe& k) { return gone.count(k.target) != 0; }), timeline_.keys.end());
    Id parent = entities_[target].parent;
    if (parent != kNoId) { auto pt = entities_.find(parent); if (pt != entities_.end()) { auto& ch = pt->second.children; ch.erase(std::remove(ch.begin(), ch.end(), target), ch.end()); } }
    for (Id id : subtree) entities_.erase(id);
    tr.ok = true; tr.id = nextId_++;
    recordVersion(tr, before);
    return tr;
  }

  bool undo() {
    if (versions_.empty()) return false;
    Version v = versions_.back(); versions_.pop_back();
    loadContent(Json::parse(v.snapshot_before));
    redo_.push_back(std::move(v));
    return true;
  }
  bool redo() {
    if (redo_.empty()) return false;
    Version v = redo_.back(); redo_.pop_back();
    loadContent(Json::parse(v.snapshot_after));
    versions_.push_back(std::move(v));
    return true;
  }
  std::size_t versionCount() const { return versions_.size(); }
  std::size_t redoCount() const { return redo_.size(); }

  struct Version { std::uint64_t number = 0; Transformation op; std::string snapshot_before; std::string snapshot_after; };
  const std::vector<Version>& versions() const { return versions_; }

 private:
  void recordVersion(const Transformation& tr, std::string before) {
    Version v; v.number = versions_.size() + 1; v.op = tr; v.snapshot_before = std::move(before); v.snapshot_after = toJson();
    versions_.push_back(std::move(v)); redo_.clear();
  }

  static Json entityToJson(const Entity& e) {
    Json j;
    j["id"] = e.id; j["name"] = e.name; j["category"] = e.category; j["parent"] = e.parent; j["children"] = e.children;
    Json g; g["type"] = detail::geometryTypeName(e.geometry.type); g["dims"] = e.geometry.dims; g["ref"] = e.geometry.ref; g["local"] = detail::transformToJson(e.geometry.local);
    j["geometry"] = g;
    Json m; m["name"] = e.material.name; m["r"] = e.material.r; m["g"] = e.material.g; m["b"] = e.material.b; m["roughness"] = e.material.roughness; m["metallic"] = e.material.metallic; m["density_kg_m3"] = e.material.density_kg_m3;
    j["material"] = m;
    j["transform"] = detail::transformToJson(e.transform);
    Json st = Json::object(); for (auto& [k, v] : e.state.vars) st[k] = detail::valueToJson(v);
    j["state"] = st;
    j["tags"] = e.tags;
    return j;
  }
  static Entity entityFromJson(const Json& j) {
    Entity e;
    e.id = j.at("id").get<Id>(); e.name = j.at("name").get<std::string>(); e.category = j.at("category").get<std::string>();
    e.parent = j.at("parent").get<Id>(); e.children = j.at("children").get<std::vector<Id>>();
    const Json& g = j.at("geometry");
    e.geometry.type = detail::geometryTypeFromName(g.at("type").get<std::string>()); e.geometry.dims = g.at("dims").get<std::map<std::string, double>>();
    e.geometry.ref = g.at("ref").get<std::string>(); e.geometry.local = detail::transformFromJson(g.at("local"));
    const Json& m = j.at("material");
    e.material.name = m.at("name").get<std::string>(); e.material.r = m.at("r").get<double>(); e.material.g = m.at("g").get<double>(); e.material.b = m.at("b").get<double>();
    e.material.roughness = m.at("roughness").get<double>(); e.material.metallic = m.at("metallic").get<double>(); e.material.density_kg_m3 = m.at("density_kg_m3").get<double>();
    e.transform = detail::transformFromJson(j.at("transform"));
    for (auto it = j.at("state").begin(); it != j.at("state").end(); ++it) e.state.vars[it.key()] = detail::valueFromJson(it.value());
    e.tags = j.at("tags").get<std::vector<std::string>>();
    return e;
  }

  Json contentJson() const {
    Json j;
    j["format"] = "nexa-world-v1"; j["name"] = name_; j["next_id"] = nextId_;
    Json ents = Json::array(); for (auto& [id, e] : entities_) ents.push_back(entityToJson(e));
    j["entities"] = ents;
    Json rels = Json::array();
    for (auto& [id, r] : relations_) { Json rj; rj["id"] = r.id; rj["type"] = detail::relationTypeName(r.type); rj["from"] = r.from; rj["to"] = r.to; rj["attrs"] = r.attrs; rels.push_back(rj); }
    j["relations"] = rels;
    Json behs = Json::array();
    for (auto& [id, b] : behaviours_) { Json bj; bj["id"] = b.id; bj["target"] = b.target; bj["type"] = detail::behaviourTypeName(b.type); bj["state_var"] = b.state_var; bj["params"] = b.params; bj["enabled"] = b.enabled; behs.push_back(bj); }
    j["behaviours"] = behs;
    Json tl; tl["duration_s"] = timeline_.duration_s;
    Json keys = Json::array();
    for (auto& k : timeline_.keys) { Json kj; kj["t"] = k.t; kj["target"] = k.target; kj["var"] = k.var; kj["value"] = detail::valueToJson(k.value); keys.push_back(kj); }
    tl["keys"] = keys; j["timeline"] = tl;
    return j;
  }

  void loadContent(const Json& j) {
    if (j.at("format").get<std::string>() != "nexa-world-v1") throw std::invalid_argument("unsupported world format");
    name_ = j.at("name").get<std::string>(); nextId_ = j.at("next_id").get<Id>();
    entities_.clear(); relations_.clear(); behaviours_.clear(); timeline_ = Timeline{};
    for (const Json& ej : j.at("entities")) { Entity e = entityFromJson(ej); entities_.emplace(e.id, std::move(e)); }
    for (const Json& rj : j.at("relations")) {
      Relation r; r.id = rj.at("id").get<Id>(); r.type = detail::relationTypeFromName(rj.at("type").get<std::string>()); r.from = rj.at("from").get<Id>(); r.to = rj.at("to").get<Id>();
      r.attrs = rj.at("attrs").get<std::map<std::string, std::string>>(); relations_.emplace(r.id, std::move(r));
    }
    for (const Json& bj : j.at("behaviours")) {
      Behaviour b; b.id = bj.at("id").get<Id>(); b.target = bj.at("target").get<Id>(); b.type = detail::behaviourTypeFromName(bj.at("type").get<std::string>());
      b.state_var = bj.at("state_var").get<std::string>(); b.params = bj.at("params").get<std::map<std::string, double>>(); b.enabled = bj.at("enabled").get<bool>();
      behaviours_.emplace(b.id, std::move(b));
    }
    const Json& tl = j.at("timeline"); timeline_.duration_s = tl.at("duration_s").get<double>();
    for (const Json& kj : tl.at("keys")) timeline_.keys.push_back(Keyframe{kj.at("t").get<double>(), kj.at("target").get<Id>(), kj.at("var").get<std::string>(), detail::valueFromJson(kj.at("value"))});
  }

  std::string name_;
  Id nextId_ = 1;
  std::map<Id, Entity> entities_;
  std::map<Id, Relation> relations_;
  std::map<Id, Behaviour> behaviours_;
  Timeline timeline_;
  std::vector<Version> versions_;
  std::vector<Version> redo_;
};

}  // namespace nexa::world
