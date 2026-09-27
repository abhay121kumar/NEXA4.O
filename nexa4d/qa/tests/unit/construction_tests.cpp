// From an understanding with roles to a recognisable coarse building, through the capability path of checkpoint N1.
//
// The semantic planner reads the understanding into a physical system plan; the building capability's own layout step
// (storey_planner) reads roles and relations into a construction plan (levels, footprint, wall runs, hosted openings,
// stairs, roof); the storey-envelope provider raises it; the registry chooses it because the plan requires a storey
// stack, and falls back to the primitive concept otherwise. Nothing in the path knows the word "home": the fixture is a
// scripted storeyed graph, and the same code is what a school or a barn would go through.
//
//   argv[1]  result json
//   argv[2]  the owner's 7B run of 2026-09-12 22:47 (fixture)
//   argv[3]  the owner's 7B run of 2026-09-13 08:00 (fixture)
#include <cmath>
#include <fstream>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/creation/procedural/storey_envelope.hpp"
#include "nexa/creation/standard_providers.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/knowledge/validator.hpp"
#include "nexa/transactions/transaction_log.hpp"
#include "nexa/world/world.hpp"

using namespace nexa::knowledge;
using nexa::application::SemanticPlanner;
using nexa::application::WorldPlanningService;
using nexa::creation::procedural::planConstruction;
using nexa::foundation::Json;

namespace {

struct LogSink final : nexa::creation::IWorldSink {
  nexa::world::World world{"test"};
  nexa::transactions::TransactionLog log;
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override { return log.apply(world, cs); }
};

PhysicalGraph storeyed() {
  PhysicalGraph g;
  g.subject = "small two-storey family home"; g.requested_subject = g.subject; g.purpose = "shelter a family";
  g.systems = {{"structure", "Structure", ""}, {"envelope", "Envelope", ""}, {"services", "Services", ""}};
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
  part("pipes", "water pipes", "services", PartRole::Equipment, "walls");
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
// world height: placements are relative to the parent, so the chain is summed (slabs, roof and stairs hang under unrotated parents)
double zOf(const nexa::planning::CreationPlan& p, std::string key) {
  double z = 0.0;
  for (int guard = 0; guard < 32; ++guard) {
    const auto* e = entity(p, key); if (!e) break;
    if (e->components.contains("placement")) z += e->components["placement"].value("z", 0.0);
    if (e->parent_key.empty()) break; key = e->parent_key;
  }
  return z;
}
bool descendsFrom(const nexa::planning::CreationPlan& p, std::string key, const std::string& ancestor) {
  for (int guard = 0; guard < 32; ++guard) { const auto* e = entity(p, key); if (!e) return false; if (e->parent_key == ancestor) return true; if (e->parent_key.empty()) return false; key = e->parent_key; }
  return false;
}

}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "construction-result.json";
  Validator v({"box", "cylinder"});
  Expectations asked; asked.requested_head = "home"; asked.requested_subject = "small two-storey family home";
  const auto u = v.validate(storeyed(), true, asked);
  h.check("C0_the_fixture_understanding_holds", u.assessment.allPass(), u.assessment.summary());
  SemanticPlanner planner;
  auto registry = nexa::creation::standardRegistry();
  WorldPlanningService service(std::make_shared<SemanticPlanner>(), registry);

