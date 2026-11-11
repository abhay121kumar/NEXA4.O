// nexa::planning — one band of a level's layout: its frame, the planner's own rule for sharing its length, the regions
// built from a share, and the hard checks every share must pass (pre-N11 learning checkpoint L1, 2026-10-19; plan
// docs/roadmap/PRE-N11-LEARNING-CHECKPOINT-PLAN-2026-10-19.md section 3).
//
// Until L1 these lived inside creation's layoutSpaces. They are here, pure, so ONE rule serves three users: the layout
// planner builds with it, a learned proposal is validated with it, and the evaluation scores the planner's baseline and
// the model with it. Nothing here learns, and nothing here names a kind of room.
//
//   a level's interior -> a circulation spine along its longer axis -> two bands, one each side
//   a band (BandCase): its frame (where it runs, how deep it is) and the spaces it holds, in order
//   cuts: where one space ends and the next begins along the band; the planner's rule is sliceProportionally
//   buildBand: the regions, the partition to the spine with a door, the partition between neighbours
//   validateBandWidths: the planner's own side rule, then checkLayout over the regions built - refused, never adjusted
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "nexa/planning/space_programme.hpp"

namespace nexa::planning {

struct LayoutOptions {
  double corridor_m = 1.2;             // the circulation spine: wide enough to walk and to carry a stair
  double partition_thickness_m = 0.12;
  double door_width_m = 0.9, door_height_m = 2.1;
  double min_room_side_m = 1.8;        // below this a "room" is a cupboard; the layout says so rather than drawing it
  double wall_height_m = 2.7;
};

/** One space in a band, in band order. `area_said`: its minimum area came from the request or the understanding.
 *  `share_m2`: its weight when nobody gave its area, by what it is for (vocabulary roomShareOf, 2026-11-07); 0 when the
 *  case carries none, and the space shares evenly as before. */
struct BandSpaceCase {
  std::string id, part_id, name;
  double min_area_m2 = 0.0;
  bool area_said = false;
  std::string beside;   // the part id of the space it stands beside (checkpoint G), or empty
  double share_m2 = 0.0;
};

/** A space's weight in its band: the area it must have, else its share by what it is for, else one. */
inline double spaceWeight(const BandSpaceCase& s) { return s.min_area_m2 > 0.0 ? s.min_area_m2 : s.share_m2 > 0.0 ? s.share_m2 : 1.0; }

/** One band of one level, in the planner's own frame (metres, footprint frame, origin centred). */
struct BandCase {
  int level = 0, band = 0;
  std::string level_name;
  bool spine_along_x = true;
  double along_from = 0, along_to = 0;   // where the band runs along the spine
  double band_lo = 0, band_hi = 0;       // across the spine: the band's two edges
  double spine_edge = 0;                 // the edge on the spine (where the doors are)
  double height_m = 2.7;                 // the storey's height: the partitions reach the floor above
  double interior_x0 = 0, interior_y0 = 0, interior_x1 = 0, interior_y1 = 0;   // the level's interior, for containment
  std::vector<BandSpaceCase> spaces;
  double run_m() const { return along_to - along_from; }
  double depth_m() const { return band_hi - band_lo; }

