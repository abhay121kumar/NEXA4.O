// Axis-aligned bounds, and the few predicates every provider needs to ask about them.
//
// WHAT THIS IS, AND WHAT IT IS NOT. This is not a geometry kernel. It holds axis-aligned boxes and answers questions
// about them. There is no mesh, no CSG, no swept volume, no exact solid containment.
//
// An AABB is a CONSERVATIVE over-estimate of the shape inside it: a box rotated 45 degrees has bounds about 41%
// larger in area than itself, and a hollow thing has the bounds of its outside. Every predicate here inherits that,
// and it makes them asymmetric:
//
//     a NEGATIVE answer is sound      - if the bounds do not cover a region, the shape certainly does not
//     a POSITIVE answer is not        - bounds may cover a region the shape leaves empty
//
// So these are safe to REFUSE with and unsafe to ACCEPT with, unless the caller has established that the shapes are
// axis-aligned boxes, where the bounds are the shape exactly. A caller that accepts on a positive answer must assert
// that precondition itself; `Aabb::isExactFor` is provided so it can.
//
// The cost of forgetting this is concrete: four walls around an empty room have the bounds of the whole room, and a
// coverage test over them would report a solid floor.
#pragma once

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

#include "nexa/foundation/math.hpp"

namespace nexa::foundation {

/** An axis-aligned box in one frame. Empty until a point is added; metres throughout. */
struct Aabb {
  Vec3 min{std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity()};
  Vec3 max{-std::numeric_limits<double>::infinity(), -std::numeric_limits<double>::infinity(), -std::numeric_limits<double>::infinity()};

  bool empty() const { return min.x > max.x || min.y > max.y || min.z > max.z; }
  void add(const Vec3& p) {
    min.x = std::min(min.x, p.x); min.y = std::min(min.y, p.y); min.z = std::min(min.z, p.z);
    max.x = std::max(max.x, p.x); max.y = std::max(max.y, p.y); max.z = std::max(max.z, p.z);
  }
  void add(const Aabb& o) { if (o.empty()) return; add(o.min); add(o.max); }

  double sizeX() const { return empty() ? 0.0 : max.x - min.x; }
  double sizeY() const { return empty() ? 0.0 : max.y - min.y; }
  double sizeZ() const { return empty() ? 0.0 : max.z - min.z; }
  double areaXY() const { return sizeX() * sizeY(); }
  Vec3 centre() const { return empty() ? Vec3{} : Vec3{(min.x + max.x) / 2, (min.y + max.y) / 2, (min.z + max.z) / 2}; }

  /** A box centred on its own origin, which is how a planned entity's geometry is expressed. */
  static Aabb centredBox(double x, double y, double z) {
    Aabb b; b.add(Vec3{-x / 2, -y / 2, -z / 2}); b.add(Vec3{x / 2, y / 2, z / 2}); return b;
  }

  /**
   * These bounds are the shape exactly only when the transform that produced them neither rotated nor sheared it.
   * A caller that wants to ACCEPT on a positive answer must check this first; one that only refuses need not.
   */
  static bool isExactFor(const Transform& t, double eps = 1e-9) {
    return approx(t.rotation_deg.x, 0.0, eps) && approx(t.rotation_deg.y, 0.0, eps) && approx(t.rotation_deg.z, 0.0, eps);
  }

