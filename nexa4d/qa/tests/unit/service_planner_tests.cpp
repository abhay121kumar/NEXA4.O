// Inside the home (2026-10-27): rooms assumed when none are named, fittings by what a room is for, and water, drains
// and wiring routed from a source to every fitting - then raised as pieces with the layer the view reads and the stage
// the schedule builds them in.
//
// The fixture is the scripted two-storey graph of construction_tests (9 m by 7 m, no room named); the same path a home,
// a hostel or a ward block would take. Nothing here names a kind of building.
//
//   argv[1]  result json
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/creation/construction_schedule.hpp"
#include "nexa/creation/procedural/service_planner.hpp"
#include "nexa/creation/procedural/storey_envelope.hpp"
#include "nexa/knowledge/validator.hpp"

using namespace nexa::knowledge;
using nexa::application::SemanticPlanner;
using nexa::creation::procedural::assumedRooms;
using nexa::creation::procedural::floorFinishOf;
using nexa::creation::procedural::planConstruction;
using nexa::creation::procedural::planServices;
using nexa::creation::procedural::ServiceDefaults;
using nexa::creation::procedural::StoreyEnvelopeProvider;
using nexa::foundation::Json;
using nexa::planning::ConstructionPlan;
using nexa::planning::Fitting;
using nexa::planning::ServiceRun;