  Json toJson() const {
    Json s = Json::array();
    for (const auto& x : spaces) {
      Json one{{"id", x.id}, {"part_id", x.part_id}, {"name", x.name}, {"min_area_m2", x.min_area_m2}, {"area_said", x.area_said}};
      if (x.share_m2 > 0.0) one["share_m2"] = x.share_m2;   // only when it has one, so a case without is written as before
      s.push_back(one);
    }
    return Json{{"level", level}, {"band", band}, {"level_name", level_name}, {"spine_along_x", spine_along_x}, {"along_from", along_from}, {"along_to", along_to},
                {"band_lo", band_lo}, {"band_hi", band_hi}, {"spine_edge", spine_edge}, {"height_m", height_m},
                {"interior", {interior_x0, interior_y0, interior_x1, interior_y1}}, {"spaces", s}};
  }
  /** Reads a case back; false (and `why`) when it is not one: a band with no length or depth, no spaces, a number that
   *  is not finite, an interior that does not hold the band. */
  static bool fromJson(const Json& j, BandCase& c, std::string& why) {
    try {
      BandCase b;
      b.level = j.value("level", 0); b.band = j.value("band", 0); b.level_name = j.value("level_name", std::string());
      b.spine_along_x = j.value("spine_along_x", true);
      b.along_from = j.at("along_from").get<double>(); b.along_to = j.at("along_to").get<double>();
      b.band_lo = j.at("band_lo").get<double>(); b.band_hi = j.at("band_hi").get<double>();
      b.spine_edge = j.at("spine_edge").get<double>(); b.height_m = j.value("height_m", 2.7);
      const auto in = j.at("interior").get<std::vector<double>>();
      if (in.size() != 4) { why = "the interior must be four numbers"; return false; }
      b.interior_x0 = in[0]; b.interior_y0 = in[1]; b.interior_x1 = in[2]; b.interior_y1 = in[3];
      for (const auto& x : j.at("spaces")) {
        BandSpaceCase s; s.id = x.value("id", std::string()); s.part_id = x.value("part_id", std::string()); s.name = x.value("name", std::string());
        s.min_area_m2 = x.value("min_area_m2", 0.0); s.area_said = x.value("area_said", false); s.share_m2 = x.value("share_m2", 0.0);
        b.spaces.push_back(s);
      }
      for (double v : {b.along_from, b.along_to, b.band_lo, b.band_hi, b.spine_edge, b.height_m, b.interior_x0, b.interior_y0, b.interior_x1, b.interior_y1})
        if (!std::isfinite(v)) { why = "the case holds a number that is not finite"; return false; }
      for (const auto& s : b.spaces) if (!std::isfinite(s.min_area_m2) || s.min_area_m2 < 0.0 || s.id.empty()) { why = "a space has no id or an area that is not a finite, non-negative number"; return false; }
      if (b.run_m() <= 0.0 || b.depth_m() <= 0.0) { why = "the band has no length or no depth"; return false; }
      if (b.spaces.empty()) { why = "the band holds no space"; return false; }
      c = std::move(b);
      return true;
    } catch (const std::exception& e) { why = std::string("the case cannot be read: ") + e.what(); return false; }
  }
};

namespace band_detail {
inline std::string trimNumber(double v) { char buf[32]; std::snprintf(buf, sizeof buf, "%.1f", v); return buf; }
}  // namespace band_detail

/**
 * The planner's own rule (unchanged since it lived in creation): slice `span` (a 1-D extent) into one piece per weight,
 * in proportion, never below `min_piece`. Returns the cut positions including both ends, so piece i runs from cuts[i]
 * to cuts[i+1]. Empty when it cannot be done.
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

/** The planner's weights for a band: each space's area, else its share by what it is for, else one. */
inline std::vector<double> baselineWeights(const BandCase& c) {
  std::vector<double> w; w.reserve(c.spaces.size());
  for (const auto& s : c.spaces) w.push_back(spaceWeight(s));
  return w;
}
/** The planner's cuts for a band (empty when the band cannot give every space its minimum side). */
inline std::vector<double> baselineCuts(const BandCase& c, const LayoutOptions& opt) {
  return sliceProportionally(c.along_from, c.along_to, baselineWeights(c), opt.min_room_side_m);
}
inline std::vector<double> widthsOfCuts(const std::vector<double>& cuts) {
  std::vector<double> w; for (std::size_t i = 0; i + 1 < cuts.size(); ++i) w.push_back(cuts[i + 1] - cuts[i]);
  return w;
}

/** A level divided into its bands, or why it cannot be: the frame and the assignment the planner has always used. */
struct LevelBands { std::string unresolved; std::vector<BandCase> bands; };

/**
 * One level: its interior (lx0..ly1, footprint frame), a circulation spine along the longer axis, two bands either side,
 * and the spaces split between the bands largest first, each going to the emptier band - a stable, area-balanced
 * division that does not depend on the order the spaces were named in. `here`: the spaces of this level in programme
 * order. Moved here unchanged from creation (L1, 2026-10-19), so the planner and the synthetic cases share it.
 */
inline LevelBands levelBands(int level, const std::string& level_name, double height_m, double lx0, double ly0, double lx1, double ly1,
                             const std::vector<BandSpaceCase>& here, const LayoutOptions& opt) {
  LevelBands out;
  if (lx1 - lx0 <= 0.0 || ly1 - ly0 <= 0.0) { out.unresolved = "on " + level_name + " there is no room left once its walls are built"; return out; }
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
    out.unresolved = "on " + level_name + " there is not enough depth either side of a corridor to hold a room";
    return out;
  }
  std::vector<BandSpaceCase> band[2];
  double band_area[2] = {0.0, 0.0};
  // Spaces asked to stand beside each other (2026-10-31, checkpoint G of the owner's ruling, answer 7) go as one unit: into
  // the same band, one after the other, so the cut between them is the wall they share. Every other space is a unit of its
  // own, so a level with no such ask is laid out exactly as before: the units largest first, each to the emptier band.
  std::vector<std::vector<BandSpaceCase>> units;
  {
    std::vector<bool> taken(here.size(), false);
    for (std::size_t i = 0; i < here.size(); ++i) {
      if (taken[i]) continue;
      taken[i] = true;
      std::vector<BandSpaceCase> unit{here[i]};
      for (std::size_t k = 0; k < here.size(); ++k) {
        if (taken[k]) continue;
        const bool pair = (!here[i].beside.empty() && here[k].part_id == here[i].beside) || (!here[k].beside.empty() && here[k].beside == here[i].part_id);
        if (pair) { unit.push_back(here[k]); taken[k] = true; break; }
      }
      units.push_back(unit);
    }
  }
  // which band a space goes to, and in what order, by the areas people gave only - exactly as before 2026-11-07. The share
  // by use (spaceWeight) only divides a band's length (baselineWeights): when it chose the bands too, the bedroom moved to
  // the end of the band where the stair stands and lost its bed (mistake 200), so it does not.
  auto unitArea = [](const std::vector<BandSpaceCase>& u) { double a = 0.0; for (const auto& s : u) a += s.min_area_m2 > 0.0 ? s.min_area_m2 : 1.0; return a; };
  auto unitLargest = [](const std::vector<BandSpaceCase>& u) { double a = 0.0; for (const auto& s : u) a = std::max(a, s.min_area_m2); return a; };
  std::stable_sort(units.begin(), units.end(), [&](const std::vector<BandSpaceCase>& a, const std::vector<BandSpaceCase>& b) { return unitLargest(a) > unitLargest(b); });
  for (const auto& unit : units) {
    const int which = band_area[0] <= band_area[1] ? 0 : 1;
    for (const auto& inst : unit) band[which].push_back(inst);
    band_area[which] += unitArea(unit);
  }
  for (int b = 0; b < 2; ++b) {
    if (band[b].empty()) continue;
    BandCase bc;
    bc.level = level; bc.band = b; bc.level_name = level_name; bc.spine_along_x = spine_along_x;
    bc.along_from = along_from; bc.along_to = along_to;
    bc.band_lo = b == 0 ? across_from : spine_hi;
    bc.band_hi = b == 0 ? spine_lo : across_to;
    bc.spine_edge = b == 0 ? spine_lo : spine_hi;
    bc.height_m = height_m;
    bc.interior_x0 = lx0; bc.interior_y0 = ly0; bc.interior_x1 = lx1; bc.interior_y1 = ly1;
    bc.spaces = band[b];
    out.bands.push_back(bc);
  }
  return out;
}