  // ---- the layout step reads roles and relations, not names
  const auto cp = planConstruction(planner.plan(u));
  h.check("C1_two_storeys_ordered_by_above_with_elevations", cp.levels.size() == 2 && cp.levels[0].part_id == "ground_floor" && cp.levels[1].part_id == "first_floor"
          && cp.levels[0].elevation_m == 0.0 && std::abs(cp.levels[1].elevation_m - 2.7) < 1e-9 && std::abs(cp.levels[1].height_m - 2.5) < 1e-9);
  h.check("C1_the_footprint_comes_from_stated_sizes", std::abs(cp.footprint.x_m - 9.0) < 1e-9 && std::abs(cp.footprint.y_m - 7.0) < 1e-9 && cp.hasEnvelope());
  h.check("C1_foundation_roof_and_walls_are_found_by_relations", cp.foundation_part_id == "foundation" && cp.roof && cp.roof->part_id == "roof"
          && cp.walls.size() == 8 && cp.walls[0].part_id == "walls");
  int doors = 0, windows = 0; bool hosted = true;
  for (const auto& o : cp.openings) { if (o.kind == "door") ++doors; if (o.kind == "window") ++windows; if (o.wall_id.rfind("walls/", 0) != 0) hosted = false; }
  h.check("C1_openings_are_kinds_with_copies_hosted_by_the_wall", doors == 1 && windows == 4 && hosted && cp.openings.size() == 5);
  h.check("C1_the_stair_joins_the_two_storeys_it_connects", cp.stairs.size() == 1 && cp.stairs[0].from_level == 0 && cp.stairs[0].to_level == 1);
  h.check("C1_what_has_no_layout_is_placed_inside_and_said", cp.placed.size() == 1 && cp.placed[0].part_id == "pipes"
          && std::any_of(cp.assumptions.begin(), cp.assumptions.end(), [](const std::string& a) { return a.find("water pipes") != std::string::npos; }));
  { PhysicalGraph g = storeyed(); g.dimensions.clear(); g.relationships.erase(g.relationships.begin());   // no sizes, no 'above'
    // the planner's derivation orders ground/first by their ordinals and says so; strip the ordinals to see the answer-order fallback
    for (auto& p : g.parts) { if (p.id == "ground_floor") p.name = "kitchen storey"; if (p.id == "first_floor") p.name = "bedroom storey"; }   // no ordinal words
    const auto cp2 = planConstruction(planner.plan(v.validate(g, true, asked)));
    bool orderSaid = false, sizeSaid = false;
    for (const auto& a : cp2.assumptions) { if (a.find("no 'above' relation ordered them") != std::string::npos) orderSaid = true; if (a.find("footprint") != std::string::npos) sizeSaid = true; }
    h.check("C2_defaults_are_admitted_never_hidden", cp2.hasEnvelope() && std::abs(cp2.footprint.x_m - 8.0) < 1e-9 && orderSaid && sizeSaid, cp2.hasEnvelope() ? std::to_string(cp2.footprint.x_m) : "no envelope"); }
  { // run 5 of the home: no 'above' at all and the first floor listed before the ground floor - the ordinals in the names order them (a derivation)
    PhysicalGraph g = storeyed(); g.relationships.erase(g.relationships.begin());
    std::swap(g.parts[1], g.parts[2]);   // first floor now listed before ground floor
    const auto system = planner.plan(v.validate(g, true, asked));
    const auto cp3 = planConstruction(system);
    bool derived = false; for (const auto& r : system.relations) if (r.type == "above" && r.from == "first_floor" && r.to == "ground_floor" && r.provenance == "derived") derived = true;
    h.check("C2_ordinal_storey_names_order_the_storeys_when_relations_do_not", cp3.levels.size() == 2 && cp3.levels[0].part_id == "ground_floor" && cp3.levels[1].part_id == "first_floor" && derived); }
  { // run 4 of the home (19:06): the 3B said the door is attached_to the walls and gave the foundation no role
    PhysicalGraph g = storeyed();
    for (auto& r : g.relationships) if (r.type == RelationType::OpensThrough) r.type = RelationType::AttachedTo;
    for (auto& p : g.parts) if (p.id == "foundation") p.role = PartRole::Unknown;
    const auto cp3 = planConstruction(planner.plan(v.validate(g, true, asked)));
    h.check("C2_an_opening_attached_to_a_structural_element_makes_it_the_wall_and_a_roleless_footing_still_counts",
            cp3.foundation_part_id == "foundation" && !cp3.walls.empty() && cp3.walls[0].part_id == "walls" && cp3.openings.size() == 5 && cp3.openings[0].wall_id.rfind("walls/", 0) == 0); }

