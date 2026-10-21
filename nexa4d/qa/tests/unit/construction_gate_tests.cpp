// Checkpoint N7: the construction gate. What was understood is judged complete for the storeyed-dwelling scope only
// when foundation, storeys, exterior walls, door, windows, a staircase joining the storeys, roof, hosted openings and a
// support path to the foundation are all understood - never assumed, never counted from entities. Only then may the
// product say "built"; otherwise the wording is "a coarse concept is ready; structure and geometry remain incomplete".
// Save and reload keep the semantic graph and produce an equivalent generated world.
//
//   argv[1]  result json     argv[2]  scratch dir     argv[3]  the owner's 7B run of 2026-09-13 08:00 (fixture)
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/application/construction_admission.hpp"
#include "nexa/creation/procedural/storey_envelope.hpp"
#include "nexa/creation/standard_providers.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/knowledge/validator.hpp"
#include "nexa/transactions/transaction_log.hpp"
#include "nexa/world/world.hpp"

using namespace nexa::knowledge;
using nexa::application::NexaApplication;
using nexa::application::PlanOutcome;
using nexa::application::SemanticPlanner;
using nexa::application::UnderstandingResult;
using nexa::application::WorldPlanningService;
using nexa::foundation::Json;

namespace {

PhysicalGraph complete() {
  PhysicalGraph g;
  g.subject = "small two-storey family home"; g.requested_subject = g.subject; g.purpose = "shelter a family"; g.source_prompt = "Create a small two-storey family home with a ground floor and a first floor.";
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
                     {"ground_floor", "walls", "", RelationType::Supports, Axis::None}, {"walls", "first_floor", "", RelationType::Supports, Axis::None},
                     {"front_door", "walls", "", RelationType::OpensThrough, Axis::None}, {"windows", "walls", "", RelationType::OpensThrough, Axis::None},
                     {"staircase", "ground_floor", "", RelationType::Connects, Axis::None}, {"staircase", "first_floor", "", RelationType::Connects, Axis::None},
                     {"roof", "first_floor", "", RelationType::Above, Axis::Z}};
  g.completed = {Pass::Systems, Pass::Outline, Pass::Hierarchy, Pass::Relationships, Pass::Dimensions};
  return g;
}
struct LogSink final : nexa::creation::IWorldSink {
  nexa::world::World world{"test"}; nexa::transactions::TransactionLog log;
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override { return log.apply(world, cs); }
};
nexa::world::World build(const nexa::planning::CreationPlan& plan) {
  LogSink sink; nexa::creation::UserEdits none; nexa::creation::SynthesisState state; nexa::creation::Synthesiser synth(plan, sink, none);
  for (const auto& o : synth.runAll(state)) if (!o.ok) throw std::runtime_error(o.detail);
  return sink.world;
}
bool anyContains(const std::vector<std::string>& v, const std::string& x) { for (const auto& s : v) if (s.find(x) != std::string::npos) return true; return false; }

}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "construction-gate-result.json";
  const std::string scratch = argc > 2 ? argv[2] : "scratch"; std::filesystem::create_directories(scratch);
  Validator v({"box"});
  Expectations asked; asked.requested_head = "home"; asked.requested_subject = "small two-storey family home";
  auto planner = std::make_shared<SemanticPlanner>();
  WorldPlanningService service(planner, nexa::creation::standardRegistry());
  nexa::creation::procedural::StoreyEnvelopeProvider envelope;

  // ---- a complete understanding passes the gate; the product may say built
  { const auto u = v.validate(complete(), true, asked); const PlanOutcome o = service.plan(u);
    h.check("G1_a_complete_storeyed_dwelling_passes_the_construction_gate", o.ok && o.gate.passed && o.gate.scope == "storeyed dwelling envelope" && o.gate.missing.empty() && o.gate.present.size() >= 9,
            o.gate.toJson().dump());
    h.check("G1_completeness_is_checked_for_the_scope_and_the_result_may_be_called_built", o.assessment.of(Dimension::PhysicalSystemCompleteness) == Outcome::Pass && o.assessment.generation_status == Generation::GeometryGenerated && o.built()
            && u.assessment.of(Dimension::PhysicalSystemCompleteness) == Outcome::NotChecked);
    UnderstandingResult r; r.ok = true; r.validated = u; NexaApplication::recordSelection(r, o);
    // N7A.5: the wording no longer says "is built". It names the level reached and, in the same sentence, what has
    // NOT been established - so a coarse envelope of the right size can never read like an engineered object.
    const std::string line = NexaApplication::statusLine(r);
    h.check("G1_the_status_line_names_the_level_reached_and_never_says_more_than_that",
            line.rfind("Your small two-storey family home reached GEOMETRY_GENERATED", 0) == 0
            && line.find("not simulated") != std::string::npos
            && line.find("not checked against a reference") != std::string::npos
            && line.find("not engineering-verified") != std::string::npos
            && line.find(" is built") == std::string::npos, line); }

  // ---- what an assumption fills in does not count: no door named -> the gate fails on the door, the envelope still assumes one
  { PhysicalGraph g = complete(); g.parts.erase(std::remove_if(g.parts.begin(), g.parts.end(), [](const PhysicalPart& p) { return p.id == "front_door"; }), g.parts.end());
    g.relationships.erase(std::remove_if(g.relationships.begin(), g.relationships.end(), [](const PhysicalRelation& r) { return r.from == "front_door"; }), g.relationships.end());
    const auto u = v.validate(g, true, asked); const PlanOutcome o = service.plan(u);
    bool assumedDoor = std::any_of(o.plan.entities.begin(), o.plan.entities.end(), [](const nexa::planning::PlannedEntity& e) { return e.name.find("assumed door") != std::string::npos; });
    h.check("G2_an_assumed_door_does_not_pass_the_gate_for_a_door", o.ok && !o.gate.passed && anyContains(o.gate.missing, "door") && !anyContains(o.gate.missing, "windows") && o.gate.present.size() >= 8, o.gate.toJson().dump());
    h.check("G2_the_result_stays_a_concept_and_the_wording_says_so", o.assessment.of(Dimension::PhysicalSystemCompleteness) == Outcome::Fail && o.assessment.generation_status == Generation::SemanticOutline && !o.built()
            && anyContains(o.plan.limitations, "incomplete: door"));
    UnderstandingResult r; r.ok = true; r.validated = u; NexaApplication::recordSelection(r, o);
    const std::string line = NexaApplication::statusLine(r);
    h.check("G2_the_status_line_is_the_honest_concept_wording", line.rfind("NEXA understood the small two-storey family home but could not build it yet", 0) == 0 && line.find("door") != std::string::npos, line);
    (void)assumedDoor; }

  // ---- each requirement is judged on relations, not names alone
  // Owner ruling 2026-10-02: with exactly two floors a staircase joins those two - NEXA's own reasoning (derived), never
  // a question. With three, which two it joins is a real question, and the requirement still fails on the relations.
  { PhysicalGraph g = complete(); g.relationships.erase(std::remove_if(g.relationships.begin(), g.relationships.end(), [](const PhysicalRelation& r) { return r.type == RelationType::Connects; }), g.relationships.end());
    const auto o = service.plan(v.validate(g, true, asked));
    int derived = 0; for (const auto& r : o.system.relations) if (r.type == "connects" && r.from == "staircase" && r.provenance == "derived") ++derived;
    h.check("G3_with_two_floors_a_staircase_that_connects_nothing_is_joined_to_both_by_nexa", anyContains(o.gate.present, "staircase") && derived == 2, std::to_string(derived)); }
  { PhysicalGraph g = complete(); g.relationships.erase(std::remove_if(g.relationships.begin(), g.relationships.end(), [](const PhysicalRelation& r) { return r.type == RelationType::Connects; }), g.relationships.end());
    PhysicalPart second; second.id = "second_floor"; second.name = "second floor"; second.system = "structure"; second.role = PartRole::Level; second.parent = "walls"; g.parts.push_back(second);
    g.relationships.push_back({"second_floor", "first_floor", "", RelationType::Above, Axis::Z}); g.relationships.push_back({"walls", "second_floor", "", RelationType::Supports, Axis::None});
    const auto o = service.plan(v.validate(g, true, asked));
    h.check("G3_with_three_floors_a_staircase_that_connects_nothing_fails_the_staircase_requirement", !o.gate.passed && anyContains(o.gate.missing, "staircase"), o.gate.toJson().dump()); }
  { PhysicalGraph g = complete(); g.relationships.erase(std::remove_if(g.relationships.begin(), g.relationships.end(), [](const PhysicalRelation& r) { return r.type == RelationType::Supports && r.to == "walls"; }), g.relationships.end());
    const auto o = service.plan(v.validate(g, true, asked));
    h.check("G3_a_broken_support_chain_fails_the_load_path_requirement", !o.gate.passed && anyContains(o.gate.missing, "support path")); }
  { PhysicalGraph g = complete(); for (auto& r : g.relationships) if (r.from == "windows" && r.type == RelationType::OpensThrough) r.type = RelationType::AdjacentTo;
    // put on a storey, not in a wall: a storey says where, not what it is in, so nothing hosts them (an opening the answer
    // put IN a wall opens through it, and one placed nowhere goes in the only wall, since 2026-10-21 / 2026-10-02)
    for (auto& p : g.parts) if (p.id == "windows") p.parent = "first_floor";
    const auto o = service.plan(v.validate(g, true, asked));
    h.check("G3_an_opening_not_hosted_by_a_wall_fails_the_hosting_requirement", !o.gate.passed && anyContains(o.gate.missing, "hosted") && anyContains(o.gate.missing, "windows")); }
  { PhysicalGraph g = complete(); g.parts.erase(std::remove_if(g.parts.begin(), g.parts.end(), [](const PhysicalPart& p) { return p.id == "first_floor" || p.id == "staircase"; }), g.parts.end());
    g.relationships.erase(std::remove_if(g.relationships.begin(), g.relationships.end(), [](const PhysicalRelation& r) { return r.from == "first_floor" || r.to == "first_floor" || r.from == "staircase" || r.from == "roof"; }), g.relationships.end());
    g.relationships.push_back({"roof", "ground_floor", "", RelationType::Above, Axis::Z});
    const auto o = service.plan(v.validate(g, true, asked));
    h.check("G3_a_single_storey_needs_no_staircase", o.ok && !anyContains(o.gate.missing, "staircase"), o.gate.toJson().dump()); }

  // ---- N7A.1, found in the three 7B acceptance runs of 2026-09-13: the gate reported "exterior walls" present
  //      because 'floor_joists supports first_floor'. A member that carries a storey is not the walls.
  { PhysicalGraph g = complete();
    g.parts.erase(std::remove_if(g.parts.begin(), g.parts.end(), [](const PhysicalPart& p) { return p.id == "walls"; }), g.parts.end());
    g.relationships.erase(std::remove_if(g.relationships.begin(), g.relationships.end(), [](const PhysicalRelation& r) { return r.from == "walls" || r.to == "walls"; }), g.relationships.end());
    PhysicalPart joists; joists.id = "floor_joists"; joists.name = "floor joists"; joists.system = "structure"; joists.role = PartRole::StructuralElement; g.parts.push_back(joists);
    g.relationships.push_back({"floor_joists", "first_floor", "", RelationType::Supports, Axis::None});
    g.relationships.push_back({"foundation", "floor_joists", "", RelationType::Supports, Axis::None});
    const auto o = service.plan(v.validate(g, true, asked));
    h.check("G7_a_structural_member_that_carries_a_storey_is_not_the_walls", !o.gate.passed && anyContains(o.gate.missing, "exterior walls") && !anyContains(o.gate.present, "exterior walls"),
            o.gate.toJson().dump());
    // and the wall requirement still passes for a real wall that only carries a storey (no opening of its own)
    PhysicalGraph w = g; PhysicalPart wall; wall.id = "external_walls"; wall.name = "external walls"; wall.system = "envelope"; wall.role = PartRole::StructuralElement; w.parts.push_back(wall);
    w.relationships.push_back({"external_walls", "first_floor", "", RelationType::Supports, Axis::None});
    const auto o2 = service.plan(v.validate(w, true, asked));
    h.check("G7_a_real_wall_that_carries_a_storey_still_counts", anyContains(o2.gate.present, "exterior walls")); }

  // ---- a capability that declares no gate can never be called built; and the primitive concept, which since the
  //      vertical slice of 2026-09-25 declares one, refuses an unsized piston by its own scope rather than by default
  { PhysicalGraph e; e.subject = "engine"; e.requested_subject = "engine"; PhysicalSystem s; s.id = "core"; s.name = "Core"; e.systems.push_back(s);
    PhysicalPart p; p.id = "piston"; p.name = "piston"; p.system = "core"; p.role = PartRole::Mechanism; e.parts.push_back(p); e.completed = {Pass::Systems, Pass::Outline, Pass::Hierarchy, Pass::Relationships};
    struct Gateless final : nexa::planning::IConstructionProvider {
      nexa::planning::CapabilityDescriptor describe() const override { nexa::planning::CapabilityDescriptor d; d.provider_id = "gateless"; d.version = "1"; d.provides = {"concept.part-entity/v1", "assembly.hierarchy/v1"}; d.quality = 0.9; d.degraded_output_kind = "one box, for the test"; return d; }
      nexa::planning::PlanResult build(const nexa::planning::PhysicalSystemPlan& g) override {
        nexa::planning::PlanResult r; r.ok = true; r.plan.purpose = "a test"; r.plan.strategy = "one box";
        r.plan.entities.push_back({"root", g.subject, g.subject_type, "", Json{{"bounding", {{"x", 1.0}, {"y", 1.0}, {"z", 1.0}}}}});
        r.plan.timeline = Json{{"duration_s", 1.0}, {"states", Json::array({Json{{"name", "as understood"}, {"t", 0.0}}})}};
        return r; }
    };
    auto gateless = std::make_shared<nexa::planning::CapabilityRegistry>(); gateless->addConstruction(std::make_shared<Gateless>());
    WorldPlanningService without(planner, gateless);
    const auto o = without.plan(v.validate(e, true, {}));
    h.check("G4_a_capability_without_a_gate_never_passes_one", o.ok && !o.gate.passed && !o.built() && o.assessment.generation_status == Generation::SemanticOutline && anyContains(o.gate.missing, "completeness gate"), o.ok ? o.gate.toJson().dump() : o.detail);
    const auto p2 = service.plan(v.validate(e, true, {}));
    h.check("G4_the_primitive_concept_refuses_an_unsized_part_by_its_own_gate", p2.ok && p2.construction.provider_id == "primitive-concept" && !p2.gate.passed && !p2.built()
            && anyContains(p2.gate.missing, "piston") && anyContains(p2.gate.missing, "size") && !anyContains(p2.gate.missing, "completeness gate"), p2.ok ? p2.gate.toJson().dump() : p2.detail); }

  // ---- save and reload: the same semantic graph, an equivalent generated world, the gate remembered
  { const auto u = v.validate(complete(), true, asked); const PlanOutcome o = service.plan(u, 1);
    UnderstandingResult r; r.ok = true; r.validated = u; r.anchor = nexa::application::anchorFor(complete().source_prompt); NexaApplication::recordSelection(r, o);
    const std::string path = scratch + "/complete-home.json";
    NexaApplication plain(nullptr); UnderstandingResult back;
    const bool loaded = NexaApplication::save(r, path) && plain.load(path, back);
    const PlanOutcome o2 = service.plan(back.validated, 1);
    const auto w1 = build(o.plan), w2 = build(o2.plan);
    h.check("G5_save_and_reload_keep_the_semantic_graph_and_the_gate", loaded && toJson(back.validated.graph) == toJson(u.graph) && back.construction_gate.passed && back.validated.assessment.generation_status == Generation::GeometryGenerated
            && back.validated.assessment.of(Dimension::PhysicalSystemCompleteness) == Outcome::Pass, loaded ? back.construction_gate.toJson().dump() : "not loaded");
    h.check("G5_the_reloaded_understanding_builds_an_equivalent_generated_world", o2.ok && w1.canonicalDump() == w2.canonicalDump() && w1.entities().size() == w2.entities().size()); }

  // ---- the owner's own 7B run of 2026-09-13 08:00: what the gate says about the live house as it stands
  if (argc > 3) {
    std::ifstream in(argv[3]); Json j = Json::parse(in); PhysicalGraph g; auto rd = fromJson(j, g);
    const auto o = service.plan(v.validate(g, true, asked));
    h.check("G6_the_owners_live_house_is_honestly_a_concept_not_built", rd.ok && o.ok && !o.gate.passed && anyContains(o.gate.missing, "door") && anyContains(o.gate.missing, "windows") && anyContains(o.gate.missing, "staircase")
            && o.assessment.generation_status == Generation::SemanticOutline, o.gate.toJson().dump()); }

  // Admission is shared by CLI and Studio and is stricter than selecting a provider.
  {
    const auto u = v.validate(complete(), true, asked); auto o = service.plan(u, 7);
    const auto admission = nexa::application::admitConstruction(u, o);
    h.check("B1_complete_recorded_scope_is_admitted", admission.accepted, admission.message());
    if (admission.accepted) {
      const auto world = build(o.plan);
      const auto restored = nexa::world::World::fromJson(Json::parse(world.dump()));
      h.check("B1_admitted_world_survives_serialization", restored.canonicalDump() == world.canonicalDump());
    }
    auto stale = u; stale.graph.parts.front().id = "changed_foundation";
    auto oldPlan = o;
    h.check("B2_stale_PASS_cannot_admit_invalid_references", !nexa::application::admitConstruction(stale, oldPlan).accepted);
  }
  {
    auto graph = complete(); PhysicalPart room; room.id = "bedroom"; room.name = "bedroom"; room.system = "structure";
    room.parent = "first_floor"; room.role = PartRole::Space; graph.parts.push_back(room);
    auto u = v.validate(graph, true, asked); auto o = service.plan(u);
    // Until storey-envelope v3 this case proved the defect: a room demanded spatial.space-layout/v1, nothing in the
    // repository supplied it, and the request was refused. The demand is still right; what changed is that it can now
    // be met. So the check is no longer "is it refused" but "is the room actually a room" - it must have its own
    // region with real floor area and a door, and it must NOT have fallen back to a placed primitive.
    h.check("B3_a_room_still_requires_a_space_layout_capability", o.system.requiresCapability("spatial.space-layout/v1"));
    const auto room_admission = nexa::application::admitConstruction(u, o);
    h.check("B3_a_room_can_now_be_admitted", room_admission.accepted, room_admission.message());
    const auto& space_layout = o.plan.solver_report.contains("space_layout") ? o.plan.solver_report.at("space_layout") : Json::object();
    h.check("B3_the_room_was_laid_out", space_layout.value("complete", false), o.plan.solver_report.dump());
    h.check("B3_the_room_has_floor_area_and_a_way_in", [&] {
      if (!space_layout.contains("regions")) return false;
      for (const auto& region : space_layout.at("regions"))
        if (region.value("part_id", std::string()) == "bedroom")
          return region.value("area_m2", 0.0) > 1.0 && !region.value("access_wall_id", std::string()).empty();
      return false;
    }(), space_layout.dump());
  }
  {
    PhysicalGraph graph; graph.subject = "home"; graph.systems = {{"structure", "Structure", ""}}; graph.completed = {Pass::Systems};
    auto u = v.validate(graph, true, {}); auto o = service.plan(u);
    h.check("B4_systems_only_preview_is_not_construction", !nexa::application::admitConstruction(u, o).accepted);
  }
  {
    auto u = v.validate(complete(), true, asked); auto o = service.plan(u);
    o.plan.solver_report = Json{{"complete", false}};
    h.check("B5_incomplete_solver_cannot_admit_a_world", !nexa::application::admitConstruction(u, o).accepted);
    nexa::application::CompletionReport report;
    auto revised = service.planWithCompletion(u, {}, {}, report, 23);
    h.check("B6_completion_keeps_caller_generation_revision", revised.plan.revision == 23);
  }

  // ---- controls
  { PhysicalGraph g = complete(); for (auto& p : g.parts) if (p.id == "roof") p.name = "top cover";   // no 'roof' word, but it is above the top storey: still a roof
    const auto o = service.plan(v.validate(g, true, asked));
    h.control("F_the_gate_reads_relations_before_names", o.gate.passed); }
  return h.finish(result);
}
