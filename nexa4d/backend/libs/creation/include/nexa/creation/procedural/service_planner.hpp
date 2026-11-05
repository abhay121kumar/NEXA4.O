// nexa::creation::procedural — the services planner: what is inside a storeyed construction and what runs through it.
//
// Inside the home (2026-10-27). The storey planner raises the shell; the space layout divides a storey into rooms.
// This step fills them, from three generic rules and nothing else:
//
//   rooms when none are named   decided by the provider (storey_envelope): a place people live in has rooms; when the
//                               understanding names none to live, cook, wash or sleep in, NEXA assumes the usual ones
//                               and SAYS so (a piece, never an understood part). Not for an office or a workshop.
//   fittings by purpose         what a room is for (cook, wash, sleep, live, work - planning/vocabulary.hpp) decides
//                               what is fixed or placed in it; every room gets light, a switch and a socket
//   systems routed to fittings  a system is a source, a carrier and the fittings it serves; the route is right-angled
//                               along the structure (in the ground, under a slab, inside a wall, under a ceiling);
//                               every straight piece knows how far along its path it is, so the flow can be shown
//
// Every size is NEXA's CONVENTION, with the standard its table follows named beside it (`source_note`: NBC 2016 Parts
// 8 and 9, IS 1172, IS 732, IS 374, Neufert). The table was written from those standards and not fetched, so no value
// here is "sourced" in this codebase's sense (a document NEXA read): that word is reserved, and the record says so.
//
// Honest limits, written into the plan's limitations: the routes are schematic - right-angled along the structure,
// not checked against doors, windows or stairs; a carrier is drawn no thinner than `drawn_bore_min_m` so it can be
// seen at the size of a house, and the bore NEXA planned is in each piece's name and state.
//
// Nothing here names a kind of building: a ward, a hostel or an office floor gets the same fittings for the same
// room purposes.
#pragma once

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "nexa/planning/construction_plan.hpp"
#include "nexa/planning/space_programme.hpp"
#include "nexa/planning/vocabulary.hpp"

namespace nexa::creation::procedural {

/** The planner's numbers, each with the standard its value follows (see the file comment: a convention, not fetched). */
struct ServiceDefaults {
  bool rooms_when_none_named = true;  // assume the usual rooms for a place people live in when none are said
  bool enabled = true;                // route the systems at all (a test of the shell alone may turn it off)
  double ground_cover_m = 0.75;       // depth of the service pipe and the sewer: NBC 2016 Part 9 asks 0.6 to 0.9 m of cover
  double boundary_m = 3.0;            // the plot boundary lies this far beyond the wall: convention
  double water_main_bore_m = 0.020;   // the service pipe to a small dwelling: 20 mm (IS 1172, NBC Part 9)
  double water_branch_bore_m = 0.015; // a branch to one fitting: 15 mm (NBC Part 9)
  double waste_bore_m = 0.040;        // basin, sink and shower wastes: 40 mm (NBC Part 9 Section 1)
  double soil_bore_m = 0.100;         // the WC soil pipe and the stack: 100 mm (NBC Part 9, IS 5329)
  double sewer_bore_m = 0.100;        // the house drain: 100 mm at a fall of 1 in 60 (NBC Part 9)
  double sewer_fall = 1.0 / 60.0;
  double conduit_main_bore_m = 0.025; // the conduit along the ceiling: 25 mm (IS 9537)
  double conduit_branch_bore_m = 0.020; // the drop to a switch or a socket: 20 mm (IS 9537)
  double board_height_m = 1.5;        // the distribution board: 1.5 m above the floor (IS 732)
  double switch_height_m = 1.2;       // switches 1.2 m above the floor (NBC Part 8 Section 2)
  double socket_height_m = 0.3;       // sockets 0.3 m above the floor (NBC Part 8 Section 2)
  double fan_sweep_m = 1.2;           // a ceiling fan: 1200 mm sweep (IS 374)
  double fan_drop_m = 0.35;           // the fan hangs this far below the ceiling: convention
  double person_height_m = 1.70;      // an adult, standing: anthropometric tables (Neufert)
  double slab_thickness_m = 0.25;     // the storey slab the envelope raises
  double chamber_wall_m = 0.05;       // the inspection chamber's wall and floor
  double drawn_bore_min_m = 0.06;     // no carrier is drawn thinner than this, so it can be seen at the size of a house
};

/**
 * What a room is for, read from its part: an assumed room carries its name in its id ("assumed kitchen"); a named room
 * is read by its part name and id; the region's own name decides when neither says. One reader, so the fittings and
 * the floor finish agree on what a room is.
 */
inline std::string purposeOfRoom(const nexa::planning::ConstructionPlan& cp, const std::string& partId, const std::string& regionName) {
  const std::string base = partId.rfind("assumed ", 0) == 0 ? partId.substr(8) : cp.nameOf(partId) + " " + partId;
  const std::string p = nexa::planning::vocabulary::roomPurposeOf(base);
  return p.empty() ? nexa::planning::vocabulary::roomPurposeOf(regionName) : p;
}
/** Whether the room's words say people bathe in it (vocabulary roomSaysBathing), read from what purposeOfRoom reads. */
inline bool bathingInRoom(const nexa::planning::ConstructionPlan& cp, const std::string& partId, const std::string& regionName) {
  const std::string base = partId.rfind("assumed ", 0) == 0 ? partId.substr(8) : cp.nameOf(partId) + " " + partId;
  return nexa::planning::vocabulary::roomSaysBathing(base) || nexa::planning::vocabulary::roomSaysBathing(regionName);
}
/**
 * The floor a room gets by what it is for (the second pass, 2026-10-28): oak where people live, sleep, work or store;
 * ceramic tile where they cook or wash; stone where they pass; plaster when nothing says. A material the understanding
 * names for the room wins over this (the caller asks materialOf first). A convention after the finishes tables in
 * Neufert, not fetched.
 */
inline std::string floorFinishOf(const std::string& purpose) {
  if (purpose == "cook" || purpose == "wash") return "ceramic";
  if (purpose == "pass") return "stone";
  if (purpose == "live" || purpose == "sleep" || purpose == "work" || purpose == "store") return "oak";
  return "plaster";
}

namespace service_detail {
using nexa::planning::Fitting;
using nexa::planning::PlanPoint;
using nexa::planning::ServiceRun;
using nexa::planning::ServiceSystem;

inline std::string num(double v) { char b[32]; std::snprintf(b, sizeof b, "%g", v); return b; }
inline double len(const PlanPoint& a, const PlanPoint& b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z)); }

