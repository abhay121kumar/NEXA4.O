// nexa::planning — the space programme and its layout: what occupied spaces were asked for, and where each one ends up.
//
// Why this exists. Until now a part with the role Space - a bedroom, a kitchen, a ward, an office, a stall - reached
// geometry through `PlacedInside`, whose own comment says it is "a part the plan could not lay out". It became a small
// primitive dropped inside a storey. A cube labelled "bedroom" is not a bedroom: it has no boundary, no door, and
// nothing can be inside it. That is why `spatial.space-layout/v1` is demanded by the planner and why, until this
// contract existed, nothing could supply it and every request naming rooms was refused.
//
// Nothing here names a category. A space is an enclosed region of a level with an area, a boundary and a way in. That
// is as true of a classroom or an engine bay as of a bedroom. Quantities, levels and areas come from the request and
// the understanding; this contract only carries them and records what could not be honoured.
//
// Limits of the first implementation, declared rather than hidden: bounded rectilinear layouts on horizontal levels.
// Rooms are axis-aligned rectangles reached from a straight circulation spine. Curved, split-level, open-plan and
// non-convex arrangements are out of scope and must be reported unresolved rather than approximated.
#pragma once

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "nexa/planning/construction_plan.hpp"

namespace nexa::planning {

/** One kind of space the request asked for, with how many of it and where it belongs. */
struct RequestedSpace {
  std::string part_id, name;
  int quantity = 1;                  // exactly this many regions must exist, or the programme is unresolved
  int level = -1;                    // -1: the layout may choose; otherwise the level index it was assigned to
  double min_area_m2 = 0.0;          // 0 when nothing said; the layout then shares its band by use (roomShareOf, 2026-11-07)
  bool needs_exterior_access = false;  // a space reached from outside rather than from the circulation spine
  std::string provenance = "model_inferred";
  // Inside another space (2026-10-30): the host's part id and name, and who said so. Such a space is carved from its
  // host's region and entered from it (contained_spaces.hpp); empty for a space off the circulation spine.
  std::string inside_of, inside_name, inside_by;
  // Beside another space (2026-10-31, checkpoint G: "store beside kitchen"): that space's part id. The layout puts the two on
  // one level and one after the other in one band, so they share a wall; empty for a space nothing is said to stand beside.
  std::string beside;
};

/** Where one instance of a requested space ended up. Coordinates are metres in the footprint's frame (origin centred). */
struct SpaceRegion {
  std::string id;                    // stable and traceable: "<part_id>#1", "#2", ... in layout order
  std::string part_id, name;
  int level = 0;
  double x0 = 0, y0 = 0, x1 = 0, y1 = 0;
  std::string access_wall_id;        // the partition run this space's door passes through
  double door_offset_m = 0.0;        // along that run, to the door's near edge
  std::vector<std::string> adjacent; // region ids sharing an edge, for later adjacency requirements
  std::string inside;                // the region it was carved from and is entered through (2026-10-30); empty: off the spine

  double width_m() const { return x1 - x0; }
  double depth_m() const { return y1 - y0; }
  double area_m2() const { return std::max(0.0, width_m()) * std::max(0.0, depth_m()); }
  bool overlaps(const SpaceRegion& o) const {
    if (level != o.level) return false;
    const double eps = 1e-6;
    return x0 < o.x1 - eps && o.x0 < x1 - eps && y0 < o.y1 - eps && o.y0 < y1 - eps;
  }
  bool within(double ix0, double iy0, double ix1, double iy1) const {
    const double eps = 1e-6;
    return x0 >= ix0 - eps && y0 >= iy0 - eps && x1 <= ix1 + eps && y1 <= iy1 + eps;
  }
};

/**
 * The result of laying a programme out. `unresolved` is the honest channel: a space that cannot be given its area, a
 * level whose footprint is too small, a quantity that cannot be met. A layout with anything unresolved must not be
 * treated as satisfying `spatial.space-layout/v1` - the request is refused instead, with these lines as the reason.
 */
struct LayoutPlan {
  std::vector<SpaceRegion> regions;
  std::vector<WallRun> partitions;   // the interior runs the layout created, in the same form the envelope raises
  std::vector<Opening> doors;        // exactly one per region: its way in
  std::vector<std::string> unresolved;
  std::vector<std::string> assumptions;
  // what a learned proposer offered for each band and what became of it (pre-N11 learning checkpoint, 2026-10-19);
  // empty when no proposer was given - every layout before it
  Json learning = Json::array();