  // ---- the provider raises the envelope; every entity traces to a graph part
  nexa::creation::procedural::StoreyEnvelopeProvider provider;
  h.check("C3_the_provider_declares_that_it_needs_a_storey_stack", provider.describe().needs.size() == 1 && provider.describe().needs[0] == "construction.storey-stack/v1" && provider.describe().misdeclared().empty());
  auto r = provider.raise(cp);
  h.check("C3_the_plan_holds", r.ok && r.plan.validate().empty() && r.plan.provider_id == "storey-envelope", r.ok ? (r.plan.validate().empty() ? "" : r.plan.validate().front()) : r.detail);
  const auto& plan = r.plan;
  bool everyPart = true; for (const auto& p : u.graph.parts) if (!entity(plan, p.id)) everyPart = false;
  h.check("C3_every_graph_part_has_its_own_entity", everyPart && entity(plan, "root")->name == "small two-storey family home");
  h.check("C3_slabs_stand_at_their_storeys_elevations", zOf(plan, "first_floor") > zOf(plan, "ground_floor") + 2.0 && zOf(plan, "foundation") < zOf(plan, "ground_floor"));
  h.check("C3_the_door_stands_in_a_gap_of_a_wall_run_that_belongs_to_the_wall_part", entity(plan, "front_door") && descendsFrom(plan, "front_door", "walls")
          && entity(plan, entity(plan, "front_door")->parent_key + "/segment 1") && entity(plan, entity(plan, "front_door")->parent_key + "/head 1"));
  int windowPanels = 0; for (const auto& e : plan.entities) if (e.key.rfind("windows", 0) == 0) ++windowPanels;
  h.check("C3_four_windows_are_four_panels_keyed_to_their_part", windowPanels == 4 && entity(plan, "windows") && entity(plan, "windows#4"));
  h.check("C3_the_roof_slopes_sit_over_the_top_storey", entity(plan, "roof/east slope") && entity(plan, "roof/west slope") && zOf(plan, "roof") >= 5.2 - 1e-9
          && entity(plan, "roof/east slope")->components["placement"]["rotation"][1].get<double>() > 0.0);
  h.check("C3_the_stair_rises_between_the_two_floors", entity(plan, "staircase") && zOf(plan, "staircase") > 1.0 && zOf(plan, "staircase") < 2.7
          && entity(plan, "staircase")->components["placement"]["rotation"][1].get<double>() != 0.0);
  h.check("C3_pipes_are_placed_inside_the_ground_storey", entity(plan, "pipes") && entity(plan, "pipes")->parent_key == "ground_floor");
  int pieces = 0, parts = 0; for (const auto& e : plan.entities) { if (e.semantic_type == "understood.piece") ++pieces; if (e.semantic_type == "understood.part") ++parts; }
  h.check("C3_pieces_are_marked_as_pieces_and_parts_as_parts", parts == 9 + 3 && pieces >= 8 + 2);   // 9 parts + 3 extra window copies; 8 runs + 2 roof slopes at least

