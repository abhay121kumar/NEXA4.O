// Checkpoint N3: provenance and generated lineage. Every world entity carries an origin record; a generated wall
// segment points to its semantic wall and the provider revision that made it; an assumed door is distinguishable from
// an understood door by origin, not by its name; save/load and undo preserve the lineage; a stray entity fails the
// audit; a world saved before origins existed migrates to legacy_unknown, never to a fabricated origin.
//
//   argv[1]  result json
//   argv[2]  the owner's 7B run of 2026-09-13 08:00 (fixture): it named no door or window, so the envelope assumed them
#include <fstream>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/creation/standard_providers.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/interaction/experience.hpp"
#include "nexa/knowledge/validator.hpp"
#include "nexa/transactions/transaction_log.hpp"
#include "nexa/world/migration.hpp"
#include "nexa/world/origin.hpp"
#include "nexa/world/world.hpp"

using namespace nexa::knowledge;
using nexa::application::SemanticPlanner;
using nexa::application::WorldPlanningService;
using nexa::foundation::Id;
using nexa::foundation::Json;
using nexa::foundation::kNoId;
using nexa::world::OriginKind;
using nexa::world::OriginRecord;
using nexa::world::World;

namespace {

struct LogSink final : nexa::creation::IWorldSink {
  World world{"test"};
  nexa::transactions::TransactionLog log;
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override { return log.apply(world, cs); }
};

PhysicalGraph storeyed() {
  PhysicalGraph g;
  g.subject = "small two-storey family home"; g.requested_subject = g.subject; g.purpose = "shelter a family";
  g.systems = {{"structure", "Structure", ""}, {"envelope", "Envelope", ""}};
  auto part = [&](const char* id, const char* name, const char* sys, PartRole role, const char* parent = "", int count = 1, Provenance prov = Provenance::ModelInferred) {
    PhysicalPart p; p.id = id; p.name = name; p.system = sys; p.role = role; p.parent = parent; p.count = count; p.provenance = prov; g.parts.push_back(p);
  };
  part("foundation", "foundation", "structure", PartRole::StructuralElement);
  part("ground_floor", "ground floor", "structure", PartRole::Level, "foundation", 1, Provenance::UserStated);
  part("first_floor", "first floor", "structure", PartRole::Level, "walls", 1, Provenance::UserStated);
  part("walls", "external walls", "envelope", PartRole::StructuralElement, "ground_floor");
  part("front_door", "front door", "envelope", PartRole::Opening, "walls");
  part("windows", "windows", "envelope", PartRole::Opening, "walls", 2);
  part("roof", "roof", "envelope", PartRole::StructuralElement, "walls");
  g.relationships = {{"first_floor", "ground_floor", "", RelationType::Above, Axis::Z}, {"foundation", "ground_floor", "", RelationType::Supports, Axis::None},
                     {"walls", "first_floor", "", RelationType::Supports, Axis::None}, {"front_door", "walls", "", RelationType::OpensThrough, Axis::None},
                     {"windows", "walls", "", RelationType::OpensThrough, Axis::None}, {"roof", "first_floor", "", RelationType::Above, Axis::Z}};
  g.completed = {Pass::Systems, Pass::Outline, Pass::Hierarchy, Pass::Relationships, Pass::Dimensions};
  return g;
}

World buildWorld(const nexa::planning::CreationPlan& plan, nexa::transactions::TransactionLog* keepLog = nullptr) {
  LogSink sink; nexa::creation::UserEdits none; nexa::creation::SynthesisState state;
  nexa::creation::Synthesiser synth(plan, sink, none);
  for (const auto& o : synth.runAll(state)) if (!o.ok) throw std::runtime_error(o.detail);
  if (keepLog) *keepLog = sink.log;
  return sink.world;
}
Id byName(const World& w, const std::string& name) { for (const auto& [id, e] : w.entities()) if (e.name == name) return id; return kNoId; }

}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "origin-result.json";
  Validator v({"box", "cylinder"});
  Expectations home; home.requested_head = "home"; home.requested_subject = "small two-storey family home";
  WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());

  // ---- the record itself round-trips through a component and through plan JSON
  { OriginRecord r; r.origin_id = "storey-envelope/walls/south_0"; r.kind = OriginKind::GeneratedPiece; r.semantic_entity_id = "walls"; r.source_claim_ids = {"claim-1"};
    r.provider_id = "storey-envelope"; r.provider_version = "2"; r.confidence = 0.6; r.generation_revision = 3;
    World w("t"); Id e = w.addEntity("x", "understood.piece"); w.addComponent(e, OriginRecord::kComponentType, r.toProps());
    auto back = nexa::world::originOf(w, e); auto fromJson = OriginRecord::fromJson(r.toJson());
    h.check("O1_an_origin_record_round_trips_through_a_component_and_through_json", back && fromJson && back->toJson() == r.toJson() && fromJson->toJson() == r.toJson()); }

  // ---- a built home: every entity has an origin; pieces point at their semantic part with the provider's revision
  const auto u = v.validate(storeyed(), true, home);
  const auto outcome = service.plan(u, 7);
  h.check("O2_the_plan_is_supported_and_every_planned_entity_carries_an_origin", outcome.ok && outcome.plan.provider_id == "storey-envelope"
          && std::all_of(outcome.plan.entities.begin(), outcome.plan.entities.end(), [](const nexa::planning::PlannedEntity& e) { return e.components.contains("origin"); }), outcome.ok ? "" : outcome.detail);
  nexa::transactions::TransactionLog log;
  World w = buildWorld(outcome.plan, &log);
  const auto audit = nexa::world::auditOrigins(w);
  h.check("O2_every_world_entity_has_an_origin_and_nothing_dangles", audit.clean() && audit.entities == w.entities().size(), audit.toJson().dump());
  {
    const Id seg = byName(w, "segment 1 of the south wall"); const Id walls = byName(w, "external walls"); const Id ground = byName(w, "ground floor"); const Id root = byName(w, "small two-storey home");
    auto so = nexa::world::originOf(w, seg); auto wo = nexa::world::originOf(w, walls); auto go = nexa::world::originOf(w, ground);
    h.check("O3_a_generated_wall_segment_points_to_its_semantic_wall_and_the_provider_revision", seg != kNoId && so && so->kind == OriginKind::GeneratedPiece && so->semantic_entity_id == "walls"
            && so->provider_id == "storey-envelope" && so->provider_version == "3" && so->generation_revision == 7, so ? so->toJson().dump() : "no origin");
    h.check("O3_the_semantic_wall_is_the_models_hypothesis_and_the_storey_the_person_named_is_user_stated", wo && wo->kind == OriginKind::ModelHypothesis && wo->semantic_entity_id == "walls" && wo->confidence == 0.5
            && go && go->kind == OriginKind::UserStated && go->confidence == 1.0);
    (void)root;
  }
  {
    // an understood door versus an assumed one: distinguishable by origin, whatever their names
    const Id door = byName(w, "front door"); auto d = nexa::world::originOf(w, door);
    PhysicalGraph g = storeyed(); g.parts.erase(std::remove_if(g.parts.begin(), g.parts.end(), [](const PhysicalPart& p) { return p.role == PartRole::Opening; }), g.parts.end());
    g.relationships.erase(std::remove_if(g.relationships.begin(), g.relationships.end(), [](const PhysicalRelation& r) { return r.type == RelationType::OpensThrough; }), g.relationships.end());
    const auto o2 = service.plan(v.validate(g, true, home), 1);
    World w2 = buildWorld(o2.plan);
    const Id assumed = byName(w2, "assumed door (assumed)"); auto a = nexa::world::originOf(w2, assumed);
    const auto audit2 = nexa::world::auditOrigins(w2);
    h.check("O4_an_assumed_door_carries_provider_assumption_with_an_assumption_id_and_names_the_wall_it_was_added_for", assumed != kNoId && a && a->kind == OriginKind::ProviderAssumption
            && a->assumption_id == "assumed-openings" && a->semantic_entity_id == "walls" && a->confidence < 0.5, a ? a->toJson().dump() : "no origin");
    h.check("O4_an_understood_door_is_a_model_hypothesis_not_an_assumption", door != kNoId && d && d->kind == OriginKind::ModelHypothesis && d->semantic_entity_id == "front_door");
    h.check("O4_the_assumed_world_audits_clean_too", audit2.clean() && audit2.by_kind[static_cast<int>(OriginKind::ProviderAssumption)] >= 1, audit2.toJson().dump());
    // a person selecting the assumed door is told so, in words
    const auto lines = nexa::interaction::inspect(w2, assumed).lines;
    // in a person's words (2026-10-02): NEXA assumed it, and for what - never the provider's or the assumption's id
    bool told = false; for (const auto& l : lines) if (l.find("Where it comes from:") == 0 && l.find("NEXA assumed it for the external walls") != std::string::npos && l.find("storey-envelope") == std::string::npos) told = true;
    h.check("O5_selecting_an_assumed_window_or_door_explains_that_it_was_assumed", told, lines.empty() ? "" : lines[lines.size() > 3 ? 3 : 0]);
  }
  // ---- save/load and undo preserve the lineage
  {
    World back = World::fromString(w.dump());
    h.check("O6_save_and_load_preserve_every_origin", back.canonicalDump() == w.canonicalDump() && nexa::world::auditOrigins(back).clean() && back.dump().find("nexa-world-v3") != std::string::npos);
    const Id seg = byName(w, "segment 1 of the south wall");
    const std::string before = w.canonicalDump();
    nexa::transactions::WorldChangeSet cs; cs.description = "drop a segment"; cs.ops.push_back(nexa::transactions::ops::removeEntity(seg));
    const auto applied = log.apply(w, cs);
    const bool gone = applied.ok() && !w.hasEntity(seg);
    const bool undone = log.undo(w) && w.hasEntity(seg) && nexa::world::originOf(w, seg) && nexa::world::originOf(w, seg)->kind == OriginKind::GeneratedPiece && w.canonicalDump() == before;
    h.check("O6_undo_restores_the_entity_with_its_origin_exactly", gone && undone);
  }
  // ---- migration: a v2 world (no origins) becomes v3 with legacy_unknown everywhere, never a fabricated origin
  {
    Json v2 = w.toJson(); v2["format"] = "nexa-world-v2"; v2["schema_version"] = 2;
    Json comps = Json::array(); for (const auto& c : v2["components"]) if (c["type"] != "origin") comps.push_back(c); v2["components"] = comps;
    for (auto& e : v2["entities"]) { Json ids = Json::array(); for (const auto& cid : e["components"]) { bool keep = false; for (const auto& c : comps) if (c["id"] == cid) keep = true; if (keep) ids.push_back(cid); } e["components"] = ids; }
    h.check("O7_the_stripped_document_is_detected_as_v2", nexa::world::migration::detectVersion(v2) == 2);
    World m = World::fromJson(v2);
    const auto am = nexa::world::auditOrigins(m);
    h.check("O7_a_v2_world_migrates_to_v3_with_legacy_unknown_on_every_entity", am.without_origin.empty() && am.by_kind[static_cast<int>(OriginKind::LegacyUnknown)] == m.entities().size()
            && am.by_kind[static_cast<int>(OriginKind::GeneratedPiece)] == 0 && m.validate().empty() && m.entities().size() == w.entities().size(), am.toJson().dump());
    const auto lines = nexa::interaction::inspect(m, byName(m, "external walls")).lines;
    bool honest = false; for (const auto& l : lines) if (l.find("Made before NEXA recorded origins") != std::string::npos) honest = true;
    h.check("O7_a_legacy_entity_says_its_origin_is_not_known", honest);
  }
  // ---- the owner's own run (7B, 2026-09-13 08:00), through the registry: it named no opening, so the envelope assumed them
  if (argc > 2) {
    std::ifstream in(argv[2]); Json j = Json::parse(in); PhysicalGraph g; auto rd = fromJson(j, g);
    const auto o = service.plan(v.validate(g, true, home), 1);
    World wo = buildWorld(o.plan);
    const auto ao = nexa::world::auditOrigins(wo);
    int assumedByName = 0, assumedByOrigin = 0;
    for (const auto& [id, e] : wo.entities()) { if (e.name.find("(assumed)") != std::string::npos) ++assumedByName; auto r = nexa::world::originOf(wo, id); if (r && r->kind == OriginKind::ProviderAssumption) ++assumedByOrigin; }
    h.check("O8_the_owners_run_audits_clean_and_every_assumed_piece_is_marked_by_origin", rd.ok && o.ok && ao.clean() && assumedByName > 0 && assumedByName == assumedByOrigin
            && ao.by_kind[static_cast<int>(OriginKind::GeneratedPiece)] > 0, ao.toJson().dump() + " named=" + std::to_string(assumedByName) + " byOrigin=" + std::to_string(assumedByOrigin));
  }
  // ---- controls
  { World s = w; Id stray = s.addEntity("chandelier", "understood.part", byName(s, "small two-storey home"));
    const auto as = nexa::world::auditOrigins(s);
    h.control("F_an_entity_without_an_origin_fails_the_audit", !as.clean() && as.without_origin.size() == 1 && as.without_origin[0] == stray); }
  { World s = w; Id piece = s.addEntity("loose piece", "understood.piece", byName(s, "small two-storey home"));
    OriginRecord r; r.kind = OriginKind::GeneratedPiece; r.semantic_entity_id = "chimney"; r.provider_id = "storey-envelope"; s.addComponent(piece, OriginRecord::kComponentType, r.toProps());
    const auto as = nexa::world::auditOrigins(s);
    h.control("F_a_piece_whose_semantic_part_does_not_exist_fails_the_audit", !as.clean() && as.dangling.size() == 1 && as.dangling[0] == piece); }
  h.control("F_the_kinds_are_the_eight_of_the_contract", nexa::world::originKindFrom("generated_piece") == OriginKind::GeneratedPiece && !nexa::world::originKindFrom("guess") && nexa::world::kOriginKinds == 8);
  return h.finish(result);
}