  bool complete() const { return unresolved.empty() && !regions.empty(); }
  std::size_t regionsOnLevel(int level) const {
    return static_cast<std::size_t>(std::count_if(regions.begin(), regions.end(), [&](const SpaceRegion& r) { return r.level == level; }));
  }
  std::size_t regionsFor(const std::string& part_id) const {
    return static_cast<std::size_t>(std::count_if(regions.begin(), regions.end(), [&](const SpaceRegion& r) { return r.part_id == part_id; }));
  }
  /** The floor a region keeps for itself: its own, less the spaces inside it (2026-10-30). */
  double netArea(const SpaceRegion& r) const {
    double a = r.area_m2();
    for (const auto& in : regions) if (in.inside == r.id) a -= in.area_m2();
    return std::max(0.0, a);
  }

  Json toJson() const {
    Json j{{"regions", Json::array()}, {"doors", Json::array()}, {"partitions", Json::array()},
           {"unresolved", unresolved}, {"assumptions", assumptions}, {"complete", complete()}};
    if (!learning.empty()) j["learning"] = learning;
    for (const auto& r : regions) {
      j["regions"].push_back({{"id", r.id}, {"part_id", r.part_id}, {"name", r.name}, {"level", r.level},
                              {"x0", r.x0}, {"y0", r.y0}, {"x1", r.x1}, {"y1", r.y1},
                              {"area_m2", r.area_m2()}, {"access_wall_id", r.access_wall_id}, {"adjacent", r.adjacent}});
      if (!r.inside.empty()) j["regions"].back()["inside"] = r.inside;
    }
    for (const auto& d : doors)
      j["doors"].push_back({{"part_id", d.part_id}, {"kind", d.kind}, {"wall_id", d.wall_id}, {"offset_m", d.offset_m}, {"width_m", d.width_m}});
    for (const auto& w : partitions)
      j["partitions"].push_back({{"id", w.id}, {"level", w.level}, {"x0", w.x0}, {"y0", w.y0}, {"x1", w.x1}, {"y1", w.y1}});
    return j;
  }
};

/**
 * Every check a layout must survive before it may be called a layout, run over the finished result rather than
 * trusted from the algorithm that produced it. Returns the failures in words; empty means the layout holds.
 *
 * The checks are the ones the owner's review named: containment, non-overlap, exact requested quantities, reachable
 * entrances. They are deliberately independent of how the regions were produced, so a future solver is held to the
 * same standard without rewriting them.
 */
inline std::vector<std::string> checkLayout(const LayoutPlan& layout, const std::vector<RequestedSpace>& programme,
                                            double interior_x0, double interior_y0, double interior_x1, double interior_y1) {
  std::vector<std::string> failures;

  for (const auto& r : layout.regions) {
    if (r.area_m2() <= 0.0) failures.push_back(r.name + " has no area");
    if (!r.within(interior_x0, interior_y0, interior_x1, interior_y1))
      failures.push_back(r.name + " falls outside the level it is on");
    if (r.access_wall_id.empty()) failures.push_back(r.name + " has no way in");
  }
  // a space inside another lies within it by design (2026-10-30): that pair is checked by checkContained, every other
  // pair must not share floor
  for (std::size_t i = 0; i < layout.regions.size(); ++i)
    for (std::size_t k = i + 1; k < layout.regions.size(); ++k)
      if (layout.regions[i].overlaps(layout.regions[k]) && layout.regions[i].inside != layout.regions[k].id && layout.regions[k].inside != layout.regions[i].id)
        failures.push_back(layout.regions[i].name + " and " + layout.regions[k].name + " occupy the same floor space");

  for (const auto& want : programme) {
    const std::size_t got = layout.regionsFor(want.part_id);
    if (static_cast<int>(got) != want.quantity)
      failures.push_back("the request asked for " + std::to_string(want.quantity) + " " + want.name + " but the layout has " + std::to_string(got));
    if (want.min_area_m2 > 0.0)
      for (const auto& r : layout.regions)
        if (r.part_id == want.part_id && layout.netArea(r) + 1e-6 < want.min_area_m2)
          failures.push_back(r.name + " is smaller than the area it was asked to have");
  }

  // one door per region, and the door must be on the run the region says it is reached through
  for (const auto& r : layout.regions) {
    std::size_t doors = 0;
    // an exact match, not a prefix: "bedroom#1" is a prefix of "bedroom#10" and a tenth room would be miscounted
    for (const auto& d : layout.doors) if (d.wall_id == r.access_wall_id && d.part_id == r.id + "/door") ++doors;
    if (doors != 1) failures.push_back(r.name + " does not have exactly one door into it");
  }
  return failures;
}

}  // namespace nexa::planning