/** One room as the fittings see it: its rectangle, which edge is the corridor and which the outer wall. */
struct RoomFrame {
  std::string id, name, purpose;
  bool bathing = false;          // its words say people bathe in it: a shower (the owner's ruling of 2026-10-30, answer 6)
  int level = 0;
  double x0 = 0, y0 = 0, x1 = 0, y1 = 0;
  bool spine_along_x = true;     // the corridor runs along x: the room's outer wall is a y edge
  double corridor_edge = 0.0;    // the across coordinate of the corridor wall (the middle of its partition)
  double corridor_half_m = 0.0;  // half that partition's thickness: what stands on its face stands this far off its middle
  double outer_edge = 0.0;       // the across coordinate of the outer wall
  double along0() const { return spine_along_x ? x0 : y0; }
  double along1() const { return spine_along_x ? x1 : y1; }
  double along() const { return along1() - along0(); }
  double across() const { return spine_along_x ? y1 - y0 : x1 - x0; }
  double mid() const { return (along0() + along1()) / 2.0; }
  /** +1 when the outer wall is on the positive side of the across axis, else -1. */
  double outward() const { return outer_edge >= corridor_edge ? 1.0 : -1.0; }
  /** A point in the room: `a` along the corridor, `fromOuter` metres in from the outer wall. */
  PlanPoint at(double a, double fromOuter, double z) const {
    const double across = outer_edge - outward() * fromOuter;
    return spine_along_x ? PlanPoint{a, across, z} : PlanPoint{across, a, z};
  }
  /** A point `fromCorridor` metres in from the corridor wall. */
  PlanPoint atCorridor(double a, double fromCorridor, double z) const {
    const double across = corridor_edge + outward() * fromCorridor;
    return spine_along_x ? PlanPoint{a, across, z} : PlanPoint{across, a, z};
  }
  /** The turn a piece lying against the outer wall needs: its length runs along the corridor. */
  double yawAlong() const { return spine_along_x ? 0.0 : 90.0; }
};

/** A route under construction: appends straight pieces to the plan and carries the distance along the path. */
struct Route {
  nexa::planning::ConstructionPlan& cp;
  const ServiceSystem& sys;
  int count = 0;
  int level = 0;   // the storey the next pieces serve
  /** One piece from `from` to `to`, beginning `step` metres along its path; returns the step at `to`. */
  double piece(const PlanPoint& from, const PlanPoint& to, double bore, double step, const char* where, const std::string& feeds = "") {
    const double l = len(from, to);
    if (l < 1e-4) return step;
    // keyed under "assumed <system>": never a part's own id, which a model may well call "electricity"
    ServiceRun r; r.id = "assumed " + sys.id + "/" + std::to_string(++count); r.system_id = sys.id; r.from = from; r.to = to; r.bore_m = bore; r.step_m = step; r.feeds = feeds; r.where = where; r.level = level;
    cp.runs.push_back(r);
    return step + l;
  }
};

/**
 * A collector: fittings along one line, served in turn by a trunk that runs from `start` past each of them, so no
 * two branches are drawn over one another and every branch leaves the trunk at a piece's end (a junction the
 * checks can see). `xs` are the positions along the line, sorted by distance from `start` in the direction given.
 */
struct Along { std::size_t fitting; double x; };
inline std::vector<Along> sortedFrom(const std::vector<Along>& items, double start, bool positive) {
  std::vector<Along> out;
  for (const auto& a : items) if (positive ? a.x >= start - 1e-9 : a.x < start - 1e-9) out.push_back(a);
  std::sort(out.begin(), out.end(), [&](const Along& a, const Along& b) { return std::fabs(a.x - start) < std::fabs(b.x - start); });
  return out;
}
}  // namespace service_detail

/**
 * Where the envelope draws the marker of a part placed inside a storey with no layout of its own: a block 0.3 m across, the
 * n-th of its storey, in rows a metre apart from 1 m in from the storey's south-west corner, its middle 0.2 m above the
 * floor. One rule for both (2026-11-05: the sofa, moved clear of the front door, stood on such a block; the fittings keep
 * clear of it now, from this same place).
 */
inline nexa::planning::PlanPoint placedMarkerAt(const nexa::planning::Footprint& F, int n, double elevation) {
  const double PX = F.x_m, PY = F.y_m;
  const int perRow = std::max(1, static_cast<int>(PX - 1.5));
  const double x = -PX / 2.0 + 1.0 + (n % perRow) * 1.0, y = -PY / 2.0 + 1.0 + (n / perRow) * 1.0;
  return {std::min(x, PX / 2.0 - 0.5), std::min(y, PY / 2.0 - 0.5), elevation + 0.2};
}
inline constexpr double kPlacedMarkerM = 0.3;

/**
 * The rooms NEXA assumes for `levels` storeys when the understanding names none. `attempt` 0: on the lowest storey a
 * living room, a kitchen, a bathroom and a bedroom; on every storey above two bedrooms and a bathroom. 1: a living
 * room and a bathroom below, a bedroom and a bathroom above. 2: one room per storey. Beyond that: none. The ids begin
 * with "assumed " so the envelope and the origin records know them for what they are; `names` gives the words a
 * person reads for each id.
 */
inline std::vector<nexa::planning::RequestedSpace> assumedRooms(const std::vector<nexa::planning::Level>& levels, int attempt,
                                                                  std::map<std::string, std::string>& names, std::string& words) {
  std::vector<nexa::planning::RequestedSpace> out;
  words.clear();
  if (attempt > 2 || levels.empty()) return out;
  auto room = [&](const nexa::planning::Level& L, const char* name, int quantity) {
    nexa::planning::RequestedSpace s;
    s.part_id = std::string("assumed ") + name + (L.index == 0 ? std::string() : " on " + L.part_id);
    s.name = name; s.name[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(s.name[0])));
    s.quantity = quantity; s.level = L.index; s.provenance = "provider_assumption";
    names[s.part_id] = s.name;
    out.push_back(s);
  };
  for (const auto& L : levels) {
    if (L.index == 0) {
      if (attempt == 0) { room(L, "living room", 1); room(L, "kitchen", 1); room(L, "bathroom", 1); room(L, "bedroom", 1); }
      else if (attempt == 1) { room(L, "living room", 1); room(L, "bathroom", 1); }
      else room(L, "living room", 1);
    } else {
      if (attempt == 0) { room(L, "bedroom", 2); room(L, "bathroom", 1); }
      else if (attempt == 1) { room(L, "bedroom", 1); room(L, "bathroom", 1); }
      else room(L, "bedroom", 1);
    }
  }
  words = attempt == 0 ? "a living room, a kitchen, a bathroom and a bedroom on the " + levels.front().name + (levels.size() > 1 ? "; two bedrooms and a bathroom on each floor above" : "")
        : attempt == 1 ? "a living room and a bathroom on the " + levels.front().name + (levels.size() > 1 ? "; a bedroom and a bathroom on each floor above" : "")
        : "one room on each floor";
  return out;
}

/**
 * Fill `cp.fittings`, `cp.services` and `cp.runs` from the rooms laid out (`layout`) on the plan's storeys. A storey
 * without rooms gets a light, a switch and a socket of its own (and a fan, and a person on the lowest, when the
 * thing is a place people live in: `livedIn`). Every choice is written to `cp.assumed` as NEXA's convention with the
 * standards named, and the limits of the routing to `cp.limitations`. Pure: a function of the plan and the layout.
 *
 * Indices, never pointers, name a fitting while `cp.fittings` may still grow (the board and the chamber are fittings
 * too; a pointer taken before they were added was invalid after - review of 2026-10-27).
 */