/**
 * The regions of one band from its cuts, appended to `out` in the planner's order: each region, the partition on the
 * spine side, its door, then the partition to the previous space. Stops at the first space that cannot be built (too
 * small for its area, too narrow for a door) and returns why; empty when every space was built.
 */
inline std::string buildBand(const BandCase& c, const std::vector<double>& cuts, const LayoutOptions& opt, LayoutPlan& out) {
  if (cuts.size() != c.spaces.size() + 1) return "the cuts do not give one piece per space";
  for (std::size_t i = 0; i < c.spaces.size(); ++i) {
    const auto& inst = c.spaces[i];
    SpaceRegion region;
    region.id = inst.id;
    region.part_id = inst.part_id;
    region.name = inst.name;
    region.level = c.level;
    if (c.spine_along_x) { region.x0 = cuts[i]; region.x1 = cuts[i + 1]; region.y0 = c.band_lo; region.y1 = c.band_hi; }
    else                 { region.y0 = cuts[i]; region.y1 = cuts[i + 1]; region.x0 = c.band_lo; region.x1 = c.band_hi; }

    if (inst.min_area_m2 > 0.0 && region.area_m2() + 1e-6 < inst.min_area_m2)
      return inst.name + " needs " + band_detail::trimNumber(inst.min_area_m2) + " m2 but only " + band_detail::trimNumber(region.area_m2()) + " m2 is left for it on " + c.level_name;

    // the partition between this space and the corridor, and the door through it. The run belongs to the REGION (the
    // room as laid out, "kitchen#1"), so the envelope hangs it under the room's own entity (N7)
    WallRun run;
    run.id = "layout/" + region.id + "/access";
    run.part_id = region.id;
    run.level = c.level;
    run.side = "interior";
    run.height_m = c.height_m;
    run.thickness_m = opt.partition_thickness_m;
    if (c.spine_along_x) { run.x0 = region.x0; run.x1 = region.x1; run.y0 = c.spine_edge; run.y1 = c.spine_edge; }
    else                 { run.y0 = region.y0; run.y1 = region.y1; run.x0 = c.spine_edge; run.x1 = c.spine_edge; }

    const double run_length = std::hypot(run.x1 - run.x0, run.y1 - run.y0);
    if (run_length + 1e-6 < opt.door_width_m) return inst.name + " is too narrow on the corridor side to fit a door";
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
      between.id = "layout/" + c.spaces[i - 1].id + "|" + inst.id;
      between.part_id = region.id;
      between.level = c.level;
      between.side = "interior";
      between.height_m = run.height_m;
      between.thickness_m = opt.partition_thickness_m;
      if (c.spine_along_x) { between.x0 = between.x1 = cuts[i]; between.y0 = c.band_lo; between.y1 = c.band_hi; }
      else                 { between.y0 = between.y1 = cuts[i]; between.x0 = c.band_lo; between.x1 = c.band_hi; }
      out.partitions.push_back(between);
    }
  }
  return {};
}

