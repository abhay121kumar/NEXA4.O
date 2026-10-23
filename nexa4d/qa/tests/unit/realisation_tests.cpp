// realized_by on a REAL answer: who says it, how it is recorded, and what it does to the geometry.
//
// The fixture is the owner's saved 7B answer of 2026-09-20 (tests/fixtures/relations/7b-two-storey-no-levels-20260920.json):
// eight parts, no level, and a load chain the model stated itself - foundation -> structural frame -> floors -> rooms.
// Level completion adds ground_floor and first_floor from the request's "two-storey". Nothing then says which thing is the
// floor of either.
//
// The boundaries these checks hold (owner ruling 2026-09-24):
//   - the KNOWLEDGE layer ranks candidates and asks; it answers nothing
//   - the PROVIDER chooses among the candidates it is given and records a ProviderAssumption; it reasons about nothing
//   - the understanding and the universal plan are untouched by the choice (U5, C4)
//   - the EVIDENCE gate never sees the choice; the DESIGN verdict does; admission still reads the gate
//   - the chosen part owns the slab geometry, in the built world, one slab per storey it realises
//
// Owner ruling 2026-10-02 (evidence wins), which changed the staircase checks below and nothing else: with exactly two
// floors, what a staircase joins is NEXA's own knowledge, worked out and written with provenance derived
// (derivations.hpp rule 3), never a provider decision and never a question. The provider still decides what a way
// between floors joins when NEXA cannot tell - three floors (Q6b') - and it still writes nothing anywhere.
//
// Owner ruling 2026-10-22 (never ask first: assume by a reason, build, say it), which moved sections 1-4 and changed
// nothing they hold: the boundaries above are the builder's, on the plan before NEXA takes its choices
// (planAndComplete). On the one path the Studio and the CLI run (planWithCompletion), NEXA then takes the builder's
// choice as its own assumption when the thing can then be built - derived, worked out by NEXA, said in the account -
// and asks the person nothing (section 6). Until then V3's refusal reached the person as "What carries the ground
// floor?" (the owner's run of 22 Oct 12:46). When something else still stops the build, nothing is taken (Q6b').
//
//   argv[1] result json      argv[2] the 7B fixture
#include <cmath>
#include <fstream>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/application/assumptions_account.hpp"
#include "nexa/application/construction_admission.hpp"
#include "nexa/application/open_questions.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/application/request_anchor.hpp"
#include "nexa/creation/standard_providers.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/foundation/geometry.hpp"
#include "nexa/knowledge/relations.hpp"
#include "nexa/transactions/transaction_log.hpp"
#include "nexa/world/geometry_query.hpp"
#include "nexa/world/origin.hpp"

using namespace nexa::knowledge;
using nexa::application::anchorFor;
using nexa::application::CompletionReport;
using nexa::application::PlanOutcome;
using nexa::application::SemanticPlanner;
using nexa::application::WorldPlanningService;
using nexa::foundation::Aabb;
using nexa::foundation::coverageOf;
using nexa::foundation::RectXY;
using nexa::foundation::Json;

