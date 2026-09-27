// Reading the geometry a world ACTUALLY holds, in world space.
//
// Everything that checked geometry until now checked the PLAN: construction_tests sums placement values down the
// parent chain and compares the total. That verifies what was intended. It cannot notice that synthesis produced
// something else, because it never reads the world. If the geometry stage silently failed, every one of those
// assertions would still pass.
//
// This reads the other side: the entities, their components, their transforms, composed from the root down. It
// depends on `world` and `foundation` only, names no domain, and is what a second provider would otherwise have to
// write again.
//
// Inherits the limits of foundation/geometry.hpp: axis-aligned bounds are conservative, so a negative answer is
// sound and a positive one is only exact when the transforms do not rotate. `boundsAreExact` reports which case a
// caller is in, and a caller that accepts on a positive answer must check it.
#pragma once

#include <map>
#include <variant>
#include <optional>
#include <string>
#include <vector>

#include "nexa/foundation/geometry.hpp"
#include "nexa/world/world.hpp"

namespace nexa::world {

using nexa::foundation::Aabb;
using nexa::foundation::Transform;

/** The geometry component an entity carries, if it has one. */
inline const Component* geometryOf(const World& w, Id entity) {
  const auto it = w.entities().find(entity);
  if (it == w.entities().end()) return nullptr;
  for (Id cid : it->second.components) {
    const auto ct = w.components().find(cid);
    if (ct != w.components().end() && ct->second.type == "geometry") return &ct->second;
  }
  return nullptr;
}

/**
 * True when this entity's geometry is still the coarse stand-in synthesis gives everything at creation.
 *
 * A surviving one means the geometry stage never refined it. Nothing checked this before, and it is the cheapest
 * possible detector of a half-built world: the flag is already written, it just had no reader.
 */
inline bool isCoarse(const World& w, Id entity) {
  const Component* g = geometryOf(w, entity);
  if (!g) return false;
  const auto* p = g->props.find("coarse");
  return p && std::holds_alternative<bool>(*p) && std::get<bool>(*p);
}

/** The entity's frame in world space, composed from the root down. */
inline Transform worldTransform(const World& w, Id entity) {
  std::vector<Id> chain;
  for (Id cur = entity; cur != foundation::kNoId;) {
    chain.push_back(cur);
    const auto it = w.entities().find(cur);
    if (it == w.entities().end()) break;
    cur = it->second.parent;
  }
  Transform t;
  for (auto i = chain.rbegin(); i != chain.rend(); ++i) {
    const auto it = w.entities().find(*i);
    if (it != w.entities().end()) t = t.compose(it->second.local);
  }
  return t;
}

/** No rotation anywhere on the way down, so bounds computed through this chain are the shape exactly. */
inline bool boundsAreExact(const World& w, Id entity) {
  for (Id cur = entity; cur != foundation::kNoId;) {
    const auto it = w.entities().find(cur);
    if (it == w.entities().end()) break;
    if (!Aabb::isExactFor(it->second.local)) return false;
    cur = it->second.parent;
  }
  return true;
}

/** This entity's own geometry in world space; empty when it has none (a container whose stand-in was retired). */
inline Aabb ownBounds(const World& w, Id entity) {
  const Component* g = geometryOf(w, entity);
  if (!g) return {};
  double x = 0, y = 0, z = 0;
  const auto num = [&](const char* key, double& into) {
    const auto* p = g->props.find(key);
    return p && nexa::foundation::propertyNumber(*p, into);
  };
  if (num("x", x) && num("y", y) && num("z", z)) return Aabb::centredBox(x, y, z).transformedBy(worldTransform(w, entity));
  // A round primitive is enclosed by its box: a cylinder stands along its own z (radius r, height h -> 2r x 2r x h),
  // a sphere by its diameter, a torus by its outer diameter and twice its minor radius. Conservative, as every AABB
  // here is: sound for "does not touch", exact only for the box itself. Anything else has no bounds.
  double r = 0, hgt = 0, major = 0, minor = 0;
  if (num("radius", r) && num("height", hgt)) return Aabb::centredBox(2 * r, 2 * r, hgt).transformedBy(worldTransform(w, entity));
  if (num("radius", r)) return Aabb::centredBox(2 * r, 2 * r, 2 * r).transformedBy(worldTransform(w, entity));
  if (num("major_radius", major) && num("minor_radius", minor))
    return Aabb::centredBox(2 * (major + minor), 2 * (major + minor), 2 * minor).transformedBy(worldTransform(w, entity));
  return {};
}

/**
 * Every geometry-bearing LEAF at or under this entity, in world space.
 *
 * Leaves, not the entity's own box, and this is the whole point. A container keeps a coarse stand-in covering
 * everything inside it until its children exist; asking whether "the walls" cover a floor would then be answered by
 * that stand-in, and four walls around an empty room would report a solid floor. Taking only the parts that have no
 * geometry-bearing descendants leaves the ring of walls, which is what is actually there.
 */
inline std::vector<Aabb> occupancy(const World& w, Id entity) {
  std::vector<Aabb> out;
  std::vector<Id> stack{entity};
  while (!stack.empty()) {
    const Id cur = stack.back(); stack.pop_back();
    const auto it = w.entities().find(cur);
    if (it == w.entities().end()) continue;
    bool descendantHasGeometry = false;
    std::vector<Id> pending{it->second.children.begin(), it->second.children.end()};
    while (!pending.empty() && !descendantHasGeometry) {
      const Id c = pending.back(); pending.pop_back();
      if (geometryOf(w, c)) { descendantHasGeometry = true; break; }
      const auto ct = w.entities().find(c);
      if (ct != w.entities().end()) pending.insert(pending.end(), ct->second.children.begin(), ct->second.children.end());
    }
    if (!descendantHasGeometry) { const Aabb b = ownBounds(w, cur); if (!b.empty()) out.push_back(b); }
    for (Id c : it->second.children) stack.push_back(c);
  }
  return out;
}

/** Every entity at or under this one whose geometry is still the coarse stand-in. */
inline std::vector<Id> coarseUnder(const World& w, Id entity) {
  std::vector<Id> out, stack{entity};
  while (!stack.empty()) {
    const Id cur = stack.back(); stack.pop_back();
    if (isCoarse(w, cur)) out.push_back(cur);
    const auto it = w.entities().find(cur);
    if (it != w.entities().end()) for (Id c : it->second.children) stack.push_back(c);
  }
  return out;
}

/** The first entity with this name, for a test or a query that speaks in the names a person sees. */
inline Id byName(const World& w, const std::string& name) {
  for (const auto& [id, e] : w.entities()) if (e.name == name) return id;
  return foundation::kNoId;
}

/**
 * A measurement between two entities, in metres: the clear vertical distance from the top of the lower to the bottom
 * of the upper, and the straight-line distance between their centres. Negative clearance means they interpenetrate.
 */
struct Measurement {
  bool ok = false;
  double vertical_clearance_m = 0.0;
  double centre_distance_m = 0.0;
  double overlap_area_xy_m2 = 0.0;
  bool exact = false;            // false when a rotation upstream made the bounds conservative
};

inline Measurement measureBetween(const World& w, Id a, Id b) {
  Measurement m;
  const Aabb ba = ownBounds(w, a), bb = ownBounds(w, b);
  if (ba.empty() || bb.empty()) return m;
  const Aabb& lower = ba.max.z <= bb.max.z ? ba : bb;
  const Aabb& upper = ba.max.z <= bb.max.z ? bb : ba;
  m.ok = true;
  m.vertical_clearance_m = upper.min.z - lower.max.z;
  m.overlap_area_xy_m2 = nexa::foundation::overlapAreaXY(ba, bb);
  const auto ca = ba.centre(), cb = bb.centre();
  m.centre_distance_m = (ca - cb).length();
  m.exact = boundsAreExact(w, a) && boundsAreExact(w, b);
  return m;
}

}  // namespace nexa::world
