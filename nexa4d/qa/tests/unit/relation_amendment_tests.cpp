// Board cell C1-W2-BE (2026-10-01): a person's sentence states how understood parts relate, and the understanding is
// planned again from it. Run on the four FROZEN Week-0 answers (real 7B output of the frozen home prompt, after NEXA's
// completion; qa/tests/fixtures/baseline-v4-20261001, hashed): each is refused for the same reason - nothing says the
// staircase connects the two storeys, and the staircase is only NEXA's assumption. One sentence from the person:
//
//   "the staircase connects the ground floor and the first floor"
//
// must make each of them admissible and buildable, through the product's own loader, planner, gate and admission,
// with the person recorded as the source. Negative controls: an unknown part is refused and changes nothing; a
// sentence with no relation word is not read as one; a model's statement is replaced, never relabelled; an inverted
// one-way statement is removed; "rests on" is stored as "supports" the right way round.
//
//   argv[1] result json      argv[2] the fixture folder qa/tests/fixtures/baseline-v4-20261001
//   argv[3] (optional) qa/tests/fixtures/live-variants-20261001
#include <cmath>
#include <filesystem>
#include <limits>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/application/construction_admission.hpp"
#include "nexa/application/derivations.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/creation/standard_providers.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/transactions/transaction_log.hpp"
#include "nexa/world/geometry_query.hpp"

using namespace nexa::knowledge;
using nexa::application::Amendment;
using nexa::application::amendUnderstanding;
using nexa::application::CompletionReport;
using nexa::application::NexaApplication;
using nexa::application::PlanOutcome;
using nexa::application::SemanticPlanner;
using nexa::application::UnderstandingResult;
using nexa::application::WorldPlanningService;