namespace {

struct LogSink final : nexa::creation::IWorldSink {
  nexa::world::World world{"realisation-proof"};
  nexa::transactions::TransactionLog log;
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override { return log.apply(world, cs); }
};

nexa::world::World Build(const nexa::planning::CreationPlan& plan, std::string& why) {
  LogSink sink; nexa::creation::UserEdits none; nexa::creation::SynthesisState state; nexa::creation::Synthesiser synth(plan, sink, none);
  for (const auto& o : synth.runAll(state)) if (!o.ok) { why = o.detail; break; }
  return sink.world;
}

int Edges(const PhysicalGraph& g, RelationType t) {
  int n = 0; for (const auto& r : g.relationships) if (r.type == t) ++n; return n;
}
bool Has(const std::vector<std::string>& v, const std::string& needle) {
  for (const auto& s : v) if (s.find(needle) != std::string::npos) return true; return false;
}
double R6(double v) { return std::round(v * 1e6) / 1e6; }

}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "realisation-result.json";
  if (argc < 3) { h.check("fixture_path_given", false, "argv[2] must be the 7B fixture"); return h.finish(result); }

  // ---- the semantics, before any fixture: a region is realised by matter, never the other way about
  {
    PhysicalGraph g; g.subject = "block"; g.systems = {{"s", "S", ""}};
    auto part = [&](const char* id, PartRole role) { PhysicalPart p; p.id = id; p.name = id; p.system = "s"; p.role = role; g.parts.push_back(p); };
    part("deck", PartRole::Level); part("cabin", PartRole::Space); part("plate", PartRole::StructuralElement);
    g.completed = {Pass::Systems, Pass::Outline, Pass::Hierarchy, Pass::Relationships, Pass::Dimensions};
    auto edge = [&](const char* from, const char* to) { PhysicalRelation r; r.from = from; r.to = to; r.type = RelationType::RealizedBy; g.relationships.push_back(r); };
    auto roleFaults = [&](const PhysicalGraph& gg) { int n = 0; for (const auto& d : Validator().validate(gg, true, {}).diagnostics) if (d.code == "REALIZED_BY_ROLE") ++n; return n; };
    { auto ok = g; edge("deck", "plate"); ok = g; g.relationships.clear();
      h.check("S1_a_level_realised_by_a_structural_part_is_well_typed", roleFaults(ok) == 0); }
    { auto rm = g; PhysicalRelation r; r.from = "cabin"; r.to = "plate"; r.type = RelationType::RealizedBy; rm.relationships.push_back(r);
      h.check("S1_a_space_realised_by_a_structural_part_is_well_typed_too", roleFaults(rm) == 0); }
    { auto bad = g; PhysicalRelation r; r.from = "plate"; r.to = "deck"; r.type = RelationType::RealizedBy; bad.relationships.push_back(r);
      h.check("S2_matter_realised_by_a_region_is_a_role_fault", roleFaults(bad) == 1); }
    { auto bad = g; PhysicalRelation r; r.from = "deck"; r.to = "cabin"; r.type = RelationType::RealizedBy; bad.relationships.push_back(r);
      h.check("S2_a_region_realised_by_another_region_is_a_role_fault", roleFaults(bad) == 1); }
    h.check("S3_the_spec_says_constitutes_not_associated", std::string(specOf(RelationType::RealizedBy).meaning).find("CONSTITUTES") != std::string::npos
            && std::string(specOf(RelationType::RealizedBy).meaning).find("Not association") != std::string::npos);
  }

  // ---- the real answer
  std::ifstream in(argv[2]); Json j = Json::parse(in); PhysicalGraph g; auto rd = fromJson(j, g);
  h.check("F0_the_7B_answer_loads", rd.ok && g.parts.size() == 8, std::to_string(g.parts.size()) + " parts");
  auto u = Validator().validate(g, true, anchorFor(g.source_prompt).expectations());
  WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
  CompletionReport report;
  // the builder's plan, before NEXA takes its choices (section 6 runs the one path that does)
  PlanOutcome out = service.planAndComplete(u, {}, {}, report, 1);
  int levels = 0; for (const auto& p : u.graph.parts) if (p.role == PartRole::Level) ++levels;
  h.check("F1_the_request_count_became_two_levels", levels == 2, std::to_string(levels));

  // ---- 1. the knowledge layer asks, ranked, and answers nothing
  {
    const auto qs = openRelationQuestions(u.graph);
    std::vector<RelationQuestion> real; for (const auto& q : qs) if (q.kind == RelationQuestion::Kind::Realisation) real.push_back(q);
    h.check("K1_each_unrealised_level_is_an_open_question", real.size() == 2, std::to_string(real.size()));
    // the knowledge layer hands over every structural element in the ANSWER'S order and ranks nothing: ordering by
    // "carries the rooms" here would derive constitution from support through the back door
    h.check("K1_knowledge_ranks_nothing_candidates_come_in_the_answers_order",
            !real.empty() && real[0].allowed_ids == std::vector<std::string>{"foundation_2", "structural_frame_2", "roof_2", "walls_2", "floors_2"},
            real.empty() ? "none" : [&] { std::string j; for (const auto& id : real[0].allowed_ids) j += id + " "; return j; }());
    h.check("K1_every_structural_part_is_a_candidate_none_is_excluded", !real.empty() && real[0].allowed_ids.size() == 5, real.empty() ? "" : std::to_string(real[0].allowed_ids.size()));
    h.check("K1_the_question_says_why_in_words", !real.empty() && real[0].why.find("nothing is said to realise it") != std::string::npos);
    h.check("K2_the_knowledge_layer_added_no_edge", Edges(u.graph, RelationType::RealizedBy) == 0);
    h.check("K3_the_question_travels_on_the_plan_as_data", [&] {
      int n = 0; for (const auto& o : out.system.open_relations) if (o.kind == "realisation") ++n; return n == 2;
    }());
  }

  // ---- 2. the provider chose, recorded it, and wrote it nowhere it does not belong
  {
    int realisations = 0, stair = 0;
    for (const auto& d : out.design.decisions) { if (d.id.rfind("structure.realises-level/", 0) == 0) ++realisations; if (d.id.rfind("circulation.connects/", 0) == 0) ++stair; }
    h.check("P1_one_realisation_decision_per_level", realisations == 2, std::to_string(realisations));
    { int derivedJoins = 0; for (const auto& r : u.graph.relationships) if (r.type == RelationType::Connects && r.from == "staircase" && r.provenance == Provenance::Derived) ++derivedJoins;
      h.check("P1_with_two_floors_what_the_staircase_joins_is_worked_out_by_nexa_not_decided", stair == 0 && derivedJoins == 2, std::to_string(stair) + " decisions, " + std::to_string(derivedJoins) + " derived joins"); }
    h.check("P2_every_decision_names_provider_version_and_revision", [&] {
      for (const auto& d : out.design.decisions) if (d.provider_id != "storey-envelope" || d.provider_version != "3" || d.generation_revision != 1 || d.user_requested) return false;
      return !out.design.decisions.empty();
    }());
    // the PROVIDER prefers what carries the occupants - as a named design policy, written into the decision, not as knowledge
    h.check("P2_the_providers_policy_prefers_what_carries_the_occupants_and_names_itself", [&] {
      for (const auto& d : out.design.decisions)
        if (d.id.rfind("structure.realises-level/", 0) == 0 && (d.decision.find("'Floors'") == std::string::npos || d.reason.find("realiser policy v1") == std::string::npos)) return false;
      return realisations == 2;
    }());
    // 5 structural candidates, 3 already serving as walls/foundation/roof, 1 chosen: exactly 1 alternative, and the
    // excluded three are named with the reason, so the explanation reaches every candidate
    h.check("P2_the_one_viable_alternative_is_recorded_and_the_excluded_are_named", [&] {
      for (const auto& d : out.design.decisions)
        if (d.id.rfind("structure.realises-level/", 0) == 0
            && (d.alternatives != std::vector<std::string>{"Structural Frame"} || d.reason.find("Not considered: Foundation, Roof, Walls") == std::string::npos)) return false;
      return realisations == 2;
    }());
    h.check("P3_every_proposed_edge_is_marked_provider_assumption", [&] {
      for (const auto& r : out.design.relations) if (r.provenance != "provider_assumption") return false;
      return out.design.relations.size() == 2;   // 2 realized_by; the staircase's joins are NEXA's own (P1)
    }(), std::to_string(out.design.relations.size()));
    // the provider wrote nothing into the understanding: no realisation, and every join there is NEXA's derivation
    h.check("P4_the_provider_wrote_nothing_into_the_understanding", Edges(u.graph, RelationType::RealizedBy) == 0 && [&] {
      for (const auto& r : u.graph.relationships) if (r.type == RelationType::Connects && (r.provenance != Provenance::Derived || r.source.rfind("derived:", 0) != 0)) return false;
      return true;
    }());
    h.check("P5_the_universal_plan_was_not_written_to_by_the_provider", [&] {
      for (const auto& r : out.system.relations) if (r.type == "realized_by" || r.provenance == "provider_assumption" || (r.type == "connects" && r.provenance != "derived")) return false;
      return out.system.toJson() == SemanticPlanner().plan(u).toJson();
    }());
    h.check("P6_the_built_relations_carry_no_provider_edge", [&] {
      for (const auto& r : out.plan.relations) if (r.type == "realized_by" || r.properties.value("provenance", std::string()) == "provider_assumption") return false;
      return true;
    }());
  }

  // ---- 3. two verdicts, kept apart; admission unchanged
  {
    h.check("V1_the_evidence_gate_still_fails_nothing_was_stated", !out.gate.passed);
    h.check("V1_and_it_still_names_the_support_path_but_not_the_staircase_nexa_joined", Has(out.gate.missing, "support path") && !Has(out.gate.missing, "staircase"));
    const auto& f = out.feasibility;
    h.check("V2_the_design_holds_under_the_providers_decisions", f.holds_under_decisions, [&] { std::string s; for (const auto& x : f.unresolved) s += x + "; "; return s; }());
    // the assumptions leaned on are EXACTLY the parts the provider supplied (provenance provider_default) - counted from
    // the graph, not assumed by this test; with no knowledge pack in this run the door and window are among them
    std::vector<std::string> supplied; for (const auto& p : u.graph.parts) if (p.provenance == Provenance::ProviderDefault) supplied.push_back(p.id);
    h.check("V2_the_verdict_leans_on_the_two_realisation_decisions_only", f.depends_on_decisions.size() == 2 && Has(f.depends_on_decisions, "structure.realises-level/ground_floor")
            && Has(f.depends_on_decisions, "structure.realises-level/first_floor") && !Has(f.depends_on_decisions, "circulation.connects/"), std::to_string(f.depends_on_decisions.size()));   // the levels NEXA adds from "two-storey" carry the storeys' names (2026-10-18)
    h.check("V2_the_assumptions_leaned_on_are_exactly_the_parts_the_provider_supplied_and_the_staircase_is_not_one", [&] {
      if (f.depends_on_assumptions.size() != supplied.size()) return false;
      for (const auto& id : supplied) if (std::find(f.depends_on_assumptions.begin(), f.depends_on_assumptions.end(), id) == f.depends_on_assumptions.end()) return false;
      const PhysicalPart* st = u.graph.part("staircase");
      return !Has(supplied, "staircase") && st && st->provenance == Provenance::Derived;
    }(), std::to_string(f.depends_on_assumptions.size()) + " vs " + std::to_string(supplied.size()) + " supplied");
    // attribution invariants: "by evidence" is exactly what the evidence gate itself reports present; "under decisions"
    // is exactly what it does not - the two verdicts cannot disagree about the same item
    h.check("V2_by_evidence_is_exactly_what_the_evidence_gate_reports_present", [&] {
      for (const auto& x : f.satisfied_by_evidence) if (!Has(out.gate.present, x)) return false;
      for (const auto& x : f.satisfied_under_decisions) if (Has(out.gate.present, x)) return false;
      return !f.satisfied_by_evidence.empty();
    }());
    h.check("V2_what_the_answer_itself_stated_is_satisfied_by_evidence",
            Has(f.satisfied_by_evidence, "foundation") && Has(f.satisfied_by_evidence, "2 storeys") && Has(f.satisfied_by_evidence, "exterior walls"));
    h.check("V2_an_opening_the_provider_supplied_is_never_satisfied_by_evidence", [&] {
      const bool doorSupplied = Has(supplied, "door");
      return doorSupplied ? (!Has(f.satisfied_by_evidence, "door") && Has(f.satisfied_under_decisions, "door")) : Has(f.satisfied_by_evidence, "door");
    }());
    h.check("V2_the_support_path_is_satisfied_only_under_the_realisation_decision",
            Has(f.satisfied_under_decisions, "support path") && !Has(f.satisfied_by_evidence, "support path"));
    h.check("V2_the_staircase_is_satisfied_by_evidence_nexa_worked_out_not_by_a_decision",
            Has(f.satisfied_by_evidence, "staircase") && !Has(f.satisfied_under_decisions, "staircase"));
    h.check("V2_nothing_is_left_unresolved_under_the_design", f.unresolved.empty());
    const auto admission = nexa::application::admitConstruction(u, out);
    h.check("V3_admission_still_reads_the_evidence_and_refuses", !admission.accepted);
  }

  // ---- 4. the geometry, on the real answer: Floors owns both slabs; the levels own nothing; no slab is assumed
  {
    h.check("G0_the_plan_built", out.ok, out.error_code + ": " + out.detail);
    std::string why; nexa::world::World w = Build(out.plan, why);
    h.check("G0_the_world_synthesised", why.empty() && !w.entities().empty(), why);
    std::vector<Aabb> low, high; int cubes = 0, coarse = 0;
    for (const auto& [id, e] : w.entities()) {
      if (nexa::world::isCoarse(w, id)) ++coarse;
      const auto o = nexa::world::originOf(w, id);
      if (!o || o->semantic_entity_id != "floors_2") continue;
      const Aabb b = nexa::world::ownBounds(w, id);
      if (b.empty()) continue;
      if (b.sizeX() < 1.0) ++cubes;
      (b.max.z < 1.0 ? low : high).push_back(b);
    }
    h.check("G1_no_entity_is_left_coarse", coarse == 0, std::to_string(coarse));
    h.check("G1_floors_is_not_a_loose_cube_any_more", cubes == 0, std::to_string(cubes));
    h.check("G2_floors_has_a_slab_at_each_storey", low.size() == 1 && high.size() == 1, std::to_string(low.size()) + "/" + std::to_string(high.size()));
    const RectXY interior{-4.0 + 0.25, -3.0 + 0.25, 4.0 - 0.25, 3.0 - 0.25};   // the default 8 x 6 footprint less its walls
    h.check("G3_the_ground_slab_owned_by_floors_covers_the_ground_storey", !low.empty() && coverageOf(interior, low).complete() && std::fabs(low[0].max.z - 0.0) < 1e-6,
            low.empty() ? "none" : std::to_string(R6(low[0].max.z)));
    h.check("G3_the_upper_slab_owned_by_floors_covers_the_upper_storey", !high.empty() && coverageOf(interior, high).complete() && std::fabs(high[0].max.z - 2.7) < 1e-6,
            high.empty() ? "none" : std::to_string(R6(high[0].max.z)));
    h.check("G4_no_slab_was_assumed_when_a_realiser_was_chosen", [&] {
      for (const auto& [id, e] : w.entities()) if (e.name.find("slab (assumed)") != std::string::npos) return false;
      return true;
    }());
    h.check("G5_the_levels_own_no_solid", [&] {
      for (const auto& [id, e] : w.entities()) if ((e.name == "level 1" || e.name == "level 2" || e.name == "Ground Floor" || e.name == "First Floor") && !nexa::world::ownBounds(w, id).empty()) return false;
      return true;
    }());
    h.check("G6_the_slabs_are_pieces_generated_for_floors_not_understood_parts", [&] {
      int pieces = 0;
      for (const auto& [id, e] : w.entities()) { const auto o = nexa::world::originOf(w, id); if (o && o->semantic_entity_id == "floors_2" && o->kind == nexa::world::OriginKind::GeneratedPiece) ++pieces; }
      return pieces == 2;
    }());
    // Q2: the slab a decision produced carries that decision's id in its own state - "why does this slab exist" has an
    // answer on the object, and it is a decision id, never a claim that anyone understood it
    h.check("G7_each_slab_produced_by_a_decision_names_the_decision_on_itself", [&] {
      int named = 0;
      for (const auto& [id, e] : w.entities()) {
        const auto o = nexa::world::originOf(w, id);
        if (!o || o->semantic_entity_id != "floors_2" || nexa::world::ownBounds(w, id).empty()) continue;
        const auto* d = e.state.find("design_decision");
        if (d && std::holds_alternative<std::string>(*d) && std::get<std::string>(*d).rfind("structure.realises-level/", 0) == 0) ++named;
      }
      return named == 2;
    }());
    h.check("G8_a_design_realisation_is_not_written_as_an_assumption", !Has(out.plan.assumptions, "is realised by"));
    h.check("G8_the_saved_understanding_carries_no_provider_edge", [&] {
      const Json saved = toJson(u.graph);
      for (const auto& r : saved.value("relationships", Json::array())) {
        const std::string t = r.value("type", ""), prov = r.value("provenance", "");
        if (t == "realized_by" || prov == "provider_assumption" || (t == "connects" && prov != "derived")) return false;
      }
      return true;
    }());
  }

  // ---- 5. precedence: what is STATED wins, and a provider default never stands beside a person's contradicting words
  {
    auto variant = [&](auto mutate) {
      PhysicalGraph v = g; mutate(v);
      auto uv = Validator().validate(v, true, anchorFor(v.source_prompt).expectations());
      CompletionReport rv; PlanOutcome ov = service.planWithCompletion(uv, {}, {}, rv, 1);
      return std::make_pair(uv, ov);
    };
    auto addPart = [](PhysicalGraph& v, const char* id, const char* name, PartRole role, Provenance prov) {
      PhysicalPart p; p.id = id; p.name = name; p.system = v.systems.empty() ? "" : v.systems.front().id; p.role = role; p.provenance = prov; v.parts.push_back(p);
    };
    auto addEdge = [](PhysicalGraph& v, const char* from, RelationType t, const char* to, Provenance prov) {
      PhysicalRelation r; r.from = from; r.to = to; r.type = t; r.provenance = prov; v.relationships.push_back(r);
    };
    auto circulationDecisions = [](const PlanOutcome& o) { int n = 0; for (const auto& d : o.design.decisions) if (d.id.rfind("circulation.connects/", 0) == 0) ++n; return n; };
    auto defaultCirculation = [](const ValidatedPhysicalGraph& uv) { for (const auto& p : uv.graph.parts) if (p.role == PartRole::Circulation && p.provenance == Provenance::ProviderDefault) return true; return false; };

    // (a) the answer names the storeys and a lift, and says what the lift joins: nothing is assumed, nothing is decided
    {
      auto [uv, ov] = variant([&](PhysicalGraph& v) {
        addPart(v, "ground_floor", "ground floor", PartRole::Level, Provenance::ModelInferred);
        addPart(v, "first_floor", "first floor", PartRole::Level, Provenance::ModelInferred);
        addPart(v, "lift", "lift", PartRole::Circulation, Provenance::UserStated);
        addEdge(v, "first_floor", RelationType::Above, "ground_floor", Provenance::ModelInferred);
        addEdge(v, "lift", RelationType::Connects, "ground_floor", Provenance::UserStated);
        addEdge(v, "lift", RelationType::Connects, "first_floor", Provenance::UserStated);
      });
      h.check("Q6a_a_stated_lift_that_joins_the_storeys_means_no_default_staircase_is_added", !defaultCirculation(uv));
      h.check("Q6a_and_no_circulation_decision_is_made", circulationDecisions(ov) == 0, std::to_string(circulationDecisions(ov)));
      h.check("Q6a_and_the_storeys_are_joined_by_evidence", Has(ov.gate.present, "staircase joining the storeys") && Has(ov.feasibility.satisfied_by_evidence, "staircase joining the storeys"));
    }
    // (b) the answer names a lift but not what it joins: no default staircase beside it; joining it is a decision, and only a decision
    {
      auto [uv, ov] = variant([&](PhysicalGraph& v) {
        addPart(v, "ground_floor", "ground floor", PartRole::Level, Provenance::ModelInferred);
        addPart(v, "first_floor", "first floor", PartRole::Level, Provenance::ModelInferred);
        addPart(v, "lift", "lift", PartRole::Circulation, Provenance::UserStated);
        addEdge(v, "first_floor", RelationType::Above, "ground_floor", Provenance::ModelInferred);
      });
      h.check("Q6b_a_stated_lift_without_a_stated_connection_still_gets_no_default_staircase_beside_it", !defaultCirculation(uv));
      // two floors: NEXA joins the lift to both itself (owner ruling 2026-10-02) - no decision, and the evidence holds
      int derivedJoins = 0; for (const auto& r : uv.graph.relationships) if (r.type == RelationType::Connects && r.from == "lift" && r.provenance == Provenance::Derived) ++derivedJoins;
      h.check("Q6b_with_two_floors_nexa_joins_the_lift_to_both_and_no_decision_is_made", circulationDecisions(ov) == 0 && derivedJoins == 2 && Has(ov.gate.present, "staircase joining the storeys"),
              std::to_string(circulationDecisions(ov)) + " decisions, " + std::to_string(derivedJoins) + " derived joins");
      // the lift is the person's; the provider supplied no circulation of its own, whatever else it had to supply
      h.check("Q6b_the_design_holds_and_leans_on_no_circulation_assumption", ov.feasibility.holds_under_decisions && !Has(ov.feasibility.depends_on_assumptions, "staircase") && !Has(ov.feasibility.depends_on_assumptions, "lift"));
    }
    // (b') three floors: which two the lift joins is a real question NEXA cannot answer - a decision, and only a decision
    {
      auto [uv, ov] = variant([&](PhysicalGraph& v) {
        addPart(v, "ground_floor", "ground floor", PartRole::Level, Provenance::ModelInferred);
        addPart(v, "first_floor", "first floor", PartRole::Level, Provenance::ModelInferred);
        addPart(v, "second_floor", "second floor", PartRole::Level, Provenance::ModelInferred);
        addPart(v, "lift", "lift", PartRole::Circulation, Provenance::UserStated);
        addEdge(v, "first_floor", RelationType::Above, "ground_floor", Provenance::ModelInferred);
        addEdge(v, "second_floor", RelationType::Above, "first_floor", Provenance::ModelInferred);
      });
      h.check("Q6b'_with_three_floors_what_the_lift_joins_becomes_one_decision_about_the_lift", circulationDecisions(ov) == 1 && [&] { for (const auto& d : ov.design.decisions) if (d.id == "circulation.connects/lift" && d.reason.find("answer names") != std::string::npos) return true; return false; }());
      h.check("Q6b'_the_evidence_gate_still_says_it_is_not_said_to_connect", Has(ov.gate.missing, "not said to connect"));
    }
    // (c) a STATED realiser that the policy would not have chosen: honoured as stated, no decision for that level
    {
      auto [uv, ov] = variant([&](PhysicalGraph& v) {
        addPart(v, "ground_floor", "ground floor", PartRole::Level, Provenance::ModelInferred);
        addPart(v, "first_floor", "first floor", PartRole::Level, Provenance::ModelInferred);
        addEdge(v, "first_floor", RelationType::Above, "ground_floor", Provenance::ModelInferred);
        addEdge(v, "first_floor", RelationType::RealizedBy, "structural_frame_2", Provenance::UserStated);   // the policy prefers Floors; the person said the frame
      });
      int decisionsForFirst = 0, decisionsForGround = 0;
      for (const auto& d : ov.design.decisions) { if (d.id == "structure.realises-level/first_floor") ++decisionsForFirst; if (d.id == "structure.realises-level/ground_floor") ++decisionsForGround; }
      h.check("Q6c_a_stated_realiser_is_never_second_guessed_by_the_policy", decisionsForFirst == 0 && decisionsForGround == 1);
      h.check("Q6c_the_stated_realisation_is_recorded_with_its_own_provenance", Has(ov.plan.assumptions, "'first floor' is realised by 'Structural Frame' (user_stated)"));
      std::string why; nexa::world::World wv = Build(ov.plan, why);
      bool frameOwnsUpperSlab = false, frameSlabNamesNoDecision = true;
      for (const auto& [id, e] : wv.entities()) {
        const auto o = nexa::world::originOf(wv, id); if (!o || o->semantic_entity_id != "structural_frame_2") continue;
        const Aabb b = nexa::world::ownBounds(wv, id); if (b.empty()) continue;
        if (std::fabs(b.max.z - 2.7) < 1e-6 && b.sizeX() >= 8.0 - 1e-6) frameOwnsUpperSlab = true;
        if (e.state.find("design_decision")) frameSlabNamesNoDecision = false;
      }
      h.check("Q6c_the_stated_realiser_owns_the_upper_slab_in_the_built_world", why.empty() && frameOwnsUpperSlab, why);
      h.check("Q6c_and_that_slab_names_no_design_decision_because_none_was_made", frameSlabNamesNoDecision);
    }
    // (d) a stated realisation survives being saved and loaded, provenance intact - the path a person's words would take
    {
      PhysicalGraph v = g;
      addPart(v, "first_floor", "first floor", PartRole::Level, Provenance::ModelInferred);
      addEdge(v, "first_floor", RelationType::RealizedBy, "floors_2", Provenance::UserStated);
      PhysicalGraph back; const auto rd2 = fromJson(toJson(v), back);
      bool kept = false; for (const auto& r : back.relationships) if (r.type == RelationType::RealizedBy && r.from == "first_floor" && r.to == "floors_2" && r.provenance == Provenance::UserStated) kept = true;
      h.check("Q6d_a_stated_realisation_round_trips_through_the_saved_form_with_its_provenance", rd2.ok && kept, rd2.problems.empty() ? "" : rd2.problems.front());
    }
  }

  // ---- 6. the one path the Studio and the CLI run (owner ruling 2026-10-22): NEXA takes the builder's choice as its own
  //         assumption, builds, and says it; the person is asked nothing
  {
    auto un = Validator().validate(g, true, anchorFor(g.source_prompt).expectations());
    CompletionReport rn; PlanOutcome on = service.planWithCompletion(un, {}, {}, rn, 1);
    const auto admission = nexa::application::admitConstruction(un, on);
    h.check("N1_the_home_is_built_and_admitted", on.ok && on.gate.passed && admission.accepted, [&] { std::string s; for (const auto& x : admission.reasons) s += x + "; "; return s; }());
    h.check("N1_no_question_is_left_for_the_person", nexa::application::openQuestions(un, on, admission).empty());
    // each floor stands on exactly the part the builder chose for it (P2), now in the understanding as NEXA's own
    h.check("N2_each_floor_stands_on_the_part_the_builder_chose_taken_as_nexas_own", [&] {
      int taken = 0;
      for (const auto& d : out.design.relations) {
        if (d.type != "realized_by") continue;
        bool found = false;
        for (const auto& r : un.graph.relationships)
          if (r.type == RelationType::RealizedBy && r.from == d.from && r.to == d.to && r.provenance == Provenance::Derived && r.source.rfind("worked out by NEXA", 0) == 0) found = true;
        if (!found) return false;
        ++taken;
      }
      return taken == 2 && Edges(un.graph, RelationType::RealizedBy) == 2;
    }());
    const std::string account = nexa::application::assumptionsAccount(un.graph, on.plan.assumed, nexa::application::builtSizesOf(on.plan));
    h.check("N3_the_account_says_what_each_floor_stands_on", [&] {
      int said = 0;
      for (const auto& r : un.graph.relationships) {
        if (r.type != RelationType::RealizedBy) continue;
        const auto* level = un.graph.part(r.from); const auto* to = un.graph.part(r.to);
        if (level && to && account.find(level->name + " stands on: the " + to->name) != std::string::npos) ++said;
      }
      return said == 2;
    }(), account);
  }

  return h.finish(result);
}
