// nexa::creation::procedural — the storey constraint solver (checkpoint N6): a laid-out ConstructionPlan becomes a
// physically consistent arrangement, or construction is refused with the reason.
//
// The layout step (storey_planner) turns the universal plan's roles and relations into levels, runs, openings, stairs
// and a roof, filling defaults where nothing was said. This step checks that arrangement against the constraints a
// storeyed building must satisfy, repairs what can be repaired deterministically, and reports every constraint with
// its outcome and explanation:
//
//   HARD  level_ordering            what the plan says is above stands higher
//         support_continuity        each storey rests on the storey below (walls reach its floor); the lowest on the ground
//         opening_in_wall_bounds    every opening lies within its run, sill and head within the wall
//         openings_non_overlapping  openings on one run do not overlap
//         stair_connects_levels     a stair joins two adjacent storeys and fits the footprint
//         roof_supported            the roof sits on the top storey
//         foundation_below          the foundation lies under the lowest storey and nothing rests under it
//         units_and_dimensions      every number is finite, positive and in metres
//   SOFT  min_clearance             openings keep a small gap between them
//         storey_height_in_range    a storey is between 2 m and 6 m
//         footprint_aspect          the footprint is not a corridor
//         stated_sizes_honoured     a size the understanding stated was kept, not clamped
//
// Rules the owner set: the solver receives no coordinate from the model as an authoritative value (the universal plan
// has none; stated sizes are hints, checked and recorded when rejected); every hard constraint is satisfied or
// construction is refused; soft trade-offs are recorded; the same inputs and seed reproduce the same result; when the
// iteration limit is reached the best validated partial result is returned, marked incomplete.
#pragma once

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "nexa/planning/construction_plan.hpp"
#include "nexa/planning/opening_copies.hpp"
#include "nexa/planning/physical_system_plan.hpp"

