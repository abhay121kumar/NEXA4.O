// From an understanding to a coarse primitive world, without a template: the primitive-concept construction provider and
// the motion behaviour provider, through the world planning service (checkpoint N1; formerly the application's mapper).
//
// The primitive concept is the lowest-quality capability: one entity per part and per system, parents from the plan,
// shapes from the nearest primitive, sizes from stated dimensions or a coarse default that is admitted, placement by
// hierarchy adjusted by relationships. The behaviour provider adds motion from behaviours and the cycle as the
// timeline. Unsupported requirements and declared limitations travel with the plan. Determinism: the same graph, the
// same plan, twice.
//
//   argv[1]  result json
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/creation/motion_behaviours.hpp"
#include "nexa/creation/primitive_concept.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/knowledge/validator.hpp"
#include "nexa/transactions/transaction_log.hpp"
#include "nexa/world/world.hpp"

using namespace nexa::knowledge;
using nexa::application::PlanOutcome;
using nexa::application::SemanticPlanner;
using nexa::application::WorldPlanningService;
using nexa::foundation::Json;

namespace {

struct LogSink final : nexa::creation::IWorldSink {
  nexa::world::World world{"test"};
  nexa::transactions::TransactionLog log;
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override { return log.apply(world, cs); }
};

PhysicalGraph engine() {
  PhysicalGraph g;
  g.subject = "single-cylinder four-stroke engine"; g.requested_subject = g.subject; g.purpose = "turn fuel into rotation";
  g.systems = {{"combustion", "Combustion system", ""}, {"crank", "Crank system", ""}};
  auto part = [&](const char* id, const char* name, const char* sys, const char* parent, Shape s, const char* material) {
    PhysicalPart p; p.id = id; p.name = name; p.system = sys; p.parent = parent; p.shape = s; p.material = material; g.parts.push_back(p);
  };
  part("cylinder", "Cylinder", "combustion", "", Shape::Tube, "iron");
  part("piston", "Piston", "combustion", "cylinder", Shape::Cylinder, "aluminium");
  part("intake_valve", "Intake valve", "combustion", "cylinder", Shape::Rod, "steel");
  part("exhaust_valve", "Exhaust valve", "combustion", "cylinder", Shape::Rod, "steel");
  part("connecting_rod", "Connecting rod", "crank", "piston", Shape::Rod, "steel");
  part("crankshaft", "Crankshaft", "crank", "", Shape::Cylinder, "");
  g.relationships = {{"piston", "cylinder", "", RelationType::SlidesIn, Axis::Z},
                     {"connecting_rod", "piston", "", RelationType::AttachedTo, Axis::None},
                     {"connecting_rod", "crankshaft", "", RelationType::RotatesAbout, Axis::Y}};
  g.dimensions = {{"cylinder", Measure::Bore, 70.0, Unit::Mm, Provenance::Estimated},
                  {"cylinder", Measure::Length, 150.0, Unit::Mm, Provenance::Estimated},
                  {"piston", Measure::Stroke, 60.0, Unit::Mm, Provenance::Estimated}};
  PhysicalBehaviour spin; spin.part = "crankshaft"; spin.kind = Motion::Rotate; spin.axis = Axis::Y; spin.period_s = 0.5;
  PhysicalBehaviour stroke; stroke.part = "piston"; stroke.kind = Motion::Translate; stroke.axis = Axis::Z; stroke.amount = 0.06; stroke.period_s = 0.5; stroke.driven_by = "crankshaft";
  PhysicalBehaviour valve; valve.part = "intake_valve"; valve.kind = Motion::OpenClose; valve.axis = Axis::Z;
  g.behaviours = {spin, stroke, valve};
  Cycle c; c.name = "four-stroke"; c.duration_s = 2.0;
  c.stages = {{"intake", "", 0.0}, {"compression", "", 0.25}, {"power", "", 0.5}, {"exhaust", "", 0.75}};
  g.cycle = c;
  g.precision = Precision::Machined;   // an engine needs machined precision: a requirement no present capability provides
  g.completed = {Pass::Systems, Pass::Outline, Pass::Hierarchy, Pass::Relationships, Pass::Dimensions, Pass::Behaviour};
  return g;
}

const nexa::planning::PlannedEntity* entity(const nexa::planning::CreationPlan& p, const std::string& key) {
  for (const auto& e : p.entities) if (e.key == key) return &e;
  return nullptr;
}

}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "primitive-concept-result.json";
  Validator v({"revolve", "extrude"});
  Expectations asked; asked.requested_head = "engine"; asked.requested_subject = "single-cylinder four-stroke engine"; asked.operates = true;
  // a registry of the two lowest capabilities only: what an engine gets until a mechanism provider exists
  auto registry = std::make_shared<nexa::planning::CapabilityRegistry>();
  registry->addConstruction(std::make_shared<nexa::creation::PrimitiveConceptProvider>());
  registry->addBehaviour(std::make_shared<nexa::creation::MotionBehaviourProvider>());
  WorldPlanningService service(std::make_shared<SemanticPlanner>(), registry);

  // ---- the plan: what the graph said, and only that
  auto u = v.validate(engine(), true, asked);
  const PlanOutcome out = service.plan(u);
  const auto& plan = out.plan;
  h.check("G1_the_plan_holds_together", out.ok && plan.validate().empty(), out.ok ? (plan.validate().empty() ? "" : plan.validate().front()) : out.error_code + ": " + out.detail);
  h.check("G1_one_entity_per_system_and_part_under_the_thing", plan.entities.size() == 1 + 2 + 6 && entity(plan, "root") && entity(plan, "system:combustion") && entity(plan, "piston")
          && entity(plan, "root")->name == "single-cylinder four-stroke engine" && entity(plan, "root")->semantic_type == "understood.single_cylinder_four_stroke_engine");
  h.check("G1_parents_come_from_the_graph_else_the_system", entity(plan, "piston")->parent_key == "cylinder" && entity(plan, "connecting_rod")->parent_key == "piston"
          && entity(plan, "cylinder")->parent_key == "system:combustion" && entity(plan, "crankshaft")->parent_key == "system:crank" && entity(plan, "system:crank")->parent_key == "root");
  const Json& cyl = entity(plan, "cylinder")->components["geometry"];
  const Json& valve = entity(plan, "intake_valve")->components["geometry"];
  h.check("G2_shapes_are_the_nearest_primitive_and_stated_sizes_are_used", cyl["primitive"] == "cylinder" && std::abs(cyl["radius"].get<double>() - 0.035) < 1e-9
          && std::abs(cyl["height"].get<double>() - 0.15) < 1e-9 && !cyl.contains("coarse") && valve["primitive"] == "cylinder" && valve.value("coarse", false));
  bool saidCoarse = false; for (const auto& a : plan.assumptions) if (a.find("no stated size") != std::string::npos) saidCoarse = true;
  h.check("G2_a_default_size_is_admitted_not_hidden", saidCoarse);
  h.check("G2_materials_carry_their_names", entity(plan, "piston")->components["material"]["name"] == "aluminium" && entity(plan, "crankshaft")->components["material"]["name"] == "plain");
  const Json& pistonPlace = entity(plan, "piston")->components["placement"];
  const Json& cylPlace = entity(plan, "cylinder")->components["placement"];
  h.check("G3_children_are_placed_and_what_slides_in_something_sits_inside_it", pistonPlace.is_object() && cylPlace.is_object() && entity(plan, "system:crank")->components.contains("placement"));
  { // two siblings: the one that rotates about the other shares its axis
    PhysicalGraph g = engine(); for (auto& p : g.parts) p.parent = ""; g.parts[4].system = "crank";   // connecting rod and crankshaft both under the crank system
    const auto p2 = service.plan(v.validate(g, true, asked)).plan;
    const Json& rod = entity(p2, "connecting_rod")->components["placement"]; const Json& crank = entity(p2, "crankshaft")->components["placement"];
    h.check("G3_what_rotates_about_a_sibling_shares_its_axis", rod["x"] == crank["x"] && rod["y"] == crank["y"]); }
  h.check("G4_relationships_become_links_with_provenance", plan.relations.size() == 3 && plan.relations[0].type == "slides_in" && plan.relations[0].properties["provenance"] == "model_inferred");
  h.check("G5_motions_become_behaviours_through_the_behaviour_provider", plan.behaviours.size() == 3 && plan.behaviours[0]["type"] == "Rotate" && plan.behaviours[0]["target_key"] == "crankshaft"
          && std::abs(plan.behaviours[0]["params"]["rate_deg_per_s"].get<double>() - 720.0) < 1e-9
          && plan.behaviours[1]["type"] == "Oscillate" && plan.behaviours[1]["state_var"] == "stroke_z_m" && std::abs(plan.behaviours[1]["params"]["amplitude"].get<double>() - 0.06) < 1e-9
          && plan.behaviours[2]["type"] == "Hinge" && plan.behaviours[2]["state_var"] == "open_deg" && out.behaviour.provider_id == "motion-behaviours");
  h.check("G5_the_cycle_is_the_timeline", plan.timeline["duration_s"] == 2.0 && plan.timeline["states"].size() == 4 && plan.timeline["states"][2]["name"] == "power" && plan.timeline["states"][2]["t"] == 1.0);
  bool precisionLimit = false; for (const auto& l : plan.limitations) if (l.find("unsupported: precision.machined/v1") != std::string::npos) precisionLimit = true;
  bool assessmentCarried = false; for (const auto& a : plan.assumptions) if (a.find("assessment:") != std::string::npos) assessmentCarried = true;
  bool jointsUnsupported = false; for (const auto& l : plan.limitations) if (l.find("unsupported: assembly.kinematic-joint/v1") != std::string::npos) jointsUnsupported = true;
  h.check("G6_what_nexa_cannot_build_is_a_stated_limitation_and_the_assessment_travels_with_the_plan", precisionLimit && assessmentCarried && jointsUnsupported
          && out.construction.kind == nexa::planning::ProviderSelection::Kind::Partial
          && out.assessment.of(Dimension::CapabilityCoverage) == Outcome::Fail && u.assessment.of(Dimension::CapabilityCoverage) == Outcome::NotChecked
          && std::find(out.unsupported_requirements.begin(), out.unsupported_requirements.end(), "assembly.kinematic-joint/v1") != out.unsupported_requirements.end());
  h.check("G7_the_same_graph_gives_the_same_plan", service.plan(u).plan.toJson() == plan.toJson());

  // ---- the plan builds, through the ordinary synthesiser, into an ordinary world
  {
    LogSink sink; nexa::creation::UserEdits none; nexa::creation::SynthesisState state;
    nexa::creation::Synthesiser synth(plan, sink, none);
    bool allOk = true; std::string why;
    for (const auto& o : synth.runAll(state)) if (!o.ok) { allOk = false; why = std::string(nexa::creation::stageName(o.stage)) + ": " + o.detail; }
    h.check("G8_every_stage_builds", allOk, why);
    const auto& w = sink.world;
    h.check("G8_the_world_has_an_entity_for_every_part_and_system", w.entities().size() == 9);
    int withGeometry = 0, withMaterial = 0;
    nexa::foundation::Id pistonId = nexa::foundation::kNoId, cylinderId = nexa::foundation::kNoId;
    for (const auto& [id, e] : w.entities()) {
      if (!w.componentsOf(id, "geometry").empty()) ++withGeometry;
      if (!w.componentsOf(id, "material").empty()) ++withMaterial;
      if (e.name == "Piston") pistonId = id;
      if (e.name == "Cylinder") cylinderId = id;
    }
    h.check("G8_parts_have_geometry_and_material_and_the_hierarchy_holds", withGeometry >= 6 && withMaterial == 6 && pistonId != nexa::foundation::kNoId
            && w.entity(pistonId).parent == cylinderId);
    h.check("G8_behaviours_and_named_states_reached_the_world", !w.behaviours().empty() && w.timeline().duration_s == 2.0);
  }

  // ---- a degraded understanding says so in the plan, and an empty one still yields a thing
  { auto d = v.validate(engine(), true, asked); d.markDegraded({}, {"where Piston is mounted"});
    const auto p = service.plan(d).plan;
    bool said = false; for (const auto& l : p.limitations) if (l.find("could not be made to hold together") != std::string::npos) said = true;
    h.check("G9_degradation_is_a_stated_limitation", said); }
  { PhysicalGraph g; g.requested_subject = "door"; g.subject = "door"; g.completed = {Pass::Systems};
    const auto o = service.plan(v.validate(g, true, {}));
    h.check("G10_a_graph_with_no_parts_yields_only_the_thing_itself_and_still_holds", o.ok && o.plan.validate().empty() && o.plan.entities.size() == 1 && o.plan.entities[0].name == "door"
            && o.construction.kind == nexa::planning::ProviderSelection::Kind::Supported, o.ok ? o.construction.reason : o.detail); }
  { // control: a plan that names a parent nobody planned is rejected before anything is built
    auto p = service.plan(u).plan; p.entities[3].parent_key = "nobody";
    h.control("F_a_part_under_a_parent_nobody_planned_is_rejected", !p.validate().empty()); }
  return h.finish(result);
}
