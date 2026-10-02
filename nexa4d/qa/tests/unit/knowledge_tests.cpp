// The semantic validator, tested against frozen faults before it was trusted with a model's output.
//
// Every fault below is one a real model produced or plausibly will. The very first 7B run against the engine prompt
// returned relationships pointing at "valve" and "valve2", neither of which was a part. The first packaged run gave
// every part a parent that was not a part, called the engine "Operating cycle", listed "Fuel System" as a part and
// said the crankshaft rotates about the connecting rod. A validator that lets any of that through is worse than
// none, because it lends the document a status it did not earn. So each fault is injected on purpose, the test is
// that it goes RED, and the test says which dimension it lands in - because the result is seven independent facts,
// not one word.
//
// The contracts are tested too: every one after the outline enumerates the known ids, and none carries a `pattern`,
// because the runtime's grammar turned "^$|^[a-z]...$" into a literal '^' before every id.
//
//   argv[1]  result json          argv[2]  schemas/intent directory (for the drift check)
#include <algorithm>
#include <fstream>
#include <limits>
#include <sstream>
#include <string>

#include "../support/harness.hpp"
#include "nexa/knowledge/contracts.hpp"
#include "nexa/knowledge/graph.hpp"
#include "nexa/knowledge/knowledge_source.hpp"
#include "nexa/knowledge/repair.hpp"
#include "nexa/knowledge/validator.hpp"

using namespace nexa::knowledge;
using nexa::foundation::Json;

