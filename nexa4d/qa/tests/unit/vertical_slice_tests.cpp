// The second-category vertical slice (owner ruling 2026-09-25): does the architecture generalise beyond the storey
// envelope? One deterministic fixture - a stool, in the shape of a model's answer to "Make a wooden stool with four
// legs." - through the SAME path the home takes, with no stool code anywhere on it:
//
//   request anchor -> saved understanding -> validated graph -> generic requirements -> registry selection
//   -> the primitive-concept capability's own evidence gate -> refusal, honestly: no size is known for the legs
//   -> an ordinary sentence AMENDS THE UNDERSTANDING (a user_stated size with its source) -> re-plan -> the gate passes
//   -> admission -> a world whose seat rests on four leg pieces -> a second amendment -> planned again.
//
// What this does NOT establish: no live model run, no Studio run, no picture. The fixture is authored, not a model's;
// the stool prompt is not the frozen ladder prompt. "Rests on" is bounding-box adjacency, never load adequacy.
//
//   argv[1] result json      argv[2] the stool fixture
#include <cmath>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/application/construction_admission.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/creation/standard_providers.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/foundation/geometry.hpp"
#include "nexa/transactions/transaction_log.hpp"
#include "nexa/world/geometry_query.hpp"
#include "nexa/world/origin.hpp"

using namespace nexa::knowledge;
using nexa::application::Amendment;
using nexa::application::amendUnderstanding;
using nexa::application::CompletionReport;
using nexa::application::NexaApplication;
using nexa::application::PlanOutcome;
using nexa::application::SemanticPlanner;
using nexa::application::UnderstandingResult;
using nexa::application::WorldPlanningService;
using nexa::foundation::Aabb;
using nexa::foundation::Id;
using nexa::foundation::Json;
using nexa::foundation::kNoId;
using nexa::planning::ProviderSelection;
using nexa::world::OriginKind;
using nexa::world::World;