namespace nexa::creation::procedural {

struct SolverOptions {
  unsigned seed = 1;                 // breaks ties among equal alternatives (which run takes an opening that does not fit); nothing else
  int max_iterations = 8;            // evaluate-repair rounds before the best validated partial result is returned, marked incomplete
  double min_opening_gap_m = 0.3, min_storey_m = 2.0, max_storey_m = 6.0, max_aspect = 3.0;
  double default_storey_m = 2.7, footprint_x_m = 8.0, footprint_y_m = 6.0;
};

struct ConstraintResult { std::string name; bool hard = true; bool satisfied = false; std::string explanation, repair; };

struct SolveReport {
  std::vector<ConstraintResult> constraints;
  std::vector<std::string> trade_offs;   // soft constraints given up or stated values replaced, in words
  int iterations = 0; bool complete = true; unsigned seed = 1;
  bool hardSatisfied() const { return std::all_of(constraints.begin(), constraints.end(), [](const ConstraintResult& c) { return !c.hard || c.satisfied; }); }
  std::vector<std::string> unsatisfied(bool hardOnly) const { std::vector<std::string> out; for (const auto& c : constraints) if (!c.satisfied && (!hardOnly || c.hard)) out.push_back(c.name + ": " + c.explanation); return out; }
  const ConstraintResult* find(const std::string& name) const { for (const auto& c : constraints) if (c.name == name) return &c; return nullptr; }
  nexa::foundation::Json toJson() const {
    nexa::foundation::Json j{{"iterations", iterations}, {"complete", complete}, {"seed", seed}, {"hard_satisfied", hardSatisfied()}, {"trade_offs", trade_offs}, {"constraints", nexa::foundation::Json::array()}};
    for (const auto& c : constraints) j["constraints"].push_back({{"name", c.name}, {"hard", c.hard}, {"satisfied", c.satisfied}, {"explanation", c.explanation}, {"repair", c.repair}});
    return j;
  }
};

namespace solver_detail {
using nexa::planning::ConstructionPlan;
using nexa::planning::PhysicalSystemPlan;
inline bool finitePositive(double v) { return std::isfinite(v) && v > 0.0; }
inline std::string num(double v) { char b[32]; std::snprintf(b, sizeof b, "%.2f", v); return b; }
inline int levelIndex(const ConstructionPlan& cp, const std::string& partId) { for (const auto& L : cp.levels) if (L.part_id == partId) return L.index; return -1; }
inline double runLength(const nexa::planning::WallRun& w) { return std::hypot(w.x1 - w.x0, w.y1 - w.y0); }

/** A run as a person says it: "the front of the First Floor", "the left side of the Ground Floor", "a wall inside the
 *  Ground Floor" - never its plan key ("walls_2/south_1"), which a refusal used to show (2026-10-21). */
inline std::string runWords(const ConstructionPlan& cp, const nexa::planning::WallRun& w) {
  std::string level = "the building";
  for (const auto& L : cp.levels) if (L.index == w.level) level = "the " + L.name;
  const std::string side = nexa::planning::wordOfSide(w.side);
  if (side == "front" || side == "back") return "the " + side + " of " + level;
  if (side == "left" || side == "right") return "the " + side + " side of " + level;
  return "a wall inside " + level;
}
/** An opening as a person reads it, the way the envelope names its panel: "window 13", "door", "door of the Kitchen". */
inline std::string openingWords(const ConstructionPlan& cp, const std::string& key) {
  if (const std::size_t slash = key.find('/'); slash != std::string::npos) { const std::string room = key.substr(0, slash); return "door of the " + cp.nameOf(room.substr(0, room.find('#'))); }
  const std::size_t hash = key.find('#');
  return cp.nameOf(key.substr(0, hash)) + (hash == std::string::npos ? std::string() : " " + key.substr(hash + 1));
}
/** "a", "a and b", "a, b and c". */
inline std::string spoken(const std::vector<std::string>& items) {
  std::string s;
  for (std::size_t i = 0; i < items.size(); ++i) s += (i == 0 ? "" : i + 1 == items.size() ? " and " : ", ") + items[i];
  return s;
}

/** What breaks the three opening rules on one run: outside the run or its wall, overlapping, closer than the gap. */
struct RunIssues {
  std::vector<const nexa::planning::Opening*> outside;
  std::vector<std::pair<const nexa::planning::Opening*, const nexa::planning::Opening*>> overlapping;
  std::vector<std::pair<std::pair<const nexa::planning::Opening*, const nexa::planning::Opening*>, double>> close;
  bool broken() const { return !outside.empty() || !overlapping.empty() || !close.empty(); }
};
/**
 * The three opening rules, run by run: one rule for the check (evaluate) and for the repair, which touches only the
 * runs named here (2026-10-21: four windows added at the front of the First Floor moved the Ground Floor's door and
 * window, because every run of the home was spread again). `noRun`: openings whose run does not exist.
 */
inline std::map<std::string, RunIssues> openingIssues(const ConstructionPlan& cp, const SolverOptions& o, std::vector<const nexa::planning::Opening*>* noRun = nullptr) {
  std::map<std::string, RunIssues> out;
  std::map<std::string, std::vector<const nexa::planning::Opening*>> perRun;
  for (const auto& op : cp.openings) {
    const auto it = std::find_if(cp.walls.begin(), cp.walls.end(), [&](const nexa::planning::WallRun& w) { return w.id == op.wall_id; });
    if (it == cp.walls.end()) { if (noRun) noRun->push_back(&op); continue; }
    const double len = runLength(*it);
    if (op.offset_m < -1e-6 || op.offset_m + op.width_m > len + 1e-6 || op.sill_m < -1e-6 || op.sill_m + op.height_m > it->height_m - 0.05 + 1e-6) out[op.wall_id].outside.push_back(&op);
    perRun[op.wall_id].push_back(&op);
  }
  // two openings are in each other's way only when they share height as well as length along the run (2026-11-06: a
  // facade section's small pane stands above its tall panel, one over the other by design); an opening that keeps its
  // place (placed by the section) is never counted against another
  auto sharesHeight = [](const nexa::planning::Opening* a, const nexa::planning::Opening* b) {
    return a->sill_m < b->sill_m + b->height_m - 1e-6 && b->sill_m < a->sill_m + a->height_m - 1e-6;
  };
  for (auto& [run, list] : perRun) {
    std::sort(list.begin(), list.end(), [](const nexa::planning::Opening* a, const nexa::planning::Opening* b) { return a->offset_m < b->offset_m; });
    for (std::size_t k = 1; k < list.size(); ++k) {
      if (list[k]->keeps_place) continue;
      // the nearest earlier opening that shares this one's height decides the gap
      const nexa::planning::Opening* before = nullptr;
      for (std::size_t j = 0; j < k; ++j) if (!list[j]->keeps_place && sharesHeight(list[j], list[k]) && (!before || list[j]->offset_m + list[j]->width_m > before->offset_m + before->width_m)) before = list[j];
      if (!before) continue;
      const double gap = list[k]->offset_m - (before->offset_m + before->width_m);
      if (gap < -1e-6) out[run].overlapping.push_back({before, list[k]});
      else if (gap < o.min_opening_gap_m - 1e-6) out[run].close.push_back({{before, list[k]}, gap});
    }
  }
  return out;
}

/** Evaluate every constraint against the plan as it stands. Pure. */
inline std::vector<ConstraintResult> evaluate(const ConstructionPlan& cp, const PhysicalSystemPlan& g, const SolverOptions& o) {
  std::vector<ConstraintResult> out;
  auto add = [&](const char* name, bool hard, bool ok, const std::string& why) { out.push_back({name, hard, ok, why, ""}); };

  // ---- H units_and_dimensions
  { std::vector<std::string> bad;
    if (!finitePositive(cp.footprint.x_m) || !finitePositive(cp.footprint.y_m)) bad.push_back("footprint");
    for (const auto& L : cp.levels) if (!finitePositive(L.height_m) || !std::isfinite(L.elevation_m)) bad.push_back("storey '" + L.name + "'");
    for (const auto& L : cp.levels) if ((L.footprint.x_m != 0.0 || L.footprint.y_m != 0.0) && (!finitePositive(L.footprint.x_m) || !finitePositive(L.footprint.y_m))) bad.push_back("plan size of storey '" + L.name + "'");
    for (const auto& w : cp.walls) if (!finitePositive(w.height_m) || !finitePositive(w.thickness_m) || !finitePositive(runLength(w))) bad.push_back("run " + w.id);
    for (const auto& op : cp.openings) if (!finitePositive(op.width_m) || !finitePositive(op.height_m) || !std::isfinite(op.sill_m) || op.sill_m < 0.0 || !std::isfinite(op.offset_m)) bad.push_back("opening " + op.part_id);
    for (const auto& s : cp.stairs) if (!finitePositive(s.width_m) || !finitePositive(s.run_m)) bad.push_back("stair " + s.part_id);
    std::string list; for (const auto& b : bad) { if (!list.empty()) list += ", "; list += b; }
    add("units_and_dimensions", true, bad.empty(), bad.empty() ? "every size is a finite positive number of metres" : "not a usable size: " + list); }

  // ---- H level_ordering: what the universal plan says is above stands higher
  { std::vector<std::string> broken;
    for (const auto& c : g.spatial_constraints) {
      if (c.kind != "above" && c.kind != "below") continue;
      const std::string upper = c.kind == "above" ? c.a : c.b, lower = c.kind == "above" ? c.b : c.a;
      const int iu = levelIndex(cp, upper), il = levelIndex(cp, lower);
      if (iu < 0 || il < 0) continue;
      if (!(cp.levels[static_cast<std::size_t>(iu)].elevation_m > cp.levels[static_cast<std::size_t>(il)].elevation_m)) broken.push_back(cp.nameOf(upper) + " should stand above " + cp.nameOf(lower));
    }
    std::string list; for (const auto& b : broken) { if (!list.empty()) list += "; "; list += b; }
    add("level_ordering", true, broken.empty(), broken.empty() ? std::to_string(cp.levels.size()) + " storeys stand in the order the plan states" : list); }

  // ---- H support_continuity: the lowest storey rests on the ground; each storey above rests on the walls of the one below
  { std::vector<std::string> broken;
    if (!cp.levels.empty() && std::abs(cp.levels.front().elevation_m) > 1e-6) broken.push_back("the lowest storey does not rest on the ground (elevation " + num(cp.levels.front().elevation_m) + " m)");
    for (std::size_t i = 1; i < cp.levels.size(); ++i) {
      const auto& below = cp.levels[i - 1]; const auto& L = cp.levels[i];
      bool carried = false;
      for (const auto& w : cp.walls) if (w.level == below.index && below.elevation_m + w.height_m + 1e-6 >= L.elevation_m) carried = true;
      if (!carried) broken.push_back("nothing carries '" + L.name + "': the walls of '" + below.name + "' do not reach its floor at " + num(L.elevation_m) + " m");
    }
    // the plan's own support graph between storeys must not invert the stack
    for (const auto& e : g.support.edges) { const int a = levelIndex(cp, e.from), b = levelIndex(cp, e.to); if (a >= 0 && b >= 0 && a > b) broken.push_back("'" + cp.nameOf(e.from) + "' is said to support '" + cp.nameOf(e.to) + "' but stands above it"); }
    std::string list; for (const auto& b : broken) { if (!list.empty()) list += "; "; list += b; }
    add("support_continuity", true, broken.empty(), broken.empty() ? "every storey rests on the one below; the lowest on the ground" : list); }

  // ---- H opening_in_wall_bounds / H openings_non_overlapping / S min_clearance, said in a person's words (2026-10-21:
  //      "overlapping: window#22 and window#24 on walls_2/east_1" reached the owner as the reason a change was refused)
  { std::vector<std::string> outside, overlapping, close;
    std::vector<const nexa::planning::Opening*> noRun;
    for (const auto& [run, issues] : openingIssues(cp, o, &noRun)) {
      const auto it = std::find_if(cp.walls.begin(), cp.walls.end(), [&](const nexa::planning::WallRun& w) { return w.id == run; });
      const std::string where = it == cp.walls.end() ? run : runWords(cp, *it);
      if (!issues.outside.empty()) {
        std::vector<std::string> names; for (const auto* op : issues.outside) names.push_back(openingWords(cp, op->part_id));
        outside.push_back(spoken(names) + (names.size() == 1 ? " does" : " do") + " not fit on " + where);
      }
      for (const auto& [a, b] : issues.overlapping) overlapping.push_back(openingWords(cp, a->part_id) + " and " + openingWords(cp, b->part_id) + " overlap on " + where);
      for (const auto& [ab, gap] : issues.close) close.push_back(openingWords(cp, ab.first->part_id) + " and " + openingWords(cp, ab.second->part_id) + " on " + where + " (" + num(gap) + " m apart)");
    }
    for (const auto* op : noRun) outside.push_back(openingWords(cp, op->part_id) + " has no wall to stand in");
    auto join = [](const std::vector<std::string>& v) { std::string s; for (const auto& x : v) { if (!s.empty()) s += "; "; s += x; } return s; };
    add("opening_in_wall_bounds", true, outside.empty(), outside.empty() ? std::to_string(cp.openings.size()) + " openings lie within their runs and walls" : join(outside));
    add("openings_non_overlapping", true, overlapping.empty(), overlapping.empty() ? "no two openings on a run overlap" : join(overlapping));
    add("min_clearance", false, close.empty(), close.empty() ? "openings keep at least " + num(o.min_opening_gap_m) + " m between them" : "closer than " + num(o.min_opening_gap_m) + " m: " + join(close)); }

  // ---- H stair_connects_levels
  { std::vector<std::string> broken;
    for (const auto& s : cp.stairs) {
      const bool levelsExist = s.from_level >= 0 && s.to_level < static_cast<int>(cp.levels.size());
      if (!levelsExist) { broken.push_back(cp.nameOf(s.part_id) + " joins storeys that do not exist"); continue; }
      if (s.to_level != s.from_level + 1) broken.push_back(cp.nameOf(s.part_id) + " must join two adjacent storeys (" + std::to_string(s.from_level) + " -> " + std::to_string(s.to_level) + ")");
      // within BOTH storeys it joins (N8 step 2: storeys may have plan sizes of their own)
      const nexa::planning::Footprint W = cp.footprintWithin(s.from_level, s.to_level);
      if (s.x_m + s.run_m > W.x_m / 2.0 + 1e-6 || s.x_m < -W.x_m / 2.0 - 1e-6 || std::abs(s.y_m) > W.y_m / 2.0 + 1e-6) broken.push_back(cp.nameOf(s.part_id) + " runs outside the storeys it joins");
    }
    std::string list; for (const auto& b : broken) { if (!list.empty()) list += "; "; list += b; }
    add("stair_connects_levels", true, broken.empty(), broken.empty() ? (cp.stairs.empty() ? "no stair is planned" : std::to_string(cp.stairs.size()) + " stair(s) join adjacent storeys inside the footprint") : list); }

  // ---- H roof_supported, H foundation_below
  add("roof_supported", true, !cp.roof || !cp.levels.empty(), cp.roof ? (cp.levels.empty() ? "a roof with no storey to sit on" : "the roof sits on the top storey '" + cp.levels.back().name + "'") : "no roof named; the envelope adds an assumed one over the top storey");
  { bool ok = true; std::string why = cp.foundation_part_id.empty() ? "no foundation named; the lowest storey rests on the ground" : "'" + cp.nameOf(cp.foundation_part_id) + "' lies under the lowest storey";
    if (!cp.foundation_part_id.empty()) for (const auto& e : g.support.edges) if (e.to == cp.foundation_part_id && levelIndex(cp, e.from) >= 0) { ok = false; why = "'" + cp.nameOf(e.from) + "' is said to support the foundation: a storey cannot carry what carries it"; }
    add("foundation_below", true, ok, why); }

  // ---- S storey_height_in_range, S footprint_aspect
  { std::vector<std::string> odd; for (const auto& L : cp.levels) if (L.height_m < o.min_storey_m || L.height_m > o.max_storey_m) odd.push_back("'" + L.name + "' " + num(L.height_m) + " m");
    std::string list; for (const auto& b : odd) { if (!list.empty()) list += ", "; list += b; }
    add("storey_height_in_range", false, odd.empty(), odd.empty() ? "every storey is between " + num(o.min_storey_m) + " and " + num(o.max_storey_m) + " m" : "outside " + num(o.min_storey_m) + "-" + num(o.max_storey_m) + " m: " + list); }
  { // the envelope and every storey with a plan size of its own (N8 step 2): the worst of them is reported
    auto aspectOf = [](const nexa::planning::Footprint& f) { return std::max(f.x_m, f.y_m) / std::max(1e-9, std::min(f.x_m, f.y_m)); };
    double a = aspectOf(cp.footprint); std::string where = "footprint " + num(cp.footprint.x_m) + " m by " + num(cp.footprint.y_m) + " m";
    for (const auto& L : cp.levels) { const nexa::planning::Footprint f = cp.footprintOf(L.index); if (aspectOf(f) > a) { a = aspectOf(f); where = "'" + L.name + "' " + num(f.x_m) + " m by " + num(f.y_m) + " m"; } }
    add("footprint_aspect", false, a <= o.max_aspect, where + " (aspect " + num(a) + ")"); }
  return out;
}
}  // namespace solver_detail

/**
 * Evaluate, repair, re-evaluate: deterministic, seeded only for ties. Repairs never invent a part; they reorder, clamp,
 * spread and re-size what the layout produced, and every stated size they had to give up is recorded as a trade-off.
 */
inline SolveReport solveConstruction(nexa::planning::ConstructionPlan& cp, const nexa::planning::PhysicalSystemPlan& g, const SolverOptions& o = {}) {
  using namespace solver_detail;
  SolveReport rep; rep.seed = o.seed;
  std::set<std::string> repaired;   // constraint -> repaired once already: a second failure is unrepairable
  std::map<std::string, std::string> repairs;   // what was done for each constraint, kept across rounds (each round re-evaluates afresh)
  for (int iter = 0; ; ++iter) {
    rep.constraints = evaluate(cp, g, o);
    for (auto& c : rep.constraints) if (repairs.count(c.name)) c.repair = repairs[c.name];
    rep.iterations = iter;
    const bool allHard = rep.hardSatisfied();
    const bool allSoft = std::all_of(rep.constraints.begin(), rep.constraints.end(), [](const ConstraintResult& c) { return c.satisfied; });
    if (allHard && allSoft) break;
    if (iter >= o.max_iterations) { rep.complete = false; break; }
    bool changed = false;
    for (auto& c : rep.constraints) {
      if (c.satisfied || repaired.count(c.name)) continue;
      repaired.insert(c.name);
      if (c.name == "units_and_dimensions") {
        if (!finitePositive(cp.footprint.x_m) || !finitePositive(cp.footprint.y_m)) { rep.trade_offs.push_back("footprint replaced by the default " + num(o.footprint_x_m) + " m by " + num(o.footprint_y_m) + " m: the stated size was not usable"); cp.footprint = {o.footprint_x_m, o.footprint_y_m}; }
        for (auto& L : cp.levels) if ((L.footprint.x_m != 0.0 || L.footprint.y_m != 0.0) && (!finitePositive(L.footprint.x_m) || !finitePositive(L.footprint.y_m))) { rep.trade_offs.push_back("plan size of '" + L.name + "' replaced by the envelope's: the stated size was not usable"); L.footprint = {}; }
        for (auto& L : cp.levels) if (!finitePositive(L.height_m)) { rep.trade_offs.push_back("storey height of '" + L.name + "' replaced by the default: not a usable size"); L.height_m = o.default_storey_m; }
        double z = 0.0; for (auto& L : cp.levels) { L.elevation_m = z; z += L.height_m; }
        for (auto& w : cp.walls) { if (!finitePositive(w.height_m)) w.height_m = cp.levels[static_cast<std::size_t>(std::clamp(w.level, 0, static_cast<int>(cp.levels.size()) - 1))].height_m; if (!finitePositive(w.thickness_m)) w.thickness_m = 0.25; }
        for (auto& op : cp.openings) { if (!finitePositive(op.width_m)) op.width_m = 0.9; if (!finitePositive(op.height_m)) op.height_m = 1.2; if (!std::isfinite(op.sill_m) || op.sill_m < 0.0) op.sill_m = 0.0; if (!std::isfinite(op.offset_m)) op.offset_m = 0.5; }
        for (auto& s : cp.stairs) { if (!finitePositive(s.width_m)) s.width_m = 1.0; if (!finitePositive(s.run_m)) s.run_m = 3.0; }
        c.repair = "unusable sizes replaced by defaults and recorded"; changed = true;
      } else if (c.name == "level_ordering") {
        // topological order by the plan's above/below among the storeys; a contradiction leaves the order and is refused
        std::vector<std::pair<std::string, std::string>> above;   // upper, lower
        for (const auto& sc : g.spatial_constraints) { if (sc.kind == "above") above.push_back({sc.a, sc.b}); else if (sc.kind == "below") above.push_back({sc.b, sc.a}); }
        std::vector<nexa::planning::Level> ordered; std::vector<nexa::planning::Level> remaining = cp.levels; bool progress = true;
        while (!remaining.empty() && progress) {
          progress = false;
          for (auto it = remaining.begin(); it != remaining.end(); ++it) {
            const bool aboveSomeRemaining = std::any_of(above.begin(), above.end(), [&](const auto& p) { return p.first == it->part_id && std::any_of(remaining.begin(), remaining.end(), [&](const nexa::planning::Level& L) { return L.part_id == p.second; }); });
            if (!aboveSomeRemaining) { ordered.push_back(*it); remaining.erase(it); progress = true; break; }
          }
        }
        if (remaining.empty()) {
          double z = 0.0; for (std::size_t i = 0; i < ordered.size(); ++i) { ordered[i].index = static_cast<int>(i); ordered[i].elevation_m = z; z += ordered[i].height_m; }
          std::map<std::string, int> newIndex; for (const auto& L : ordered) newIndex[L.part_id] = L.index;
          std::map<int, int> oldToNew; for (const auto& L : cp.levels) oldToNew[L.index] = newIndex[L.part_id];
          for (auto& w : cp.walls) w.level = oldToNew[w.level]; for (auto& s : cp.stairs) { s.from_level = oldToNew[s.from_level]; s.to_level = oldToNew[s.to_level]; } for (auto& p : cp.placed) p.level = oldToNew[p.level];
          cp.levels = ordered; c.repair = "storeys reordered by the plan's above/below relations"; changed = true;
        } else c.repair = "the plan's above/below relations contradict one another; no order satisfies them";
      } else if (c.name == "support_continuity") {
        if (!cp.levels.empty()) { double z = 0.0; for (auto& L : cp.levels) { L.elevation_m = z; z += L.height_m; } }
        for (std::size_t i = 1; i < cp.levels.size(); ++i) for (auto& w : cp.walls) if (w.level == cp.levels[i - 1].index) w.height_m = std::max(w.height_m, cp.levels[i].elevation_m - cp.levels[i - 1].elevation_m);
        c.repair = "storeys stacked from the ground; walls raised to reach the floor above"; changed = true;
      } else if (c.name == "opening_in_wall_bounds" || c.name == "openings_non_overlapping" || c.name == "min_clearance") {
        // per run: shrink what does not fit (recording the stated size given up), spread evenly, move what still does not fit to another run of the same storey
        std::map<std::string, std::vector<nexa::planning::Opening*>> perRun; for (auto& op : cp.openings) perRun[op.wall_id].push_back(&op);
        // only a run that breaks one of the three rules is repaired: the others keep the places the layout gave them
        const auto issues = openingIssues(cp, o);
        for (auto& [runId, list] : perRun) {
          const auto it = std::find_if(cp.walls.begin(), cp.walls.end(), [&](const nexa::planning::WallRun& w) { return w.id == runId; });
          if (it == cp.walls.end()) continue;
          if (const auto broken = issues.find(runId); broken == issues.end() || !broken->second.broken()) continue;
          // a run the style's facade section laid out keeps that layout (2026-11-06): its openings stand side by side and one
          // above another by design, and the others on it were placed beside the section by the same planner
          if (std::any_of(list.begin(), list.end(), [](const nexa::planning::Opening* op) { return op->keeps_place; })) continue;
          const double len = runLength(*it);
          for (auto* op : list) {
            const double maxH = it->height_m - 0.05 - std::max(0.0, op->sill_m);
            if (op->height_m > maxH) { rep.trade_offs.push_back("opening '" + cp.nameOf(op->part_id.substr(0, op->part_id.find('#'))) + "' height " + num(op->height_m) + " m reduced to " + num(maxH) + " m to fit the wall"); op->height_m = std::max(0.3, maxH); }
            if (op->sill_m < 0.0) op->sill_m = 0.0;
            if (op->width_m > len - 0.2) { rep.trade_offs.push_back("opening '" + cp.nameOf(op->part_id.substr(0, op->part_id.find('#'))) + "' width " + num(op->width_m) + " m reduced to fit a " + num(len) + " m run"); op->width_m = std::max(0.3, len - 0.2); }
          }
          std::sort(list.begin(), list.end(), [](const nexa::planning::Opening* a, const nexa::planning::Opening* b) { return a->offset_m < b->offset_m; });
          // what fits with the gap; the rest moves to another run of the same storey and owner, chosen deterministically from the seed
          std::vector<nexa::planning::Opening*> keep, overflow; double used = 0.0;
          for (auto* op : list) { if (used + op->width_m + (keep.empty() ? 0.0 : o.min_opening_gap_m) <= len - 0.2 + 1e-9) { used += op->width_m + (keep.empty() ? 0.0 : o.min_opening_gap_m); keep.push_back(op); } else overflow.push_back(op); }
          const double free = len - used; const double gap = keep.size() > 1 ? (free - 0.2) / (keep.size() + 1) + o.min_opening_gap_m : 0.0;
          double cursor = keep.size() > 1 ? 0.1 + (free - 0.2) / (keep.size() + 1) : (len - used) / 2.0;
          for (auto* op : keep) { op->offset_m = cursor; cursor += op->width_m + gap; }
          // an opening a person placed is never moved to a side they did not say: it stays on its run, past its end, so
          // the run is seen not to hold it and the plan is refused - the change path then says how many do fit
          // (2026-10-21: "add 4 window on the first floor at the front" put two of them at the back and on the left, and
          // NEXA said "They go on the First Floor, at the front")
          std::vector<nexa::planning::Opening*> movable; double past = len + 0.1;
          for (auto* op : overflow) {
            if (!op->placed_by_person) { movable.push_back(op); continue; }
            op->offset_m = past; past += op->width_m + o.min_opening_gap_m;
            c.repair = "no room on " + runWords(cp, *it) + " for " + openingWords(cp, op->part_id) + ", which a person placed there; it was not moved to another side";
          }
          if (!movable.empty()) {
            std::vector<nexa::planning::WallRun*> others; for (auto& w : cp.walls) if (w.level == it->level && w.part_id == it->part_id && w.id != runId) others.push_back(&w);
            for (std::size_t k = 0; k < movable.size(); ++k) {
              if (others.empty()) { c.repair = "no run of this storey has room for '" + movable[k]->part_id + "'"; continue; }
              nexa::planning::WallRun* target = others[(o.seed + k) % others.size()];
              movable[k]->wall_id = target->id; movable[k]->offset_m = 0.1 + 0.5 * k;
              rep.trade_offs.push_back("opening '" + cp.nameOf(movable[k]->part_id.substr(0, movable[k]->part_id.find('#'))) + "' moved from " + runId + " to " + target->id + ": the run had no room");
            }
          }
        }
        if (c.repair.empty()) c.repair = "openings shrunk to fit, spread evenly, and moved where a run had no room";
        changed = true;
      } else if (c.name == "stair_connects_levels") {
        for (auto& s : cp.stairs) {
          s.from_level = std::clamp(s.from_level, 0, std::max(0, static_cast<int>(cp.levels.size()) - 2)); s.to_level = s.from_level + 1;
          const nexa::planning::Footprint W = cp.footprintWithin(s.from_level, s.to_level);
          s.run_m = std::min(s.run_m, W.x_m - 1.0); s.x_m = std::clamp(s.x_m, -W.x_m / 2.0 + 0.5, W.x_m / 2.0 - s.run_m - 0.2); s.y_m = std::clamp(s.y_m, -W.y_m / 2.0 + 0.6, W.y_m / 2.0 - 0.6);
        }
        c.repair = "stairs made to join adjacent storeys inside both of them"; changed = true;
      } else if (c.name == "storey_height_in_range") {
        for (auto& L : cp.levels) if (L.height_m < o.min_storey_m || L.height_m > o.max_storey_m) { rep.trade_offs.push_back("storey height of '" + L.name + "' " + num(L.height_m) + " m replaced by " + num(o.default_storey_m) + " m: a stated size is a hint, not a measurement"); L.height_m = o.default_storey_m; }
        double z = 0.0; for (auto& L : cp.levels) { L.elevation_m = z; z += L.height_m; }
        for (auto& w : cp.walls) w.height_m = cp.levels[static_cast<std::size_t>(std::clamp(w.level, 0, static_cast<int>(cp.levels.size()) - 1))].height_m;
        c.repair = "out-of-range storey heights replaced by the default and recorded"; changed = true;
      } else if (c.name == "footprint_aspect") {
        const double a = std::max(cp.footprint.x_m, cp.footprint.y_m) / std::max(1e-9, std::min(cp.footprint.x_m, cp.footprint.y_m));
        rep.trade_offs.push_back("footprint aspect " + num(a) + " kept as stated; the envelope reads as a corridor");
        c.repair = "kept as stated"; changed = true;   // a soft constraint given up, recorded
      }
      // roof_supported and foundation_below have no repair: they are refused when broken
    }
    for (const auto& c : rep.constraints) if (!c.repair.empty()) repairs[c.name] = c.repair;
    if (!changed) break;   // nothing left to repair: what is unsatisfied stays unsatisfied, and the report says so
  }
  for (auto& c : rep.constraints) if (repairs.count(c.name)) c.repair = repairs[c.name];
  return rep;
}

}  // namespace nexa::creation::procedural