  // ---- the registry: a storeyed understanding goes to the envelope, anything else to the primitive concept; both build
  const auto chosen = service.plan(u);
  h.check("C4_the_registry_chooses_the_envelope_for_a_storeyed_understanding", chosen.ok && chosen.plan.provider_id == "storey-envelope" && chosen.plan.relations.size() == 8
          && std::any_of(chosen.plan.assumptions.begin(), chosen.plan.assumptions.end(), [](const std::string& a) { return a.rfind("assessment:", 0) == 0; })
          && std::any_of(chosen.plan.assumptions.begin(), chosen.plan.assumptions.end(), [](const std::string& a) { return a.rfind("selection: Supported by storey-envelope", 0) == 0; }),
          chosen.ok ? chosen.construction.reason : chosen.detail);
  { PhysicalGraph g = storeyed(); for (auto& p : g.parts) p.role = PartRole::Unknown;
    for (auto& p : g.parts) { if (p.id == "ground_floor") p.name = "lower slab"; if (p.id == "first_floor") p.name = "upper slab"; }   // no storey by role or by name
    const auto fallback = service.plan(v.validate(g, true, asked));
    h.check("C4_without_a_storey_by_role_or_name_the_primitive_concept_is_used_and_says_so", fallback.ok && fallback.plan.provider_id == "primitive-concept" && fallback.plan.validate().empty()
            && fallback.construction.kind != nexa::planning::ProviderSelection::Kind::Supported, fallback.ok ? fallback.construction.reason : fallback.detail); }
  { PhysicalGraph g = storeyed(); for (auto& p : g.parts) if (p.role == PartRole::Level) p.role = PartRole::StructuralElement;   // the 7B's answer of 2026-09-13
    const auto byName = service.plan(v.validate(g, true, asked));
    h.check("C4_storeys_named_ground_and_first_floor_raise_the_envelope_whatever_the_role", byName.ok && byName.plan.provider_id == "storey-envelope"); }
  h.check("C4_the_same_understanding_gives_the_same_plan", service.plan(u).plan.toJson() == chosen.plan.toJson());
  {
    LogSink sink; nexa::creation::UserEdits none; nexa::creation::SynthesisState state;
    nexa::creation::Synthesiser synth(chosen.plan, sink, none);
    bool allOk = true; std::string why;
    for (const auto& o : synth.runAll(state)) if (!o.ok) { allOk = false; why = std::string(nexa::creation::stageName(o.stage)) + ": " + o.detail; }
    h.check("C5_the_envelope_builds_into_an_ordinary_world", allOk, why);
    const auto& w = sink.world;
    nexa::foundation::Id door = nexa::foundation::kNoId, walls = nexa::foundation::kNoId, ground = nexa::foundation::kNoId, first = nexa::foundation::kNoId;
    for (const auto& [id, e] : w.entities()) { if (e.name == "front door") door = id; if (e.name == "external walls") walls = id; if (e.name == "ground floor") ground = id; if (e.name == "first floor") first = id; }
    bool doorUnderWalls = false;
    for (nexa::foundation::Id cur = door; cur != nexa::foundation::kNoId && w.hasEntity(cur); cur = w.entity(cur).parent) if (cur == walls) doorUnderWalls = true;
    h.check("C5_in_the_world_the_door_hangs_under_the_walls_and_the_floors_differ_in_height", door != nexa::foundation::kNoId && doorUnderWalls
            && first != nexa::foundation::kNoId && ground != nexa::foundation::kNoId && w.entity(first).local.position.z > w.entity(ground).local.position.z + 2.0);
    h.check("C5_the_world_has_every_planned_entity", w.entities().size() == chosen.plan.entities.size(), std::to_string(w.entities().size()) + " vs " + std::to_string(chosen.plan.entities.size()));
  }
  // ---- the owner's own run (7B, 2026-09-12 22:47, kept unchanged as a fixture): foundation by name, roof by name,
  //      no wall part (the walls belong to the storeys), joists as members under a storey, siding on the walls,
  //      roofing on the roof, flooring on its storey, and an assumed door because the model named no opening
  if (argc > 2) {
    std::ifstream in(argv[2]); Json j = Json::parse(in); PhysicalGraph g; auto rd = fromJson(j, g);
    Expectations home; home.requested_head = "home"; home.requested_subject = "small two-storey family home";
    const auto uo = v.validate(g, true, home);
    const auto cpo = planConstruction(planner.plan(uo));
    auto hostOf = [&](const std::vector<nexa::planning::Attached>& v2, const std::string& id) -> std::string { for (const auto& a : v2) if (a.part_id == id) return a.host_kind + ":" + a.host; return "-"; };
    h.check("C6_the_owners_run_reads_as_a_building", rd.ok && cpo.hasEnvelope() && cpo.levels.size() == 2 && cpo.levels[0].part_id == "ground_floor" && cpo.foundation_part_id == "foundation_2"
            && cpo.roof && cpo.roof->part_id == "roof_trusses" && !cpo.walls.empty() && cpo.walls[0].part_id == "ground_floor"
            && hostOf(cpo.members, "floor_joists") == "level:ground_floor" && hostOf(cpo.layers, "siding") == "walls:" && hostOf(cpo.layers, "roofing_material") == "roof:roof_trusses"
            && hostOf(cpo.layers, "flooring") == "level:first_floor" && cpo.placed.empty(),
            "foundation=" + cpo.foundation_part_id + " roof=" + (cpo.roof ? cpo.roof->part_id : std::string("-")) + " walls=" + (cpo.walls.empty() ? std::string("-") : cpo.walls[0].part_id)
            + " joists=" + hostOf(cpo.members, "floor_joists") + " siding=" + hostOf(cpo.layers, "siding") + " flooring=" + hostOf(cpo.layers, "flooring") + " placed=" + std::to_string(cpo.placed.size()));
    auto ro = provider.raise(cpo);
    bool assumedDoor = false, roofSlopes = false; for (const auto& e : ro.plan.entities) { if (e.name == "assumed door (assumed)") assumedDoor = true; if (e.key == "roof_trusses/east slope") roofSlopes = true; }
    h.check("C6_the_envelope_gets_an_assumed_door_and_the_named_roof_gets_slopes", ro.ok && ro.plan.validate().empty() && assumedDoor && roofSlopes, ro.ok ? (ro.plan.validate().empty() ? std::string() : ro.plan.validate().front()) : ro.detail);
    const auto through = service.plan(uo);
    h.check("C6_through_the_registry_the_owners_run_is_supported_by_the_envelope", through.ok && through.plan.provider_id == "storey-envelope", through.ok ? through.construction.reason : through.detail);
  }

