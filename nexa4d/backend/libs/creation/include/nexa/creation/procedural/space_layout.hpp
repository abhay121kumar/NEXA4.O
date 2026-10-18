// nexa::creation — laying a space programme out on rectilinear levels.
//
// This is the missing half of `spatial.space-layout/v1`. `storey_envelope` raises the shell of a storeyed thing:
// levels, exterior walls, openings, stairs, a roof. It had no way to divide a level into enclosed spaces, so every
// request that named rooms was refused - not because the model answered badly, but because nothing in NEXA could
// supply the capability the planner demanded.
//
// The method, stated plainly so its limits are visible:
//
//   - Each level's interior is a rectangle (the footprint less the exterior wall).
//   - A straight circulation spine runs the length of the longer axis, through the middle. Everything opens onto it,
//     so "every space is reachable" is true by construction AND checked afterwards over the finished result.
//   - The bands either side of the spine are sliced across, one slice per space, in proportion to the area each space
//     was asked to have (evenly when nothing said).
//   - Every slice gets a partition wall on the spine side and a door through it.
//
// Nothing here is about dwellings. A level, a spine and enclosed regions off it describe a school corridor, a ward
// block, a workshop mezzanine or an office floor equally well. There is no category word in this file.
//
// What it cannot do, and reports as unresolved rather than approximating: curved or non-rectangular boundaries,
// open-plan regions with no door, split levels, spaces that must be inside other spaces, and any level whose area
// cannot give every space the area it was asked for.
#pragma once

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

#include "nexa/planning/space_programme.hpp"

