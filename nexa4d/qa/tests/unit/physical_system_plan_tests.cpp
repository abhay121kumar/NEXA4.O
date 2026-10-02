// Checkpoint N5: the Universal Physical System Plan. One domain-neutral plan represents both the frozen home and the
// frozen engine; it carries assemblies, parts, interfaces, containment/support/flow/kinematic graphs, spatial
// constraints, behavioural requirements, state variables, uncertainty, capability requirements and unresolved
// questions; it contains no render-engine actor and no coordinate; no provider default is written back into it; an
// invalid support, containment or kinematic graph is rejected before anything is synthesised.
//
//   argv[1]  result json
#include <functional>
#include <set>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/creation/mechanism/mechanism_planner.hpp"
#include "nexa/creation/standard_providers.hpp"
#include "nexa/knowledge/validator.hpp"

using namespace nexa::knowledge;
using nexa::application::PlanOutcome;
using nexa::application::SemanticPlanner;
using nexa::application::WorldPlanningService;
using nexa::foundation::Json;
using nexa::planning::PhysicalSystemPlan;

namespace {

PhysicalGraph home() {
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
  part("windows", "windows", "envelope", PartRole::Opening, "walls", 4);
  part("staircase", "staircase", "structure", PartRole::Circulation, "ground_floor");
  part("roof", "roof", "envelope", PartRole::StructuralElement, "walls");
  g.relationships = {{"first_floor", "ground_floor", "", RelationType::Above, Axis::Z}, {"foundation", "ground_floor", "", RelationType::Supports, Axis::None},
                     {"walls", "first_floor", "", RelationType::Supports, Axis::None}, {"front_door", "walls", "", RelationType::OpensThrough, Axis::None},
                     {"windows", "walls", "", RelationType::OpensThrough, Axis::None}, {"staircase", "ground_floor", "", RelationType::Connects, Axis::None},
                     {"staircase", "first_floor", "", RelationType::Connects, Axis::None}, {"roof", "first_floor", "", RelationType::Above, Axis::Z}};
  g.states = {"occupied", "empty"};
  g.completed = {Pass::Systems, Pass::Outline, Pass::Hierarchy, Pass::Relationships, Pass::Dimensions};
  return g;
}

PhysicalGraph engine() {
  PhysicalGraph g;
  g.subject = "single-cylinder four-stroke engine"; g.requested_subject = g.subject; g.purpose = "turn fuel into rotation";
  g.systems = {{"combustion", "Combustion system", ""}, {"crank", "Crank system", ""}};
  auto part = [&](const char* id, const char* name, const char* sys, const char* parent, PartRole role) { PhysicalPart p; p.id = id; p.name = name; p.system = sys; p.parent = parent; p.role = role; g.parts.push_back(p); };
  part("cylinder", "Cylinder", "combustion", "", PartRole::Mechanism);
  part("piston", "Piston", "combustion", "cylinder", PartRole::Mechanism);
  part("intake_valve", "Intake valve", "combustion", "cylinder", PartRole::Mechanism);
  part("connecting_rod", "Connecting rod", "crank", "piston", PartRole::Mechanism);
  part("crankshaft", "Crankshaft", "crank", "", PartRole::Mechanism);
  part("coolant", "coolant", "combustion", "cylinder", PartRole::Equipment);
  g.relationships = {{"piston", "cylinder", "", RelationType::SlidesIn, Axis::Z}, {"connecting_rod", "piston", "", RelationType::AttachedTo, Axis::None},
                     {"connecting_rod", "crankshaft", "", RelationType::RotatesAbout, Axis::Y}, {"crankshaft", "piston", "", RelationType::Drives, Axis::None},
                     {"coolant", "cylinder", "", RelationType::ConductsTo, Axis::None}};
  PhysicalBehaviour spin; spin.part = "crankshaft"; spin.kind = Motion::Rotate; spin.axis = Axis::Y; spin.period_s = 0.5;
  PhysicalBehaviour stroke; stroke.part = "piston"; stroke.kind = Motion::Translate; stroke.axis = Axis::Z; stroke.amount = 0.06; stroke.period_s = 0.5; stroke.driven_by = "crankshaft";
  PhysicalBehaviour valve; valve.part = "intake_valve"; valve.kind = Motion::OpenClose; valve.axis = Axis::Z;
  PhysicalBehaviour flow; flow.part = "coolant"; flow.kind = Motion::Flow;
  g.behaviours = {spin, stroke, valve, flow};
  Cycle c; c.name = "four-stroke"; c.duration_s = 2.0; c.stages = {{"intake", "", 0.0}, {"compression", "", 0.25}, {"power", "", 0.5}, {"exhaust", "", 0.75}}; g.cycle = c;
  g.precision = Precision::Machined;
  g.completed = {Pass::Systems, Pass::Outline, Pass::Hierarchy, Pass::Relationships, Pass::Dimensions, Pass::Behaviour};
  return g;
}

bool hasEdge(const nexa::planning::SemanticGraph& gr, const std::string& from, const std::string& type, const std::string& to) {
  for (const auto& e : gr.edges) if (e.from == from && e.type == type && e.to == to) return true;
  return false;
}
/** Every key in a JSON document, recursively. */
void keysOf(const Json& j, std::set<std::string>& out) {
  if (j.is_object()) for (auto it = j.begin(); it != j.end(); ++it) { out.insert(it.key()); keysOf(it.value(), out); }
  else if (j.is_array()) for (const auto& v : j) keysOf(v, out);
}

}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "physical-system-plan-result.json";
  Validator v({"box"});
  Expectations homeAsked; homeAsked.requested_head = "home"; homeAsked.requested_subject = "small two-storey family home";
  Expectations engineAsked; engineAsked.requested_head = "engine"; engineAsked.requested_subject = "single-cylinder four-stroke engine"; engineAsked.operates = true;
  SemanticPlanner planner;
  const PhysicalSystemPlan H = planner.plan(v.validate(home(), true, homeAsked));
  const PhysicalSystemPlan E = planner.plan(v.validate(engine(), true, engineAsked));

  // ---- one plan, two very different things
  h.check("U1_the_plan_is_v1_and_holds_for_both_the_home_and_the_engine", H.schema == "nexa.physical-system-plan.v1" && E.schema == H.schema && H.validate().empty() && E.validate().empty(),
          (H.validate().empty() ? "" : H.validate().front()) + (E.validate().empty() ? "" : E.validate().front()));
  h.check("U2_the_home_has_assemblies_containment_support_and_spatial_constraints", H.assemblies.size() >= 2 && hasEdge(H.containment, "walls", "contains", "front_door") && hasEdge(H.containment, "foundation", "contains", "ground_floor")
          && hasEdge(H.support, "foundation", "supports", "ground_floor") && hasEdge(H.support, "walls", "supports", "first_floor")
          && std::any_of(H.spatial_constraints.begin(), H.spatial_constraints.end(), [](const nexa::planning::SpatialConstraint& c) { return c.kind == "above" && c.a == "first_floor" && c.b == "ground_floor"; })
          && std::any_of(H.spatial_constraints.begin(), H.spatial_constraints.end(), [](const nexa::planning::SpatialConstraint& c) { return c.kind == "opens_through" && c.a == "front_door" && c.b == "walls"; })
          && H.kinematic.edges.empty() && H.flow.edges.empty(), std::to_string(H.assemblies.size()) + " assemblies, " + std::to_string(H.support.edges.size()) + " support edges");
  h.check("U2_the_home_has_an_opening_interface_and_a_connection_interface", std::any_of(H.interfaces.begin(), H.interfaces.end(), [](const nexa::planning::Interface& i) { return i.kind == "opening" && i.part_a == "front_door" && i.part_b == "walls"; })
          && std::any_of(H.interfaces.begin(), H.interfaces.end(), [](const nexa::planning::Interface& i) { return i.kind == "connection" && i.part_a == "staircase"; }));
  { const auto roots = H.support.roots(); h.check("U2_the_homes_support_graph_is_acyclic_and_the_foundation_is_a_root", std::find(roots.begin(), roots.end(), "foundation") != roots.end() && H.support.acyclic()); }
  h.check("U2_named_states_become_state_variables", std::any_of(H.state_variables.begin(), H.state_variables.end(), [](const nexa::planning::StateVariable& s) { return s.kind == "named_state" && s.name == "occupied"; }));
  h.check("U3_the_engine_has_a_kinematic_graph_a_flow_graph_drivers_and_state_variables", hasEdge(E.kinematic, "piston", "slides_in", "cylinder") && hasEdge(E.kinematic, "connecting_rod", "rotates_about", "crankshaft")
          && hasEdge(E.kinematic, "crankshaft", "drives", "piston") && hasEdge(E.flow, "coolant", "conducts_to", "cylinder")
          && std::any_of(E.state_variables.begin(), E.state_variables.end(), [](const nexa::planning::StateVariable& s) { return s.part == "crankshaft" && s.kind == "angle"; })
          && std::any_of(E.state_variables.begin(), E.state_variables.end(), [](const nexa::planning::StateVariable& s) { return s.part == "piston" && s.kind == "displacement"; })
          && std::any_of(E.interfaces.begin(), E.interfaces.end(), [](const nexa::planning::Interface& i) { return i.kind == "joint"; }) && E.support.edges.empty());
  h.check("U3_the_engine_requires_a_kinematic_joint_and_machined_precision_which_no_capability_provides_yet", E.requiresCapability("assembly.kinematic-joint/v1") && E.requiresCapability("precision.machined/v1"));

  // ---- no actor, no coordinate, anywhere in either plan
  { std::set<std::string> keys; keysOf(H.toJson(), keys); keysOf(E.toJson(), keys);
    bool coordinate = false; for (const char* k : {"x", "y", "z", "position", "rotation", "transform", "actor", "mesh", "x_m", "y_m", "elevation_m", "placement"}) if (keys.count(k)) coordinate = true;
    h.check("U4_neither_plan_contains_a_coordinate_or_a_render_engine_actor", !coordinate); }

  // ---- no provider default is written back as an understood fact
  {
    WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
    const auto u = v.validate(home(), true, homeAsked);
    const PlanOutcome o = service.plan(u);
    bool anySize = false; for (const auto& p : o.system.parts) if (!p.sizes.empty()) anySize = true;
    h.check("U5_after_the_build_the_universal_plan_is_unchanged_and_carries_no_provider_default", o.ok && o.system.toJson() == planner.plan(u).toJson() && !anySize
            && std::any_of(o.plan.assumptions.begin(), o.plan.assumptions.end(), [](const std::string& a) { return a.find("footprint 8 m by 6 m") != std::string::npos; }), o.ok ? "" : o.detail);
  }

  // ---- invalid graphs are rejected before synthesis
  {
    WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
    // a support circle NEXA cannot rank (neither name says top or bottom, neither is a floor) still reaches the plan's
    // own check and is rejected there
    PhysicalGraph g = home(); g.relationships.push_back({"walls", "staircase", "", RelationType::Supports, Axis::None}); g.relationships.push_back({"staircase", "walls", "", RelationType::Supports, Axis::None});
    const auto o = service.plan(v.validate(g, true, homeAsked));
    h.check("U6_a_support_cycle_is_rejected_before_synthesis", !o.ok && o.error_code == "INVALID_PHYSICAL_SYSTEM_PLAN" && o.detail.find("SUPPORT_CYCLE") != std::string::npos && o.plan.entities.empty(), o.error_code + ": " + o.detail);
    // owner ruling 2026-10-02 (evidence wins): a circle NEXA can rank - the ground floor holding up the foundation that
    // holds it up - is broken by NEXA itself: a foundation is at the bottom, so the floor's statement is the wrong one
    PhysicalGraph r = home(); r.relationships.push_back({"ground_floor", "foundation", "", RelationType::Supports, Axis::None});
    const auto ro = service.plan(v.validate(r, true, homeAsked));
    bool said = false; for (const auto& n : ro.system.uncertainty) if (n.find("a circle in which each part would carry itself") != std::string::npos && n.find("removed 'the ground floor holds up the foundation'") != std::string::npos) said = true;
    h.check("U6b_a_support_circle_nexa_can_rank_is_broken_by_nexa_and_said_plainly", ro.ok && said, ro.ok ? "not said" : ro.error_code + ": " + ro.detail);
    PhysicalSystemPlan bad = H; bad.containment.edges.push_back({"front_door", "walls", "contains", "none", "test"});   // walls contains door and door contains walls
    const auto errors = bad.validate();
    h.check("U6_a_containment_cycle_is_rejected", std::any_of(errors.begin(), errors.end(), [](const std::string& e) { return e.rfind("CONTAINMENT_CYCLE", 0) == 0; }));
    PhysicalSystemPlan self = E; self.kinematic.edges.push_back({"piston", "piston", "rotates_about", "z", "test"});
    const auto errors2 = self.validate();
    h.check("U6_a_self_joint_is_rejected", std::any_of(errors2.begin(), errors2.end(), [](const std::string& e) { return e.rfind("KINEMATIC_SELF_JOINT", 0) == 0; }));
  }

  // ---- the specialised translations: building (the storey planner, tested in unit_construction) and mechanism
  {
    const auto m = nexa::creation::mechanism::planMechanism(E);
    const auto* cyl = m.link("cylinder");
    bool prismatic = false, revolute = false, gear = false; for (const auto& j : m.joints) { if (j.kind == "prismatic" && j.child_link == "piston" && j.parent_link == "cylinder" && j.axis == "z") prismatic = true; if (j.kind == "revolute" && j.child_link == "connecting_rod" && j.parent_link == "crankshaft") revolute = true; if (j.kind == "gear" && j.parent_link == "crankshaft" && j.child_link == "piston") gear = true; }
    bool crankDrives = std::any_of(m.drivers.begin(), m.drivers.end(), [](const nexa::planning::Driver& d) { return d.part_id == "crankshaft" && d.kind == "rotate"; });
    bool pistonNotADriver = std::none_of(m.drivers.begin(), m.drivers.end(), [](const nexa::planning::Driver& d) { return d.part_id == "piston"; });
    h.check("U7_the_engine_translates_to_links_joints_a_driver_and_the_cycle", m.hasMechanism() && cyl && cyl->fixed && prismatic && revolute && gear && crankDrives && pistonNotADriver && m.stages.size() == 4 && m.cycle_s == 2.0, m.toJson().dump().substr(0, 200));
    const auto none = nexa::creation::mechanism::planMechanism(H);
    h.check("U7_a_home_has_no_mechanism_and_the_translation_says_so", !none.hasMechanism() && !none.limitations.empty());
  }

  // ---- controls
  { PhysicalSystemPlan p; p.subject = "x"; p.parts.push_back({}); p.parts.back().id = "a"; p.parts.back().name = "a";
    p.support.edges.push_back({"a", "b", "supports", "none", "test"});
    const auto errors = p.validate();
    h.control("F_a_graph_edge_to_a_part_that_does_not_exist_is_rejected", std::any_of(errors.begin(), errors.end(), [](const std::string& e) { return e.find("GRAPH_END_UNKNOWN") != std::string::npos; })); }
  return h.finish(result);
}