namespace {

PhysicalGraph storeyed() {
  PhysicalGraph g;
  g.subject = "small two-storey family home"; g.requested_subject = g.subject; g.purpose = "shelter a family"; g.source_prompt = "make me a small two-storey family home";
  g.systems = {{"structure", "Structure", ""}, {"envelope", "Envelope", ""}};
  auto part = [&](const char* id, const char* name, const char* sys, PartRole role, const char* parent = "", int count = 1) {
    PhysicalPart p; p.id = id; p.name = name; p.system = sys; p.role = role; p.parent = parent; p.count = count; g.parts.push_back(p);
  };
  part("foundation", "foundation", "structure", PartRole::StructuralElement);
  part("ground_floor", "ground floor", "structure", PartRole::Level, "foundation");
  part("first_floor", "first floor", "structure", PartRole::Level, "walls");
  part("walls", "external walls", "envelope", PartRole::StructuralElement, "ground_floor");
  part("front_door", "front door", "envelope", PartRole::Opening, "walls");
  part("windows", "windows", "envelope", PartRole::Opening, "walls", 4);
  part("staircase", "staircase", "structure", PartRole::Circulation, "ground_floor");
  part("roof", "roof", "envelope", PartRole::StructuralElement, "walls");
  g.relationships = {{"first_floor", "ground_floor", "", RelationType::Above, Axis::Z},
                     {"foundation", "ground_floor", "", RelationType::Supports, Axis::None},
                     {"walls", "first_floor", "", RelationType::Supports, Axis::None},
                     {"front_door", "walls", "", RelationType::OpensThrough, Axis::None},
                     {"windows", "walls", "", RelationType::OpensThrough, Axis::None},
                     {"staircase", "ground_floor", "", RelationType::Connects, Axis::None},
                     {"staircase", "first_floor", "", RelationType::Connects, Axis::None},
                     {"roof", "first_floor", "", RelationType::Above, Axis::Z}};
  g.dimensions = {{"ground_floor", Measure::Length, 9.0, Unit::M, Provenance::Estimated}, {"ground_floor", Measure::Width, 7.0, Unit::M, Provenance::Estimated},
                  {"first_floor", Measure::Height, 2.5, Unit::M, Provenance::Estimated}};
  g.completed = {Pass::Systems, Pass::Outline, Pass::Hierarchy, Pass::Relationships, Pass::Dimensions};
  return g;
}

const nexa::planning::PlannedEntity* entity(const nexa::planning::CreationPlan& p, const std::string& key) {
  for (const auto& e : p.entities) if (e.key == key) return &e;
  return nullptr;
}
bool near(const nexa::planning::PlanPoint& a, const nexa::planning::PlanPoint& b) { return std::fabs(a.x - b.x) < 1e-6 && std::fabs(a.y - b.y) < 1e-6 && std::fabs(a.z - b.z) < 1e-6; }
double length(const ServiceRun& r) { return std::sqrt((r.to.x - r.from.x) * (r.to.x - r.from.x) + (r.to.y - r.from.y) * (r.to.y - r.from.y) + (r.to.z - r.from.z) * (r.to.z - r.from.z)); }
const Fitting* fittingOfKind(const ConstructionPlan& cp, const char* kind, int level = -1) {
  for (const auto& f : cp.fittings) if (f.kind == kind && (level < 0 || f.level == level)) return &f;
  return nullptr;
}
std::string layerOf(const nexa::planning::PlannedEntity& e) {
  return e.components.contains("detail") && e.components.at("detail").is_object() ? e.components.at("detail").value("layer", std::string()) : std::string();
}

}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "service-planner-result.json";
  Validator v({"box", "cylinder"});
  Expectations asked; asked.requested_head = "home"; asked.requested_subject = "small two-storey family home";
  const auto u = v.validate(storeyed(), true, asked);
  h.check("S0_the_fixture_understanding_holds", u.assessment.allPass(), u.assessment.summary());
  SemanticPlanner planner;
  const auto system = planner.plan(u);

  // ---- S1: rooms assumed when none are named, laid out by the existing room layout
  ConstructionPlan cp = planConstruction(system);
  std::map<std::string, std::string> names; std::string words;
  const auto programme = assumedRooms(cp.levels, 0, names, words);
  h.check("S1_the_usual_rooms_are_assumed_for_two_storeys", programme.size() == 6 && names.count("assumed kitchen") && names.at("assumed kitchen") == "Kitchen"
          && names.count("assumed bedroom on first_floor") && words.find("two bedrooms and a bathroom on each floor above") != std::string::npos, words);
  const auto layout = nexa::creation::layoutSpaces(programme, cp.levels, cp.footprint, 0.25);
  h.check("S1_they_fit_the_9_by_7_footprint_as_seven_rooms", layout.complete() && layout.regions.size() == 7, layout.unresolved.empty() ? "" : layout.unresolved.front());
  for (const auto& [id, name] : names) cp.names[id] = name;
  cp.walls.insert(cp.walls.end(), layout.partitions.begin(), layout.partitions.end());
  cp.openings.insert(cp.openings.end(), layout.doors.begin(), layout.doors.end());

  // ---- S2: fittings by what each room is for
  planServices(cp, layout, ServiceDefaults{});
  std::map<std::string, std::set<std::string>> kindsByRoom;
  for (const auto& f : cp.fittings) kindsByRoom[f.room_id].insert(f.kind);
  bool everyRoomLit = true;
  for (const auto& r : layout.regions) { const auto& k = kindsByRoom[r.id]; if (!k.count("light") || !k.count("switch") || !k.count("socket")) everyRoomLit = false; }
  h.check("S2_every_room_has_a_light_a_switch_and_a_socket", everyRoomLit);
  const auto& kitchen = kindsByRoom["assumed kitchen#1"];
  const auto& bath = kindsByRoom["assumed bathroom#1"];
  const auto& living = kindsByRoom["assumed living room#1"];
  const auto& bed = kindsByRoom["assumed bedroom#1"];
  h.check("S2_the_kitchen_has_a_sink", kitchen.count("sink") == 1);
  h.check("S2_the_bathroom_has_a_basin_and_a_wc", bath.count("basin") == 1 && bath.count("wc") == 1);
  h.check("S2_the_living_room_has_a_fan_a_sofa_and_a_person", living.count("fan") == 1 && living.count("sofa") == 1 && living.count("person") == 1);
  h.check("S2_the_bedroom_has_a_bed_and_a_fan", bed.count("bed") == 1 && bed.count("fan") == 1);
  // every size is a convention with the standard it follows named; none claims to be a document NEXA read
  bool honest = true;
  for (const auto& f : cp.fittings) if (f.source_note.empty() || f.basis != "convention") honest = false;
  for (const auto& s : cp.services) if (s.basis != "convention" || s.source_note.empty()) honest = false;
  h.check("S2_every_fitting_and_system_is_a_convention_naming_the_standard_it_follows", honest && !cp.fittings.empty());
  // every fitting stands inside the room it was placed in: its whole footprint, turned as it is, within the rectangle
  bool insideRoom = true; std::string outside;
  for (const auto& f : cp.fittings) {
    if (f.room_id.empty()) continue;
    const bool turned = std::fabs(f.yaw_deg) > 1e-6;
    const double ex = (turned ? f.width_m : f.length_m) / 2.0, ey = (turned ? f.length_m : f.width_m) / 2.0;
    for (const auto& region : layout.regions) if (region.id == f.room_id)
      if (f.at.x - ex < region.x0 - 1e-6 || f.at.x + ex > region.x1 + 1e-6 || f.at.y - ey < region.y0 - 1e-6 || f.at.y + ey > region.y1 + 1e-6) { insideRoom = false; outside = f.id; }
  }
  h.check("S2_every_fittings_whole_footprint_lies_inside_its_room", insideRoom, outside);

  // ---- S3: three systems, every fitting reached by the systems that serve it
  std::set<std::string> ids; for (const auto& s : cp.services) ids.insert(s.id);
  h.check("S3_water_drains_and_wiring_are_planned", ids == std::set<std::string>{"water_supply", "drainage", "electricity"});
  bool everyTapFed = true, everyWasteDrained = true, everyPointWired = true;
  for (const auto& f : cp.fittings) {
    for (const auto& sys : f.systems) {
      if (sys == "water_supply") { bool fed = false; for (const auto& r : cp.runs) if (r.system_id == "water_supply" && r.feeds == f.id) fed = true; if (!fed) everyTapFed = false; }
      if (sys == "drainage") { bool drained = false; for (const auto& r : cp.runs) if (r.system_id == "drainage" && std::fabs(r.from.x - f.at.x) < 1e-6 && std::fabs(r.from.y - f.at.y) < 1e-6 && r.step_m == 0.0) drained = true; if (f.kind != "chamber" && !drained) everyWasteDrained = false; }
      if (sys == "electricity" && f.kind != "board") { bool wired = false; for (const auto& r : cp.runs) if (r.system_id == "electricity" && r.feeds == f.id) wired = true; if (!wired) everyPointWired = false; }
    }
  }
  h.check("S3_every_water_fitting_is_fed_by_a_pipe_that_ends_at_it", everyTapFed);
  h.check("S3_every_water_fitting_has_a_waste_that_starts_at_it", everyWasteDrained);
  h.check("S3_every_light_fan_switch_and_socket_is_wired", everyPointWired);

  // ---- S4a: no two runs of a system lie over one another (a collector serves the taps in turn; 2026-10-27)
  bool noOverlap = true; std::string overlapping;
  for (const auto& s : cp.services) {
    std::vector<const ServiceRun*> runs; for (const auto& r : cp.runs) if (r.system_id == s.id) runs.push_back(&r);
    for (std::size_t i = 0; i < runs.size() && noOverlap; ++i)
      for (std::size_t k = i + 1; k < runs.size(); ++k) {
        const ServiceRun& a = *runs[i]; const ServiceRun& b = *runs[k];
        // the same line (both axis-aligned on the same two coordinates) and their spans overlap by more than a touch
        auto axis = [](const ServiceRun& r) { return std::fabs(r.to.x - r.from.x) > 1e-6 ? 0 : std::fabs(r.to.y - r.from.y) > 1e-6 ? 1 : 2; };
        if (axis(a) != axis(b)) continue;
        const int ax = axis(a);
        auto c = [&](const nexa::planning::PlanPoint& p, int i) { return i == 0 ? p.x : i == 1 ? p.y : p.z; };
        bool sameLine = true; for (int i = 0; i < 3; ++i) if (i != ax && std::fabs(c(a.from, i) - c(b.from, i)) > 1e-6) sameLine = false;
        if (!sameLine) continue;
        const double a0 = std::min(c(a.from, ax), c(a.to, ax)), a1 = std::max(c(a.from, ax), c(a.to, ax)), b0 = std::min(c(b.from, ax), c(b.to, ax)), b1 = std::max(c(b.from, ax), c(b.to, ax));
        if (std::min(a1, b1) - std::max(a0, b0) > 1e-3) { noOverlap = false; overlapping = a.id + " over " + b.id; break; }
      }
  }
  h.check("S4_no_two_runs_lie_over_one_another", noOverlap, overlapping);
  // ---- S4: every path is connected and its steps are consistent, in every system, drains included. A run begins
  //      (a) at the system's source with step 0 (water, electricity), or at a fitting's outlet with step 0 (drains);
  //      (b) at the end of other runs, with step = the largest (step + length) among them (a junction);
  //      (c) on another run part way, with step = that run's step + the distance along it (a branch off a trunk);
  //      (d) for the drain, across the chamber: at the chamber's far wall, with step = the step at the near wall + the chamber.
  bool connected = true, stepsRight = true; std::string why;
  const Fitting* chamber = fittingOfKind(cp, "chamber");
  auto along = [](const ServiceRun& p, const nexa::planning::PlanPoint& q, double& t) {
    const double dx = p.to.x - p.from.x, dy = p.to.y - p.from.y, dz = p.to.z - p.from.z, l2 = dx * dx + dy * dy + dz * dz;
    if (l2 < 1e-12) return false;
    t = ((q.x - p.from.x) * dx + (q.y - p.from.y) * dy + (q.z - p.from.z) * dz) / l2;
    if (t < -1e-6 || t > 1.0 + 1e-6) return false;
    return std::fabs(p.from.x + t * dx - q.x) < 1e-6 && std::fabs(p.from.y + t * dy - q.y) < 1e-6 && std::fabs(p.from.z + t * dz - q.z) < 1e-6;
  };
  for (const auto& s : cp.services) {
    std::vector<const ServiceRun*> runs; for (const auto& r : cp.runs) if (r.system_id == s.id) runs.push_back(&r);
    for (const ServiceRun* r : runs) {
      bool start = false;
      if (s.id == "drainage") { for (const auto& f : cp.fittings) if (std::fabs(r->from.x - f.at.x) < 1e-6 && std::fabs(r->from.y - f.at.y) < 1e-6 && r->step_m == 0.0) start = true; }
      else start = near(r->from, s.source_at) && r->step_m == 0.0;
      if (start) continue;
      double expected = -1.0; bool joined = false;
      for (const ServiceRun* p : runs) {
        if (p == r) continue;
        double t = 0.0;
        if (near(p->to, r->from)) { joined = true; expected = std::max(expected, p->step_m + length(*p)); }
        else if (along(*p, r->from, t)) { joined = true; expected = std::max(expected, p->step_m + t * length(*p)); }
      }
      if (!joined && chamber && s.id == "drainage") {   // across the chamber: from its near wall to its far wall
        for (const ServiceRun* p : runs) if (p != r && std::fabs(p->to.x - r->from.x) < 1e-6 && std::fabs(p->to.z - r->from.z) < 1e-6 && std::fabs(p->to.y - chamber->at.y) < chamber->width_m && std::fabs(r->from.y - chamber->at.y) < chamber->width_m) {
          joined = true; expected = p->step_m + length(*p) + std::fabs(r->from.y - p->to.y);
        }
      }
      if (!joined) { connected = false; why = r->id; continue; }
      if (std::fabs(expected - r->step_m) > 1e-6) { stepsRight = false; why = r->id + " step " + std::to_string(r->step_m) + " expected " + std::to_string(expected); }
    }
  }
  h.check("S4_every_run_starts_at_a_source_or_a_fitting_or_where_another_run_is", connected, why);
  h.check("S4_every_step_is_the_distance_along_its_path_junctions_included", stepsRight, why);
  // ---- S4b: directed reachability. Water and wiring: from the source, following runs forward, every served fitting's
  //      feeding run is reached, and every run of the system is on such a path. Drains: from every fitting's outlet,
  //      following runs forward, the outfall is reached; and every drain run lies on some fitting's path. A run follows
  //      another when it begins at its end, on it part way, or (drains) across the chamber.
  auto follows = [&](const ServiceRun& p, const ServiceRun& r, bool drains) {
    double t = 0.0;
    if (near(p.to, r.from) || along(p, r.from, t)) return true;
    return drains && chamber && std::fabs(p.to.x - r.from.x) < 1e-6 && std::fabs(p.to.z - r.from.z) < 1e-6 && std::fabs(p.to.y - chamber->at.y) < chamber->width_m && std::fabs(r.from.y - chamber->at.y) < chamber->width_m;
  };
  bool reachable = true; std::string unreached;
  for (const auto& s : cp.services) {
    std::vector<const ServiceRun*> runs; for (const auto& r : cp.runs) if (r.system_id == s.id) runs.push_back(&r);
    const bool drains = s.id == "drainage";
    std::set<const ServiceRun*> onAPath;
    auto walk = [&](std::vector<const ServiceRun*> frontier, std::set<const ServiceRun*>& seen) {
      while (!frontier.empty()) {
        const ServiceRun* p = frontier.back(); frontier.pop_back();
        if (!seen.insert(p).second) continue;
        for (const ServiceRun* r : runs) if (r != p && !seen.count(r) && follows(*p, *r, drains)) frontier.push_back(r);
      }
    };
    if (!drains) {
      std::vector<const ServiceRun*> starts; for (const ServiceRun* r : runs) if (near(r->from, s.source_at)) starts.push_back(r);
      walk(starts, onAPath);
      for (const auto& f : cp.fittings) {
        if (std::find(f.systems.begin(), f.systems.end(), s.id) == f.systems.end() || f.kind == "board") continue;
        bool fed = false; for (const ServiceRun* r : onAPath) if (r->feeds == f.id) fed = true;
        if (!fed) { reachable = false; unreached = s.id + " does not reach " + f.id; }
      }
    } else {
      for (const auto& f : cp.fittings) {
        if (std::find(f.systems.begin(), f.systems.end(), s.id) == f.systems.end() || f.kind == "chamber") continue;
        std::vector<const ServiceRun*> starts; for (const ServiceRun* r : runs) if (std::fabs(r->from.x - f.at.x) < 1e-6 && std::fabs(r->from.y - f.at.y) < 1e-6 && r->step_m == 0.0) starts.push_back(r);
        std::set<const ServiceRun*> seen; walk(starts, seen);
        bool outfall = false; for (const ServiceRun* r : seen) if (near(r->to, s.source_at)) outfall = true;
        if (!outfall) { reachable = false; unreached = f.id + " does not reach the outfall"; }
        onAPath.insert(seen.begin(), seen.end());
      }
    }
    if (onAPath.size() != runs.size()) { reachable = false; unreached = s.id + ": " + std::to_string(runs.size() - onAPath.size()) + " run(s) on no path"; }
  }
  h.check("S4_every_fitting_is_reached_from_its_source_or_reaches_the_outfall_and_no_run_is_off_a_path", reachable, unreached);

  // ---- S5: the mains, the chamber and the sewer lie in the ground, under the foundation
  bool underground = true; int groundRuns = 0;
  for (const auto& r : cp.runs) if (r.where == "ground") { ++groundRuns; if (r.from.z >= -0.55 || r.to.z >= -0.55) underground = false; }
  h.check("S5_the_ground_runs_lie_below_the_foundation", underground && groundRuns > 0 && chamber && chamber->at.z < 0.0);
  // the chamber's floor lies below the drain's invert and its cover at the ground; the drain reaches its near wall and the sewer leaves its far wall
  if (chamber) {
    const double floorZ = chamber->at.z - chamber->height_m / 2.0, topZ = chamber->at.z + chamber->height_m / 2.0;
    bool drainIn = false, sewerOut = false;
    for (const auto& r : cp.runs) {
      if (r.system_id != "drainage") continue;
      if (std::fabs(r.to.y - (chamber->at.y - chamber->width_m / 2.0 + 0.025)) < 1e-6 && r.to.z > floorZ && r.to.z < topZ) drainIn = true;
      if (std::fabs(r.from.y - (chamber->at.y + chamber->width_m / 2.0 - 0.025)) < 1e-6 && r.from.z > floorZ && r.from.z < topZ) sewerOut = true;
    }
    h.check("S5_the_drain_enters_the_chamber_through_its_near_wall_and_the_sewer_leaves_through_its_far_wall_above_its_floor", drainIn && sewerOut && topZ > 0.0 && floorZ < -0.75);
  }
  const nexa::planning::ServiceSystem* water = nullptr; for (const auto& s : cp.services) if (s.id == "water_supply") water = &s;
  h.check("S5_the_water_comes_from_under_the_front_boundary", water && water->source_at.y < -cp.footprint.y_m / 2.0 - 2.0 && water->source_at.z < -0.5 && std::fabs(water->main_bore_m - 0.020) < 1e-9);

  // ---- S6: the provider raises them as pieces, with the layer the view reads and the pivot a fan turns on
  StoreyEnvelopeProvider provider;
  auto r = provider.build(system);
  h.check("S6_the_home_with_everything_inside_still_builds", r.ok && r.plan.validate().empty(), r.ok ? (r.plan.validate().empty() ? "" : r.plan.validate().front()) : r.detail);
  int parts = 0, pieces = 0; for (const auto& e : r.plan.entities) { if (e.semantic_type == "understood.piece") ++pieces; if (e.semantic_type == "understood.part") ++parts; }
  h.check("S6_nothing_assumed_is_a_part", parts == 8 + 3 && pieces > 100, std::to_string(parts) + " parts, " + std::to_string(pieces) + " pieces");
  const auto* waterBox = entity(r.plan, "assumed water_supply"); const auto* firstRun = entity(r.plan, "assumed water_supply/1");
  h.check("S6_a_system_is_a_container_with_its_runs_under_it", waterBox && waterBox->name == "Water supply (assumed)" && firstRun && firstRun->parent_key == "assumed water_supply"
          && layerOf(*firstRun) == "service" && firstRun->components["detail"].value("flow_step", -1.0) == 0.0);
  const auto* livingRoom = entity(r.plan, "assumed living room#1");
  const auto* blade = entity(r.plan, "assumed living room#1/assumed fan/blade 1");
  h.check("S6_an_assumed_room_is_a_piece_named_as_one", livingRoom && livingRoom->semantic_type == "understood.piece" && livingRoom->name == "Living room (assumed)" && layerOf(*livingRoom) == "room");
  h.check("S6_a_fan_blade_carries_the_pivot_it_turns_on", blade && blade->components["detail"].contains("spin_pivot") && blade->components["detail"].value("spin_deg_per_s", 0.0) > 0.0 && layerOf(*blade) == "fitting");
  const auto* head = entity(r.plan, "assumed living room#1/assumed person/head");
  h.check("S6_the_person_is_a_figure_with_a_head_in_the_person_layer", head && layerOf(*head) == "person" && head->components["geometry"].value("primitive", "") == "sphere");
  bool everyDrawnHasALayer = true, wallIsWall = false;
  for (const auto& e : r.plan.entities) { if (!e.components.contains("geometry")) continue; if (layerOf(e).empty()) everyDrawnHasALayer = false; if (e.key.find("walls/south_0/segment") == 0 && layerOf(e) == "wall") wallIsWall = true; }
  h.check("S6_every_drawn_piece_has_a_layer_and_the_walls_are_in_the_wall_layer", everyDrawnHasALayer && wallIsWall);
  // the containers (a system, a room, a fitting, a room's door) are the assumptions and are named "(assumed)"; what hangs
  // under them is a piece generated for them; every one names a storey (an entity) as what it was made for
  bool originsRight = true, originsNameAnEntity = true, namesMatch = true; std::string odd, oddName;
  for (const auto& e : r.plan.entities) {
    if (e.key.rfind("assumed ", 0) != 0 && e.key.find("/assumed ") == std::string::npos && e.key.rfind("layout/assumed ", 0) != 0) continue;
    const std::string kind = e.components["origin"].value("origin_kind", ""), who = e.components["origin"].value("semantic_entity_id", "");
    const bool named = e.name.find("(assumed)") != std::string::npos;
    if (kind != "provider_assumption" && kind != "generated_piece") { originsRight = false; odd = e.key + " " + kind; }
    if (named != (kind == "provider_assumption")) { namesMatch = false; oddName = e.key + " " + kind; }
    if (who == "root" || !entity(r.plan, who)) { originsNameAnEntity = false; odd = e.key + " -> " + who; }
  }
  h.check("S6_every_assumed_container_is_an_assumption_and_what_hangs_under_it_a_generated_piece", originsRight, odd);
  h.check("S6_a_piece_is_named_assumed_exactly_when_its_origin_is_an_assumption", namesMatch, oddName);
  h.check("S6_and_every_one_names_a_storey_as_what_it_was_made_for", originsNameAnEntity, odd);
  const auto* blade1 = entity(r.plan, "assumed living room#1/assumed fan/blade 1");
  const auto* fan = entity(r.plan, "assumed living room#1/assumed fan");
  h.check("S6_the_fan_is_the_assumption_and_its_blade_a_generated_piece_both_of_the_ground_floor", fan && blade1 && fan->components["origin"].value("origin_kind", "") == "provider_assumption"
          && blade1->components["origin"].value("origin_kind", "") == "generated_piece" && blade1->components["origin"].value("semantic_entity_id", "") == "ground_floor");
  bool roomsSaid = false, insideSaid = false;
  for (const auto& a : r.plan.assumed) { if (a.value("what", "") == "rooms" && a.value("change", "") == "add a kitchen") roomsSaid = true; if (a.value("what", "") == "inside" && a.value("basis", "") == "calculated" && a.value("source", "").find("not fetched") != std::string::npos) insideSaid = true; }
  h.check("S6_the_rooms_and_what_is_inside_are_said_as_assumptions_with_their_sources", roomsSaid && insideSaid);

  // ---- S13 (the second pass, 2026-10-28): the envelope knows which way it looks out, so the view can leave the far walls
  //      solid; the floors are finished by what each room is for; a light is a lamp
  h.check("S13_the_floor_finish_follows_what_the_room_is_for", floorFinishOf("cook") == "ceramic" && floorFinishOf("wash") == "ceramic" && floorFinishOf("live") == "oak"
          && floorFinishOf("sleep") == "oak" && floorFinishOf("work") == "oak" && floorFinishOf("store") == "oak" && floorFinishOf("pass") == "stone" && floorFinishOf("") == "plaster");
  auto materialName = [](const nexa::planning::PlannedEntity* e) { return e && e->components.contains("material") ? e->components.at("material").value("name", std::string()) : std::string(); };
  const auto* kitchenPlate = entity(r.plan, "assumed kitchen#1");
  const auto* bedPlate = entity(r.plan, "assumed bedroom#1");
  h.check("S13_the_kitchen_floor_is_tiled_and_the_bedroom_floor_is_oak", kitchenPlate && bedPlate && materialName(kitchenPlate) == "ceramic" && materialName(bedPlate) == "oak" && layerOf(*kitchenPlate) == "room",
          materialName(kitchenPlate) + " / " + materialName(bedPlate));
  const auto* lightPlate = entity(r.plan, "assumed kitchen#1/assumed light/body");
  h.check("S13_a_light_is_a_lamp_the_view_can_light", lightPlate && materialName(lightPlate) == "lamp", materialName(lightPlate));
  bool floorsSaid = false; for (const auto& a : r.plan.assumed) if (a.value("what", "") == "inside" && a.value("value", "").find("floors of oak") != std::string::npos) floorsSaid = true;
  h.check("S13_the_account_names_the_floors", floorsSaid);
  // every piece of an exterior run is in the wall layer and looks out: a unit vector, pointing away from the footprint's
  // middle from the run's middle; every piece of a partition is a partition with no outward; a slab is a slab; the roof
  // deck looks up; a gable looks out of its end; nothing drawn is left in the old shell layer
  std::map<std::string, const nexa::planning::WallRun*> runOf; for (const auto& w : cp.walls) runOf[w.id] = &w;
  int wallPieces = 0, partitionPieces = 0, slabPieces = 0, roofPieces = 0, shellLeft = 0; bool outwardRight = true, partitionsRight = true; std::string oddWall;
  for (const auto& e : r.plan.entities) {
    if (!e.components.contains("geometry")) continue;
    const std::string layer = layerOf(e);
    auto run = runOf.find(e.key); if (run == runOf.end()) run = runOf.find(e.parent_key);
    if (run != runOf.end()) {
      const nexa::planning::WallRun& w = *run->second;
      if (w.side == "interior") { ++partitionPieces; if (layer != "partition" || e.components["detail"].contains("outward")) { partitionsRight = false; oddWall = e.key + " " + layer; } continue; }
      ++wallPieces;
      const Json out = e.components["detail"].value("outward", Json::array());
      if (layer != "wall" || !out.is_array() || out.size() != 3) { outwardRight = false; oddWall = e.key + " " + layer; continue; }
      const double ox = out[0].get<double>(), oy = out[1].get<double>(), oz = out[2].get<double>();
      const double mx = (w.x0 + w.x1) / 2.0, my = (w.y0 + w.y1) / 2.0;
      if (std::fabs(std::sqrt(ox * ox + oy * oy + oz * oz) - 1.0) > 1e-6 || std::fabs(oz) > 1e-9 || ox * mx + oy * my <= 0.0) { outwardRight = false; oddWall = e.key; }
      continue;
    }
    if (layer == "slab") ++slabPieces;
    if (layer == "roof") ++roofPieces;
    if (layer == "shell") { ++shellLeft; oddWall = e.key; }
  }
  h.check("S13_every_exterior_wall_piece_looks_out_of_the_footprint", outwardRight && wallPieces >= 4, oddWall);
  h.check("S13_every_partition_piece_is_a_partition_with_no_outward", partitionsRight && partitionPieces >= 4, oddWall);
  const nexa::planning::PlannedEntity* deck = nullptr; const nexa::planning::PlannedEntity* southGable = nullptr; const nexa::planning::PlannedEntity* aSlab = nullptr;
  for (const auto& e : r.plan.entities) { if ((e.key.size() > 5 && e.key.compare(e.key.size() - 5, 5, "/deck") == 0) || (e.key.size() > 11 && e.key.compare(e.key.size() - 11, 11, "/east slope") == 0)) deck = &e; if (e.key.find("/south gable 1") != std::string::npos) southGable = &e; if (e.key.size() > 5 && e.key.compare(e.key.size() - 5, 5, " slab") == 0) aSlab = &e; }
  auto outwardIs = [](const nexa::planning::PlannedEntity* e, double x, double y, double z) {
    if (!e || !e->components["detail"].contains("outward")) return false;
    const Json& o = e->components["detail"]["outward"]; return o.is_array() && o.size() == 3 && std::fabs(o[0].get<double>() - x) < 1e-9 && std::fabs(o[1].get<double>() - y) < 1e-9 && std::fabs(o[2].get<double>() - z) < 1e-9;
  };
  h.check("S13_the_roof_deck_looks_up_and_a_gable_looks_out_of_its_end", deck && layerOf(*deck) == "roof" && outwardIs(deck, 0, 0, 1) && (!southGable || (layerOf(*southGable) == "roof" && outwardIs(southGable, 0, -1, 0))) && roofPieces >= 1,
          deck ? layerOf(*deck) : "no deck");
  h.check("S13_a_slab_is_a_slab_and_no_drawn_piece_is_left_in_the_old_shell_layer", aSlab && layerOf(*aSlab) == "slab" && slabPieces >= 1 && shellLeft == 0,
          "slabs " + std::to_string(slabPieces) + ", shell left " + std::to_string(shellLeft) + " " + oddWall);

  // ---- S7: the schedule lays the services after the structure, the fittings with the finish, the mains with the foundation
  const auto schedule = nexa::creation::scheduleConstruction(r.plan);
  int servicesStage = -1, finishStage = -1, lastStorey = -1, groundStage = -1;
  std::string ceilingRun; for (const auto& run : cp.runs) if (run.where == "in ceiling") { ceilingRun = run.id; break; }
  for (std::size_t i = 0; i < schedule.stages.size(); ++i) {
    const auto& s = schedule.stages[i];
    for (const auto& k : s.keys) {
      if (k == ceilingRun) servicesStage = static_cast<int>(i);
      if (k == "assumed water_supply/1") groundStage = static_cast<int>(i);
      if (k == "assumed living room#1/assumed sofa/seat") finishStage = static_cast<int>(i);
      if (k.rfind("walls/", 0) == 0 && k.find("segment") != std::string::npos) lastStorey = std::max(lastStorey, static_cast<int>(i));
    }
  }
  h.check("S7_the_services_stage_comes_after_the_last_storey_and_before_the_finish", servicesStage > lastStorey && servicesStage < finishStage && finishStage == static_cast<int>(schedule.stages.size()) - 1,
          std::to_string(groundStage) + " " + std::to_string(lastStorey) + " " + std::to_string(servicesStage) + " " + std::to_string(finishStage));
  h.check("S7_the_mains_are_laid_with_the_foundation", groundStage == 1 && schedule.stages[1].name.find("foundation") != std::string::npos, schedule.stages.size() > 1 ? schedule.stages[1].name : "");

  // ---- S8: the shell alone, when the services are turned off: the behaviour before this checkpoint
  ServiceDefaults off; off.enabled = false; off.rooms_when_none_named = false;
  StoreyEnvelopeProvider bare({}, {}, nullptr, off);
  auto r2 = bare.build(system);
  bool noneInside = true; for (const auto& e : r2.plan.entities) if (e.key.rfind("assumed ", 0) == 0 || e.key.find("/assumed light") != std::string::npos) noneInside = false;
  h.check("S8_with_the_services_off_the_shell_alone_is_raised", r2.ok && noneInside);

  // ---- S9: a footprint too small for the usual rooms gets fewer, and still builds
  { PhysicalGraph g = storeyed();
    g.dimensions = {{"ground_floor", Measure::Length, 4.0, Unit::M, Provenance::Estimated}, {"ground_floor", Measure::Width, 4.0, Unit::M, Provenance::Estimated}};
    auto small = provider.build(planner.plan(v.validate(g, true, asked)));
    int rooms = 0; for (const auto& e : small.plan.entities) if (e.key.rfind("assumed ", 0) == 0 && e.key.find('/') == std::string::npos && e.key.find('#') != std::string::npos && e.key.find("assumed room") == std::string::npos) ++rooms;
    h.check("S9_a_4_by_4_home_gets_fewer_rooms_and_still_builds", small.ok && rooms >= 0 && rooms < 7, small.ok ? std::to_string(rooms) + " rooms" : small.detail); }

  // ---- S10: a room the understanding names is laid out instead of the assumed ones, and gets its fittings
  { PhysicalGraph g = storeyed();
    PhysicalPart k; k.id = "kitchen"; k.name = "kitchen"; k.system = "structure"; k.role = PartRole::Space; k.parent = "ground_floor"; g.parts.push_back(k);
    auto named = provider.build(planner.plan(v.validate(g, true, asked)));
    const bool kitchenSink = entity(named.plan, "kitchen#1/assumed sink") != nullptr;
    bool assumedRoom = false; for (const auto& e : named.plan.entities) if (e.key.rfind("assumed living", 0) == 0) assumedRoom = true;
    h.check("S10_a_named_kitchen_is_laid_out_with_its_sink_and_no_room_is_assumed", named.ok && kitchenSink && !assumedRoom, named.ok ? "" : named.detail); }

  // ---- S14 (2026-10-31, the owner's ruling of 2026-10-30, answer 6: "Do not assume whether bathing is included unless the
  //      prompt or selected option says so"): a toilet the understanding names gets a basin and a WC and no shower, and the
  //      account says bathing there was not said; a bathroom is a room to bathe in by its name
  { PhysicalGraph g = storeyed();
    PhysicalPart t; t.id = "toilet"; t.name = "Toilet"; t.system = "structure"; t.role = PartRole::Space; t.parent = "ground_floor"; g.parts.push_back(t);
    auto named = provider.build(planner.plan(v.validate(g, true, asked)));
    bool shower = false; for (const auto& e : named.plan.entities) if (e.key.rfind("toilet#", 0) == 0 && e.key.find("/assumed shower") != std::string::npos) shower = true;
    std::string inside; for (const auto& a : named.plan.assumed) if (a.value("what", "") == "inside") inside = a.value("value", "");
    h.check("S14_a_named_toilet_gets_a_wc_and_no_shower_and_that_is_said", named.ok && entity(named.plan, "toilet#1/assumed wc") && !shower
                && inside.find("no shower in the Toilet: bathing there was not said") != std::string::npos,
            named.ok ? inside : named.detail);
    h.check("S14_bathing_is_read_from_the_rooms_own_words", nexa::planning::vocabulary::roomSaysBathing("Bathroom") && nexa::planning::vocabulary::roomSaysBathing("assumed bathroom")
                && !nexa::planning::vocabulary::roomSaysBathing("Toilet") && !nexa::planning::vocabulary::roomSaysBathing("separate toilet") && !nexa::planning::vocabulary::roomSaysBathing("WC")); }

  // ---- S12: a storeyed thing nobody lives in gets no bedroom, no kitchen and no person assumed for it
  { PhysicalGraph g = storeyed(); g.subject = "two-storey office block"; g.requested_subject = g.subject; g.purpose = "space to work in"; g.source_prompt = "make a two-storey office block";
    Expectations askedOffice; askedOffice.requested_head = "office block"; askedOffice.requested_subject = g.subject;
    auto office = provider.build(planner.plan(v.validate(g, true, askedOffice)));
    bool anyRoomAssumed = false, anyPerson = false, anyLight = false;
    for (const auto& e : office.plan.entities) { if (e.key.rfind("assumed ", 0) == 0 && e.key.find('#') != std::string::npos) anyRoomAssumed = true; if (e.key.find("assumed person") != std::string::npos) anyPerson = true; if (e.key.find("assumed light") != std::string::npos) anyLight = true; }
    const bool said = std::any_of(office.plan.limitations.begin(), office.plan.limitations.end(), [](const std::string& l) { return l.find("nothing in the request says people live in it") != std::string::npos; });
    h.check("S12_an_office_block_gets_light_and_power_but_no_rooms_or_person_assumed_and_says_why", office.ok && !anyRoomAssumed && !anyPerson && anyLight && said, office.ok ? "" : office.detail); }
  // the model's word alone never makes it a dwelling: the person asked for an office block and the model called it a family home
  { PhysicalGraph g = storeyed(); g.subject = "family home"; g.purpose = "shelter a family"; g.requested_subject = "two-storey office block"; g.source_prompt = "make a two-storey office block";
    Expectations askedOffice; askedOffice.requested_head = "office block"; askedOffice.requested_subject = g.requested_subject;
    auto office = provider.build(planner.plan(v.validate(g, true, askedOffice)));
    bool anyRoomAssumed = false; for (const auto& e : office.plan.entities) if (e.key.rfind("assumed ", 0) == 0 && e.key.find('#') != std::string::npos) anyRoomAssumed = true;
    h.check("S12_the_models_calling_it_a_home_assumes_no_room_when_the_person_asked_for_an_office", office.ok && !anyRoomAssumed, office.ok ? "" : office.detail); }
  // a kitchen the MODEL named is laid out and fitted, but does not by itself make the thing a dwelling
  { PhysicalGraph g = storeyed(); g.subject = "two-storey office block"; g.requested_subject = g.subject; g.purpose = "space to work in"; g.source_prompt = "make a two-storey office block";
    PhysicalPart k; k.id = "kitchen"; k.name = "kitchen"; k.system = "structure"; k.role = PartRole::Space; k.parent = "ground_floor"; k.provenance = Provenance::ModelInferred; g.parts.push_back(k);
    Expectations askedOffice; askedOffice.requested_head = "office block"; askedOffice.requested_subject = g.subject;
    auto office = provider.build(planner.plan(v.validate(g, true, askedOffice)));
    bool anyRoomAssumed = false, anyPerson = false; for (const auto& e : office.plan.entities) { if (e.key.rfind("assumed ", 0) == 0 && e.key.find('#') != std::string::npos) anyRoomAssumed = true; if (e.key.find("assumed person") != std::string::npos) anyPerson = true; }
    h.check("S12_a_model_named_kitchen_in_an_office_gets_its_sink_and_makes_no_home_of_it", office.ok && entity(office.plan, "kitchen#1/assumed sink") && !anyRoomAssumed && !anyPerson, office.ok ? "" : office.detail); }

  // ---- S11: the same understanding gives the same keys twice (a change by difference depends on it)
  auto again = provider.build(system);
  bool sameKeys = again.ok && again.plan.entities.size() == r.plan.entities.size();
  if (sameKeys) for (std::size_t i = 0; i < r.plan.entities.size(); ++i) if (r.plan.entities[i].key != again.plan.entities[i].key) sameKeys = false;
  h.check("S11_building_twice_gives_the_same_pieces_in_the_same_order", sameKeys);

  return h.finish(result);
}