namespace {

// A small, correct engine. Every test starts from this and breaks one thing.
PhysicalGraph goodEngine() {
  PhysicalGraph g;
  g.subject = "single-cylinder four-stroke engine"; g.requested_subject = "single-cylinder four-stroke engine"; g.purpose = "turn fuel into rotation";
  g.systems = {{"combustion", "Combustion system", ""}, {"crank", "Crank system", ""}};
  auto part = [&](const char* id, const char* name, const char* sys, const char* parent, Shape s) {
    PhysicalPart p; p.id = id; p.name = name; p.system = sys; p.parent = parent; p.shape = s; g.parts.push_back(p);
  };
  part("cylinder", "Cylinder", "combustion", "", Shape::Tube);
  part("piston", "Piston", "combustion", "cylinder", Shape::Cylinder);
  part("intake_valve", "Intake valve", "combustion", "cylinder", Shape::Rod);
  part("exhaust_valve", "Exhaust valve", "combustion", "cylinder", Shape::Rod);
  part("connecting_rod", "Connecting rod", "crank", "piston", Shape::Rod);
  part("crankshaft", "Crankshaft", "crank", "", Shape::Cylinder);
  g.relationships = {{"piston", "cylinder", "", RelationType::SlidesIn, Axis::Z},
                     {"connecting_rod", "piston", "", RelationType::AttachedTo, Axis::None},
                     {"connecting_rod", "crankshaft", "", RelationType::RotatesAbout, Axis::Y}};
  g.dimensions = {{"cylinder", Measure::Bore, 70.0, Unit::Mm, Provenance::Estimated},
                  {"piston", Measure::Stroke, 60.0, Unit::Mm, Provenance::Estimated}};
  PhysicalBehaviour b; b.part = "crankshaft"; b.kind = Motion::Rotate; b.axis = Axis::Y; b.period_s = 0.5; b.phase_fraction = 0.0;
  g.behaviours = {b};
  Cycle c; c.name = "four-stroke"; c.duration_s = 1.0;
  c.stages = {{"intake", "", 0.0}, {"compression", "", 0.25}, {"power", "", 0.5}, {"exhaust", "", 0.75}};
  g.cycle = c;
  g.completed = {Pass::Systems, Pass::Outline, Pass::Hierarchy, Pass::Relationships, Pass::Dimensions, Pass::Behaviour};
  return g;
}

Expectations engineAsked() {
  Expectations e; e.requested_subject = "single-cylinder four-stroke engine"; e.requested_head = "engine"; e.operates = true;
  return e;
}

bool has(const ValidatedPhysicalGraph& v, const char* code) {
  for (const auto& d : v.diagnostics) if (d.code == code) return true;
  return false;
}
const Diagnostic* find(const ValidatedPhysicalGraph& v, const char* code) {
  for (const auto& d : v.diagnostics) if (d.code == code) return &d;
  return nullptr;
}
Outcome of(const ValidatedPhysicalGraph& v, Dimension d) { return v.assessment.of(d); }

std::string readAll(const std::string& path) {
  std::ifstream in(path, std::ios::binary); std::stringstream s; s << in.rdbuf(); return s.str();
}

}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "knowledge-result.json";
  const std::string schemasDir = argc > 2 ? argv[2] : "";
  const std::string knowledgeFixture = argc > 3 ? argv[3] : "";
  Validator v({"revolve", "extrude", "csg"});
  using D = Dimension;

  // ---- a correct graph passes every dimension, and says only what it checked
  auto good = v.validate(goodEngine(), true, engineAsked());
  h.check("K1_correct_graph_passes_every_dimension", good.assessment.allPass(), good.assessment.summary());
  h.check("K1_correct_graph_has_no_diagnostics", good.diagnostics.empty());
  h.check("K1_nothing_is_built_so_the_level_is_only_a_semantic_outline", good.assessment.generation_status == Generation::SemanticOutline && !good.assessment.degraded);
  { const std::string s = good.assessment.summary(); bool all = true;
    for (int i = 0; i < kDimensions; ++i) if (s.find(name(static_cast<Dimension>(i))) == std::string::npos) all = false;
    h.check("K1_summary_names_all_ten_dimensions", all && s.find("SEMANTIC_OUTLINE") != std::string::npos, s); }

  // ---- the frozen faults. Each must go red, be caught by name, and land in its own dimension.
  { auto g = goodEngine(); g.parts.push_back(g.parts[1]); auto r = v.validate(g, true, engineAsked());
    h.control("F_duplicate_id", has(r, "DUPLICATE_ID") && of(r, D::ReferenceIntegrity) == Outcome::Fail); }
  { auto g = goodEngine(); g.parts[1].parent = "block"; auto r = v.validate(g, true, engineAsked());
    h.control("F_missing_parent", has(r, "MISSING_PARENT") && of(r, D::ReferenceIntegrity) == Outcome::Fail && find(r, "MISSING_PARENT")->repairable); }
  { auto g = goodEngine(); g.parts[1].parent = "combustion"; auto r = v.validate(g, true, engineAsked());
    h.control("F_parent_is_a_system_not_a_part", has(r, "PARENT_IS_A_SYSTEM") && of(r, D::ReferenceIntegrity) == Outcome::Fail); }
  { auto g = goodEngine(); g.relationships.push_back({"valve", "cylinder", "", RelationType::AttachedTo, Axis::None}); auto r = v.validate(g, true, engineAsked());
    const Diagnostic* d = find(r, "INVALID_RELATION_ENDPOINT");
    h.control("F_invalid_relation_endpoint_the_real_7b_fault", d && of(r, D::ReferenceIntegrity) == Outcome::Fail && d->where == "valve|attached_to|cylinder"); }
  { auto g = goodEngine(); g.parts[0].parent = "piston"; /* cylinder -> piston -> cylinder */ auto r = v.validate(g, true, engineAsked());
    h.control("F_hierarchy_cycle", has(r, "HIERARCHY_CYCLE") && of(r, D::HierarchyIntegrity) == Outcome::Fail); }
  { auto g = goodEngine(); g.parts[5].parent = "crankshaft"; auto r = v.validate(g, true, engineAsked());
    h.control("F_self_parent", has(r, "SELF_PARENT") && of(r, D::HierarchyIntegrity) == Outcome::Fail); }
  { auto g = goodEngine(); for (auto& p : g.parts) p.parent.clear(); auto r = v.validate(g, true, engineAsked());
    const Diagnostic* d = find(r, "NO_PART_HIERARCHY");
    h.control("F_no_part_hierarchy_the_packaged_fault", d && of(r, D::HierarchyIntegrity) == Outcome::Fail && d->repairable && of(r, D::ReferenceIntegrity) == Outcome::Pass); }
  { auto g = goodEngine(); g.subject = "Operating cycle"; auto r = v.validate(g, true, engineAsked());
    const Diagnostic* d = find(r, "SUBJECT_DRIFT");
    h.control("F_subject_drift_the_packaged_fault", d && of(r, D::RequestedContentCoverage) == Outcome::Fail && d->repairable
              && d->detail.find("single-cylinder four-stroke engine") != std::string::npos && d->detail.find("Operating cycle") != std::string::npos); }
  { auto g = goodEngine(); g.subject = "Single-cylinder four-stroke petrol engines"; auto r = v.validate(g, true, engineAsked());
    h.check("K1b_a_refined_subject_that_names_the_head_is_accepted", !has(r, "SUBJECT_DRIFT") && of(r, D::RequestedContentCoverage) == Outcome::Pass); }
  // ---- what the sentence itself names must be among the parts (the 3B home answer left out both floors it was given)
  { auto asked = engineAsked(); asked.named_components = {"intake valves", "hinges"}; auto r = v.validate(goodEngine(), true, asked);
    const Diagnostic* d = find(r, "REQUESTED_PART_MISSING");
    h.control("F_a_component_the_request_names_is_missing", d && d->where == "hinges" && d->repairable && of(r, D::RequestedContentCoverage) == Outcome::Fail
              && familyOf("REQUESTED_PART_MISSING") == RepairFamily::Parts && d->detail.find("hinges") != std::string::npos);
    int count = 0; for (const auto& x : r.diagnostics) if (x.code == "REQUESTED_PART_MISSING") ++count;
    h.check("K14_a_named_component_present_under_a_plural_is_not_reported", count == 1); }
  { bool ok = true; for (const char* n : {"above", "below", "intersects", "aligned_with", "opens_through", "connects", "supplies", "adjacent_to"}) { auto t = relationFrom(n); if (!t || std::string(name(*t)) != n) ok = false; }
    h.check("K16_spatial_and_functional_relation_types_round_trip", ok); }
  // ---- WP2: roles are part of the contract; an opening in nothing is a relationship fault the model is asked about
  { bool ok = true; for (const char* n : {"structural_element", "space", "level", "surface", "opening", "circulation", "equipment", "mechanism", "anatomical_structure", "unknown"}) { auto t = roleFrom(n); if (!t || std::string(name(*t)) != n) ok = false; }
    PhysicalGraph g = goodEngine(); g.parts[1].role = PartRole::Mechanism; PhysicalGraph back; auto rd = fromJson(toJson(g), back);
    h.check("K17_part_roles_round_trip_by_name_and_through_a_saved_file", ok && rd.ok && back.part("piston") && back.part("piston")->role == PartRole::Mechanism && back.part("cylinder")->role == PartRole::Unknown); }
  { PhysicalGraph g = goodEngine(); PhysicalPart door; door.id = "port"; door.name = "Inspection port"; door.system = "combustion"; door.role = PartRole::Opening; g.parts.push_back(door);
    auto r = v.validate(g, true, engineAsked()); const Diagnostic* d = find(r, "OPENING_WITHOUT_HOST");
    h.control("F_an_opening_that_passes_through_nothing", d && d->repairable && d->where == "isolated|port" && of(r, D::RelationshipConsistency) == Outcome::Fail && familyOf("OPENING_WITHOUT_HOST") == RepairFamily::Relationships);
    g.relationships.push_back({"port", "cylinder", "", RelationType::OpensThrough, Axis::None}); auto r2 = v.validate(g, true, engineAsked());
    h.check("K17_an_opening_through_something_is_hosted", !has(r2, "OPENING_WITHOUT_HOST")); }
  { Json doc = Json::parse(R"({"dimensions":[],"materials":[],"shapes":[],"roles":{"piston":"mechanism","cylinder":"structural_element"},"uncertainties":[]})");
    PhysicalGraph g = goodEngine(); auto rr = readDimensions(doc, g);
    Json legacy = Json::parse(R"({"dimensions":[],"materials":[],"shapes":[],"roles":[{"part":"piston","role":"mechanism"}],"uncertainties":[]})");
    PhysicalGraph g2 = goodEngine(); auto rr2 = readDimensions(legacy, g2);
    const Json schema = contracts::dimensionsSchema(g);
    h.check("K17_pass_b3_reads_roles_keyed_by_part_and_the_old_list", rr.ok && g.part("piston")->role == PartRole::Mechanism && g.part("cylinder")->role == PartRole::StructuralElement
            && rr2.ok && g2.part("piston")->role == PartRole::Mechanism);
    h.check("K17_the_contract_requires_a_role_for_every_part", schema["properties"]["roles"]["required"].size() == g.parts.size()
            && schema["properties"]["roles"]["properties"].contains("crankshaft") && schema["$defs"]["role"]["enum"].size() == 10); }
  // ---- what a licensed source lists is checked only when a source spoke; completeness of the decomposition is never self-awarded
  { auto r = v.validate(goodEngine(), true, engineAsked());
    h.check("K15_without_a_source_external_coverage_is_not_checked_and_completeness_never_is", of(r, D::ExternalKnowledgeCoverage) == Outcome::NotChecked
            && of(r, D::PhysicalSystemCompleteness) == Outcome::NotChecked && r.assessment.allPass()); }
  { auto asked = engineAsked(); asked.external_components = {"crankshaft", "camshaft"}; auto r = v.validate(goodEngine(), true, asked);
    const Diagnostic* d = find(r, "EXTERNAL_PART_MISSING");
    h.control("F_a_part_a_source_lists_is_missing", d && d->where == "camshaft" && !d->repairable && of(r, D::ExternalKnowledgeCoverage) == Outcome::Fail
              && of(r, D::PhysicalSystemCompleteness) == Outcome::NotChecked); }
  { auto asked = engineAsked(); asked.external_components = {"crankshaft", "piston"}; auto r = v.validate(goodEngine(), true, asked);
    h.check("K15_a_source_whose_parts_are_all_present_passes_external_coverage", of(r, D::ExternalKnowledgeCoverage) == Outcome::Pass && of(r, D::PhysicalSystemCompleteness) == Outcome::NotChecked); }
  { auto asked = engineAsked(); asked.named_components = {"connecting rod", "piston"}; auto r = v.validate(goodEngine(), true, asked);
    h.check("K14_named_components_that_are_present_raise_nothing", !has(r, "REQUESTED_PART_MISSING") && of(r, D::RequestedContentCoverage) == Outcome::Pass); }
  { auto g = goodEngine(); PhysicalPart p; p.id = "fuel_system"; p.name = "Fuel System"; p.system = "combustion"; p.parent = "cylinder"; g.parts.push_back(p);
    g.relationships.push_back({"fuel_system", "cylinder", "", RelationType::AttachedTo, Axis::None}); auto r = v.validate(g, true, engineAsked());
    h.control("F_system_listed_as_a_part_the_packaged_fault", has(r, "SYSTEM_AS_PART") && of(r, D::StructuralSelfConsistency) == Outcome::Fail); }
  { auto g = goodEngine(); PhysicalPart p; p.id = "battery"; p.name = "Battery"; p.system = "crank"; g.parts.push_back(p); auto r = v.validate(g, true, engineAsked());
    const Diagnostic* d = find(r, "ISOLATED_PARTS");
    h.control("F_a_part_connected_to_nothing_the_7b_engine_fault", d && of(r, D::StructuralSelfConsistency) == Outcome::Fail && d->repairable && d->where == "isolated|battery"
              && familyOf(d->code) == RepairFamily::Relationships);
    std::vector<Diagnostic> findings = {*d};
    auto req = composeFieldRepair(RepairFamily::Relationships, findings, g, 1);
    h.check("K7c_an_isolated_part_is_asked_for_by_name", req.user_message.find("connected to nothing") != std::string::npos && req.user_message.find("battery") != std::string::npos
            && req.schema.at("properties").at("relationships").at("maxItems") == 1);
    Kept kept = keepTheValidPortion(g, findings);
    h.check("K9c_an_isolated_part_left_unanswered_is_recorded", kept.removed.size() == 1 && kept.removed[0].find("battery") != std::string::npos && kept.graph.parts.size() == 7); }
  { auto g = goodEngine(); g.systems.push_back({"cooling", "Cooling system", ""}); auto r = v.validate(g, true, engineAsked());
    h.control("F_system_without_parts", has(r, "SYSTEM_WITHOUT_PARTS") && of(r, D::StructuralSelfConsistency) == Outcome::Fail); }
  { auto g = goodEngine(); PhysicalPart p; p.id = "valve_assembly"; p.name = "Valve assembly"; p.system = "combustion"; p.parent = "cylinder"; g.parts.push_back(p);
    auto r = v.validate(g, true, engineAsked());
    h.control("F_group_named_but_empty", has(r, "GROUP_WITHOUT_PARTS") && of(r, D::StructuralSelfConsistency) == Outcome::Fail); }
  { auto g = goodEngine(); PhysicalBehaviour b; b.part = "connecting_rod"; b.kind = Motion::Translate; b.axis = Axis::Z; g.behaviours.push_back(b);
    g.relationships.push_back({"crankshaft", "connecting_rod", "", RelationType::RotatesAbout, Axis::Y}); auto r = v.validate(g, true, engineAsked());
    const Diagnostic* d = find(r, "KINEMATIC_CONFLICT");
    h.control("F_rotates_about_a_part_that_slides_the_packaged_fault", d && of(r, D::RelationshipConsistency) == Outcome::Fail && d->repairable && d->where == "crankshaft|rotates_about|connecting_rod"); }
  { auto g = goodEngine(); PhysicalBehaviour b; b.part = "piston"; b.kind = Motion::Translate; b.axis = Axis::Z; g.behaviours.push_back(b);
    g.relationships.push_back({"piston", "cylinder", "", RelationType::Supports, Axis::None}); auto r = v.validate(g, true, engineAsked());
    h.control("F_a_moving_part_supporting_a_still_one", has(r, "MOVING_SUPPORT") && of(r, D::RelationshipConsistency) == Outcome::Fail); }
  { auto g = goodEngine(); g.relationships.push_back({"crankshaft", "piston", "", RelationType::Contains, Axis::None}); auto r = v.validate(g, true, engineAsked());
    h.control("F_contains_what_is_mounted_elsewhere", has(r, "NESTING_CONFLICT") && of(r, D::RelationshipConsistency) == Outcome::Fail); }
  { auto g = goodEngine(); g.dimensions[0].value = std::numeric_limits<double>::quiet_NaN(); auto r = v.validate(g, true, engineAsked());
    h.control("F_nan_value", has(r, "NON_FINITE_VALUE") && of(r, D::DimensionBounds) == Outcome::Fail && of(r, D::ReferenceIntegrity) == Outcome::Pass); }
  { auto g = goodEngine(); g.dimensions[0].value = -70.0; auto r = v.validate(g, true, engineAsked());
    h.control("F_negative_dimension", has(r, "NEGATIVE_DIMENSION") && of(r, D::DimensionBounds) == Outcome::Fail); }
  { auto g = goodEngine(); g.dimensions[0].value = 5000.0; g.dimensions[0].unit = Unit::M; auto r = v.validate(g, true, engineAsked());
    h.control("F_implausible_magnitude", has(r, "IMPLAUSIBLE_MAGNITUDE") && of(r, D::DimensionBounds) == Outcome::Fail); }
  { auto g = goodEngine(); g.behaviours[0].part = "camshaft"; auto r = v.validate(g, true, engineAsked());
    h.control("F_behaviour_on_unknown_part", has(r, "BEHAVIOUR_UNKNOWN_PART") && of(r, D::ReferenceIntegrity) == Outcome::Fail); }
  { auto g = goodEngine(); g.relationships.push_back({"cylinder", "piston", "", RelationType::SlidesIn, Axis::Z}); auto r = v.validate(g, true, engineAsked());
    h.control("F_contradictory_relation", has(r, "CONTRADICTORY_RELATION") && of(r, D::RelationshipConsistency) == Outcome::Fail); }
  { auto g = goodEngine(); g.cycle->stages[2].at_fraction = 0.1; auto r = v.validate(g, true, engineAsked());
    h.control("F_cycle_stage_out_of_order", has(r, "CYCLE_STAGE_ORDER") && of(r, D::DimensionBounds) == Outcome::Fail); }
  { auto g = goodEngine(); for (int i = 0; i < 300; ++i) { PhysicalPart p; p.id = "p" + std::to_string(i); p.name = "p"; p.system = "crank"; p.parent = "crankshaft"; g.parts.push_back(p); }
    auto r = v.validate(g, true, engineAsked()); h.control("F_graph_too_large", has(r, "GRAPH_TOO_LARGE")); }
  { auto g = goodEngine(); std::string prev = "crankshaft";
    for (int i = 0; i < 14; ++i) { PhysicalPart p; p.id = "n" + std::to_string(i); p.name = "n"; p.system = "crank"; p.parent = prev; g.parts.push_back(p); prev = p.id; }
    auto r = v.validate(g, true, engineAsked()); h.control("F_graph_too_deep", has(r, "GRAPH_TOO_DEEP") && of(r, D::HierarchyIntegrity) == Outcome::Fail); }
  { // N2 detection control: a build operation the model offers carries no authority - recorded, ignored, coverage untouched
    auto g = goodEngine(); Json rels = Json::parse(R"({"relationships":[{"from":"piston","type":"slides_in","to":"cylinder"},{"from":"connecting_rod","type":"rotates_about","to":"crankshaft"}],"required_capabilities":["gear_teeth"]})");
    auto rd = readRelationships(rels, g); auto r = v.validate(g, true, engineAsked());
    bool said = false; for (const auto& u : g.uncertainties) if (u.find("gear_teeth") != std::string::npos && u.find("ignores") != std::string::npos) said = true;
    h.control("F_a_build_operation_the_model_offers_is_ignored_not_authoritative", rd.ok && g.ignored_operations.size() == 1 && g.ignored_operations[0] == "gear_teeth" && said
              && of(r, D::CapabilityCoverage) == Outcome::NotChecked && !has(r, "UNSUPPORTED_CAPABILITY") && r.unsupported_requirements.empty()); }
  { auto g = goodEngine(); g.dimensions[0].provenance = Provenance::UserStated; auto r = v.validate(g, true, engineAsked());
    h.control("F_estimate_presented_as_fact", has(r, "ESTIMATE_PRESENTED_AS_FACT") && of(r, D::DimensionBounds) == Outcome::Fail); }
  { auto g = goodEngine(); g.behaviours.clear(); auto r = v.validate(g, true, engineAsked());
    h.control("F_asked_to_operate_but_nothing_moves", has(r, "MISSING_BEHAVIOUR") && of(r, D::RequestedContentCoverage) == Outcome::Fail); }
  { auto r = v.validate(goodEngine(), false, engineAsked());
    bool othersUnchecked = true;
    for (int i = 1; i < kDimensions; ++i) if (r.assessment.outcome[i] != Outcome::NotChecked) othersUnchecked = false;
    h.control("F_schema_invalid_fails_schema_integrity_and_checks_nothing_else", of(r, D::SchemaIntegrity) == Outcome::Fail && othersUnchecked); }

  // ---- the dimensions are independent: one failing leaves the others exactly as they were
  { auto g = goodEngine(); g.dimensions[0].value = std::numeric_limits<double>::quiet_NaN();
    auto r = v.validate(g, true, engineAsked());
    h.check("K2_dimensions_are_independent", of(r, D::DimensionBounds) == Outcome::Fail && of(r, D::CapabilityCoverage) == Outcome::NotChecked
            && of(r, D::ReferenceIntegrity) == Outcome::Pass && of(r, D::HierarchyIntegrity) == Outcome::Pass
            && of(r, D::StructuralSelfConsistency) == Outcome::Pass && of(r, D::RequestedContentCoverage) == Outcome::Pass && of(r, D::RelationshipConsistency) == Outcome::Pass, r.assessment.summary()); }
  { PhysicalGraph g; readSubject(Json::parse(R"({"subject":"door","systems":["Frame"]})"), g);
    readParts(Json::parse(R"({"parts":[{"system":"frame","name":"Leaf"},{"system":"frame","name":"Hinge"}]})"), g); auto r = v.validate(g, true, {});
    h.check("K2b_before_the_structural_passes_their_dimensions_are_not_checked", of(r, D::HierarchyIntegrity) == Outcome::NotChecked
            && of(r, D::RelationshipConsistency) == Outcome::NotChecked && of(r, D::CapabilityCoverage) == Outcome::NotChecked && of(r, D::DimensionBounds) == Outcome::NotChecked
            && of(r, D::StructuralSelfConsistency) == Outcome::Pass && of(r, D::RequestedContentCoverage) == Outcome::Pass && of(r, D::ReferenceIntegrity) == Outcome::Pass, r.assessment.summary()); }
  { auto g = goodEngine(); g.completed.erase(Pass::Dimensions); g.dimensions.clear(); auto r = v.validate(g, true, engineAsked());
    h.check("K2c_sizes_are_optional_once_the_structure_is_known", of(r, D::DimensionBounds) == Outcome::Pass && r.assessment.allPass(), r.assessment.summary()); }

  // ---- degradation: a graph that lost data never reads like one that was right first time
  { auto g = goodEngine(); g.relationships.push_back({"valve", "cylinder", "", RelationType::AttachedTo, Axis::None});
    auto broken = v.validate(g, true, engineAsked());
    Kept kept = keepTheValidPortion(g, broken.diagnostics);
    auto r = v.validate(kept.graph, true, engineAsked());
    h.check("K3_the_reduced_graph_alone_would_pass", r.assessment.allPass() && r.diagnostics.empty());
    r.markDegraded(broken.diagnostics, kept.removed);
    h.control("F_degraded_graph_never_reads_clean", !r.assessment.allPass() && r.assessment.degraded && of(r, D::ReferenceIntegrity) == Outcome::PassAfterDroppingData
              && r.original_diagnostics.size() == 1 && r.original_diagnostics[0].code == "INVALID_RELATION_ENDPOINT"
              && r.removed_information.size() == 1 && r.removed_information[0].find("valve") != std::string::npos);
    Assessment back = Assessment::fromJson(r.assessment.toJson());
    h.check("K3_degradation_survives_its_own_json", back.degraded && back.of(D::ReferenceIntegrity) == Outcome::PassAfterDroppingData && back.summary() == r.assessment.summary()); }

  // ---- the JSON boundary round-trips and refuses what it does not know
  { auto g = goodEngine(); PhysicalGraph back; auto rd = fromJson(toJson(g), back);
    h.check("K4_graph_round_trips_through_its_own_json", rd.ok && back.parts.size() == g.parts.size() && back.relationships.size() == 3
            && back.cycle && back.cycle->stages.size() == 4 && back.completed.size() == 6 && back.dimensions[0].si() > 0.069 && back.dimensions[0].si() < 0.071
            && back.requested_subject == g.requested_subject && back.parts[1].parent == "cylinder" && back.parts[0].shape == Shape::Tube, rd.problems.empty() ? "" : rd.problems[0]); }
  { Json legacy = toJson(goodEngine()); legacy["completed"] = Json::array({"outline", "structure", "behaviour"}); PhysicalGraph back; auto rd = fromJson(legacy, back);
    h.check("K4b_a_file_saved_before_the_passes_were_split_still_reads", rd.ok && back.hasStructure() && back.has(Pass::Dimensions) && back.has(Pass::Behaviour)); }
  { PhysicalGraph g; g.requested_subject = "door";
    auto ra = readSubject(Json::parse(R"({"subject":"door","systems":["Frame","Frame"]})"), g);
    h.check("K5_the_subject_pass_reads_and_a_system_named_twice_is_one_system", ra.ok && g.has(Pass::Systems) && !g.has(Pass::Outline) && g.systems.size() == 1 && g.systems[0].id == "frame" && g.subject == "door");
    auto rd = readParts(Json::parse(R"({"parts":[{"system":"frame","name":"Leaf"},{"system":"frame","name":"Hinge"},{"system":"frame","name":"Hinge"},{"system":"frame","name":"Door handle"}]})"), g);
    h.check("K5_minimal_outline_reads_and_ids_are_derived", rd.ok && g.has(Pass::Outline) && !g.hasStructure() && g.systems.size() == 1 && g.systems[0].id == "frame"
            && g.parts.size() == 3 && g.parts[0].id == "leaf" && g.parts[1].id == "hinge" && g.parts[1].count == 2 && g.parts[2].id == "door_handle"
            && g.parts[2].system == "frame" && g.requested_subject == "door", rd.problems.empty() ? "" : rd.problems[0]);
    { PhysicalGraph trial = g;   // a reader replaces what it reads; the application reads into a copy for exactly this reason
      auto rbad = readParts(Json::parse(R"({"parts":[{"system":"engine","name":"Leaf"}]})"), trial);
      h.control("F_parts_pass_refuses_a_system_the_subject_pass_never_named", !rbad.ok && !rbad.problems.empty()); }
    Json parents = Json::parse(R"({"parents":{"leaf":"","hinge":"leaf","ghost":""}})");
    auto rh = readHierarchy(parents, g);
    h.control("F_hierarchy_pass_refuses_a_part_the_outline_never_named", !rh.ok && !rh.problems.empty() && g.parts.size() == 3);
    Json parentsOk = Json::parse(R"({"parents":{"leaf":"","hinge":"leaf","door_handle":"leaf"}})");
    h.check("K5a_hierarchy_pass_reads", readHierarchy(parentsOk, g).ok && g.has(Pass::Hierarchy) && g.part("hinge")->parent == "leaf");
    Json rels = Json::parse(R"({"relationships":[{"from":"hinge","type":"attached_to","to":"leaf","axis":"none"}],"required_capabilities":["revolve"]})");
    h.check("K5a_relationships_pass_reads", readRelationships(rels, g).ok && g.hasStructure() && g.relationships.size() == 1 && g.ignored_operations.size() == 1); }
  { PhysicalGraph g;
    readSubject(Json::parse(R"({"subject":"engine","systems":["Intake","Compression"]})"), g);
    auto rd = readParts(Json::parse(R"({"parts":[{"system":"intake","name":"Intake valve"},{"system":"intake","name":"Cylinder"},{"system":"compression","name":"Cylinder"},{"system":"compression","name":"Piston"}]})"), g);
    h.check("K5c_a_part_named_under_two_systems_is_one_part", rd.ok && g.parts.size() == 3 && g.part("cylinder") && g.part("cylinder")->system == "intake"
            && g.part("cylinder_2") == nullptr && g.uncertainties.size() == 1 && g.uncertainties[0].find("Cylinder") != std::string::npos); }
  h.check("K5_slugs_match_the_contract_pattern", detail::slugify("Connecting Rod") == "connecting_rod" && detail::slugify("3-way valve") == "p_3_way_valve"
          && detail::slugify("A") == "a_1" && detail::slugify("  Spark   plug! ") == "spark_plug");
  { PhysicalGraph g; g.parts.push_back({"x", "X", "", "", "", 1, Shape::Unknown});
    Json bad = Json::parse(R"({"dimensions":[],"materials":[],"shapes":[{"part":"x","shape":"dodecahedron"}],"uncertainties":[]})");
    auto rs = readDimensions(bad, g);
    h.control("F_unknown_enum_string_is_reported_not_defaulted", !rs.ok); }
  { PhysicalGraph g; g.parts.push_back({"x", "X", "", "", "", 1, Shape::Unknown});
    Json s = Json::parse(R"({"dimensions":[{"part":"x","measure":"length","value":2,"unit":"m","provenance":"estimated"}],"materials":[{"part":"x","material":"steel"}],"shapes":[{"part":"x","shape":"box"}],"material_behaviours":{"x":"soft_tissue"},"precision":"machined","uncertainties":["exact size"]})");
    auto rs = readDimensions(s, g);
    h.check("K5b_sizes_materials_shapes_and_uncertainties_arrive_with_the_dimensions_pass", rs.ok && g.has(Pass::Dimensions) && g.dimensions.size() == 1
            && g.parts[0].material == "steel" && g.parts[0].shape == Shape::Box && g.uncertainties.size() == 1 && g.uncertainties[0] == "exact size"
            && g.parts[0].material_behaviour == MaterialBehaviour::SoftTissue && g.precision == Precision::Machined);
    Json bad = Json::parse(R"({"dimensions":[],"materials":[],"shapes":[],"material_behaviours":{"x":"jelly"},"precision":"coarse","uncertainties":[]})");
    h.control("F_an_unknown_material_behaviour_is_reported_not_defaulted", !readDimensions(bad, g).ok); }
  { // RAID I7 (2026-10-02): the 7B wrote "uncertainties" as the material of six parts of every home; that is no material,
    // whether it arrives in an answer or in an answer saved before
    PhysicalGraph g; g.parts.push_back({"x", "X", "", "", "", 1, Shape::Unknown}); g.parts.push_back({"y", "Y", "", "", "", 1, Shape::Unknown});
    Json s = Json::parse(R"({"dimensions":[],"materials":[{"part":"x","material":"uncertainties"},{"part":"y","material":"brick"}],"shapes":[],"uncertainties":["material of x"]})");
    const bool read = readDimensions(s, g).ok;
    Json saved = toJson(g); saved["parts"][1]["material"] = "Unknown";
    PhysicalGraph back; const bool loaded = fromJson(saved, back).ok;
    h.check("K5e_a_material_that_says_it_is_not_known_is_no_material", read && g.parts[0].material.empty() && g.parts[1].material == "brick"
            && loaded && back.parts.size() == 2 && back.parts[0].material.empty() && back.parts[1].material.empty()); }

  { PhysicalGraph g = goodEngine();
    Json rels = Json::parse(R"({"relationships":[{"from":"piston","type":"slides_in","to":"cylinder"},{"from":"piston","type":"slides_in","to":"cylinder"},{"from":"connecting_rod","type":"rotates_about","to":"crankshaft"}],"required_capabilities":[]})");
    Json behs = Json::parse(R"({"behaviours":[{"part":"crankshaft","kind":"rotate","axis":"y"},{"part":"crankshaft","kind":"rotate","axis":"y"},{"part":"piston","kind":"translate","axis":"z"},{"part":"crankshaft","kind":"rotate","axis":"y"}],
      "cycle":{"name":"c","duration_s":1.0,"stages":[{"name":"intake","at_fraction":0}]}})");
    h.check("K5d_the_same_relationship_or_motion_said_twice_is_one", readRelationships(rels, g).ok && g.relationships.size() == 2 && readBehaviour(behs, g).ok && g.behaviours.size() == 2); }

  // ---- repair: the family of a finding, the field-level request, and the merge back
  h.check("K6_repair_families", familyOf("MISSING_PARENT") == RepairFamily::Parents && familyOf("NO_PART_HIERARCHY") == RepairFamily::Parents
          && familyOf("INVALID_RELATION_ENDPOINT") == RepairFamily::Relationships && familyOf("KINEMATIC_CONFLICT") == RepairFamily::Relationships
          && familyOf("SUBJECT_DRIFT") == RepairFamily::Subject && familyOf("SYSTEM_AS_PART") == RepairFamily::Mixed && familyOf("UNREADABLE_FIELD") == RepairFamily::Mixed);
  { auto g = goodEngine(); for (auto& p : g.parts) p.parent = "engine";
    auto r = v.validate(g, true, engineAsked());
    std::vector<Diagnostic> all; for (const auto& d : r.diagnostics) if (d.repairable) all.push_back(d);
    std::vector<Diagnostic> findings; for (const auto& d : all) if (familyOf(d.code) == RepairFamily::Parents) findings.push_back(d);
    // six parents, the missing hierarchy, and - because two valves now hang nowhere and touch nothing - one isolated-parts finding of another family
    h.check("K7_all_parents_wrong_is_one_family_plus_the_parts_it_leaves_isolated", all.size() == 8 && findings.size() == 7 && familyOf(findings) == RepairFamily::Parents
            && std::count_if(all.begin(), all.end(), [](const Diagnostic& d) { return d.code == "ISOLATED_PARTS"; }) == 1);
    auto req = composeFieldRepair(RepairFamily::Parents, findings, g, 1);
    const Json& props = req.schema.at("properties").at("parents").at("properties");
    const Json& pistonEnum = props.at("piston").at("enum");
    bool hasEmpty = false, hasCylinder = false, hasSelf = false;
    for (const auto& e : pistonEnum) { if (e == "") hasEmpty = true; if (e == "cylinder") hasCylinder = true; if (e == "piston") hasSelf = true; }
    h.check("K7_field_repair_asks_only_for_parents_under_an_enum_of_permitted_ids", props.size() == 6 && hasEmpty && hasCylinder && !hasSelf
            && req.user_message.find("MISSING_PARENT") != std::string::npos && req.user_message.find("Parts: cylinder, piston") != std::string::npos
            && req.user_message.find("did you mean") == std::string::npos && req.family == RepairFamily::Parents);
    Json doc = Json::parse(R"({"parents":{"cylinder":"engine","piston":"engine","intake_valve":"engine","exhaust_valve":"engine","connecting_rod":"engine","crankshaft":"engine"}})");
    Json reply = Json::parse(R"({"parents":{"cylinder":"","piston":"cylinder","intake_valve":"cylinder","exhaust_valve":"cylinder","connecting_rod":"piston","crankshaft":""}})");
    h.check("K7_reply_is_merged_into_the_hierarchy_document", applyFieldRepair(RepairFamily::Parents, reply, findings, g, doc)
            && doc["parents"]["piston"] == "cylinder" && doc["parents"]["cylinder"] == "" && doc["parents"].size() == 6); }
  { auto g = goodEngine(); g.relationships.push_back({"valve", "cylinder", "", RelationType::AttachedTo, Axis::None});
    auto r = v.validate(g, true, engineAsked());
    std::vector<Diagnostic> findings; for (const auto& d : r.diagnostics) if (d.repairable) findings.push_back(d);
    auto req = composeFieldRepair(RepairFamily::Relationships, findings, g, 1);
    const Json& fromEnum = req.schema.at("properties").at("relationships").at("items").at("properties").at("from").at("enum");
    bool hasIntake = false, hasValve = false; for (const auto& e : fromEnum) { if (e == "intake_valve") hasIntake = true; if (e == "valve") hasValve = true; }
    h.check("K7b_relationship_repair_admits_only_real_parts", hasIntake && !hasValve && req.schema.at("properties").at("relationships").at("maxItems") == 1);
    Json doc = Json::parse(R"({"relationships":[{"from":"piston","type":"slides_in","to":"cylinder"},{"from":"valve","type":"attached_to","to":"cylinder"}],"required_capabilities":[]})");
    Json reply = Json::parse(R"({"relationships":[{"from":"intake_valve","type":"attached_to","to":"cylinder"}]})");
    h.check("K7b_faulty_relationship_is_replaced_not_duplicated", applyFieldRepair(RepairFamily::Relationships, reply, findings, g, doc)
            && doc["relationships"].size() == 2 && doc["relationships"][1]["from"] == "intake_valve"); }
  { auto g = goodEngine(); std::vector<Diagnostic> findings = {{"UNREADABLE_FIELD", "document", "relationship: type 'holds' is not a value NEXA knows", Dimension::SchemaIntegrity, true}};
    auto req = composeSectionRepair(Json::object(), findings, g, 1);
    h.check("K8_section_reask_names_the_fault_and_the_ids_and_does_not_guess",
            req.user_message.find("UNREADABLE_FIELD") != std::string::npos && req.user_message.find("intake_valve") != std::string::npos
            && req.user_message.find("Attempt 1 of 2") != std::string::npos && req.user_message.find("did you mean") == std::string::npos
            && req.instruction.find("Do not add parts") != std::string::npos && req.family == RepairFamily::Mixed && req.schema.is_null());
    g.relationships.push_back({"valve", "cylinder", "", RelationType::AttachedTo, Axis::None});
    auto r = v.validate(g, true, engineAsked());
    Kept kept = keepTheValidPortion(g, r.diagnostics);
    h.check("K9_fallback_keeps_valid_relations_and_explains_the_rest", kept.graph.relationships.size() == 3 && kept.graph.parts.size() == 6
            && !kept.graph.uncertainties.empty() && kept.graph.uncertainties.back().find("valve") != std::string::npos
            && kept.removed.size() == 1 && kept.removed[0].find("valve") != std::string::npos);
    h.check("K9_fallback_result_resolves_its_references", v.validate(kept.graph, true, engineAsked()).referencesResolve()); }
  { auto g = goodEngine(); g.subject = "Operating cycle";
    auto r = v.validate(g, true, engineAsked());
    Kept kept = keepTheValidPortion(g, r.diagnostics);
    h.check("K9b_a_drifted_subject_gives_way_to_the_requested_one", kept.graph.subject == "single-cylinder four-stroke engine" && kept.removed.size() == 1
            && kept.removed[0].find("Operating cycle") != std::string::npos && !kept.graph.uncertainties.empty()); }

  // ---- the contracts: every id is an enumeration filled from the graph, and no contract carries a pattern
  { auto g = goodEngine();
    const Json hier = contracts::hierarchySchema(g);
    const Json& props = hier.at("properties").at("parents").at("properties");
    const Json& parentEnum = hier.at("$defs").at("parentId").at("enum");
    h.check("K11_hierarchy_contract_asks_one_parent_per_part_from_an_enum", props.size() == 6 && props.contains("piston") && hier.at("properties").at("parents").at("required").size() == 6
            && parentEnum.size() == 7 && parentEnum[0] == "" && parentEnum[1] == "cylinder");
    const Json rels = contracts::relationshipsSchema(g);
    h.check("K11_relationship_contract_enumerates_the_parts_and_is_bounded_by_them", rels.at("$defs").at("partId").at("enum").size() == 6
            && rels.at("properties").at("relationships").at("maxItems") == 18 && contracts::listBound(rels, "relationships") == 18);
    const Json beh = contracts::behaviourSchema(g);
    h.check("K11_behaviour_contract_enumerates_parts_and_drivers", beh.at("$defs").at("partId").at("enum").size() == 6 && beh.at("$defs").at("driverId").at("enum").size() == 7
            && beh.at("$defs").at("driverId").at("enum")[0] == "");
    const Json dims = contracts::dimensionsSchema(g);
    h.check("K11_dimensions_contract_enumerates_the_parts_and_is_bounded", dims.at("$defs").at("partId").at("enum").size() == 6 && dims.at("properties").at("dimensions").at("maxItems") == 12
            && dims.at("properties").at("materials").at("maxItems") == 6 && dims.at("properties").at("shapes").at("maxItems") == 6 && beh.at("properties").at("behaviours").at("maxItems") == 12);
    { PhysicalGraph big = goodEngine(); for (int i = 0; i < 30; ++i) { PhysicalPart p; p.id = "p" + std::to_string(i); p.name = "p"; p.system = "crank"; big.parts.push_back(p); }
      h.check("K11_bounds_never_exceed_the_template_maximum", contracts::relationshipsSchema(big).at("properties").at("relationships").at("maxItems") == 40
              && contracts::behaviourSchema(big).at("properties").at("behaviours").at("maxItems") == 20); }
    bool anyPattern = false;
    for (const Json* s : {&hier, &rels, &beh, &dims}) if (s->dump().find("\"pattern\"") != std::string::npos) anyPattern = true;
    if (contracts::subjectSchema().dump().find("\"pattern\"") != std::string::npos || contracts::partsSchema(g).dump().find("\"pattern\"") != std::string::npos) anyPattern = true;
    h.check("K11_parts_contract_enumerates_the_systems", contracts::partsSchema(g).at("$defs").at("systemId").at("enum").size() == 2 && contracts::partsSchema(g).at("properties").at("parts").at("maxItems") == 25);
    h.control("F_no_contract_carries_a_pattern_the_grammar_could_corrupt", !anyPattern); }

  // ---- the retrieval boundary: a licensed file of claims, matched by head noun, shown as candidates with its source named
  if (!knowledgeFixture.empty()) {
    FileKnowledgeSource src(knowledgeFixture);
    h.check("K12_a_knowledge_file_loads_and_names_its_licence", src.loaded() && src.name() == "test-source" && !src.licence().empty() && src.entries() == 1, src.problem());
    auto claims = src.lookup("door", "simple door");
    int components = 0, relations = 0, motions = 0, functions = 0;
    for (const auto& c : claims) { switch (c.kind) { case KnowledgeClaim::Kind::Component: ++components; break; case KnowledgeClaim::Kind::Relation: ++relations; break;
                                                     case KnowledgeClaim::Kind::Motion: ++motions; break; default: ++functions; } }
    h.check("K12_lookup_returns_every_kind_of_claim_with_its_source", components == 4 && relations == 2 && motions == 1 && functions == 1
            && claims.front().source == "test-source" && !claims.front().licence.empty());
    h.check("K12_lookup_tolerates_plurals_and_aliases_and_knows_nothing_of_other_things", src.lookup("doors", "").size() == claims.size() && src.lookup("doorway", "").size() == claims.size()
            && src.lookup("engine", "an engine").empty());
    const std::string text = candidatesText(claims, KnowledgeClaim::Kind::Component);
    h.check("K12_candidates_are_named_as_candidates_from_a_source", text.find("Candidates from test-source") != std::string::npos && text.find("not the answer") != std::string::npos
            && text.find("- hinge") != std::string::npos && candidatesText(claims, KnowledgeClaim::Kind::Relation).find("hinge attached_to frame") != std::string::npos);
    FileKnowledgeSource missing(knowledgeFixture + ".does-not-exist");
    h.control("F_a_missing_knowledge_file_is_an_empty_source_with_a_reason", !missing.loaded() && !missing.problem().empty() && missing.lookup("door", "").empty() && missing.name() == "none");
    NullKnowledgeSource none;
    h.check("K12_no_source_means_no_candidates", none.lookup("door", "").empty() && none.name() == "none" && candidatesText({}, KnowledgeClaim::Kind::Component).empty());
  }
  { auto g = goodEngine(); g.parts[0].provenance = Provenance::RetrievedReference; g.parts[0].source = "test-source";
    g.relationships[0].provenance = Provenance::RetrievedReference; g.relationships[0].source = "test-source";
    PhysicalGraph back; auto rd = fromJson(toJson(g), back);
    h.check("K13_provenance_of_parts_and_relationships_round_trips", rd.ok && back.parts[0].provenance == Provenance::RetrievedReference && back.parts[0].source == "test-source"
            && back.parts[1].provenance == Provenance::ModelInferred && back.relationships[0].provenance == Provenance::RetrievedReference && back.behaviours[0].provenance == Provenance::ModelInferred); }

  // ---- the embedded contracts are the files, byte for byte as JSON
  if (!schemasDir.empty()) {
    bool same = true; std::string which;
    const std::pair<const char*, Json> pairs[] = {{"physical-subject.v1.json", contracts::subjectSchema()},
                                                  {"physical-parts.v1.json", contracts::partsTemplate()},
                                                  {"physical-hierarchy.v1.json", contracts::hierarchyTemplate()},
                                                  {"physical-relationships.v2.json", contracts::relationshipsTemplate()},
                                                  {"physical-dimensions.v2.json", contracts::dimensionsTemplate()},
                                                  {"physical-behaviour.v2.json", contracts::behaviourTemplate()}};
    for (const auto& [file, embedded] : pairs) {
      const std::string text = readAll(schemasDir + "/" + file);
      if (text.empty() || Json::parse(text) != embedded) { same = false; which = file; break; }
    }
    h.check("K10_embedded_contracts_match_the_schema_files", same, which);
    h.check("K10_the_first_answer_is_the_subject_and_its_systems_alone", contracts::subjectSchema().at("properties").size() == 2
            && contracts::subjectSchema().at("properties").at("systems").at("maxItems") == 5 && !contracts::subjectSchema().at("properties").contains("parts"));
  }
  return h.finish(result);
}