inline void planServices(nexa::planning::ConstructionPlan& cp, const nexa::planning::LayoutPlan& layout, const ServiceDefaults& d = {}, bool livedIn = true) {
  using namespace service_detail;
  namespace voc = nexa::planning::vocabulary;
  if (!d.enabled || cp.levels.empty() || !cp.hasEnvelope()) return;
  cp.fittings.clear(); cp.services.clear(); cp.runs.clear();

  // ---- the frame: the lowest storey's walls carry the risers, the ground carries the mains
  const nexa::planning::Footprint low = cp.footprintOf(cp.levels.front().index);
  double wt0 = 0.25;
  for (const auto& w : cp.walls) if (w.level == cp.levels.front().index && w.side != "interior") { wt0 = w.thickness_m; break; }
  const double hx0 = low.x_m / 2.0, hy0 = low.y_m / 2.0;
  const double foundT = cp.foundation_part_id.empty() ? 0.0 : cp.statedFirstOf(cp.foundation_part_id, {"height", "thickness", "depth"}, 0.3, 0.1, 3.0);
  const double foundationBottom = -d.slab_thickness_m - foundT;
  const double ground = std::min(-d.ground_cover_m, foundationBottom - 0.15);   // the mains lie under the foundation, never through it
  auto levelOf = [&](int index) -> const nexa::planning::Level& { for (const auto& L : cp.levels) if (L.index == index) return L; return cp.levels.front(); };
  auto wallThicknessOf = [&](int index) { for (const auto& w : cp.walls) if (w.level == index && w.side != "interior") return w.thickness_m; return wt0; };
  /** The height under a storey's slab where its branches run: in the ground for the lowest, in the ceiling of the storey below otherwise. */
  auto underSlab = [&](const nexa::planning::Level& L) { return L.index == 0 ? ground : L.elevation_m - d.slab_thickness_m - 0.08; };

  // ---- the rooms as frames
  std::vector<RoomFrame> rooms;
  for (const auto& region : layout.regions) {
    RoomFrame f; f.id = region.id; f.name = region.name; f.level = region.level;
    f.x0 = region.x0; f.y0 = region.y0; f.x1 = region.x1; f.y1 = region.y1;
    f.purpose = purposeOfRoom(cp, region.part_id, region.name);
    f.bathing = bathingInRoom(cp, region.part_id, region.name);
    // the corridor side: the access run lies on it; it is horizontal when the spine runs along x
    bool found = false;
    for (const auto& p : layout.partitions) {
      if (p.id != region.access_wall_id) continue;
      f.spine_along_x = std::fabs(p.y1 - p.y0) < 1e-9;
      f.corridor_edge = f.spine_along_x ? p.y0 : p.x0;
      f.corridor_half_m = p.thickness_m / 2.0;
      found = true; break;
    }
    if (!found) { f.spine_along_x = (region.x1 - region.x0) >= (region.y1 - region.y0); f.corridor_edge = f.spine_along_x ? (std::fabs(region.y0) < std::fabs(region.y1) ? region.y0 : region.y1) : (std::fabs(region.x0) < std::fabs(region.x1) ? region.x0 : region.x1); }
    if (f.spine_along_x) f.outer_edge = std::fabs(f.corridor_edge - region.y0) < 1e-6 ? region.y1 : region.y0;
    else f.outer_edge = std::fabs(f.corridor_edge - region.x0) < 1e-6 ? region.x1 : region.x0;
    // the spaces inside this one (2026-10-30) take its far end along the corridor (planning/contained_spaces.hpp): what
    // this room's fittings stand on keeps clear of them
    for (const auto& in : layout.regions) {
      if (in.inside != region.id) continue;
      if (f.spine_along_x) f.x1 = std::min(f.x1, in.x0); else f.y1 = std::min(f.y1, in.y0);
    }
    rooms.push_back(f);
  }

  // ---- the fittings, by what each room is for. Every size is a convention, with the standard it follows noted.
  auto fitting = [&](const std::string& id, const char* kind, const std::string& name, const RoomFrame* room, int level, PlanPoint at,
                     double l, double w, double h, double yaw, const char* mount, const char* material, std::vector<std::string> systems, const char* note) {
    Fitting f; f.id = id; f.kind = kind; f.name = name; f.room_id = room ? room->id : ""; f.level = level; f.at = at;
    f.length_m = l; f.width_m = w; f.height_m = h; f.yaw_deg = yaw; f.mount = mount; f.material = material; f.systems = std::move(systems); f.basis = "convention"; f.source_note = note;
    cp.fittings.push_back(f);
  };
  int lights = 0, fans = 0, furniture = 0, people = 0;
  std::vector<std::string> noBathing;   // washing rooms whose words do not say bathing: no shower, and that is said
  for (const RoomFrame& r : rooms) {
    const nexa::planning::Level& L = levelOf(r.level);
    const double E = L.elevation_m, H = L.height_m, ceiling = E + H;
    const double along = r.along(), across = r.across();
    const std::string key = r.id + "/assumed ";
    // every room: a light at the ceiling, a switch inside the door, a socket on the outer wall. Where a fan hangs at the
    // centre, the light sits a quarter in from the outer wall, so the fan's rod does not pass through it.
    const bool fanFits = H >= 2.4 && along >= d.fan_sweep_m + 0.4 && across >= d.fan_sweep_m + 0.4;
    const bool fanHere = (r.purpose == "live" || r.purpose == "sleep" || r.purpose == "work") && fanFits;
    fitting(key + "light", "light", "light", &r, r.level, r.at(r.mid(), fanHere ? across / 4.0 : across / 2.0, ceiling - 0.04), 0.30, 0.30, 0.06, 0.0, "ceiling", "plastic", {"electricity"}, "one light per room, after IS 732"); ++lights;
    {
      const double a = r.mid() + 0.45 + 0.25 <= r.along1() - 0.1 ? r.mid() + 0.70 : r.mid() - 0.70;   // beside the door, which is centred on the corridor wall
      // on the corridor partition's face, not half inside it (2026-11-05: measured 6 cm into the partition)
      fitting(key + "switch", "switch", "switch", &r, r.level, r.atCorridor(std::clamp(a, r.along0() + 0.15, r.along1() - 0.15), r.corridor_half_m + 0.04, E + d.switch_height_m), 0.08, 0.08, 0.12, r.yawAlong(), "wall", "plastic", {"electricity"}, "switch 1.2 m above the floor, after NBC 2016 Part 8");
    }
    fitting(key + "socket", "socket", "socket", &r, r.level, r.at(std::clamp(r.along0() + 0.6, r.along0() + 0.15, r.along1() - 0.15), 0.04, E + d.socket_height_m), 0.08, 0.08, 0.08, r.yawAlong(), "wall", "plastic", {"electricity"}, "socket 0.3 m above the floor, after NBC 2016 Part 8");
    if (fanHere) {
      fitting(key + "fan", "fan", "ceiling fan", &r, r.level, r.at(r.mid(), across / 2.0, ceiling - d.fan_drop_m), d.fan_sweep_m, d.fan_sweep_m, d.fan_drop_m, 0.0, "ceiling", "metal", {"electricity"}, "ceiling fan 1200 mm sweep, after IS 374"); ++fans;
    }
    if (r.purpose == "cook" && along >= 1.6 && across >= 1.4) {
      const double counter = std::min(2.4, along - 0.4);
      fitting(key + "sink", "sink", "kitchen sink", &r, r.level, r.at(r.mid(), 0.32, E + 0.45), counter, 0.6, 0.9, r.yawAlong(), "floor", "steel", {"water_supply", "drainage"}, "counter 600 mm deep, 900 mm high, after Neufert");
    }
    if (r.purpose == "wash") {
      if (along >= 1.2 && across >= 1.2) fitting(key + "basin", "basin", "wash basin", &r, r.level, r.at(r.along0() + 0.45, 0.25, E + 0.40), 0.55, 0.45, 0.80, r.yawAlong(), "floor", "marble", {"water_supply", "drainage"}, "basin 550 by 450 mm, rim 800 mm, after Neufert");
      if (along >= 1.6 && across >= 1.2) fitting(key + "wc", "wc", "WC", &r, r.level, r.at(r.along1() - 0.45, 0.37, E + 0.20), 0.40, 0.70, 0.40, r.yawAlong(), "floor", "marble", {"water_supply", "drainage"}, "WC pan 400 by 700 mm, seat 400 mm, after Neufert");
      // a shower only where the room's words say bathing (answer 6: "separate toilet" says a toilet, not a bath)
      if (!r.bathing) noBathing.push_back(r.name);
      else if (along >= 2.2 && across >= 2.2) fitting(key + "shower", "shower", "shower", &r, r.level, r.atCorridor(r.along1() - 0.5, 0.5, E + 0.025), 0.90, 0.90, 0.05, 0.0, "floor", "marble", {"water_supply", "drainage"}, "shower tray 900 by 900 mm, after Neufert");
    }
    if (r.purpose == "sleep") {
      if (along >= 1.9 && across >= 2.3) { fitting(key + "bed", "bed", "bed", &r, r.level, r.at(r.mid(), 1.0, E + 0.25), 1.50, 1.90, 0.50, r.yawAlong(), "floor", "fabric", {}, "double bed 1500 by 1900 mm, after Neufert"); ++furniture; }
      else if (along >= 2.3 && across >= 1.9) { fitting(key + "bed", "bed", "bed", &r, r.level, r.at(r.mid(), 0.8, E + 0.25), 1.90, 1.50, 0.50, r.yawAlong(), "floor", "fabric", {}, "double bed 1500 by 1900 mm along the wall, after Neufert"); ++furniture; }
    }
    if (r.purpose == "live") {
      if (along >= 2.2 && across >= 1.4) { fitting(key + "sofa", "sofa", "sofa", &r, r.level, r.at(r.mid(), 0.5, E + 0.425), 1.80, 0.90, 0.85, r.yawAlong(), "floor", "fabric", {}, "three-seat sofa 1800 by 900 mm, after Neufert"); ++furniture; }
      if (along >= 2.2 && across >= 2.8) { fitting(key + "table", "table", "table", &r, r.level, r.at(r.mid(), 1.9, E + 0.375), 1.20, 0.80, 0.75, r.yawAlong(), "floor", "wood", {}, "table 1200 by 800 mm, 750 mm high, after Neufert"); ++furniture; }
      if (livedIn && along >= 2.0 && across >= 1.6) { fitting(key + "person", "person", "a person", &r, r.level, r.atCorridor(std::clamp(r.mid() - 0.9, r.along0() + 0.4, r.along1() - 0.4), 0.7, E), 0.45, 0.30, d.person_height_m, r.yawAlong(), "floor", "fabric", {}, "adult stature 1.70 m, after anthropometric tables (Neufert)"); ++people; }
    }
    if (r.purpose == "work" && along >= 1.6 && across >= 1.4) {
      fitting(key + "desk", "desk", "desk", &r, r.level, r.at(r.mid(), 0.32, E + 0.375), 1.20, 0.60, 0.75, r.yawAlong(), "floor", "wood", {}, "desk 1200 by 600 mm, 750 mm high, after Neufert"); ++furniture;
    }
  }
  // a storey without rooms: a light, a switch and a socket of its own; a fan, and a person on the lowest, where people live
  for (const auto& L : cp.levels) {
    if (std::any_of(rooms.begin(), rooms.end(), [&](const RoomFrame& r) { return r.level == L.index; })) continue;
    const nexa::planning::Footprint F = cp.footprintOf(L.index);
    const double wt = wallThicknessOf(L.index), E = L.elevation_m, H = L.height_m, ceiling = E + H;
    const std::string key = L.part_id + "/assumed ";
    fitting(key + "light", "light", "light", nullptr, L.index, PlanPoint{0.0, 0.0, ceiling - 0.04}, 0.30, 0.30, 0.06, 0.0, "ceiling", "plastic", {"electricity"}, "one light per floor, after IS 732"); ++lights;
    if (livedIn && H >= 2.4 && F.x_m >= 3.0 && F.y_m >= 3.0) { fitting(key + "fan", "fan", "ceiling fan", nullptr, L.index, PlanPoint{0.0, 1.2, ceiling - d.fan_drop_m}, d.fan_sweep_m, d.fan_sweep_m, d.fan_drop_m, 0.0, "ceiling", "metal", {"electricity"}, "ceiling fan 1200 mm sweep, after IS 374"); ++fans; }
    fitting(key + "switch", "switch", "switch", nullptr, L.index, PlanPoint{-F.x_m / 2.0 + wt + 0.8, -F.y_m / 2.0 + wt + 0.04, E + d.switch_height_m}, 0.08, 0.08, 0.12, 0.0, "wall", "plastic", {"electricity"}, "switch 1.2 m above the floor, after NBC 2016 Part 8");
    fitting(key + "socket", "socket", "socket", nullptr, L.index, PlanPoint{F.x_m / 2.0 - wt - 0.8, -F.y_m / 2.0 + wt + 0.04, E + d.socket_height_m}, 0.08, 0.08, 0.08, 0.0, "wall", "plastic", {"electricity"}, "socket 0.3 m above the floor, after NBC 2016 Part 8");
    if (livedIn && L.index == 0 && F.x_m >= 3.0 && F.y_m >= 3.0) { fitting(key + "person", "person", "a person", nullptr, L.index, PlanPoint{-1.0, -0.8, E}, 0.45, 0.30, d.person_height_m, 0.0, "floor", "fabric", {}, "adult stature 1.70 m, after anthropometric tables (Neufert)"); ++people; }
  }

  // ---- clear of the doors and the stairs (2026-11-05, the owner's review of the visuals: the sofa stood in the swing of the
  //      front door, the table in the living room's door). A door keeps clear what its leaf sweeps, on both sides of its
  //      wall: as deep as the leaf is wide and 5 cm past each side - the usual planning rule (interior guides give 750 to
  //      900 mm; no code sets a number). A stair keeps clear, on the storey it leaves, a landing as deep as it is wide at its
  //      foot and the floor under its flight, and the ceiling over the flight (where the floor above opens for it); on the
  //      storey it reaches, that opening and a landing at its head. A fitting on the floor or the ceiling that stands in
  //      such a place, or on another fitting there, moves to the nearest place in its room that is clear: along the wall it
  //      stands against (within 0.1 m of it, as a sofa's back or a bed's head does), any way when it stands free (a table,
  //      a light). Where no place is clear, a piece of furniture is left out, and anything else stays where it was; either
  //      is said. Before any route is drawn, so every pipe and cable reaches a fitting where it stands.
  {
    struct Zone { int level; double x0, y0, x1, y1; bool floor; };   // kept clear on the floor, or else at the ceiling
    std::vector<Zone> zones;
    // the doors: the envelope's own and the rooms' (the layout's doors and partitions joined cp.openings and cp.walls
    // before this step)
    for (const auto& o : cp.openings) {
      if (o.kind != "door") continue;
      for (const auto& w : cp.walls) {
        if (w.id != o.wall_id) continue;
        const double dx = w.x1 - w.x0, dy = w.y1 - w.y0, run = std::hypot(dx, dy);
        if (run < 1e-6) break;
        const double ux = dx / run, uy = dy / run, deep = o.width_m + 0.05;
        const double ax = w.x0 + ux * (o.offset_m - 0.05), ay = w.y0 + uy * (o.offset_m - 0.05);
        const double bx = w.x0 + ux * (o.offset_m + o.width_m + 0.05), by = w.y0 + uy * (o.offset_m + o.width_m + 0.05);
        zones.push_back({w.level, std::min(ax, bx) - std::fabs(uy) * deep, std::min(ay, by) - std::fabs(ux) * deep,
                         std::max(ax, bx) + std::fabs(uy) * deep, std::max(ay, by) + std::fabs(ux) * deep, true});
        break;
      }
    }
    // the stairs: each climbs along +x from x_m (storey_planner), as wide as it is about y_m
    for (const auto& s : cp.stairs) {
      const double y0 = s.y_m - s.width_m / 2.0, y1 = s.y_m + s.width_m / 2.0;
      zones.push_back({s.from_level, s.x_m - s.width_m, y0, s.x_m + s.run_m, y1, true});
      zones.push_back({s.from_level, s.x_m, y0, s.x_m + s.run_m, y1, false});
      zones.push_back({s.to_level, s.x_m, y0, s.x_m + s.run_m + s.width_m, y1, true});
    }
    // the blocks drawn for the parts with no layout of their own, where the envelope draws them (placedMarkerAt), 5 cm round
    {
      std::map<int, int> slot;
      for (const auto& p : cp.placed) {
        const auto L = std::find_if(cp.levels.begin(), cp.levels.end(), [&](const nexa::planning::Level& l) { return l.index == p.level; });
        const nexa::planning::Level& level = L == cp.levels.end() ? cp.levels.front() : *L;
        const PlanPoint m = placedMarkerAt(cp.footprintOf(level.index), slot[level.index]++, level.elevation_m);
        const double r = kPlacedMarkerM / 2.0 + 0.05;
        zones.push_back({level.index, m.x - r, m.y - r, m.x + r, m.y + r, true});
      }
    }
    auto turnedBy = [](double yaw) { return std::fabs(std::fmod(std::fabs(yaw), 180.0) - 90.0) < 1.0; };
    auto footprintAt = [&turnedBy](const Fitting& f, double cx, double cy, double yaw, double out[4]) {
      const bool turned = turnedBy(yaw);
      const double ex = (turned ? f.width_m : f.length_m) / 2.0, ey = (turned ? f.length_m : f.width_m) / 2.0;
      out[0] = cx - ex; out[1] = cy - ey; out[2] = cx + ex; out[3] = cy + ey;
    };
    auto overlapping = [](const double a[4], double b0, double b1, double b2, double b3) { return a[0] < b2 - 1e-6 && b0 < a[2] - 1e-6 && a[1] < b3 - 1e-6 && b1 < a[3] - 1e-6; };
    auto onFloor = [](const Fitting& f) { return f.mount == "floor" && f.kind != "chamber"; };
    auto onCeiling = [](const Fitting& f) { return f.mount == "ceiling"; };
    // in the way at (cx, cy), turned by yaw: of a zone kept clear on its surface. Clear there: of those, and of every other
    // fitting on its storey and its surface (a light and a fan share a ceiling as the planner placed them; not a clash)
    auto inAZone = [&](const Fitting& f, double cx, double cy, double yaw) {
      double r[4]; footprintAt(f, cx, cy, yaw, r);
      for (const auto& z : zones) if (z.level == f.level && z.floor == onFloor(f) && overlapping(r, z.x0, z.y0, z.x1, z.y1)) return true;
      return false;
    };
    auto clearAt = [&](std::size_t i, double cx, double cy, double yaw) {
      const Fitting& f = cp.fittings[i];
      if (inAZone(f, cx, cy, yaw)) return false;
      double r[4]; footprintAt(f, cx, cy, yaw, r);
      for (std::size_t j = 0; j < cp.fittings.size(); ++j) {
        const Fitting& g = cp.fittings[j];
        if (j == i || g.level != f.level || g.mount != f.mount) continue;
        double o[4]; footprintAt(g, g.at.x, g.at.y, g.yaw_deg, o);
        if (overlapping(r, o[0], o[1], o[2], o[3])) return false;
      }
      return true;
    };
    std::vector<std::size_t> dropped;
    std::vector<std::string> slid, turnedTo, stuck, gone;
    for (std::size_t i = 0; i < cp.fittings.size(); ++i) {
      Fitting& f = cp.fittings[i];
      if ((!onFloor(f) && !onCeiling(f)) || !inAZone(f, f.at.x, f.at.y, f.yaw_deg)) continue;
      const RoomFrame* room = nullptr;
      for (const auto& r : rooms) if (r.id == f.room_id) room = &r;
      if (!room) continue;   // a storey without rooms has no room to move in
      double r0[4]; footprintAt(f, f.at.x, f.at.y, f.yaw_deg, r0);
      // the wall it stands against, if any: then it keeps to that wall and moves along it only
      const double gapX = std::min(r0[0] - room->x0, room->x1 - r0[2]), gapY = std::min(r0[1] - room->y0, room->y1 - r0[3]);
      const bool alongX = gapY <= 0.1 && (gapX > 0.1 || room->spine_along_x), alongY = gapX <= 0.1 && !alongX;
      double bestD = 1e18, bestX = f.at.x, bestY = f.at.y, bestYaw = f.yaw_deg;
      // every place on a 5 cm grid it may take, turned by yaw, inside its room and 8 cm clear of the room's edges (a
      // partition's half sits inside them): one line of them along a wall (`slideX`: along x at `fixedY`; `slideY`: along y
      // at `fixedX`), or every place when it stands free; the nearest clear one to where it stood is kept
      auto search = [&](double yaw, bool slideX, bool slideY, double fixedX, double fixedY) {
        double r[4]; footprintAt(f, 0.0, 0.0, yaw, r);
        const double hx = (r[2] - r[0]) / 2.0, hy = (r[3] - r[1]) / 2.0;
        const double minX = room->x0 + hx + 0.08, maxX = room->x1 - hx - 0.08, minY = room->y0 + hy + 0.08, maxY = room->y1 - hy - 0.08;
        const int nx = static_cast<int>(std::floor((maxX - minX) / 0.05 + 1e-9)), ny = static_cast<int>(std::floor((maxY - minY) / 0.05 + 1e-9));
        for (int ix = 0; ix <= std::max(0, nx); ++ix)
          for (int iy = 0; iy <= std::max(0, ny); ++iy) {
            if ((slideY && ix > 0) || (slideX && iy > 0)) continue;
            const double cx = slideY ? fixedX : minX + ix * 0.05, cy = slideX ? fixedY : minY + iy * 0.05;
            if ((!slideY && cx > maxX + 1e-9) || (!slideX && cy > maxY + 1e-9)) continue;
            const double d2 = (cx - f.at.x) * (cx - f.at.x) + (cy - f.at.y) * (cy - f.at.y);
            if (d2 < bestD && clearAt(i, cx, cy, yaw)) { bestD = d2; bestX = cx; bestY = cy; bestYaw = yaw; }
          }
      };
      bool otherWall = false;
      if (!alongX && !alongY) search(f.yaw_deg, false, false, f.at.x, f.at.y);
      else {
        search(f.yaw_deg, alongX, alongY, f.at.x, f.at.y);
        // no place along its own wall (2026-11-05, the owner's house: the sofa, between the front door's swing and a marker,
        // was left out of the living room): against another wall of its room, turned so the same side faces that wall and
        // as far off it as it stood, or 8 cm where that is less (a partition's half)
        if (bestD >= 1e17) {
          const double depth = alongX ? r0[3] - r0[1] : r0[2] - r0[0], gap = std::max(alongX ? gapY : gapX, 0.08);
          const double across = turnedBy(f.yaw_deg) ? 0.0 : 90.0;
          search(alongX ? f.yaw_deg : across, true, false, 0.0, room->y0 + gap + depth / 2.0);
          search(alongX ? f.yaw_deg : across, true, false, 0.0, room->y1 - gap - depth / 2.0);
          search(alongY ? f.yaw_deg : across, false, true, room->x0 + gap + depth / 2.0, 0.0);
          search(alongY ? f.yaw_deg : across, false, true, room->x1 - gap - depth / 2.0, 0.0);
          otherWall = bestD < 1e17;
        }
      }
      if (bestD < 1e17) {
        f.at.x = bestX; f.at.y = bestY; f.yaw_deg = bestYaw;
        (otherWall ? turnedTo : slid).push_back("the " + f.name + " in the " + room->name);
      }
      else if (onFloor(f) && f.systems.empty()) { dropped.push_back(i); gone.push_back("the " + f.name + " in the " + room->name); }
      else stuck.push_back("the " + f.name + " in the " + room->name);
    }
    for (auto it = dropped.rbegin(); it != dropped.rend(); ++it) {
      const std::string kind = cp.fittings[*it].kind;
      if (kind == "person") --people; else if (kind != "light" && kind != "fan") --furniture;
      cp.fittings.erase(cp.fittings.begin() + static_cast<std::ptrdiff_t>(*it));
    }
    auto list = [](const std::vector<std::string>& v) { std::string s; for (std::size_t i = 0; i < v.size(); ++i) s += (i == 0 ? "" : i + 1 == v.size() ? " and " : ", ") + v[i]; return s; };
    if (!slid.empty()) cp.assumptions.push_back("moved along its room to stand clear of a door's swing or a stair: " + list(slid));
    if (!turnedTo.empty()) cp.assumptions.push_back("moved to another wall of its room, as no place along its own stands clear of a door's swing or a stair: " + list(turnedTo));
    if (!gone.empty()) cp.assumptions.push_back("left out, as no place along its room stands clear of a door's swing or a stair: " + list(gone));
    if (!stuck.empty()) cp.limitations.push_back("stands where a door swings or a stair runs, as no place along its room is clear: " + list(stuck));
  }

  // ---- the systems. `served` gives INDICES into cp.fittings, which stay valid while the vector grows.
  auto served = [&](const char* system) { std::vector<std::size_t> out; for (std::size_t i = 0; i < cp.fittings.size(); ++i) if (std::find(cp.fittings[i].systems.begin(), cp.fittings[i].systems.end(), system) != cp.fittings[i].systems.end()) out.push_back(i); return out; };
  std::vector<std::string> inside;   // what is said to the person: one short layer for everything inside

  // water supply: the mains under the front boundary, a service pipe under the ground to a riser inside the front
  // wall, a branch under each storey's slab to every water fitting, rising through the floor to it. The path step
  // counts from the mains.
  if (const auto taps = served("water_supply"); !taps.empty()) {
    ServiceSystem s; s.id = "water_supply"; s.name = "Water supply"; s.medium = "water"; s.carrier = "pipe"; s.material = "water";
    s.source = "underground"; s.source_side = "south"; s.main_bore_m = d.water_main_bore_m; s.branch_bore_m = d.water_branch_bore_m;
    s.basis = "convention"; s.source_note = "20 mm service pipe, 15 mm branches, 0.75 m of cover, after IS 1172 and NBC 2016 Part 9";
    const double rx = -hx0 + wt0 + 0.25, ry = -hy0 + wt0 / 2.0;
    s.source_at = {rx, -hy0 - d.boundary_m, ground};
    cp.services.push_back(s);
    Route route{cp, cp.services.back()};
    route.level = 0;
    const double step = route.piece(s.source_at, {rx, ry, ground}, s.main_bore_m, 0.0, "ground");
    // the riser inside the front wall, up to the highest storey's branch level; the step at each storey's level is kept
    std::map<int, double> stepAt;
    std::vector<std::pair<double, int>> byHeight; for (const auto& L : cp.levels) byHeight.push_back({underSlab(L), L.index});
    std::sort(byHeight.begin(), byHeight.end());
    double z = ground, at = step;
    for (const auto& [zb, index] : byHeight) { route.level = index; if (zb > z + 1e-6) at = route.piece({rx, ry, z}, {rx, ry, zb}, s.main_bore_m, at, "in wall"); z = std::max(z, zb); stepAt[index] = at; }
    // on each storey a trunk along the front wall under the slab, past each tap in turn (each way from the riser), and
    // from the trunk's end at a tap's position a branch to it, rising through the floor
    for (const auto& L : cp.levels) {
      route.level = L.index;
      const double zb = underSlab(L);
      const char* where = L.index == 0 ? "ground" : "under slab";
      std::vector<Along> here; for (const std::size_t i : taps) if (cp.fittings[i].level == L.index) here.push_back({i, cp.fittings[i].at.x});
      for (const bool positive : {true, false}) {
        double x = rx, b = stepAt[L.index];
        for (const Along& a : sortedFrom(here, rx, positive)) {
          const Fitting& f = cp.fittings[a.fitting];
          b = route.piece({x, ry, zb}, {f.at.x, ry, zb}, s.branch_bore_m, b, where); x = f.at.x;   // the trunk to this tap's position (nothing when it is there already)
          const double inlet = f.kind == "sink" ? L.elevation_m + 1.05 : f.kind == "basin" ? L.elevation_m + 0.90 : f.kind == "wc" ? L.elevation_m + 0.55 : L.elevation_m + 1.9;
          double br = route.piece({f.at.x, ry, zb}, {f.at.x, f.at.y, zb}, s.branch_bore_m, b, where);
          route.piece({f.at.x, f.at.y, zb}, {f.at.x, f.at.y, inlet}, s.branch_bore_m, br, "in wall", f.id);
        }
      }
    }
    inside.push_back("water from the mains at the front to " + std::to_string(taps.size()) + " tap" + (taps.size() == 1 ? "" : "s") + " (20 and 15 mm pipes)");
  }

  // drainage: from every water fitting a waste under the floor to a soil stack on the back wall, down into an
  // inspection chamber in the ground behind, and a sewer falling to the back boundary. The system FLOWS OUT: every
  // path begins at a fitting (step 0 at its outlet); where paths join, the joined piece's step is the largest step
  // reaching it, so the flow shown is the farthest fitting's; `source_at` is the outfall at the back boundary.
  if (const auto wastes = served("drainage"); !wastes.empty()) {
    ServiceSystem s; s.id = "drainage"; s.name = "Drainage"; s.medium = "waste"; s.carrier = "pipe"; s.material = "waste";
    s.source = "outfall"; s.source_side = "north"; s.main_bore_m = d.soil_bore_m; s.branch_bore_m = d.waste_bore_m;
    s.basis = "convention"; s.source_note = "40 mm wastes, 100 mm soil pipe and house drain at 1 in 60, an inspection chamber 450 by 600 mm, after NBC 2016 Part 9 and IS 5329";
    const double sx = hx0 - wt0 - 0.25, sy = hy0 - wt0 / 2.0;
    const double bottom = ground - 0.15;   // the drain's invert at the foot of the stack
    const double chamberY = hy0 + 1.0, chamberInnerX = 0.45, chamberInnerY = 0.60, chamberWall = d.chamber_wall_m;
    const double sewerLen = d.boundary_m - 1.0 - chamberInnerY / 2.0 - chamberWall;
    s.source_at = {sx, hy0 + d.boundary_m, bottom - sewerLen * d.sewer_fall};
    cp.services.push_back(s);
    Route route{cp, cp.services.back()};
    // the branches: on each storey every fitting's waste drops and runs to the back wall line, where a collector
    // gathers them in turn (from the farthest towards the stack, each way) and ends at the stack; a joined piece
    // begins at the largest step reaching it, and every join is a piece's end
    std::map<double, std::pair<double, int>> joinStep;   // junction height on the stack -> the largest step reaching it, and the storey
    for (const auto& L : cp.levels) {
      route.level = L.index;
      const double zb = L.index == 0 ? bottom : underSlab(L) - 0.05;
      const char* where = L.index == 0 ? "ground" : "under slab";
      std::vector<Along> here; for (const std::size_t i : wastes) if (cp.fittings[i].level == L.index) here.push_back({i, cp.fittings[i].at.x});
      if (here.empty()) continue;
      std::map<std::size_t, double> endStep;   // the step at each fitting's arrival on the back wall line
      for (const Along& a : here) {
        const Fitting& f = cp.fittings[a.fitting];
        const double outlet = f.kind == "sink" ? L.elevation_m + 0.75 : f.kind == "basin" ? L.elevation_m + 0.65 : f.kind == "wc" ? L.elevation_m + 0.10 : L.elevation_m + 0.02;
        const double bore = f.kind == "wc" ? d.soil_bore_m : d.waste_bore_m;
        double b = route.piece({f.at.x, f.at.y, outlet}, {f.at.x, f.at.y, zb}, bore, 0.0, "in wall");
        endStep[a.fitting] = route.piece({f.at.x, f.at.y, zb}, {f.at.x, sy, zb}, bore, b, where);
      }
      double gathered = 0.0;
      for (const bool positive : {true, false}) {
        std::vector<Along> side = sortedFrom(here, sx, positive);   // nearest the stack first ...
        std::reverse(side.begin(), side.end());                     // ... run from the farthest towards it
        if (side.empty()) continue;
        double x = side.front().x, b = endStep[side.front().fitting];
        bool soil = cp.fittings[side.front().fitting].kind == "wc";
        for (std::size_t k = 1; k < side.size(); ++k) {
          b = route.piece({x, sy, zb}, {side[k].x, sy, zb}, soil ? d.soil_bore_m : d.waste_bore_m, b, where);
          x = side[k].x; b = std::max(b, endStep[side[k].fitting]); soil = soil || cp.fittings[side[k].fitting].kind == "wc";
        }
        b = route.piece({x, sy, zb}, {sx, sy, zb}, soil ? d.soil_bore_m : d.waste_bore_m, b, where);
        gathered = std::max(gathered, b);
      }
      joinStep[zb] = {std::max(joinStep[zb].first, gathered), L.index};
    }
    // the stack: one piece from each junction down to the next, each beginning at the largest step reaching it
    double z = joinStep.rbegin()->first, b = joinStep.rbegin()->second.first;
    route.level = joinStep.rbegin()->second.second;
    for (auto it = std::next(joinStep.rbegin()); it != joinStep.rend(); ++it) {
      b = route.piece({sx, sy, z}, {sx, sy, it->first}, s.main_bore_m, b, "in wall");
      z = it->first; b = std::max(b, it->second.first); route.level = it->second.second;
    }
    route.level = 0;
    if (z > bottom + 1e-6) b = route.piece({sx, sy, z}, {sx, sy, bottom}, s.main_bore_m, b, "in wall");
    // the chamber: hollow, its floor below the invert, its cover at the ground; the drain enters through its near wall
    // and the sewer leaves through its far wall, so each pipe ends inside a wall and not at thin air
    const double chamberFloor = bottom - 0.15, chamberTop = 0.05;
    Fitting c; c.id = "assumed drainage/assumed chamber"; c.kind = "chamber"; c.name = "inspection chamber"; c.level = 0;
    c.at = {sx, chamberY, (chamberFloor + chamberTop) / 2.0};
    c.length_m = chamberInnerX + 2 * chamberWall; c.width_m = chamberInnerY + 2 * chamberWall; c.height_m = chamberTop - chamberFloor;
    c.mount = "ground"; c.material = "concrete"; c.systems = {"drainage"}; c.basis = "convention"; c.source_note = "inspection chamber 450 by 600 mm inside, after NBC 2016 Part 9";
    cp.fittings.push_back(c);
    const double nearWall = chamberY - chamberInnerY / 2.0 - chamberWall / 2.0, farWall = chamberY + chamberInnerY / 2.0 + chamberWall / 2.0;
    b = route.piece({sx, sy, bottom}, {sx, nearWall, bottom}, s.main_bore_m, b, "ground");
    b += chamberInnerY + chamberWall;   // across the chamber
    route.piece({sx, farWall, bottom}, s.source_at, d.sewer_bore_m, b, "ground");
    inside.push_back("drains from every tap to a stack, a chamber and a sewer at the back (40 and 100 mm pipes)");
  }

  // electricity: a service cable in the ground from the front boundary (in the water's trench, so nothing of the home
  // stands above its roof), rising inside the front wall to a meter and a distribution board, a conduit under each
  // ceiling along the middle of the storey to every light and fan, and a drop inside the wall to every switch and
  // socket. The board is a fitting of its own, added BEFORE the served fittings are collected.
  {
    ServiceSystem s; s.id = "electricity"; s.name = "Electricity"; s.medium = "electricity"; s.carrier = "cable"; s.material = "cable";
    s.source = "underground"; s.source_side = "south"; s.main_bore_m = d.conduit_main_bore_m; s.branch_bore_m = d.conduit_branch_bore_m;
    s.basis = "convention"; s.source_note = "25 mm conduit along the ceiling, 20 mm drops, board at 1.5 m, switches 1.2 m, sockets 0.3 m, after IS 732, IS 9537 and NBC 2016 Part 8";
    const double px = hx0 - wt0 - 0.25, py = -hy0 + wt0 / 2.0;
    const double entry = ground + 0.12;   // above the water pipe in the trench, still under the foundation
    s.source_at = {px, -hy0 - d.boundary_m, entry};
    const std::vector<std::size_t> beforeBoard = served("electricity");
    if (!beforeBoard.empty()) {
      Fitting board; board.id = "assumed electricity/assumed board"; board.kind = "board"; board.name = "meter and distribution board"; board.level = 0; board.at = {px, -hy0 + wt0 + 0.05, d.board_height_m};
      board.length_m = 0.30; board.width_m = 0.08; board.height_m = 0.40; board.mount = "wall"; board.material = "plastic"; board.systems = {"electricity"}; board.basis = "convention"; board.source_note = "distribution board 1.5 m above the floor, after IS 732";
      cp.fittings.push_back(board);
      cp.services.push_back(s);
      Route route{cp, cp.services.back()};
      route.level = 0;
      double step = route.piece(s.source_at, {px, py, entry}, s.main_bore_m, 0.0, "ground");
      step = route.piece({px, py, entry}, {px, py, d.board_height_m + 0.2}, s.main_bore_m, step, "in wall", board.id);
      std::map<int, double> stepAt;
      double z = d.board_height_m + 0.2, at = step;
      std::vector<std::pair<double, int>> byHeight; for (const auto& L : cp.levels) byHeight.push_back({L.elevation_m + L.height_m - 0.12, L.index});
      std::sort(byHeight.begin(), byHeight.end());
      for (const auto& [zc, index] : byHeight) { route.level = index; if (zc > z + 1e-6) at = route.piece({px, py, z}, {px, py, zc}, s.main_bore_m, at, "in wall"); z = std::max(z, zc); stepAt[index] = at; }
      const std::vector<std::size_t> points = served("electricity");   // the board included, and skipped below
      for (const auto& L : cp.levels) {
        route.level = L.index;
        const double zc = L.elevation_m + L.height_m - 0.12;
        const nexa::planning::Footprint F = cp.footprintOf(L.index);
        const double wt = wallThicknessOf(L.index);
        // the trunk: from the riser to the middle of the storey, then across it under the ceiling
        const double trunkStart = route.piece({px, py, zc}, {px, 0.0, zc}, s.main_bore_m, stepAt[L.index], "in ceiling");
        const double xEnd = -F.x_m / 2.0 + wt + 0.3;
        route.piece({px, 0.0, zc}, {xEnd, 0.0, zc}, s.main_bore_m, trunkStart, "in ceiling");
        // the branches, one line per position along the trunk: the fittings that share a position are served in turn
        // along that line (a light and a fan on one room's centre line), so no two branches lie over one another
        std::vector<Along> here; for (const std::size_t i : points) if (cp.fittings[i].level == L.index && cp.fittings[i].kind != "board") here.push_back({i, cp.fittings[i].at.x});
        std::sort(here.begin(), here.end(), [](const Along& a, const Along& b) { return a.x < b.x; });
        for (std::size_t k = 0; k < here.size();) {
          std::size_t end = k; while (end < here.size() && std::fabs(here[end].x - here[k].x) < 1e-6) ++end;
          std::vector<std::size_t> line; for (std::size_t m = k; m < end; ++m) line.push_back(here[m].fitting);
          // a branch leaves the trunk part way: its step is the trunk's step there
          const double x = here[k].x;
          for (const bool positive : {true, false}) {
            std::vector<std::size_t> side; for (const std::size_t i : line) if (positive ? cp.fittings[i].at.y >= -1e-9 : cp.fittings[i].at.y < -1e-9) side.push_back(i);
            std::sort(side.begin(), side.end(), [&](std::size_t a, std::size_t b) { return std::fabs(cp.fittings[a].at.y) < std::fabs(cp.fittings[b].at.y); });
            double y = 0.0, branch = trunkStart + std::fabs(px - x);
            for (const std::size_t i : side) {
              const Fitting& f = cp.fittings[i];
              branch = route.piece({x, y, zc}, {x, f.at.y, zc}, s.branch_bore_m, branch, "in ceiling", f.mount == "ceiling" ? f.id : ""); y = f.at.y;
              if (f.mount != "ceiling") route.piece({x, f.at.y, zc}, {x, f.at.y, f.at.z + f.height_m / 2.0}, s.branch_bore_m, branch, "in wall", f.id);
            }
          }
          k = end;
        }
      }
      inside.push_back("wiring from a board at the front to " + std::to_string(lights) + " light" + (lights == 1 ? "" : "s") + ", " + std::to_string(fans) + " fan" + (fans == 1 ? "" : "s") + ", the switches and sockets");
    }
  }
  if (furniture + people > 0)
    inside.push_back(std::to_string(furniture) + " piece" + (furniture == 1 ? "" : "s") + " of furniture and " + std::to_string(people) + (people == 1 ? " person" : " people") + " by what each room is for");
  // the floors by what each room is for (the second pass, 2026-10-28), raised by the envelope from floorFinishOf
  if (!rooms.empty()) inside.push_back("floors of oak where people live, sleep or work, ceramic tile where they cook or wash, stone where they pass");
  if (!noBathing.empty()) {
    std::string names; for (std::size_t i = 0; i < noBathing.size(); ++i) names += (i == 0 ? "" : i + 1 == noBathing.size() ? " and " : ", ") + noBathing[i];
    inside.push_back("no shower in the " + names + ": bathing there was not said");
  }
  // one layer the person reads: NEXA's convention, with the standards its table follows named as the source (the table
  // was written from them, not fetched; "sourced" is for the documents NEXA read)
  if (!inside.empty()) {
    std::string value; for (std::size_t i = 0; i < inside.size(); ++i) value += (i == 0 ? "" : "; ") + inside[i];
    // "calculated": the routes are worked out from the rooms and the structure; the sizes they use are the table's. The
    // reason says what is NOT worked out (the review of 2026-10-29): no flow, pressure or fall - a drawn layout
    const std::string drawn = "; the sizes are drawn, not calculated";   // the account keeps each point short (A2: at most 600 characters)
    cp.assume("", "inside", value, (livedIn ? std::string("routed by NEXA from the rooms; a place people live in has these") : std::string("routed by NEXA from the rooms; a place people use has light and power")) + drawn, "calculated", "",
              "sizes from NEXA's table after IS 1172, NBC 2016 Parts 8 and 9, IS 732, IS 374 and Neufert, not fetched");
  }
  if (!cp.fittings.empty()) {
    cp.assumptions.push_back(std::to_string(cp.fittings.size()) + " fitting(s) and " + std::to_string(cp.runs.size()) + " service piece(s) in " + std::to_string(cp.services.size()) + " system(s) were planned by what each room is for; sizes from NEXA's reference table (IS 1172, NBC 2016 Parts 8 and 9, IS 732, IS 374, Neufert), not fetched");
    cp.limitations.push_back("services: the routes are schematic - right-angled along the structure, not checked against doors, windows or stairs; a pipe or cable is drawn no thinner than " + num(d.drawn_bore_min_m * 1000.0) + " mm so it can be seen, and the bore NEXA planned is in each piece's name");
  }
}

}  // namespace nexa::creation::procedural