namespace {
const char* kSentence = "the staircase connects the ground floor and the first floor";
// the second settling sentence: three of the four answers state the storeys' order the wrong way round
const char* kOrder = "the first floor is above the ground floor";

struct LogSink final : nexa::creation::IWorldSink {
  nexa::world::World world{"relation-amendment"};
  nexa::transactions::TransactionLog log;
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override { return log.apply(world, cs); }
};
nexa::world::World BuildWorld(const nexa::planning::CreationPlan& plan, std::string& why) {
  LogSink sink; nexa::creation::UserEdits none; nexa::creation::SynthesisState state; nexa::creation::Synthesiser synth(plan, sink, none);
  for (const auto& o : synth.runAll(state)) if (!o.ok) { why = std::string(nexa::creation::stageName(o.stage)) + ": " + o.detail; break; }
  return sink.world;
}
/** The lowest point of the built slab raised for the storey named `level` ("<realiser> (<level>)"); NaN when absent. */
double SlabBottom(const nexa::world::World& w, const std::string& level) {
  double z = std::numeric_limits<double>::quiet_NaN();
  for (const auto& [id, e] : w.entities()) if (e.name.find("(" + level + ")") != std::string::npos) {
    const auto b = nexa::world::ownBounds(w, id); if (!b.empty() && (std::isnan(z) || b.min.z < z)) z = b.min.z; }
  return z;
}
bool Has(const std::vector<std::string>& v, const std::string& needle) { for (const auto& s : v) if (s.find(needle) != std::string::npos) return true; return false; }
std::string Join(const std::vector<std::string>& v) { std::string s; for (const auto& x : v) s += (s.empty() ? "" : " | ") + x; return s; }
int Count(const PhysicalGraph& g, RelationType t, const std::string& a, const std::string& b) {
  int n = 0; for (const auto& r : g.relationships) if (r.type == t && ((r.from == a && r.to == b) || (r.from == b && r.to == a))) ++n; return n;
}
const PhysicalRelation* Find(const PhysicalGraph& g, RelationType t, const std::string& from, const std::string& to) {
  for (const auto& r : g.relationships) if (r.type == t && r.from == from && r.to == to) return &r;
  return nullptr;
}
}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "relation-amendment-result.json";
  if (argc < 3) { h.check("fixture_folder_given", false, "argv[2] must be qa/tests/fixtures/baseline-v4-20261001"); return h.finish(result); }
  const std::filesystem::path dir = argv[2];
  const std::vector<std::string> runs = {"owner-20260930-2328", "run1-20261001-0054", "run2-20261001-0113", "run3-20261001-0134"};
  WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
  NexaApplication app(nullptr);

  // ---- the positive path, on every frozen answer
  int admitted = 0, built = 0;
  for (const auto& run : runs) {
    UnderstandingResult u;
    const bool loaded = app.load((dir / (run + ".json")).string(), u);
    h.check("A0_" + run + "_loads_through_the_product_loader", loaded && !u.validated.graph.parts.empty());
    if (!loaded) continue;
    CompletionReport r0; PlanOutcome before = service.planWithCompletion(u.validated, {}, {}, r0, 1);
    const auto adm0 = nexa::application::admitConstruction(u.validated, before);
    h.check("A1_" + run + "_is_refused_before_the_sentence_and_the_refusal_is_about_the_staircase",
            !adm0.accepted && Has(adm0.reasons, "staircase"), adm0.message());

    const Amendment a = amendUnderstanding(u.validated.graph, kSentence);
    const PhysicalPart* stair = u.validated.graph.part("staircase");
    const PhysicalRelation* toGround = Find(u.validated.graph, RelationType::Connects, "staircase", "ground_floor");
    const PhysicalRelation* toFirst = Find(u.validated.graph, RelationType::Connects, "staircase", "first_floor");
    h.check("A2_" + run + "_the_sentence_is_read_as_connects_and_applied", a.understood && a.applied && a.relation == "connects" && a.part_id == "staircase", a.problem + " " + Join(a.explanation));
    h.check("A2_" + run + "_both_edges_are_the_persons_with_the_sentence_as_source",
            toGround && toFirst && toGround->provenance == Provenance::UserStated && toFirst->provenance == Provenance::UserStated
            && toGround->source.find(kSentence) != std::string::npos && toFirst->source.find(kSentence) != std::string::npos);
    h.check("A2_" + run + "_the_assumed_staircase_is_now_stated_by_the_person_and_the_explanation_says_so",
            stair && stair->provenance == Provenance::UserStated && stair->source.find(kSentence) != std::string::npos && Has(a.explanation, "was NEXA's assumption"));

    const Amendment order = amendUnderstanding(u.validated.graph, kOrder);
    h.check("A2_" + run + "_the_order_sentence_is_read_as_above_and_leaves_no_opposite_statement", order.applied && order.relation == "above"
            && Find(u.validated.graph, RelationType::Above, "first_floor", "ground_floor") && !Find(u.validated.graph, RelationType::Above, "ground_floor", "first_floor")
            && !Find(u.validated.graph, RelationType::Below, "first_floor", "ground_floor"), order.problem + " " + Join(order.explanation));
    u.validated = WorldPlanningService::revalidate(u.validated);
    CompletionReport r1; PlanOutcome after = service.planWithCompletion(u.validated, {}, {}, r1, 2);
    const auto adm1 = nexa::application::admitConstruction(u.validated, after);
    h.check("A3_" + run + "_the_gate_passes_and_admission_accepts_after_one_sentence", after.ok && after.gate.passed && adm1.accepted,
            "gate missing: " + Join(after.gate.missing) + " / admission: " + adm1.message());
    if (adm1.accepted) ++admitted;
    std::string why; const nexa::world::World w = adm1.accepted ? BuildWorld(after.plan, why) : nexa::world::World{"none"};
    const std::size_t n = w.entities().size();
    h.check("A4_" + run + "_a_world_is_built_from_the_amended_understanding", adm1.accepted && n > 1 && why.empty(), why + " entities=" + std::to_string(n));
    const double groundZ = SlabBottom(w, "Ground Floor"), firstZ = SlabBottom(w, "First Floor");
    h.check("A4_" + run + "_the_built_ground_floor_is_below_the_built_first_floor", !std::isnan(groundZ) && !std::isnan(firstZ) && groundZ < firstZ,
            "ground slab bottom " + std::to_string(groundZ) + ", first " + std::to_string(firstZ));
    if (n > 1 && why.empty() && groundZ < firstZ) ++built;
    h.check("A5_" + run + "_saying_it_again_adds_nothing", [&] { auto g = u.validated.graph; const auto before2 = g.relationships.size(); const Amendment again = amendUnderstanding(g, kSentence);
            return again.applied && g.relationships.size() == before2 && Has(again.explanation, "already said"); }());
  }
  h.check("A6_all_four_frozen_answers_are_admitted_and_built_the_right_way_up_after_two_sentences", admitted == 4 && built == 4, "admitted " + std::to_string(admitted) + ", built " + std::to_string(built));

  // ---- negative controls on one frozen answer
  UnderstandingResult u; const bool loaded = app.load((dir / "run1-20261001-0054.json").string(), u);
  h.check("N0_the_control_fixture_loads", loaded);
  if (!loaded) return h.finish(result);
  const PhysicalGraph g0 = u.validated.graph;

  { PhysicalGraph g = g0; const Amendment a = amendUnderstanding(g, "the chimney connects the ground floor and the first floor");
    h.check("N1_an_unknown_part_is_refused_and_nothing_changes", a.understood && !a.applied && a.problem.find("'chimney'") != std::string::npos
            && toJson(g).dump() == toJson(g0).dump(), a.problem); }
  { PhysicalGraph g = g0; const Amendment a = amendUnderstanding(g, "hello there");
    h.check("N2_a_sentence_with_no_relation_word_is_not_read_as_one", !a.understood && !a.applied && toJson(g).dump() == toJson(g0).dump(), a.problem); }
  { PhysicalGraph g = g0; const Amendment a = amendUnderstanding(g, "the ground floor rests on the foundation");
    const PhysicalRelation* s = Find(g, RelationType::Supports, "foundation_2", "ground_floor");
    h.check("N3_rests_on_is_stored_as_supports_the_right_way_round", a.applied && a.relation == "supports" && s && s->provenance == Provenance::UserStated
            && !Find(g, RelationType::Supports, "ground_floor", "foundation_2"), a.problem + " " + Join(a.explanation)); }
  { PhysicalGraph g = g0;
    PhysicalRelation wrong; wrong.type = RelationType::Supports; wrong.from = "ground_floor"; wrong.to = "foundation_2"; wrong.provenance = Provenance::ModelInferred;
    g.relationships.push_back(wrong);
    const Amendment a = amendUnderstanding(g, "the foundation supports the ground floor");
    h.check("N4_an_inverted_model_statement_is_removed_and_the_persons_is_kept", a.applied && !Find(g, RelationType::Supports, "ground_floor", "foundation_2")
            && Find(g, RelationType::Supports, "foundation_2", "ground_floor") && Has(a.explanation, "Removed the opposite statement"), Join(a.explanation)); }
  { // a model edge that says the same thing is replaced by a new record, never relabelled
    PhysicalGraph g = g0; const PhysicalRelation* model = nullptr;
    for (const auto& r : g.relationships) if (r.provenance == Provenance::ModelInferred && r.type == RelationType::Supports) { model = &r; break; }
    h.check("N5_the_fixture_holds_a_model_supports_edge_to_restate", model != nullptr);
    if (model) {
      const std::string from = model->from, to = model->to;
      const std::string sentence = "the " + std::string(g.part(from) ? g.part(from)->name : from) + " supports the " + std::string(g.part(to) ? g.part(to)->name : to);
      const Amendment a = amendUnderstanding(g, sentence);
      const PhysicalRelation* now = Find(g, RelationType::Supports, from, to);
      h.check("N5_a_restated_model_edge_is_one_record_with_the_person_as_source", a.applied && Count(g, RelationType::Supports, from, to) == 1 && now
              && now->provenance == Provenance::UserStated && now->source.find(sentence) != std::string::npos && Has(a.explanation, "The model had said this too"), sentence + " -> " + Join(a.explanation));
    }
  }
  // "Make it bigger" on a part's card (2026-10-02): the card names the part; no measure means every known size grows
  { PhysicalGraph g = g0; std::vector<double> before;
    for (const auto& d : g.dimensions) if (d.part == "foundation_2") before.push_back(d.si());
    const Amendment a = amendUnderstanding(g, "make the foundation bigger");
    std::vector<double> after; bool derived = true;
    for (const auto& d : g.dimensions) if (d.part == "foundation_2") { after.push_back(d.si()); derived = derived && d.provenance == Provenance::Derived; }
    bool scaled = !before.empty() && before.size() == after.size();
    for (std::size_t i = 0; scaled && i < before.size(); ++i) scaled = std::fabs(after[i] - before[i] * 1.2) < 1e-9;
    h.check("M1_bigger_with_no_measure_scales_every_known_size_of_the_part_and_marks_it_derived", a.applied && a.measure == "size" && scaled && derived, a.problem + " " + Join(a.explanation)); }
  { PhysicalGraph g = g0; bool staircaseHasSize = false; for (const auto& d : g.dimensions) if (d.part == "staircase") staircaseHasSize = true;
    const Amendment a = amendUnderstanding(g, "make the staircase bigger");
    h.check("M2_bigger_on_a_part_with_no_known_size_is_refused_with_how_to_say_one", !staircaseHasSize && a.understood && !a.applied
            && a.problem.find("no size is known for the staircase") != std::string::npos && toJson(g).dump() == toJson(g0).dump(), a.problem); }
  { PhysicalGraph g = g0; const Amendment a = amendUnderstanding(g, "make it bigger");
    h.check("M3_bigger_about_the_whole_thing_still_asks_which_part", a.understood && !a.applied && a.problem.find("say which part") != std::string::npos, a.problem); }
  { PhysicalGraph g = g0; const Amendment a = amendUnderstanding(g, "make the roof flat");
    h.check("N6_a_shape_sentence_is_still_read_as_a_shape", a.applied && a.measure == "shape" && a.relation.empty(), a.problem); }

  // detection control: the promotion is what closes the gate - without it the edges alone do not
  { UnderstandingResult v = u; Amendment a = amendUnderstanding(v.validated.graph, kSentence);
    for (auto& p : v.validated.graph.parts) if (p.id == "staircase") p.provenance = Provenance::ProviderDefault;
    v.validated = WorldPlanningService::revalidate(v.validated);
    CompletionReport r; PlanOutcome o = service.planWithCompletion(v.validated, {}, {}, r, 3);
    h.control("C1_with_the_staircase_left_as_an_assumption_admission_still_refuses", a.applied && !nexa::application::admitConstruction(v.validated, o).accepted); }

  // ---- floor order (2026-10-02, root cause): the model's statement that contradicts the request's own floor names is
  //      removed and said plainly; the person's own statement is never overridden
  { PhysicalGraph g = g0;
    const bool modelInverted = Find(g, RelationType::Above, "ground_floor", "first_floor") && Find(g, RelationType::Above, "ground_floor", "first_floor")->provenance == Provenance::ModelInferred;
    nexa::application::deriveFromRoles(g);
    bool said = false; for (const auto& n : g.uncertainties) if (n.rfind("The model put 'Ground Floor' above 'First Floor'", 0) == 0) said = true;
    h.check("O1_the_model's_inverted_floor_order_is_removed_and_said_in_plain_words", modelInverted && !Find(g, RelationType::Above, "ground_floor", "first_floor")
            && Find(g, RelationType::Above, "first_floor", "ground_floor") && said); }
  { UnderstandingResult v = u; const Amendment a = amendUnderstanding(v.validated.graph, kSentence);
    v.validated = WorldPlanningService::revalidate(v.validated);
    CompletionReport r; PlanOutcome o = service.planWithCompletion(v.validated, {}, {}, r, 4);
    const auto adm = nexa::application::admitConstruction(v.validated, o);
    std::string why; const nexa::world::World w = adm.accepted ? BuildWorld(o.plan, why) : nexa::world::World{"none"};
    const double g = SlabBottom(w, "Ground Floor"), f = SlabBottom(w, "First Floor");
    h.check("O2_run1_with_only_the_staircase_sentence_is_now_built_the_right_way_up", a.applied && adm.accepted && !std::isnan(g) && !std::isnan(f) && g < f,
            "ground " + std::to_string(g) + ", first " + std::to_string(f)); }
  // detection control: an order the PERSON states is kept even against the names, so the height check goes red
  { UnderstandingResult v = u; amendUnderstanding(v.validated.graph, kSentence);
    const Amendment a = amendUnderstanding(v.validated.graph, "the ground floor is above the first floor");
    v.validated = WorldPlanningService::revalidate(v.validated);
    CompletionReport r; PlanOutcome o = service.planWithCompletion(v.validated, {}, {}, r, 6);
    const auto adm = nexa::application::admitConstruction(v.validated, o);
    std::string why; const nexa::world::World w = adm.accepted ? BuildWorld(o.plan, why) : nexa::world::World{"none"};
    const double g = SlabBottom(w, "Ground Floor"), f = SlabBottom(w, "First Floor");
    h.control("C2_a_floor_order_the_person_states_is_never_overridden", a.applied && adm.accepted && !std::isnan(g) && !std::isnan(f) && !(g < f),
              "ground " + std::to_string(g) + ", first " + std::to_string(f)); }

  // ---- a live answer the frozen four did not cover (2026-10-01 03:38, qa/tests/fixtures/live-variants-20261001): the
  //      model called its storeys "Ground Floor Floors" / "First Floor Floors" and ALSO gave "Ground Floor Rooms" /
  //      "First Floor Rooms" the role level. Pinned as it behaves today, limits included.
  if (argc > 3) {
    UnderstandingResult v; const bool vl = app.load((std::filesystem::path(argv[3]) / "run5-20261001-0338.json").string(), v);
    h.check("V0_the_live_variant_loads", vl);
    if (vl) {
      const PhysicalGraph gv = v.validated.graph;
      { PhysicalGraph g = gv; const Amendment a = amendUnderstanding(g, kSentence);
        h.check("V1_the_wrong_name_is_refused_and_the_reply_names_the_parts_with_those_words",
                a.understood && !a.applied && a.relation == "connects" && a.problem.find("'ground floor'") != std::string::npos
                && a.problem.find("Ground Floor Floors") != std::string::npos && a.problem.find("Ground Floor Rooms") != std::string::npos
                && toJson(g).dump() == toJson(gv).dump(), a.problem); }
      const Amendment a = amendUnderstanding(v.validated.graph, "the staircase connects the ground floor floors and the first floor floors");
      h.check("V2_the_answer's_own_names_are_read_and_applied", a.applied && Find(v.validated.graph, RelationType::Connects, "staircase", "ground_floor_floors")
              && Find(v.validated.graph, RelationType::Connects, "staircase", "first_floor_floors"), a.problem + " " + Join(a.explanation));
      v.validated = WorldPlanningService::revalidate(v.validated);
      CompletionReport r; PlanOutcome o = service.planWithCompletion(v.validated, {}, {}, r, 5);
      const auto adm = nexa::application::admitConstruction(v.validated, o);
      // known limit, recorded not hidden: the rooms still count as storeys, and no sentence can yet say what a part IS
      h.check("V3_known_limit_the_staircase_is_settled_but_the_four_storeys_are_not", !adm.accepted && !Has(adm.reasons, "staircase joining the storeys")
              && Has(adm.reasons, "stacked levels"), adm.message());
    }
  }

  return h.finish(result);
}
