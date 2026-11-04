// nexa::planning — a space inside another space (2026-10-30, the owner's direction of 12:10: gather what is known, keep it
// as relations, decide, and build what was decided; the owner's run of 08:30: "add bathroom in the bedroom" was said as
// done while the new room stood off the corridor like any other).
//
// A space someone says is INSIDE another is not a room off the circulation spine. It is part of its host's floor, walled
// off from it and entered from it. The band builds the host as one region; this file then places the contained spaces in
// the host's far corner:
//
//   the host's region   stays the host's whole floor - the contained spaces are inside it - and keeps its door to the
//                       corridor
//   each contained one  a corner piece against the outer wall, at the host's end along the corridor, side by side when
//                       there are several: as wide and deep as its least area needs, never less than a room's least
//                       side either way; a partition on its side facing the host, with a door through it, and one across
//                       its other side
//
// The far side of a band is the outer wall, so a space carved there keeps a wall to the outside (for a window, or the air
// a document asks of it). Nothing here names a kind of room: a store in a garage, a cabin in a hall and a bathroom in a
// bedroom are the same operation.
//
// Refused, never squeezed: when the host cannot hold its contained spaces and still keep a room's least side on its
// corridor side and its own least area, the layout says which, by how much, and builds nothing smaller.
#pragma once

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "nexa/planning/band_layout.hpp"
#include "nexa/planning/space_programme.hpp"

