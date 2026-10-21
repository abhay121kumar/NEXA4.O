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

#include "nexa/foundation/logger.hpp"
#include "nexa/planning/band_layout.hpp"
#include "nexa/planning/layout_proposer.hpp"
#include "nexa/planning/space_programme.hpp"

namespace nexa::creation {

using nexa::planning::LayoutPlan;
using nexa::planning::Level;
using nexa::planning::Opening;
using nexa::planning::RequestedSpace;
using nexa::planning::SpaceRegion;
using nexa::planning::WallRun;

// the options, the band frame, the proportional slice and the regions-from-cuts builder live in planning/band_layout.hpp
// since the pre-N11 learning checkpoint (2026-10-19): one rule for this planner, for validating a learned proposal and
// for the evaluation that compares them
using LayoutOptions = nexa::planning::LayoutOptions;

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

using nexa::planning::sliceProportionally;   // the planner's rule, in planning/band_layout.hpp
}  // namespace detail

/**
 * Lay `programme` out across `levels` inside `footprint`. Every space gets a region, a partition and a door, or the
 * plan comes back with `unresolved` saying which space could not be given one and why.
 *
 * `exterior_wall_thickness_m` is taken off every side, because a space must sit inside the envelope, not through it.
 */
inline LayoutPlan layoutSpaces(const std::vector<RequestedSpace>& programme, const std::vector<Level>& levels,
                               const nexa::planning::Footprint& footprint, double exterior_wall_thickness_m,
                               const LayoutOptions& opt = {}, const nexa::planning::ILayoutProposer* proposer = nullptr) {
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
    // the frame (a spine along the longer axis, a band each side) and the split of the spaces between the bands, largest
    // first to the emptier band: planning/band_layout.hpp levelBands, the same rule the synthetic cases use (L1)
    std::vector<nexa::planning::BandSpaceCase> spacesHere;
    for (const auto& inst : here) spacesHere.push_back({inst.id, inst.part_id, inst.name, inst.min_area_m2, inst.min_area_m2 > 0.0});
    // as tall as its storey, so a room's walls reach the floor above (N8 step 2: they stood 2.7 m in a 3.5 m storey)
    const double storeyHeight = levels[li].height_m > 0.0 ? levels[li].height_m : opt.wall_height_m;
    const nexa::planning::LevelBands lb = nexa::planning::levelBands(level, levels[li].name, storeyHeight, lx0, ly0, lx1, ly1, spacesHere, opt);
    if (!lb.unresolved.empty()) { out.unresolved.push_back(lb.unresolved); continue; }

    for (const auto& bc : lb.bands) {
      std::vector<double> cuts = nexa::planning::baselineCuts(bc, opt);
      if (cuts.empty()) {
        out.unresolved.push_back("on " + levels[li].name + ", " + std::to_string(bc.spaces.size()) + " space(s) cannot each be given at least "
                                 + detail::trimNumber(opt.min_room_side_m) + " m across a run of " + detail::trimNumber(bc.run_m()) + " m");
        break;
      }
      // a learned proposal, when the composition root gave a proposer: validated by the hard checks, recorded, and built
      // only in "use" mode and only when it passes; a refused proposal is never adjusted (pre-N11 learning checkpoint)
      if (proposer) {
        nexa::planning::BandProposalRecord record = nexa::planning::proposeBand(*proposer, bc, cuts, opt);
        if (record.used) cuts = nexa::planning::cutsFromWidths(bc, record.widths);
        record.built_widths = nexa::planning::widthsOfCuts(cuts);
        record.band_case = bc.toJson();
        NEXA_LOG_INFO("Layout proposal : " + record.line());
        out.learning.push_back(record.toJson());
      }
      const std::string failed = nexa::planning::buildBand(bc, cuts, opt, out);
      if (!failed.empty()) { out.unresolved.push_back(failed); break; }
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