namespace nexa::creation {

using nexa::planning::LayoutPlan;
using nexa::planning::Level;
using nexa::planning::Opening;
using nexa::planning::RequestedSpace;
using nexa::planning::SpaceRegion;
using nexa::planning::WallRun;

struct LayoutOptions {
  double corridor_m = 1.2;             // the circulation spine: wide enough to walk and to carry a stair
  double partition_thickness_m = 0.12;
  double door_width_m = 0.9, door_height_m = 2.1;
  double min_room_side_m = 1.8;        // below this a "room" is a cupboard; the layout says so rather than drawing it
  double wall_height_m = 2.7;
};

namespace detail {

/** One space to place: a single instance of a requested space, after quantities have been expanded. */
struct SpaceInstance {
  std::string id, part_id, name;
  int level = 0;
  double min_area_m2 = 0.0;
};

inline std::string trimNumber(double v) {
  char buf[32];
  std::snprintf(buf, sizeof buf, "%.1f", v);
  return buf;
}

/**
 * Slice `span` (a 1-D extent) into one piece per weight, in proportion, never below `min_piece`. Returns the cut
 * positions including both ends, so piece i runs from cuts[i] to cuts[i+1]. Empty when it cannot be done.
 */
inline std::vector<double> sliceProportionally(double from, double to, const std::vector<double>& weights, double min_piece) {
  const double span = to - from;
  const std::size_t n = weights.size();
  if (n == 0 || span <= 0.0) return {};
  if (span + 1e-9 < min_piece * static_cast<double>(n)) return {};   // cannot give every piece its minimum
  double total = 0.0;
  for (double w : weights) total += std::max(0.0, w);
  std::vector<double> share(n, span / static_cast<double>(n));
  if (total > 0.0) for (std::size_t i = 0; i < n; ++i) share[i] = span * std::max(0.0, weights[i]) / total;

  // Raise every piece to the minimum, then take the difference back from the pieces that have room to give it.
  double owed = 0.0;
  for (auto& s : share) if (s < min_piece) { owed += min_piece - s; s = min_piece; }
  if (owed > 0.0) {
    double spare = 0.0;
    for (double s : share) spare += std::max(0.0, s - min_piece);
    if (spare <= 1e-9) return {};
    for (auto& s : share) { const double give = std::max(0.0, s - min_piece); s -= owed * (give / spare); }
  }
  std::vector<double> cuts;
  cuts.reserve(n + 1);
  double at = from;
  cuts.push_back(at);
  for (std::size_t i = 0; i < n; ++i) { at += share[i]; cuts.push_back(at); }
  cuts.back() = to;   // absorb rounding into the last cut so the band is exactly filled
  return cuts;
}

}  // namespace detail

/**
 * Lay `programme` out across `levels` inside `footprint`. Every space gets a region, a partition and a door, or the
 * plan comes back with `unresolved` saying which space could not be given one and why.
 *
 * `exterior_wall_thickness_m` is taken off every side, because a space must sit inside the envelope, not through it.
 */
inline LayoutPlan layoutSpaces(const std::vector<RequestedSpace>& programme, const std::vector<Level>& levels,
                               const nexa::planning::Footprint& footprint, double exterior_wall_thickness_m,
                               const LayoutOptions& opt = {}) {
  LayoutPlan out;
  if (programme.empty()) return out;
  if (levels.empty()) { out.unresolved.push_back("there is no level to lay these spaces out on"); return out; }

  const double hx = footprint.x_m / 2.0, hy = footprint.y_m / 2.0;
  const double ix0 = -hx + exterior_wall_thickness_m, ix1 = hx - exterior_wall_thickness_m;
  const double iy0 = -hy + exterior_wall_thickness_m, iy1 = hy - exterior_wall_thickness_m;
  if (ix1 - ix0 <= 0.0 || iy1 - iy0 <= 0.0) {
    out.unresolved.push_back("the footprint is too small to hold anything once its walls are built");
    return out;
  }

  // ---- quantities become instances, and every instance ends up on a level
  std::vector<detail::SpaceInstance> instances;
  std::size_t unassigned = 0;
  for (const auto& want : programme) {
    if (want.quantity <= 0) { out.unresolved.push_back(want.name + " was asked for " + std::to_string(want.quantity) + " times"); continue; }
    for (int n = 1; n <= want.quantity; ++n) {
      detail::SpaceInstance inst;
      inst.part_id = want.part_id;
      inst.id = want.part_id + "#" + std::to_string(n);
      inst.name = want.quantity > 1 ? want.name + " " + std::to_string(n) : want.name;
      inst.min_area_m2 = want.min_area_m2;
      inst.level = want.level;
      if (inst.level < 0 || inst.level >= static_cast<int>(levels.size())) { inst.level = -1; ++unassigned; }
      instances.push_back(inst);
    }
  }
  if (instances.empty()) return out;

  // Nothing said which level a space belongs on. Spreading them evenly is NEXA's choice, not the request's, so it is
  // recorded as an assumption with that provenance rather than presented as something the person asked for.
  if (unassigned > 0) {
    int next = 0;
    for (auto& inst : instances)
      if (inst.level < 0) { inst.level = next % static_cast<int>(levels.size()); ++next; }
    out.assumptions.push_back("storey-envelope: " + std::to_string(unassigned) + " space(s) were not assigned to a storey; they were spread evenly over the "
                              + std::to_string(levels.size()) + " storey(s) in the order they were named");
  }

  // ---- one level at a time
  for (std::size_t li = 0; li < levels.size(); ++li) {
    const int level = static_cast<int>(li);
    std::vector<detail::SpaceInstance> here;
    for (const auto& inst : instances) if (inst.level == level) here.push_back(inst);
    if (here.empty()) continue;

    // This storey's own plan size when it has one (N8 step 2), else the footprint given: a room is laid out within
    // its own floor, so a floor made bigger on its own gives its rooms the room.
    const nexa::planning::Footprint F = levels[li].footprint.x_m > 0.0 && levels[li].footprint.y_m > 0.0 ? levels[li].footprint : footprint;
    const double lx0 = -F.x_m / 2.0 + exterior_wall_thickness_m, lx1 = F.x_m / 2.0 - exterior_wall_thickness_m;
    const double ly0 = -F.y_m / 2.0 + exterior_wall_thickness_m, ly1 = F.y_m / 2.0 - exterior_wall_thickness_m;
    if (lx1 - lx0 <= 0.0 || ly1 - ly0 <= 0.0) { out.unresolved.push_back("on " + levels[li].name + " there is no room left once its walls are built"); continue; }

    // The spine runs along the longer axis so the bands either side are as deep as possible.
    const double width = lx1 - lx0, depth = ly1 - ly0;
    const bool spine_along_x = width >= depth;
    const double across_from = spine_along_x ? ly0 : lx0;
    const double across_to = spine_along_x ? ly1 : lx1;
    const double along_from = spine_along_x ? lx0 : ly0;
    const double along_to = spine_along_x ? lx1 : ly1;

    const double across_mid = (across_from + across_to) / 2.0;
    const double spine_lo = across_mid - opt.corridor_m / 2.0, spine_hi = across_mid + opt.corridor_m / 2.0;
    if (spine_lo - across_from < opt.min_room_side_m || across_to - spine_hi < opt.min_room_side_m) {
      out.unresolved.push_back("on " + levels[li].name + " there is not enough depth either side of a corridor to hold a room");
      continue;
    }

    // Split the spaces between the two bands, largest first, each going to the emptier band: a stable, area-balanced
    // division that does not depend on the order the model happened to name things in.
    std::vector<detail::SpaceInstance> band[2];
    double band_area[2] = {0.0, 0.0};
    std::vector<detail::SpaceInstance> ordered = here;
    std::stable_sort(ordered.begin(), ordered.end(), [](const detail::SpaceInstance& a, const detail::SpaceInstance& b) { return a.min_area_m2 > b.min_area_m2; });
    for (const auto& inst : ordered) {
      const int which = band_area[0] <= band_area[1] ? 0 : 1;
      band[which].push_back(inst);
      band_area[which] += inst.min_area_m2 > 0.0 ? inst.min_area_m2 : 1.0;
    }

    bool level_failed = false;
    for (int b = 0; b < 2 && !level_failed; ++b) {
      if (band[b].empty()) continue;
      const double band_lo = b == 0 ? across_from : spine_hi;
      const double band_hi = b == 0 ? spine_lo : across_to;
      std::vector<double> weights;
      weights.reserve(band[b].size());
      for (const auto& inst : band[b]) weights.push_back(inst.min_area_m2 > 0.0 ? inst.min_area_m2 : 1.0);
      const std::vector<double> cuts = detail::sliceProportionally(along_from, along_to, weights, opt.min_room_side_m);
      if (cuts.empty()) {
        out.unresolved.push_back("on " + levels[li].name + ", " + std::to_string(band[b].size()) + " space(s) cannot each be given at least "
                                 + detail::trimNumber(opt.min_room_side_m) + " m across a run of " + detail::trimNumber(along_to - along_from) + " m");
        level_failed = true;
        break;
      }
      for (std::size_t i = 0; i < band[b].size(); ++i) {
        const auto& inst = band[b][i];
        SpaceRegion region;
        region.id = inst.id;
        region.part_id = inst.part_id;
        region.name = inst.name;
        region.level = level;
        if (spine_along_x) { region.x0 = cuts[i]; region.x1 = cuts[i + 1]; region.y0 = band_lo; region.y1 = band_hi; }
        else               { region.y0 = cuts[i]; region.y1 = cuts[i + 1]; region.x0 = band_lo; region.x1 = band_hi; }

        if (inst.min_area_m2 > 0.0 && region.area_m2() + 1e-6 < inst.min_area_m2) {
          out.unresolved.push_back(inst.name + " needs " + detail::trimNumber(inst.min_area_m2) + " m2 but only "
                                   + detail::trimNumber(region.area_m2()) + " m2 is left for it on " + levels[li].name);
          level_failed = true;
          break;
        }

        // the partition between this space and the corridor, and the door through it. The run belongs to the REGION
        // (the room as laid out, "kitchen#1"), so the envelope hangs it under the room's own entity; until 2026-10-03 it
        // belonged to the part, and the envelope then raised a container the size of the whole house named after the
        // room (the kitchen's card read the house's size, N7)
        WallRun run;
        run.id = "layout/" + region.id + "/access";
        run.part_id = region.id;
        run.level = level;
        run.side = "interior";
        // as tall as its storey, so a room's walls reach the floor above (N8 step 2: they stood 2.7 m in a 3.5 m storey)
        run.height_m = levels[li].height_m > 0.0 ? levels[li].height_m : opt.wall_height_m;
        run.thickness_m = opt.partition_thickness_m;
        const double spine_edge = b == 0 ? spine_lo : spine_hi;
        if (spine_along_x) { run.x0 = region.x0; run.x1 = region.x1; run.y0 = spine_edge; run.y1 = spine_edge; }
        else               { run.y0 = region.y0; run.y1 = region.y1; run.x0 = spine_edge; run.x1 = spine_edge; }

        const double run_length = std::hypot(run.x1 - run.x0, run.y1 - run.y0);
        if (run_length + 1e-6 < opt.door_width_m) {
          out.unresolved.push_back(inst.name + " is too narrow on the corridor side to fit a door");
          level_failed = true;
          break;
        }
        Opening door;
        door.part_id = region.id + "/door";
        door.kind = "door";
        door.wall_id = run.id;
        door.offset_m = (run_length - opt.door_width_m) / 2.0;   // centred
        door.width_m = opt.door_width_m;
        door.height_m = opt.door_height_m;

        region.access_wall_id = run.id;
        region.door_offset_m = door.offset_m;
        out.regions.push_back(region);
        out.partitions.push_back(run);
        out.doors.push_back(door);

        // the partition to the previous space in this band, so neighbours are separated as well as enclosed
        if (i > 0) {
          WallRun between;
          between.id = "layout/" + band[b][i - 1].id + "|" + inst.id;
          between.part_id = region.id;
          between.level = level;
          between.side = "interior";
          between.height_m = run.height_m;
          between.thickness_m = opt.partition_thickness_m;
          if (spine_along_x) { between.x0 = between.x1 = cuts[i]; between.y0 = band_lo; between.y1 = band_hi; }
          else               { between.y0 = between.y1 = cuts[i]; between.x0 = band_lo; between.x1 = band_hi; }
          out.partitions.push_back(between);
        }
      }
    }
  }

  // ---- who ends up next to whom, read off the finished regions rather than assumed from the algorithm
  for (std::size_t i = 0; i < out.regions.size(); ++i)
    for (std::size_t k = i + 1; k < out.regions.size(); ++k) {
      auto& a = out.regions[i];
      auto& b = out.regions[k];
      if (a.level != b.level) continue;
      const double eps = 1e-6;
      const bool share_x = a.x0 < b.x1 - eps && b.x0 < a.x1 - eps;
      const bool share_y = a.y0 < b.y1 - eps && b.y0 < a.y1 - eps;
      const bool touch_vertically = share_x && (std::fabs(a.y1 - b.y0) < eps || std::fabs(b.y1 - a.y0) < eps);
      const bool touch_horizontally = share_y && (std::fabs(a.x1 - b.x0) < eps || std::fabs(b.x1 - a.x0) < eps);
      if (touch_vertically || touch_horizontally) { a.adjacent.push_back(b.id); b.adjacent.push_back(a.id); }
    }

  // ---- and the result is checked against the request, not trusted because the algorithm ran to the end
  const auto failures = nexa::planning::checkLayout(out, programme, ix0, iy0, ix1, iy1);
  for (const auto& f : failures)
    if (std::find(out.unresolved.begin(), out.unresolved.end(), f) == out.unresolved.end()) out.unresolved.push_back(f);
  return out;
}

}  // namespace nexa::creation