namespace {

struct LogSink final : nexa::creation::IWorldSink {
  World world{"vertical-slice"};
  nexa::transactions::TransactionLog log;
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override { return log.apply(world, cs); }
};

World Build(const nexa::planning::CreationPlan& plan, std::string& why) {
  LogSink sink; nexa::creation::UserEdits none; nexa::creation::SynthesisState state; nexa::creation::Synthesiser synth(plan, sink, none);
  for (const auto& o : synth.runAll(state)) if (!o.ok) { why = std::string(nexa::creation::stageName(o.stage)) + ": " + o.detail; break; }
  return sink.world;
}
bool Has(const std::vector<std::string>& v, const std::string& needle) { for (const auto& s : v) if (s.find(needle) != std::string::npos) return true; return false; }
bool HasCode(const ValidatedPhysicalGraph& v, const std::string& code) { for (const auto& d : v.diagnostics) if (d.code == code) return true; return false; }
double R6(double v) { return std::round(v * 1e6) / 1e6; }
Id ByName(const World& w, const std::string& name) { for (const auto& [id, e] : w.entities()) if (e.name == name) return id; return kNoId; }
const PhysicalDimension* Dim(const PhysicalGraph& g, const std::string& part, Measure m) { for (const auto& d : g.dimensions) if (d.part == part && d.measure == m) return &d; return nullptr; }
int DimCount(const PhysicalGraph& g, const std::string& part) { int n = 0; for (const auto& d : g.dimensions) if (d.part == part) ++n; return n; }
std::string Diags(const ValidatedPhysicalGraph& v) { std::string s; for (const auto& d : v.diagnostics) s += d.code + ": " + d.detail + "; "; return s; }
Json WithoutDimensions(const PhysicalGraph& g) { Json j = toJson(g); j.erase("dimensions"); j.erase("uncertainties"); return j; }

/** The seat's bounds, the four leg pieces' bounds, and whether the seat rests on every one of them within its footprint. */
struct Stance { Aabb seat; std::vector<Aabb> legs; std::vector<Id> pieces; bool restsOnAll = true, withinFootprint = true; };
Stance StanceOf(const World& w) {
  Stance s; const Id seat = ByName(w, "seat"), legs = ByName(w, "legs");
  if (seat == kNoId || legs == kNoId) { s.restsOnAll = s.withinFootprint = false; return s; }
  s.seat = nexa::world::ownBounds(w, seat);
  for (const auto& [id, e] : w.entities()) if (e.parent == legs) { s.pieces.push_back(id); s.legs.push_back(nexa::world::ownBounds(w, id)); }
  if (s.legs.empty()) { s.restsOnAll = s.withinFootprint = false; return s; }
  for (const auto& b : s.legs) {
    if (!nexa::foundation::restsOn(s.seat, b, 1e-6, 1e-4)) s.restsOnAll = false;
    const auto c = b.centre();
    if (c.x < s.seat.min.x || c.x > s.seat.max.x || c.y < s.seat.min.y || c.y > s.seat.max.y) s.withinFootprint = false;
  }
  return s;
}

}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "vertical-slice-result.json";
  if (argc < 3) { h.check("fixture_path_given", false, "argv[2] must be the stool fixture"); return h.finish(result); }

  // ---- 1. request -> understanding, through the product's own loader and anchor
  NexaApplication app(nullptr);
  UnderstandingResult u;
  const bool loaded = app.load(argv[2], u);
  h.check("S1_the_stool_fixture_loads_through_the_product_loader", loaded && u.validated.graph.parts.size() == 2, loaded ? std::to_string(u.validated.graph.parts.size()) + " parts" : "not loaded");
  if (!loaded) return h.finish(result);
  const auto expect = u.anchor.expectations();
  h.check("S1_the_anchor_reads_the_head_and_the_stated_count_of_legs", u.anchor.head == "stool" && expect.requested_counts.count("legs") && expect.requested_counts.at("legs") == 4, "head '" + u.anchor.head + "'");
  h.check("S1_the_fixture_validates_against_the_request", u.validated.assessment.of(Dimension::RequestedContentCoverage) == Outcome::Pass && u.validated.assessment.of(Dimension::ReferenceIntegrity) == Outcome::Pass
          && u.validated.assessment.of(Dimension::DimensionBounds) == Outcome::Pass && !u.validated.assessment.degraded, Diags(u.validated));
  const PhysicalGraph g0 = u.validated.graph;   // the understanding as loaded, kept for the refusal checks at the end

  // ---- 2. grounded graph -> generic planning -> selection
  WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
  CompletionReport r1; PlanOutcome first = service.planWithCompletion(u.validated, {}, {}, r1, 1);
  auto req = [&](const char* id) { return first.system.requiresCapability(id); };
  h.check("S2_the_planner_derives_only_generic_requirements_for_a_thing_with_no_storey", first.ok && req("concept.part-entity/v1") && req("assembly.hierarchy/v1")
          && !req("construction.storey-stack/v1") && !req("spatial.space-layout/v1") && !req("assembly.host-opening/v1") && !req("construction.wall-run/v1"), first.ok ? "" : first.error_code + ": " + first.detail);
  h.check("S2_the_registry_supports_it_with_the_primitive_concept_and_never_considers_the_envelope", first.construction.kind == ProviderSelection::Kind::Supported && first.construction.provider_id == "primitive-concept"
          && Has(first.construction.considered, "storey-envelope: not considered"), first.construction.reason);

  // ---- 3. the capability's own evidence gate: honest refusal, nothing designed, nothing assumed
  h.check("S3_the_evidence_gate_refuses_because_no_size_is_known_for_the_legs", !first.gate.passed && Has(first.gate.missing, "'legs'") && Has(first.gate.missing, "size") && Has(first.gate.missing_ids, "size:legs")
          && !Has(first.gate.missing, "'seat'") && first.gate.scope == "coarse arrangement of sized, connected parts", first.gate.toJson().dump());
  h.check("S3_the_seat_size_and_the_join_are_present_by_evidence", Has(first.gate.present, "a size for 'seat'") && Has(first.gate.present, "diameter 0.320") && Has(first.gate.present, "how 'legs' joins") && Has(first.gate.present, "how 'seat' joins"), first.gate.toJson().dump());
  h.check("S3_no_design_decision_is_made_and_no_part_is_assumed", first.design.empty() && first.feasibility.depends_on_decisions.empty() && first.feasibility.depends_on_assumptions.empty()
          && !first.feasibility.holds_under_decisions && Has(first.feasibility.unresolved, "'legs'"), first.feasibility.toJson().dump());
  const auto adm1 = nexa::application::admitConstruction(u.validated, first);
  h.check("S4_admission_refuses_and_names_the_open_item", !adm1.accepted && Has(adm1.reasons, "'legs'"), adm1.message());
  h.check("S4_completion_filled_nothing_because_a_size_has_no_default_part", r1.outcomes.empty() && r1.assumed == 0 && r1.added == 0);
  h.check("S4_the_status_line_is_the_honest_concept_wording", [&] { auto c = u; NexaApplication::recordSelection(c, first); const auto line = NexaApplication::statusLine(c);
          return line.rfind("NEXA understood the wooden stool but could not build it yet", 0) == 0 && line.find("legs") != std::string::npos && line.find("reached") == std::string::npos; }());

  // ---- 4. modification: a sentence amends the UNDERSTANDING, with the person as its source
  const Json beforeAmend = WithoutDimensions(u.validated.graph);
  const Amendment a = amendUnderstanding(u.validated.graph, "make the legs 42 cm long");
  h.check("S5_the_sentence_is_read_and_applied_to_the_understanding", a.understood && a.applied && a.part_id == "legs" && a.measure == "length" && R6(a.value_m) == 0.42 && a.provenance == "user_stated", a.problem);
  const PhysicalDimension* legLength = Dim(u.validated.graph, "legs", Measure::Length);
  h.check("S5_the_size_is_a_user_stated_fact_that_names_its_source", legLength && R6(legLength->si()) == 0.42 && legLength->provenance == Provenance::UserStated && legLength->source.find("make the legs 42 cm long") != std::string::npos);
  h.check("S5_nothing_else_in_the_understanding_changed", WithoutDimensions(u.validated.graph) == beforeAmend && DimCount(u.validated.graph, "seat") == 2 && DimCount(u.validated.graph, "legs") == 1
          && Dim(u.validated.graph, "seat", Measure::Diameter) && Dim(u.validated.graph, "seat", Measure::Diameter)->provenance == Provenance::Estimated);
  { PhysicalGraph back; const auto rd = fromJson(toJson(u.validated.graph), back); const auto* d = Dim(back, "legs", Measure::Length);
    h.check("S5_the_amendment_survives_save_and_load_with_its_provenance_and_source", rd.ok && d && d->provenance == Provenance::UserStated && !d->source.empty() && R6(d->si()) == 0.42); }
  u.validated = WorldPlanningService::revalidate(u.validated);
  h.check("S5_the_validator_accepts_a_sourced_user_stated_size", !HasCode(u.validated, "ESTIMATE_PRESENTED_AS_FACT") && u.validated.assessment.of(Dimension::DimensionBounds) == Outcome::Pass, Diags(u.validated));
  { PhysicalGraph unsourced = u.validated.graph; for (auto& d : unsourced.dimensions) d.source.clear();
    const auto v = Validator().validate(unsourced, true, u.anchor.expectations());
    h.check("S5_the_same_size_without_a_source_is_still_caught_as_an_estimate_dressed_as_fact", HasCode(v, "ESTIMATE_PRESENTED_AS_FACT") && v.assessment.of(Dimension::DimensionBounds) != Outcome::Pass, Diags(v)); }

  // ---- 5. re-plan from the amended understanding: the evidence gate passes on the person's fact, not on a default
  CompletionReport r2; PlanOutcome second = service.planWithCompletion(u.validated, {}, {}, r2, 2);
  h.check("S6_after_the_amendment_the_evidence_gate_passes", second.ok && second.gate.passed && second.gate.missing.empty() && Has(second.gate.present, "length 0.420 m, user_stated"), second.ok ? second.gate.toJson().dump() : second.detail);
  const auto adm2 = nexa::application::admitConstruction(u.validated, second);
  h.check("S6_admission_accepts_and_the_result_may_be_called_built", adm2.accepted && second.built() && second.assessment.generation_status == Generation::GeometryGenerated, adm2.message());
  h.check("S6_still_no_decision_and_no_assumption_on_the_way_in", second.design.empty() && second.feasibility.depends_on_assumptions.empty() && r2.assumed == 0);
  { auto c = u; NexaApplication::recordSelection(c, second); const auto line = NexaApplication::statusLine(c);
    h.check("S6_the_status_line_says_what_was_reached_and_no_more", line.find("reached GEOMETRY_GENERATED") != std::string::npos && line.find("not engineering-verified") != std::string::npos, line); }

  // ---- 6. the world: the seat rests on four leg pieces, every origin tells the truth
  std::string why; const World w = Build(second.plan, why);
  const Id seat = ByName(w, "seat"), legs = ByName(w, "legs");
  Stance st = StanceOf(w);
  h.check("S7_the_world_has_the_seat_the_legs_and_four_generated_leg_pieces", why.empty() && seat != kNoId && legs != kNoId && st.pieces.size() == 4 && ByName(w, "legs 1 of 4") != kNoId && ByName(w, "legs 4 of 4") != kNoId, why);
  { int assumed = 0, generated = 0, revisionRight = 0; bool seatModel = false, legsModel = false, rootStated = false;
    for (const auto& [id, e] : w.entities()) {
      auto o = nexa::world::originOf(w, id); if (!o) continue;
      if (o->kind == OriginKind::ProviderAssumption || o->kind == OriginKind::ProviderDefault) ++assumed;
      if (o->kind == OriginKind::GeneratedPiece && o->semantic_entity_id == "legs") { ++generated; if (o->generation_revision == 2) ++revisionRight; }
      if (id == seat) seatModel = o->kind == OriginKind::ModelHypothesis;
      if (id == legs) legsModel = o->kind == OriginKind::ModelHypothesis;
      if (e.parent == kNoId) rootStated = o->kind == OriginKind::UserStated;
    }
    h.check("S7_origins_seat_and_legs_are_the_models_the_pieces_are_generated_nothing_is_assumed", assumed == 0 && generated == 4 && revisionRight == 4 && seatModel && legsModel && rootStated,
            "assumed " + std::to_string(assumed) + " generated " + std::to_string(generated) + " rev " + std::to_string(revisionRight)); }
  h.check("S8_the_seat_is_a_disc_of_the_estimated_diameter_and_thickness", !st.seat.empty() && R6(st.seat.sizeX()) == 0.32 && R6(st.seat.sizeY()) == 0.32 && R6(st.seat.sizeZ()) == 0.03,
          std::to_string(st.seat.sizeX()) + " x " + std::to_string(st.seat.sizeZ()));
  { bool all = !st.legs.empty(); for (const auto& b : st.legs) if (b.empty() || R6(b.sizeZ()) != 0.42) all = false;
    h.check("S8_every_leg_piece_is_the_stated_length", all); }
  h.check("S8_the_seat_rests_on_every_leg", st.restsOnAll);
  h.check("S8_every_leg_stands_within_the_seats_footprint", st.withinFootprint);
  h.check("S8_the_legs_container_holds_no_solid_of_its_own_its_pieces_are_the_matter", nexa::world::ownBounds(w, legs).empty() && nexa::world::occupancy(w, legs).size() == 4);
  { std::string why2; const World again = Build(service.planWithCompletion(u.validated, {}, {}, r2, 2).plan, why2);
    h.check("S8_the_same_amended_understanding_gives_the_same_world_twice", why2.empty() && again.canonicalDump() == w.canonicalDump()); }

  // ---- 7. a second amendment supersedes the model's estimate, and the thing is planned again
  const Amendment b = amendUnderstanding(u.validated.graph, "make the seat 40 cm across");
  h.check("S9_a_second_sentence_replaces_the_estimated_diameter_with_a_stated_one", b.applied && b.part_id == "seat" && b.measure == "diameter" && R6(b.value_m) == 0.40 && b.provenance == "user_stated"
          && DimCount(u.validated.graph, "seat") == 2 && Dim(u.validated.graph, "seat", Measure::Diameter)->provenance == Provenance::UserStated, b.problem);
  u.validated = WorldPlanningService::revalidate(u.validated);
  CompletionReport r3; PlanOutcome third = service.planWithCompletion(u.validated, {}, {}, r3, 3);
  std::string why3; const World w3 = Build(third.plan, why3); const Stance st3 = StanceOf(w3);
  h.check("S9_the_world_is_planned_again_from_the_amended_understanding", third.ok && third.gate.passed && nexa::application::admitConstruction(u.validated, third).accepted && why3.empty()
          && R6(st3.seat.sizeX()) == 0.40 && st3.pieces.size() == 4 && st3.restsOnAll && st3.withinFootprint, why3 + " seat " + std::to_string(st3.seat.sizeX()));
  { bool rev3 = !st3.pieces.empty(); for (Id p : st3.pieces) { auto o = nexa::world::originOf(w3, p); if (!o || o->generation_revision != 3) rev3 = false; }
    h.check("S9_the_new_world_carries_the_new_revision_on_what_it_generated", rev3); }
  { // the legs moved outward with the wider seat: they stand under the new footprint, not the old
    double reach = 0.0; for (const auto& l : st3.legs) reach = std::max(reach, std::hypot(l.centre().x - st3.seat.centre().x, l.centre().y - st3.seat.centre().y));
    double before = 0.0; for (const auto& l : st.legs) before = std::max(before, std::hypot(l.centre().x - st.seat.centre().x, l.centre().y - st.seat.centre().y));
    h.check("S9_the_legs_follow_the_seat_they_carry", reach > before + 1e-6 && reach < 0.20, std::to_string(before) + " -> " + std::to_string(reach)); }

  // ---- 8. what an amendment refuses, and what it derives rather than states
  { const Json snap = toJson(u.validated.graph); const Amendment c = amendUnderstanding(u.validated.graph, "make the backrest 30 cm tall");
    h.check("S10_a_part_the_understanding_does_not_have_cannot_be_amended", c.understood && !c.applied && c.problem.find("backrest") != std::string::npos && toJson(u.validated.graph) == snap, c.problem); }
  { const Json snap = toJson(u.validated.graph); const Amendment c = amendUnderstanding(u.validated.graph, "paint the seat black");
    h.check("S10_a_change_to_the_picture_is_not_a_change_to_the_understanding", c.understood && !c.applied && toJson(u.validated.graph) == snap, c.problem); }
  { const Amendment c = amendUnderstanding(u.validated.graph, "make the legs longer by 5 cm"); const auto* d = Dim(u.validated.graph, "legs", Measure::Length);
    h.check("S11_a_relative_change_is_derived_from_the_previous_size_and_says_so", c.applied && c.provenance == "derived" && R6(c.value_m) == 0.47 && d && d->provenance == Provenance::Derived
            && Has(u.validated.graph.uncertainties, "derived from \"make the legs longer by 5 cm\""), c.problem + " " + std::to_string(c.value_m)); }
  { PhysicalGraph fresh = g0; const Amendment c = amendUnderstanding(fresh, "make the legs longer");
    h.check("S11_a_relative_change_without_a_known_size_is_refused_and_says_what_to_say", c.understood && !c.applied && c.problem.find("does not know how long the legs") != std::string::npos && toJson(fresh) == toJson(g0), c.problem); }

  return h.finish(result);
}
