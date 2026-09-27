// Checkpoint N1: composition and dependency repair. The application constructs no provider; the registry chooses one
// by comparing what a plan requires with what each provider declares; the choice is explainable, deterministic and
// blind to what the thing is called; removing the storey provider makes a storeyed thing honestly unsupported.
//
//   argv[1]  result json
//   argv[2]  the libs/application directory, scanned for concrete provider includes (the exit gate, as code)
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/creation/standard_providers.hpp"
#include "nexa/knowledge/contracts.hpp"
#include "nexa/knowledge/validator.hpp"

using namespace nexa::knowledge;
using nexa::application::PlanOutcome;
using nexa::application::SemanticPlanner;
using nexa::application::WorldPlanningService;
using nexa::foundation::Json;
using nexa::planning::CapabilityRegistry;
using nexa::planning::ProviderSelection;

namespace {

PhysicalGraph storeyed(const char* subject = "small two-storey family home") {
  PhysicalGraph g;
  g.subject = subject; g.requested_subject = subject; g.purpose = "shelter a family";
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
  g.completed = {Pass::Systems, Pass::Outline, Pass::Hierarchy, Pass::Relationships, Pass::Dimensions};
  return g;
}

PhysicalGraph engine() {
  PhysicalGraph g;
  g.subject = "single-cylinder four-stroke engine"; g.requested_subject = g.subject; g.purpose = "turn fuel into rotation";
  g.systems = {{"combustion", "Combustion", ""}};
  auto part = [&](const char* id, const char* name, PartRole role, const char* parent = "") { PhysicalPart p; p.id = id; p.name = name; p.system = "combustion"; p.role = role; p.parent = parent; g.parts.push_back(p); };
  part("cylinder", "cylinder", PartRole::Mechanism); part("piston", "piston", PartRole::Mechanism, "cylinder"); part("crankshaft", "crankshaft", PartRole::Mechanism);
  part("coolant", "coolant", PartRole::Equipment);
  g.relationships = {{"piston", "cylinder", "", RelationType::SlidesIn, Axis::Z}, {"piston", "crankshaft", "", RelationType::Drives, Axis::None}};
  PhysicalBehaviour spin; spin.part = "crankshaft"; spin.kind = Motion::Rotate; spin.axis = Axis::Y;
  PhysicalBehaviour flow; flow.part = "coolant"; flow.kind = Motion::Flow;
  g.behaviours = {spin, flow};
  g.completed = {Pass::Systems, Pass::Outline, Pass::Hierarchy, Pass::Relationships, Pass::Dimensions, Pass::Behaviour};
  return g;
}

bool has(const std::vector<std::string>& v, const std::string& x) { return std::find(v.begin(), v.end(), x) != v.end(); }
bool anyContains(const std::vector<std::string>& v, const std::string& x) { for (const auto& s : v) if (s.find(x) != std::string::npos) return true; return false; }

/** A provider declared with a free word instead of a typed id: the control for misdeclaration. */
struct FreeWordProvider final : nexa::planning::IConstructionProvider {
  nexa::planning::CapabilityDescriptor describe() const override { nexa::planning::CapabilityDescriptor d; d.provider_id = "sloppy"; d.version = "1"; d.provides = {"box", "concept.part-entity/v1"}; return d; }
  nexa::planning::PlanResult build(const nexa::planning::PhysicalSystemPlan&) override { return {}; }
};

}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "planning-service-result.json";
  Validator v({"box", "cylinder"});
  Expectations home; home.requested_head = "home"; home.requested_subject = "small two-storey family home";
  auto planner = std::make_shared<SemanticPlanner>();
  auto standard = nexa::creation::standardRegistry();
  WorldPlanningService service(planner, standard);

  // ---- declarations: every provider NEXA ships declares typed, versioned ids; every derived requirement is typed
  bool allTyped = true; std::string bad;
  for (const auto& d : standard->constructionDescriptors()) for (const auto& m : d.misdeclared()) { allTyped = false; bad += d.provider_id + ":" + m + " "; }
  for (const auto& d : standard->behaviourDescriptors()) for (const auto& m : d.misdeclared()) { allTyped = false; bad += d.provider_id + ":" + m + " "; }
  h.check("N1_1_every_shipped_provider_declares_typed_versioned_capabilities", allTyped, bad);
  const auto u = v.validate(storeyed(), true, home);
  const auto system = planner->plan(u);
  h.check("N1_1_every_derived_requirement_is_typed_and_the_plan_holds", system.validate().empty() && !system.capability_requirements.empty(), system.validate().empty() ? "" : system.validate().front());

  // ---- the storeyed thing: Supported by the envelope, with an explanation a person can read
  const PlanOutcome home1 = service.plan(u);
  h.check("N1_2_a_storeyed_understanding_is_supported_by_the_storey_envelope", home1.ok && home1.construction.kind == ProviderSelection::Kind::Supported && home1.construction.provider_id == "storey-envelope"
          && home1.plan.provider_id == "storey-envelope", home1.ok ? home1.construction.reason : home1.error_code + ": " + home1.detail);
  h.check("N1_2_the_selection_names_what_was_satisfied_and_why", has(home1.construction.satisfied_requirements, "construction.storey-stack/v1") && has(home1.construction.satisfied_requirements, "assembly.host-opening/v1")
          && has(home1.construction.satisfied_requirements, "construction.stair-connection/v1") && has(home1.construction.satisfied_requirements, "construction.roof/v1")
          && has(home1.construction.satisfied_requirements, "construction.foundation/v1") && !home1.construction.reason.empty() && home1.construction.considered.size() == 2
          && home1.construction.estimated_quality > 0.0 && home1.construction.estimated_cost > 0.0);
  bool becauseNamesParts = false;
  for (const auto& r : system.capability_requirements) if (r.id == "construction.storey-stack/v1" && r.because.find("ground_floor") != std::string::npos && r.because.find("first_floor") != std::string::npos) becauseNamesParts = true;
  h.check("N1_2_every_requirement_points_back_to_the_plan_elements_that_caused_it", becauseNamesParts);

  // ---- deterministic: the same understanding, the same selection and the same plan, twice
  const PlanOutcome home2 = service.plan(u);
  h.check("N1_3_the_same_understanding_gives_the_same_selection_and_plan", home1.construction.toJson() == home2.construction.toJson() && home1.plan.toJson() == home2.plan.toJson());

  // ---- blind to names: the subject renamed changes nothing about the selection
  { auto g = storeyed("xyz-thing"); const PlanOutcome other = service.plan(v.validate(g, true, {}));
    Json a = home1.construction.toJson(), b = other.construction.toJson();
    h.check("N1_4_selection_never_reads_the_subject_name", a == b, a == b ? "" : b.dump()); }
  { auto g = storeyed("engine"); const PlanOutcome other = service.plan(v.validate(g, true, {}));
    h.check("N1_4_a_storeyed_thing_called_engine_is_still_built_as_a_storeyed_thing", other.ok && other.construction.provider_id == "storey-envelope"); }

  // ---- the exit gate: remove the storey provider and the home is honestly unsupported
  {
    auto without = std::make_shared<CapabilityRegistry>();
    without->addConstruction(std::make_shared<nexa::creation::PrimitiveConceptProvider>());
    for (auto& p : nexa::creation::standardBehaviourProviders()) without->addBehaviour(p);
    WorldPlanningService reduced(planner, without);
    const PlanOutcome r = reduced.plan(u);
    h.check("N1_5_without_the_storey_provider_the_home_is_not_supported", r.ok && r.construction.kind == ProviderSelection::Kind::Partial && r.construction.provider_id == "primitive-concept"
            && has(r.construction.missing_requirements, "construction.storey-stack/v1") && has(r.construction.missing_requirements, "assembly.host-opening/v1")
            && !r.construction.degraded_output_kind.empty(), r.construction.reason);
    h.check("N1_5_the_unsupported_requirements_are_written_into_the_plan", anyContains(r.plan.limitations, "unsupported: construction.storey-stack/v1") && anyContains(r.plan.limitations, "ground_floor")
            && anyContains(r.plan.assumptions, "selection: Partial"));
    h.check("N1_5_the_reason_says_what_is_left_unsupported_in_ordinary_words", r.construction.reason.find("leaves unsupported") != std::string::npos && r.construction.reason.find("storey") != std::string::npos);
  }
  {
    auto empty = std::make_shared<CapabilityRegistry>();
    WorldPlanningService none(planner, empty);
    const PlanOutcome r = none.plan(u);
    h.check("N1_6_with_no_provider_at_all_the_answer_is_unsupported_not_a_crash", !r.ok && r.error_code == "CAPABILITY_UNAVAILABLE" && r.construction.kind == ProviderSelection::Kind::Unsupported
            && r.construction.missing_requirements.size() == system.capability_requirements.size() && r.detail.find("no provider is registered") != std::string::npos, r.detail);
  }

  // ---- an engine: the envelope is not considered (it needs a storey); the primitive concept is Partial, missing the joints
  {
    Expectations asked; asked.requested_head = "engine"; asked.requested_subject = "single-cylinder four-stroke engine"; asked.operates = true;
    const PlanOutcome e = service.plan(v.validate(engine(), true, asked));
    h.check("N1_7_an_engine_never_gets_the_storey_envelope", e.ok && e.construction.provider_id == "primitive-concept" && anyContains(e.construction.considered, "storey-envelope: not considered, it needs construction.storey-stack/v1"), e.construction.reason);
    h.check("N1_7_the_engine_is_partial_until_a_mechanism_capability_exists", e.construction.kind == ProviderSelection::Kind::Partial && has(e.construction.missing_requirements, "assembly.kinematic-joint/v1")
            && anyContains(e.plan.limitations, "unsupported: assembly.kinematic-joint/v1"));
    h.check("N1_8_behaviour_is_selected_on_its_own_and_flow_is_an_explicit_missing_requirement", e.behaviour.kind == ProviderSelection::Kind::Partial && e.behaviour.provider_id == "motion-behaviours"
            && has(e.behaviour.satisfied_requirements, "behaviour.motion.rotate/v1") && has(e.behaviour.missing_requirements, "behaviour.motion.flow/v1")
            && anyContains(e.plan.limitations, "unsupported: behaviour.motion.flow/v1") && e.plan.behaviours.size() == 1);
  }
  h.check("N1_8_a_still_thing_requires_no_behaviour_and_says_so", home1.behaviour.kind == ProviderSelection::Kind::Supported && home1.behaviour.provider_id.empty() && home1.plan.behaviours.empty());

  // ---- the exit gate as code: no file under libs/application includes a concrete provider header or creation at all
  if (argc > 2) {
    std::vector<std::string> offenders;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(argv[2])) {
      if (!entry.is_regular_file()) continue;
      std::ifstream in(entry.path()); std::stringstream ss; ss << in.rdbuf(); const std::string text = ss.str();
      if (text.find("nexa/creation/") != std::string::npos) offenders.push_back(entry.path().filename().string());
    }
    h.check("N1_9_the_application_includes_no_creation_header_and_no_concrete_provider", offenders.empty(), offenders.empty() ? "" : offenders.front());
  }

  // ---- N2: capability contract repair. The model authors no build operation; the planner derives typed requirements
  //      from roles, relations, motions, material behaviour and precision; coverage is settled by the selection.
  {
    // the detection control: "gear_teeth" injected into a house model response
    PhysicalGraph g = storeyed();
    Json rels = Json::parse(R"({"relationships":[{"from":"first_floor","type":"above","to":"ground_floor"},{"from":"front_door","type":"opens_through","to":"walls"}],"required_capabilities":["gear_teeth","thread"]})");
    const auto rd = readRelationships(rels, g);
    const PlanOutcome o = service.plan(v.validate(g, true, home));
    bool anyGear = false; for (const auto& r : o.system.capability_requirements) if (r.id.find("gear") != std::string::npos || r.id.find("thread") != std::string::npos) anyGear = true;
    for (const auto& r : o.system.behaviour_requirements) if (r.id.find("gear") != std::string::npos) anyGear = true;
    bool recorded = false; for (const auto& a : o.plan.assumptions) if (a.find("offered build operations (gear_teeth, thread); ignored") != std::string::npos) recorded = true;
    h.check("N2_1_an_injected_gear_teeth_is_ignored_as_implementation_authority_and_never_requested", rd.ok && !anyGear && o.system.validate().empty() && recorded
            && o.ok && o.construction.provider_id == "storey-envelope", o.ok ? o.construction.reason : o.detail);
    h.check("N2_1_the_house_cannot_request_thread_or_gear_generation", !o.system.requiresCapability("feature.thread/v1") && !o.system.requiresCapability("feature.gear-teeth/v1"));
  }
  h.check("N2_2_the_validator_no_longer_judges_capability_coverage", u.assessment.of(Dimension::CapabilityCoverage) == Outcome::NotChecked
          && home1.assessment.of(Dimension::CapabilityCoverage) == Outcome::Pass && home1.unsupported_requirements.empty());
  {
    auto without = std::make_shared<CapabilityRegistry>();
    without->addConstruction(std::make_shared<nexa::creation::PrimitiveConceptProvider>());
    const PlanOutcome r = WorldPlanningService(planner, without).plan(u);
    h.check("N2_2_coverage_fails_when_the_selection_is_partial_and_names_the_typed_requirements", r.assessment.of(Dimension::CapabilityCoverage) == Outcome::Fail
            && has(r.unsupported_requirements, "construction.storey-stack/v1") && std::all_of(r.unsupported_requirements.begin(), r.unsupported_requirements.end(), nexa::planning::isTypedCapabilityId));
  }
  {
    // semantic needs -> typed requirements: soft tissue and machined precision come from the model as needs, never as operations
    PhysicalGraph g = engine(); g.precision = Precision::Machined; for (auto& p : g.parts) if (p.id == "coolant") p.material_behaviour = MaterialBehaviour::Fluid;
    PhysicalPart tissue; tissue.id = "gasket"; tissue.name = "gasket"; tissue.system = "combustion"; tissue.role = PartRole::Mechanism; tissue.material_behaviour = MaterialBehaviour::SoftTissue; g.parts.push_back(tissue);
    Expectations asked; asked.requested_head = "engine"; asked.requested_subject = "single-cylinder four-stroke engine"; asked.operates = true;
    const PlanOutcome e = service.plan(v.validate(g, true, asked));
    std::string because; for (const auto& r : e.system.capability_requirements) if (r.id == "physics.deformable-tissue/v1") because = r.because;
    h.check("N2_3_material_behaviour_and_precision_become_typed_requirements_that_point_back_to_the_graph", e.system.requiresCapability("physics.deformable-tissue/v1") && because.find("gasket") != std::string::npos
            && e.system.requiresCapability("physics.fluid-volume/v1") && e.system.requiresCapability("precision.machined/v1")
            && has(e.unsupported_requirements, "physics.deformable-tissue/v1") && has(e.unsupported_requirements, "precision.machined/v1") && e.assessment.of(Dimension::CapabilityCoverage) == Outcome::Fail);
    h.check("N2_3_every_requirement_id_is_typed_and_versioned", std::all_of(e.system.capability_requirements.begin(), e.system.capability_requirements.end(), [](const nexa::planning::CapabilityRequirement& r) { return nexa::planning::isTypedCapabilityId(r.id); })
            && std::all_of(e.system.behaviour_requirements.begin(), e.system.behaviour_requirements.end(), [](const nexa::planning::CapabilityRequirement& r) { return nexa::planning::isTypedCapabilityId(r.id); }));
  }
  {
    // the 3B integration run of 2026-09-13 14:45: "windows slides_in walls, roof slides_in walls" for a house. A relation
    // word between still parts is not a kinematic joint; the envelope must stay Supported.
    PhysicalGraph g = storeyed();
    g.relationships.push_back({"windows", "walls", "", RelationType::SlidesIn, Axis::None});
    g.relationships.push_back({"roof", "walls", "", RelationType::SlidesIn, Axis::None});
    const PlanOutcome o = service.plan(v.validate(g, true, home));
    h.check("N2_5_a_slides_in_between_still_parts_is_not_a_kinematic_joint_and_the_home_stays_supported", o.ok && !o.system.requiresCapability("assembly.kinematic-joint/v1")
            && o.construction.kind == ProviderSelection::Kind::Supported && o.construction.provider_id == "storey-envelope", o.construction.reason);
    PhysicalGraph e = storeyed(); PhysicalBehaviour swing; swing.part = "front_door"; swing.kind = Motion::OpenClose; e.behaviours.push_back(swing);
    e.relationships.push_back({"front_door", "walls", "", RelationType::RotatesAbout, Axis::Z}); e.completed.insert(Pass::Behaviour);
    const PlanOutcome o2 = service.plan(v.validate(e, true, home));
    h.check("N2_5_a_part_that_moves_about_another_is_a_kinematic_joint", o2.system.requiresCapability("assembly.kinematic-joint/v1"));
  }
  {
    // the schema prose can leak nothing: neither contract text names a build operation the model could copy
    const std::string rel = nexa::knowledge::contracts::relationshipsSchemaText(), dim = nexa::knowledge::contracts::dimensionsSchemaText();
    const std::string relI = nexa::knowledge::contracts::relationshipsInstruction();
    bool leak = false; for (const char* w : {"revolve", "thread", "gear teeth", "gear_teeth", "weld", "required_capabilities"}) if (rel.find(w) != std::string::npos || dim.find(w) != std::string::npos || relI.find(w) != std::string::npos) leak = true;
    h.check("N2_4_no_capability_example_can_leak_from_schema_prose_into_model_output", !leak);
  }

  // ---- controls
  { FreeWordProvider sloppy; const auto m = sloppy.describe().misdeclared();
    h.control("F_a_provider_declared_with_a_free_word_is_reported_as_misdeclared", m.size() == 1 && m.front() == "box"); }
  h.control("F_a_free_word_is_not_a_typed_capability_id", !nexa::planning::isTypedCapabilityId("thread") && !nexa::planning::isTypedCapabilityId("gear_teeth") && nexa::planning::isTypedCapabilityId("feature.thread/v1"));
  return h.finish(result);
}