  /** The bounds of this box seen in the parent frame. Conservative when `t` rotates: all eight corners are taken. */
  Aabb transformedBy(const Transform& t) const {
    Aabb out;
    if (empty()) return out;
    for (int i = 0; i < 8; ++i)
      out.add(t.apply(Vec3{i & 1 ? max.x : min.x, i & 2 ? max.y : min.y, i & 4 ? max.z : min.z}));
    return out;
  }
};

/** The two boxes share some volume. Touching faces alone do not count: the overlap must be positive in all three axes. */
inline bool intersects(const Aabb& a, const Aabb& b, double eps = 1e-9) {
  if (a.empty() || b.empty()) return false;
  return a.min.x < b.max.x - eps && b.min.x < a.max.x - eps
      && a.min.y < b.max.y - eps && b.min.y < a.max.y - eps
      && a.min.z < b.max.z - eps && b.min.z < a.max.z - eps;
}

/** The area the two boxes share when both are flattened onto the ground plane. Zero when they only touch. */
inline double overlapAreaXY(const Aabb& a, const Aabb& b) {
  if (a.empty() || b.empty()) return 0.0;
  const double w = std::min(a.max.x, b.max.x) - std::max(a.min.x, b.min.x);
  const double d = std::min(a.max.y, b.max.y) - std::max(a.min.y, b.min.y);
  return w > 0.0 && d > 0.0 ? w * d : 0.0;
}

/**
 * `lower`'s top face meets `upper`'s bottom face, and they overlap enough to bear on one another.
 *
 * This is bounding-box adjacency and nothing more. It says two boxes are in the position of resting on one another.
 * It does NOT say the lower one can carry the upper one: no section, no material strength, no span and no load case
 * exists anywhere in NEXA. The honest words for a positive answer are "rests on", never "carries" or "will hold".
 */
inline bool restsOn(const Aabb& upper, const Aabb& lower, double gap_tolerance_m, double min_bearing_area_m2) {
  if (upper.empty() || lower.empty()) return false;
  if (std::fabs(upper.min.z - lower.max.z) > gap_tolerance_m) return false;
  return overlapAreaXY(upper, lower) >= min_bearing_area_m2;
}

/** A rectangle on the ground plane, for asking what covers a region. */
struct RectXY {
  double x0 = 0, y0 = 0, x1 = 0, y1 = 0;
  double area() const { return std::max(0.0, x1 - x0) * std::max(0.0, y1 - y0); }
  bool empty() const { return area() <= 0.0; }
};

/** What a coverage question answered: how much of the region is covered, and which parts of it are not. */
struct Coverage {
  double region_area_m2 = 0.0;
  double covered_area_m2 = 0.0;
  std::vector<RectXY> uncovered;   // the region's own parts that nothing reached
  double uncoveredArea() const { return std::max(0.0, region_area_m2 - covered_area_m2); }
  bool complete(double eps = 1e-6) const { return region_area_m2 > 0.0 && uncoveredArea() <= eps; }
  double fraction() const { return region_area_m2 > 0.0 ? covered_area_m2 / region_area_m2 : 0.0; }
};

/**
 * How much of `region` the given boxes cover between them, by exact rectangle decomposition rather than sampling:
 * every box edge cuts the region into cells, and a cell counts as covered when its centre lies inside some box. With
 * axis-aligned boxes this is exact, and the cells nothing covers come back as the uncovered rectangles - so a caller
 * can say WHERE the hole is, not merely that the number fell short.
 *
 * Four walls around an empty room cover only the ring of cells their own boxes occupy; the middle comes back
 * uncovered, which is the whole reason this is not a bounds-area comparison.
 */
inline Coverage coverageOf(const RectXY& region, const std::vector<Aabb>& boxes) {
  Coverage out;
  if (region.empty()) return out;
  out.region_area_m2 = region.area();

  std::vector<double> xs{region.x0, region.x1}, ys{region.y0, region.y1};
  for (const auto& b : boxes) {
    if (b.empty()) continue;
    for (double x : {b.min.x, b.max.x}) if (x > region.x0 && x < region.x1) xs.push_back(x);
    for (double y : {b.min.y, b.max.y}) if (y > region.y0 && y < region.y1) ys.push_back(y);
  }
  std::sort(xs.begin(), xs.end()); xs.erase(std::unique(xs.begin(), xs.end(), [](double a, double b) { return std::fabs(a - b) < 1e-9; }), xs.end());
  std::sort(ys.begin(), ys.end()); ys.erase(std::unique(ys.begin(), ys.end(), [](double a, double b) { return std::fabs(a - b) < 1e-9; }), ys.end());

  for (std::size_t i = 0; i + 1 < xs.size(); ++i)
    for (std::size_t k = 0; k + 1 < ys.size(); ++k) {
      const RectXY cell{xs[i], ys[k], xs[i + 1], ys[k + 1]};
      if (cell.empty()) continue;
      const double cx = (cell.x0 + cell.x1) / 2, cy = (cell.y0 + cell.y1) / 2;
      bool covered = false;
      for (const auto& b : boxes)
        if (!b.empty() && cx > b.min.x && cx < b.max.x && cy > b.min.y && cy < b.max.y) { covered = true; break; }
      if (covered) out.covered_area_m2 += cell.area();
      else out.uncovered.push_back(cell);
    }
  return out;
}

}  // namespace nexa::foundation