namespace nexa::planning {

/** One contained space to place: its instance (id "<part>#n", name, least area) and the host region it goes in. */
struct ContainedSpace {
  BandSpaceCase space;
  std::string host_region;
};

/**
 * Place `inner` (all in one host) in the host region `host_id` of band `c`, already built into `out` by buildBand.
 * `host_min_area_m2`: the host's own least area (0 when nobody gave one). Returns why it cannot be done; empty when it was.
 */
inline std::string carveContained(const BandCase& c, const std::string& host_id, double host_min_area_m2,
                                  const std::vector<ContainedSpace>& inner, const LayoutOptions& opt, LayoutPlan& out) {
  if (inner.empty()) return {};
  const auto hostIt = std::find_if(out.regions.begin(), out.regions.end(), [&](const SpaceRegion& r) { return r.id == host_id; });
  if (hostIt == out.regions.end()) return inner.front().space.name + " was asked to be inside a room that was not laid out";
  const SpaceRegion host = *hostIt;   // a copy: out.regions grows below
  const double a0 = c.spine_along_x ? host.x0 : host.y0, a1 = c.spine_along_x ? host.x1 : host.y1;
  const double run = a1 - a0, depth = c.depth_m();
  // the far side: the band edge away from the spine, where the outer wall is ("far" and "near" are macros in the Windows
  // headers the Studio compiles with, so the edge is called outerEdge)
  const bool farIsHigh = std::fabs(c.spine_edge - c.band_lo) < 1e-9;
  const double outerEdge = farIsHigh ? c.band_hi : c.band_lo;
  const double side = opt.min_room_side_m;

  // each piece: as square as its least area allows, never less than a room's least side either way
  std::vector<double> widths, depths;
  double along = 0.0, deepest = 0.0, taken = 0.0;
  std::string names;
  for (const auto& s : inner) {
    const double w = std::max(side, std::sqrt(std::max(0.0, s.space.min_area_m2)));
    const double d = std::max(side, s.space.min_area_m2 > 0.0 ? s.space.min_area_m2 / w : 0.0);
    widths.push_back(w); depths.push_back(d);
    along += w; deepest = std::max(deepest, d); taken += w * d;
    names += (names.empty() ? "" : " and ") + s.space.name;
  }
  if (along > run + 1e-9)
    return names + " need " + band_detail::trimNumber(along) + " m along the corridor inside " + host.name + ", which is " + band_detail::trimNumber(run) + " m";
  if (depth - deepest + 1e-9 < side)
    return host.name + " is " + band_detail::trimNumber(depth) + " m deep: with " + names + " inside it (" + band_detail::trimNumber(deepest)
         + " m) it would keep " + band_detail::trimNumber(std::max(0.0, depth - deepest)) + " m by its corridor, less than the " + band_detail::trimNumber(side) + " m a room needs";
  const double keeps = run * depth - taken;
  if (host_min_area_m2 > 0.0 && keeps + 1e-9 < host_min_area_m2)
    return host.name + " would keep " + band_detail::trimNumber(keeps) + " m2 with " + names + " inside it, less than the " + band_detail::trimNumber(host_min_area_m2) + " m2 it needs";

  // from the host's end along the corridor, back towards its start
  double end = a1;
  for (std::size_t i = 0; i < inner.size(); ++i) {
    const BandSpaceCase& s = inner[i].space;
    const double start = end - widths[i];
    const double line = farIsHigh ? outerEdge - depths[i] : outerEdge + depths[i];   // the side facing the host
    const double lo = std::min(line, outerEdge), hi = std::max(line, outerEdge);
    SpaceRegion r;
    r.id = s.id; r.part_id = s.part_id; r.name = s.name; r.level = c.level; r.inside = host_id;
    if (c.spine_along_x) { r.x0 = start; r.x1 = end; r.y0 = lo; r.y1 = hi; }
    else                 { r.y0 = start; r.y1 = end; r.x0 = lo; r.x1 = hi; }
    // the partition facing the host, with its door: it is entered from the host, never from the corridor
    WallRun access;
    access.id = "layout/" + r.id + "/access";
    access.part_id = r.id;
    access.level = c.level;
    access.side = "interior";
    access.height_m = c.height_m;
    access.thickness_m = opt.partition_thickness_m;
    if (c.spine_along_x) { access.x0 = start; access.x1 = end; access.y0 = access.y1 = line; }
    else                 { access.y0 = start; access.y1 = end; access.x0 = access.x1 = line; }
    if (widths[i] + 1e-9 < opt.door_width_m) return s.name + " is too narrow on " + host.name + "'s side to fit a door";
    Opening door;
    door.part_id = r.id + "/door";
    door.kind = "door";
    door.wall_id = access.id;
    door.offset_m = (widths[i] - opt.door_width_m) / 2.0;
    door.width_m = opt.door_width_m;
    door.height_m = opt.door_height_m;
    r.access_wall_id = access.id;
    r.door_offset_m = door.offset_m;
    // the partition across its other side, from the line to the outer wall
    WallRun across;
    across.id = "layout/" + r.id + "/side";
    across.part_id = r.id;
    across.level = c.level;
    across.side = "interior";
    across.height_m = c.height_m;
    across.thickness_m = opt.partition_thickness_m;
    if (c.spine_along_x) { across.x0 = across.x1 = start; across.y0 = lo; across.y1 = hi; }
    else                 { across.y0 = across.y1 = start; across.x0 = lo; across.x1 = hi; }
    out.regions.push_back(r);
    out.partitions.push_back(access);
    out.partitions.push_back(across);
    out.doors.push_back(door);
    end = start;
  }
  return {};
}

/**
 * The checks a contained space must pass, over the finished layout: it lies within a region of the part it was asked to
 * be inside, on the same level, and its way in is a partition inside that region, on its own edge - so it is entered
 * from its host and from nowhere else. Returns the failures in words; empty means every contained space is where it was
 * asked to be.
 */
inline std::vector<std::string> checkContained(const LayoutPlan& layout, const std::vector<RequestedSpace>& programme) {
  std::vector<std::string> failures;
  const double eps = 1e-9;   // the same arithmetic made both edges: they are equal, not near
  for (const auto& want : programme) {
    if (want.inside_of.empty()) continue;
    for (const auto& r : layout.regions) {
      if (r.part_id != want.part_id) continue;
      const auto host = std::find_if(layout.regions.begin(), layout.regions.end(), [&](const SpaceRegion& h) { return h.id == r.inside; });
      if (r.inside.empty() || host == layout.regions.end() || host->part_id != want.inside_of) {
        failures.push_back(r.name + " was asked to be inside " + want.inside_name + " but is not");
        continue;
      }
      if (host->level != r.level || !r.within(host->x0, host->y0, host->x1, host->y1)) {
        failures.push_back(r.name + " was asked to be inside " + host->name + " but stands apart from it");
        continue;
      }
      bool entered = false;
      for (const auto& w : layout.partitions) {
        if (w.id != r.access_wall_id) continue;
        const bool inHost = std::min(w.x0, w.x1) >= host->x0 - eps && std::max(w.x0, w.x1) <= host->x1 + eps && std::min(w.y0, w.y1) >= host->y0 - eps && std::max(w.y0, w.y1) <= host->y1 + eps;
        const bool onItsEdge = (std::fabs(w.y0 - w.y1) < eps && (std::fabs(w.y0 - r.y0) < eps || std::fabs(w.y0 - r.y1) < eps))
                            || (std::fabs(w.x0 - w.x1) < eps && (std::fabs(w.x0 - r.x0) < eps || std::fabs(w.x0 - r.x1) < eps));
        entered = inHost && onItsEdge;
      }
      if (!entered) failures.push_back(r.name + " is not entered from " + host->name);
    }
  }
  return failures;
}

}  // namespace nexa::planning
