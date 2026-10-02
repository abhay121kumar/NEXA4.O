// Checkpoint N6: the constraint and alternative solver for the home. Every hard constraint is satisfied or construction
// is refused with the reason; soft trade-offs are recorded; the same inputs and seed reproduce the same result; a
// stated size is a hint that is checked, never a coordinate taken as truth; when the iteration limit is reached the best
// validated partial result is returned, marked incomplete.
//
//   argv[1]  result json
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/creation/procedural/storey_envelope.hpp"
#include "nexa/creation/procedural/storey_planner.hpp"
#include "nexa/creation/procedural/storey_solver.hpp"
#include "nexa/creation/standard_providers.hpp"
#include "nexa/knowledge/validator.hpp"

using namespace nexa::knowledge;
using namespace nexa::creation::procedural;
using nexa::application::SemanticPlanner;
using nexa::application::WorldPlanningService;
using nexa::foundation::Json;

namespace {

PhysicalGraph storeyed(int windows = 4) {
  PhysicalGraph g;
  g.subject = "small two-storey family home"; g.requested_subject = g.subject; g.purpose = "shelter a family";
  g.systems = {{"structure", "Structure", ""}, {"envelope", "Envelope", ""}};
  auto part = [&](const char* id, const char* name, const char* sys, PartRole role, const char* parent = "", int count = 1) {
    PhysicalPart p; p.id = id; p.name = name; p.system = sys; p.role = role; p.parent = parent; p.count = count; g.parts.push_back(p);
  };
  part("foundation", "foundation", "structure", PartRole::StructuralElement);
  part("ground_floor", "ground floor", "structure", PartRole::Level, "foundation");
  part("first_floor", "first floor", "structure", PartRole::Level, "walls");
  part("walls", "external walls", "envelope", PartRole::StructuralElement, "ground_floor");
  part("front_door", "front door", "envelope", PartRole::Opening, "walls");
  part("windows", "windows", "envelope", PartRole::Opening, "walls", windows);
  part("staircase", "staircase", "structure", PartRole::Circulation, "ground_floor");
  part("roof", "roof", "envelope", PartRole::StructuralElement, "walls");
  g.relationships = {{"first_floor", "ground_floor", "", RelationType::Above, Axis::Z}, {"foundation", "ground_floor", "", RelationType::Supports, Axis::None},
                     {"walls", "first_floor", "", RelationType::Supports, Axis::None}, {"front_door", "walls", "", RelationType::OpensThrough, Axis::None},
                     {"windows", "walls", "", RelationType::OpensThrough, Axis::None}, {"staircase", "ground_floor", "", RelationType::Connects, Axis::None},
                     {"staircase", "first_floor", "", RelationType::Connects, Axis::None}, {"roof", "first_floor", "", RelationType::Above, Axis::Z}};
  g.completed = {Pass::Systems, Pass::Outline, Pass::Hierarchy, Pass::Relationships, Pass::Dimensions};
  return g;
}
bool overlapFree(const nexa::planning::ConstructionPlan& cp) {
  for (std::size_t i = 0; i < cp.openings.size(); ++i) for (std::size_t k = i + 1; k < cp.openings.size(); ++k) {
    const auto& a = cp.openings[i]; const auto& b = cp.openings[k];
    if (a.wall_id != b.wall_id) continue;
    if (a.offset_m < b.offset_m + b.width_m - 1e-6 && b.offset_m < a.offset_m + a.width_m - 1e-6) return false;
  }
  return true;
}

}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "storey-solver-result.json";
  Validator v({"box"});
  Expectations asked; asked.requested_head = "home"; asked.requested_subject = "small two-storey family home";
  SemanticPlanner planner;

  // ---- the well-formed home: every hard constraint satisfied, every constraint explained
  { const auto g = planner.plan(v.validate(storeyed(), true, asked)); auto cp = planConstruction(g);
    const auto rep = solveConstruction(cp, g);
    bool allExplained = std::all_of(rep.constraints.begin(), rep.constraints.end(), [](const ConstraintResult& c) { return !c.explanation.empty(); });
    int hard = 0; for (const auto& c : rep.constraints) if (c.hard) ++hard;
    h.check("S1_the_home_satisfies_every_hard_constraint_and_each_is_explained", rep.hardSatisfied() && rep.complete && hard >= 8 && allExplained && rep.find("level_ordering") && rep.find("support_continuity")
            && rep.find("opening_in_wall_bounds") && rep.find("openings_non_overlapping") && rep.find("stair_connects_levels") && rep.find("roof_supported") && rep.find("foundation_below") && rep.find("units_and_dimensions"),
            [&] { std::string s; for (const auto& u : rep.unsatisfied(true)) s += u + " | "; return s; }());
    h.check("S1_soft_constraints_are_reported_too", rep.find("min_clearance") && !rep.find("min_clearance")->hard && rep.find("storey_height_in_range") && rep.find("footprint_aspect")); }

  // ---- alternatives: twelve windows on the runs of a small home - spread, shrunk or moved to another run, never overlapping, and every move recorded
  auto crowd = [](nexa::planning::ConstructionPlan& cp) {   // every window onto the first run, all at the same offset: an arrangement no layout would hand over
    const std::string run = cp.walls.front().id;
    for (auto& op : cp.openings) if (op.kind == "window") { op.wall_id = run; op.offset_m = 0.5; }
  };
  { const auto g = planner.plan(v.validate(storeyed(12), true, asked)); auto cp = planConstruction(g); crowd(cp);
    const bool before = overlapFree(cp);
    const auto rep = solveConstruction(cp, g);
    h.check("S2_openings_that_do_not_fit_are_spread_shrunk_or_moved_and_end_non_overlapping", rep.hardSatisfied() && overlapFree(cp) && rep.find("openings_non_overlapping")->satisfied && rep.find("opening_in_wall_bounds")->satisfied,
            std::string(before ? "no overlap before" : "overlapped before") + "; " + [&] { std::string s; for (const auto& u : rep.unsatisfied(true)) s += u + " | "; return s; }());
    auto cp2 = planConstruction(g); crowd(cp2); const auto rep2 = solveConstruction(cp2, g);
    h.check("S3_the_same_inputs_and_seed_reproduce_the_same_arrangement", cp2.toJson() == cp.toJson() && rep2.toJson() == rep.toJson());
    auto cp3 = planConstruction(g); crowd(cp3); SolverOptions other; other.seed = 7; const auto rep3 = solveConstruction(cp3, g, other);
    h.check("S3_another_seed_still_satisfies_every_hard_constraint", rep3.hardSatisfied() && overlapFree(cp3)); }

  // ---- a stated size is a hint: an absurd one is rejected, recorded, and never taken as truth
  { PhysicalGraph g = storeyed(); g.dimensions = {{"first_floor", Measure::Height, 50.0, Unit::M, Provenance::Estimated}};
    const auto s = planner.plan(v.validate(g, true, asked)); auto cp = planConstruction(s);
    // the layout step already refused the 50 m storey; here the solver faces sizes handed over as if they were true
    for (auto& op : cp.openings) if (op.kind == "window") op.height_m = 9.0;
    cp.levels[1].height_m = 50.0;
    const auto rep = solveConstruction(cp, s);
    bool heightRecorded = std::any_of(rep.trade_offs.begin(), rep.trade_offs.end(), [](const std::string& t) { return t.find("windows") != std::string::npos && t.find("height") != std::string::npos; });
    bool storeyOk = std::all_of(cp.levels.begin(), cp.levels.end(), [](const nexa::planning::Level& L) { return L.height_m >= 2.0 && L.height_m <= 6.0; });
    h.check("S4_a_stated_size_that_cannot_stand_is_rejected_and_recorded_not_believed", rep.hardSatisfied() && storeyOk && heightRecorded && rep.find("opening_in_wall_bounds")->satisfied, [&] { std::string t; for (const auto& x : rep.trade_offs) t += x + " | "; return t; }()); }

  // ---- a contradiction no arrangement satisfies: construction is refused with the reason
  // The floors carry names with no order in them, so NEXA cannot work out which is lower and must refuse (owner ruling
  // 2026-10-02: resolve what the evidence settles, refuse or ask only when it genuinely cannot). With the names "ground
  // floor" / "first floor" NEXA's knowledge settles the order and removes the model's opposite statement instead.
  { PhysicalGraph g = storeyed();
    for (auto& p : g.parts) { if (p.id == "ground_floor") p.name = "level a"; if (p.id == "first_floor") p.name = "level b"; }
    g.relationships.push_back({"ground_floor", "first_floor", "", RelationType::Above, Axis::Z});   // each storey above the other
    const auto s = planner.plan(v.validate(g, true, asked)); auto cp = planConstruction(s);
    const auto rep = solveConstruction(cp, s);
    h.check("S5_a_contradiction_leaves_a_hard_constraint_unsatisfied_with_an_explanation", !rep.hardSatisfied() && !rep.unsatisfied(true).empty() && rep.unsatisfied(true)[0].find("level_ordering") != std::string::npos, rep.unsatisfied(true).empty() ? "" : rep.unsatisfied(true)[0]);
    StoreyEnvelopeProvider provider; const auto r = provider.build(s);
    h.check("S5_the_provider_refuses_to_construct_it_and_says_why", !r.ok && r.error_code == "CONSTRAINTS_UNSATISFIED" && r.detail.find("level_ordering") != std::string::npos, r.error_code + ": " + r.detail);
    WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
    const auto o = service.plan(v.validate(g, true, asked));
    h.check("S5_the_service_reports_the_refusal_rather_than_building_something_else", !o.ok && o.error_code == "CONSTRAINTS_UNSATISFIED" && o.plan.entities.empty(), o.error_code); }

  // ---- the iteration limit: the best validated partial result, marked incomplete
  { const auto g = planner.plan(v.validate(storeyed(12), true, asked)); auto cp = planConstruction(g); crowd(cp);
    SolverOptions o; o.max_iterations = 0;
    const auto rep = solveConstruction(cp, g, o);
    h.check("S6_at_the_iteration_limit_the_result_is_marked_incomplete_and_lists_what_stands_unsatisfied", !rep.hardSatisfied() && !rep.complete && rep.iterations == 0 && !rep.unsatisfied(true).empty());
    // a soft constraint left standing at the limit: the plan is still built, marked incomplete
    auto cp2 = planConstruction(g); SolverOptions one; one.max_iterations = 0; one.max_aspect = 1.0;   // the 8 by 6 footprint now breaks the soft aspect rule
    const auto rep2 = solveConstruction(cp2, g, one);
    h.check("S6_a_soft_constraint_left_at_the_limit_keeps_every_hard_one_and_is_marked_incomplete", rep2.hardSatisfied() && !rep2.complete && rep2.find("footprint_aspect") && !rep2.find("footprint_aspect")->satisfied);
    StoreyEnvelopeProvider lenient(SpatialDefaults{}, one); const auto r = lenient.build(g);
    bool marked = r.ok && std::any_of(r.plan.limitations.begin(), r.plan.limitations.end(), [](const std::string& l) { return l.find("incomplete") != std::string::npos; });
    h.check("S6_a_plan_built_from_an_incomplete_solve_says_so", r.ok && marked, r.ok ? "built without the mark" : r.error_code); }

  // ---- support continuity is repaired when the layout falls short, and the report says what was raised
  { const auto g = planner.plan(v.validate(storeyed(), true, asked)); auto cp = planConstruction(g);
    for (auto& w : cp.walls) if (w.level == 0) w.height_m = 1.0;   // the ground storey's walls no longer reach the first floor
    std::string before; for (const auto& w : cp.walls) before += w.id + "=" + std::to_string(w.level) + ":" + std::to_string(w.height_m).substr(0, 4) + " ";
    before += " levels: "; for (const auto& L : cp.levels) before += L.part_id + "@" + std::to_string(L.elevation_m).substr(0, 4) + "/" + std::to_string(L.index) + " ";
    const auto rep = solveConstruction(cp, g);
    bool raised = std::all_of(cp.walls.begin(), cp.walls.end(), [&](const nexa::planning::WallRun& w) { return w.level != 0 || w.height_m >= cp.levels[1].elevation_m - 1e-6; });
    h.check("S7_walls_that_fall_short_of_the_floor_above_are_raised_and_the_repair_is_recorded", rep.hardSatisfied() && raised && rep.find("support_continuity")->satisfied && !rep.find("support_continuity")->repair.empty(), before + " || " + rep.find("support_continuity")->explanation + " repair=" + rep.find("support_continuity")->repair); }

  // ---- the solver receives no coordinate from the model: the universal plan has none, and the report is about relations and sizes only
  { const auto g = planner.plan(v.validate(storeyed(), true, asked));
    const std::string dump = g.toJson().dump();
    h.check("S8_the_solver_input_carries_no_coordinate", dump.find("\"x\":") == std::string::npos && dump.find("\"position\"") == std::string::npos && dump.find("\"placement\"") == std::string::npos); }

  // ---- through the provider: the report travels with the plan
  { const auto g = planner.plan(v.validate(storeyed(12), true, asked)); StoreyEnvelopeProvider provider; const auto r = provider.build(g);
    h.check("S9_the_solver_report_travels_with_the_creation_plan", r.ok && r.plan.solver_report.is_object() && r.plan.solver_report.value("hard_satisfied", false) && r.plan.solver_report.contains("constraints")
            && std::any_of(r.plan.assumptions.begin(), r.plan.assumptions.end(), [](const std::string& a) { return a.rfind("solver:", 0) == 0; }), r.ok ? r.plan.solver_report.dump().substr(0, 120) : r.detail); }

  // ---- controls
  { const auto g = planner.plan(v.validate(storeyed(), true, asked)); auto cp = planConstruction(g); cp.footprint.x_m = -1.0;
    const auto rep = solveConstruction(cp, g);
    h.control("F_an_unusable_size_is_caught_by_units_and_dimensions_and_replaced_with_a_recorded_default", rep.hardSatisfied() && cp.footprint.x_m > 0.0 && std::any_of(rep.trade_offs.begin(), rep.trade_offs.end(), [](const std::string& t) { return t.find("footprint replaced") != std::string::npos; })); }
  // a support circle NEXA cannot rank (neither the walls nor the staircase say top or bottom). Until 2026-10-02 this used
  // a storey carrying its own foundation, which NEXA now settles itself by knowledge (derivations rule 4: a foundation is
  // at the bottom) - the owner's evidence-wins ruling - so the refusal is proved on a circle nothing can settle
  { PhysicalGraph g = storeyed(); g.relationships.push_back({"walls", "staircase", "", RelationType::Supports, Axis::None}); g.relationships.push_back({"staircase", "walls", "", RelationType::Supports, Axis::None});
    const auto s = planner.plan(v.validate(g, true, asked));
    // the universal plan refuses the support cycle before the solver ever sees it
    h.control("F_a_support_cycle_never_reaches_the_solver", !s.validate().empty()); }
  return h.finish(result);
}