/** Cuts from widths, in band order, starting at the band's start. Empty when the widths are not one finite positive
 *  number per space or do not fill the band (within a millimetre): such widths are refused, never stretched. */
inline std::vector<double> cutsFromWidths(const BandCase& c, const std::vector<double>& widths, std::string* why = nullptr) {
  if (widths.size() != c.spaces.size()) { if (why) *why = "the proposal gives " + std::to_string(widths.size()) + " widths for " + std::to_string(c.spaces.size()) + " spaces"; return {}; }
  double sum = 0.0;
  for (double w : widths) { if (!std::isfinite(w) || w <= 0.0) { if (why) *why = "the proposal holds a width that is not a finite positive length"; return {}; } sum += w; }
  if (std::fabs(sum - c.run_m()) > 1e-3) { if (why) *why = "the proposed widths add up to " + band_detail::trimNumber(sum) + " m, not the band's " + band_detail::trimNumber(c.run_m()) + " m"; return {}; }
  std::vector<double> cuts{c.along_from};
  double at = c.along_from;
  for (double w : widths) { at += w; cuts.push_back(at); }
  return cuts;
}

/**
 * Every hard check a share of the band must pass before it may be built: one finite positive width per space that
 * together fill the band; each space at least the planner's minimum side; then the regions built from it must pass
 * checkLayout (inside the level, no overlap, each space's area, exactly one door each). Returns the failures; empty
 * means the share holds. Nothing is adjusted: a share that fails is refused as it is.
 */
inline std::vector<std::string> validateBandWidths(const BandCase& c, const std::vector<double>& widths, const LayoutOptions& opt) {
  std::vector<std::string> failures;
  std::string why;
  const std::vector<double> cuts = cutsFromWidths(c, widths, &why);
  if (cuts.empty()) { failures.push_back(why); return failures; }
  for (std::size_t i = 0; i < widths.size(); ++i)
    if (widths[i] + 1e-9 < opt.min_room_side_m)
      failures.push_back(c.spaces[i].name + " would be " + band_detail::trimNumber(widths[i]) + " m along the corridor, less than the " + band_detail::trimNumber(opt.min_room_side_m) + " m a space needs");
  LayoutPlan scratch;
  const std::string built = buildBand(c, cuts, opt, scratch);
  if (!built.empty()) failures.push_back(built);
  // the same validator the whole layout must survive, over this band's regions and the spaces it holds
  std::vector<RequestedSpace> sub;
  for (const auto& s : c.spaces) {
    auto it = std::find_if(sub.begin(), sub.end(), [&](const RequestedSpace& r) { return r.part_id == s.part_id; });
    if (it == sub.end()) { RequestedSpace r; r.part_id = s.part_id; r.name = s.name; r.quantity = 1; r.min_area_m2 = s.min_area_m2; sub.push_back(r); }
    else ++it->quantity;
  }
  if (built.empty())
    for (const auto& f : checkLayout(scratch, sub, c.interior_x0, c.interior_y0, c.interior_x1, c.interior_y1))
      if (std::find(failures.begin(), failures.end(), f) == failures.end()) failures.push_back(f);
  return failures;
}

}  // namespace nexa::planning