  // ---- the owner's run of 2026-09-13 08:00 (7B): both floors came back as structural elements; by their names they
  //      are storeys (a derivation with provenance), so the envelope is raised; roof deck by name; shingles on it; siding on the walls
  if (argc > 3) {
    std::ifstream in(argv[3]); Json j = Json::parse(in); PhysicalGraph g; auto rd = fromJson(j, g);
    Expectations home; home.requested_head = "home"; home.requested_subject = "small two-storey family home";
    const auto system = planner.plan(v.validate(g, true, home));
    const auto cpo = planConstruction(system);
    auto hostOf = [&](const std::vector<nexa::planning::Attached>& v2, const std::string& id) -> std::string { for (const auto& a : v2) if (a.part_id == id) return a.host_kind + ":" + a.host; return "-"; };
    bool saidByName = false; for (const auto& s : system.uncertainty) if (s.find("treated as a storey by its name") != std::string::npos) saidByName = true;
    h.check("C7_storeys_named_as_storeys_raise_the_envelope_even_when_the_model_called_them_structure", rd.ok && cpo.hasEnvelope() && cpo.levels.size() == 2
            && cpo.levels[0].part_id == "ground_floor" && cpo.foundation_part_id == "foundation_2" && cpo.roof && cpo.roof->part_id == "roof_deck"
            && hostOf(cpo.layers, "shingles") == "roof:roof_deck" && hostOf(cpo.layers, "siding") == "walls:" && hostOf(cpo.members, "floor_joists").rfind("level:", 0) == 0 && saidByName,
            "levels=" + std::to_string(cpo.levels.size()) + " foundation=" + cpo.foundation_part_id + " roof=" + (cpo.roof ? cpo.roof->part_id : std::string("-")) + " shingles=" + hostOf(cpo.layers, "shingles") + " joists=" + hostOf(cpo.members, "floor_joists"));
  }

  // ---- control: nothing storeyed, no envelope, and the registry never considers the envelope for it
  { PhysicalGraph g; g.subject = "engine"; g.requested_subject = "engine"; PhysicalPart p; p.id = "piston"; p.name = "piston"; p.role = PartRole::Mechanism; g.parts.push_back(p); g.completed = {Pass::Systems, Pass::Outline};
    const auto system = planner.plan(v.validate(g, true, {}));
    const auto none = planConstruction(system);
    const auto sel = registry->selectConstruction(system);
    h.control("F_an_engine_has_no_storey_and_gets_no_envelope", !none.hasEnvelope() && !none.limitations.empty() && sel.provider_id != "storey-envelope"
              && std::any_of(sel.considered.begin(), sel.considered.end(), [](const std::string& c) { return c.find("storey-envelope: not considered") != std::string::npos; })); }
  return h.finish(result);
}
