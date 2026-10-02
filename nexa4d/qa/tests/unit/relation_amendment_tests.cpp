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
// 2026-10-02 (P*, Q*): the person's other corrections, judged on the BUILT world - four more windows are five window
// panels, a chimney put on the roof stands on the roof, another staircase is a second flight, asking for the door NEXA
// only assumed makes it one door of theirs - and the one plain question NEXA asks when it cannot tell (where, how many,
// which floor, what), with nothing changed and no jargon.
//
//   argv[1] result json      argv[2] the fixture folder qa/tests/fixtures/baseline-v4-20261001
//   argv[3] (optional) qa/tests/fixtures/live-variants-20261001
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <limits>
#include <set>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/world/origin.hpp"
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
  int admitted = 0, built = 0, admittedAlone = 0;
  for (const auto& run : runs) {
    UnderstandingResult u;
    const bool loaded = app.load((dir / (run + ".json")).string(), u);
    h.check("A0_" + run + "_loads_through_the_product_loader", loaded && !u.validated.graph.parts.empty());
    if (!loaded) continue;
    // 1. before any sentence, NEXA gets the obvious right by itself (owner ruling 2026-10-02): the staircase the request
    //    entails is worked out and joins the only two floors, and the floors stand in the order their names mean
    CompletionReport r0; PlanOutcome before = service.planWithCompletion(u.validated, {}, {}, r0, 1);
    const auto adm0 = nexa::application::admitConstruction(u.validated, before);
    { const PhysicalPart* st = u.validated.graph.part("staircase");
      const PhysicalRelation* cg = Find(u.validated.graph, RelationType::Connects, "staircase", "ground_floor");
      const PhysicalRelation* cf = Find(u.validated.graph, RelationType::Connects, "staircase", "first_floor");
      h.check("A1_" + run + "_without_any_sentence_the_staircase_is_worked_out_by_nexa_and_joins_both_floors",
              st && st->provenance == Provenance::Derived && cg && cf && cg->provenance == Provenance::Derived && cf->provenance == Provenance::Derived,
              st ? std::string(name(st->provenance)) : "no staircase");
      std::string why0; const nexa::world::World w0 = adm0.accepted ? BuildWorld(before.plan, why0) : nexa::world::World{"none"};
      const double g0z = SlabBottom(w0, "Ground Floor"), f0z = SlabBottom(w0, "First Floor");
      h.check("A1_" + run + "_without_any_sentence_the_home_is_admitted_and_built_the_right_way_up",
              adm0.accepted && w0.entities().size() > 1 && why0.empty() && !std::isnan(g0z) && !std::isnan(f0z) && g0z < f0z,
              adm0.message() + " " + why0);
      if (adm0.accepted) ++admittedAlone; }

    // 2. the person's genuine correction still works and is recorded as theirs

    const Amendment a = amendUnderstanding(u.validated.graph, kSentence);
    const PhysicalPart* stair = u.validated.graph.part("staircase");
    const PhysicalRelation* toGround = Find(u.validated.graph, RelationType::Connects, "staircase", "ground_floor");
    const PhysicalRelation* toFirst = Find(u.validated.graph, RelationType::Connects, "staircase", "first_floor");
    h.check("A2_" + run + "_the_sentence_is_read_as_connects_and_applied", a.understood && a.applied && a.relation == "connects" && a.part_id == "staircase", a.problem + " " + Join(a.explanation));
    h.check("A2_" + run + "_both_edges_are_the_persons_with_the_sentence_as_source",
            toGround && toFirst && toGround->provenance == Provenance::UserStated && toFirst->provenance == Provenance::UserStated
            && toGround->source.find(kSentence) != std::string::npos && toFirst->source.find(kSentence) != std::string::npos);
    h.check("A2_" + run + "_nexa_says_it_had_worked_this_out_too", stair && Has(a.explanation, "NEXA had worked this out too"), Join(a.explanation));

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
  h.check("A6_all_four_frozen_answers_are_admitted_and_built_without_any_sentence", admittedAlone == 4, "admitted alone " + std::to_string(admittedAlone));
  h.check("A6_and_still_admitted_and_built_the_right_way_up_after_the_corrections", admitted == 4 && built == 4, "admitted " + std::to_string(admitted) + ", built " + std::to_string(built));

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

  // detection control: what is only CUSTOM still cannot buy a pass. Without the window the pack gave, the window NEXA
  // supplies for daylight is its assumption, and admission refuses.
  { UnderstandingResult v = u;
    auto& parts = v.validated.graph.parts; parts.erase(std::remove_if(parts.begin(), parts.end(), [](const PhysicalPart& p) { return p.id == "window"; }), parts.end());
    auto& rels = v.validated.graph.relationships; rels.erase(std::remove_if(rels.begin(), rels.end(), [](const PhysicalRelation& r) { return r.from == "window" || r.to == "window"; }), rels.end());
    v.validated = WorldPlanningService::revalidate(v.validated);
    CompletionReport r; PlanOutcome o = service.planWithCompletion(v.validated, {}, {}, r, 3);
    h.control("C1_an_assumed_window_does_not_let_the_home_pass", !nexa::application::admitConstruction(v.validated, o).accepted); }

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

  // ---- the person's corrections (board cells C1-W1-BE / C1-W2-BE, 2026-10-02): something added or counted, where a
  //      part is, what it is. Each starts from the understanding as the Studio holds it after its first build, goes
  //      through the product's amendment, revalidation, planner, gate and admission, and is judged on the BUILT world.
  struct Built { PlanOutcome o; bool admitted = false; std::string reasons, why; nexa::world::World w{"none"}; };
  auto planBuild = [&](UnderstandingResult& v, int rev) {
    Built b; CompletionReport r; b.o = service.planWithCompletion(v.validated, {}, {}, r, rev);
    const auto adm = nexa::application::admitConstruction(v.validated, b.o);
    b.admitted = adm.accepted; b.reasons = adm.message();
    if (b.admitted) b.w = BuildWorld(b.o.plan, b.why);
    return b;
  };
  auto asBuilt = [&] { UnderstandingResult v = u; planBuild(v, 1); return v; };
  auto amendAndBuild = [&](UnderstandingResult& v, const std::string& sentence, int rev, Amendment& a) {
    a = amendUnderstanding(v.validated.graph, sentence);
    v.validated = WorldPlanningService::revalidate(v.validated);
    return planBuild(v, rev);
  };
  // built as understood parts: "window", "window 2", ... (a counted part's copies are that part too)
  auto partsNamed = [](const nexa::world::World& w, const std::string& stem) {
    int n = 0; for (const auto& [id, e] : w.entities()) if (e.category == "understood.part" && (e.name == stem || e.name.rfind(stem + " ", 0) == 0)) ++n;
    return n;
  };
  { UnderstandingResult v = asBuilt(); const Built b = planBuild(v, 9);
    h.control("C3_without_the_sentence_the_built_home_does_not_have_five_windows", partsNamed(b.w, "window") != 5, std::to_string(partsNamed(b.w, "window"))); }
  { UnderstandingResult v = asBuilt(); Amendment a;
    const Built b = amendAndBuild(v, "add four windows in the walls", 10, a);
    const PhysicalPart* win = v.validated.graph.part("window");
    int planned = 0; for (const auto& e : b.o.plan.entities) if (e.semantic_type == "understood.part" && (e.key == "window" || e.key.rfind("window#", 0) == 0)) ++planned;
    h.check("P1_four_more_windows_make_five_and_five_are_built", a.applied && win && win->count == 5 && Has(a.explanation, "There are now 5 windows")
            && b.admitted && b.why.empty() && planned == 5 && partsNamed(b.w, "window") == 5,
            Join(a.explanation) + " / " + b.reasons + " planned=" + std::to_string(planned) + " built=" + std::to_string(partsNamed(b.w, "window"))); }
  { UnderstandingResult v = asBuilt(); Amendment a;
    const Built b = amendAndBuild(v, "there are six windows", 11, a);
    const PhysicalPart* win = v.validated.graph.part("window");
    h.check("P2_there_are_six_windows_is_the_persons_statement_and_six_are_built", a.applied && win && win->count == 6 && win->provenance == Provenance::UserStated
            && win->source.rfind(nexa::application::kSaidByThePerson, 0) == 0 && b.admitted && partsNamed(b.w, "window") == 6, Join(a.explanation) + " / " + b.reasons); }
  { UnderstandingResult v = asBuilt(); Amendment a;
    const Built b = amendAndBuild(v, "add a door", 12, a);
    const PhysicalPart* door = v.validated.graph.part("door");
    h.check("P3_add_a_door_with_no_place_adds_one_where_the_door_is", a.applied && door && door->count == 2 && Has(a.explanation, "There are now 2 doors")
            && b.admitted && partsNamed(b.w, "door") == 2, Join(a.explanation) + " / " + b.reasons); }
  { UnderstandingResult v = asBuilt(); Amendment a;
    const Built b = amendAndBuild(v, "put a chimney on the roof", 13, a);
    const PhysicalPart* ch = v.validated.graph.part("chimney");
    const PhysicalRelation* carried = Find(v.validated.graph, RelationType::Supports, "roof_2", "chimney");
    double chimneyBottom = std::numeric_limits<double>::quiet_NaN();
    for (const auto& [id, e] : b.w.entities()) if (e.name == "chimney") { const auto bb = nexa::world::ownBounds(b.w, id); if (!bb.empty()) chimneyBottom = bb.min.z; }
    const double firstZ = SlabBottom(b.w, "First Floor");
    h.check("P4_a_chimney_put_on_the_roof_is_a_new_part_of_yours_the_roof_carries", a.applied && ch && ch->provenance == Provenance::UserStated && ch->role == PartRole::StructuralElement
            && carried && carried->provenance == Provenance::UserStated, Join(a.explanation));
    h.check("P4_and_it_is_built_standing_on_the_roof", b.admitted && !std::isnan(chimneyBottom) && !std::isnan(firstZ) && chimneyBottom > firstZ + 2.5,
            b.reasons + " chimney bottom " + std::to_string(chimneyBottom) + ", first floor slab " + std::to_string(firstZ)); }
  { UnderstandingResult v = asBuilt(); Amendment a;
    const Built b = amendAndBuild(v, "add another staircase", 14, a);
    const PhysicalPart* st = v.validated.graph.part("staircase");
    std::vector<double> ys;
    for (const auto& [id, e] : b.w.entities()) if (e.category == "understood.part" && (e.name == "staircase" || e.name == "staircase 2")) { const auto bb = nexa::world::ownBounds(b.w, id); if (!bb.empty()) ys.push_back((bb.min.y + bb.max.y) / 2.0); }
    h.check("P5_another_staircase_is_a_second_flight_beside_the_first", a.applied && st && st->count == 2 && b.admitted && ys.size() == 2 && std::fabs(ys[0] - ys[1]) > 1.0,
            Join(a.explanation) + " / " + b.reasons + " flights=" + std::to_string(ys.size())); }
  { UnderstandingResult v = asBuilt(); const Amendment a = amendUnderstanding(v.validated.graph, "the door is in the walls");
    const PhysicalRelation* r = Find(v.validated.graph, RelationType::OpensThrough, "door", "walls_2");
    h.check("P6_the_door_is_in_the_walls_is_recorded_as_the_persons_and_said_plainly", a.applied && a.relation == "opens_through" && r && r->provenance == Provenance::UserStated
            && Count(v.validated.graph, RelationType::OpensThrough, "door", "walls_2") == 1 && Has(a.explanation, "NEXA had worked this out too"), Join(a.explanation)); }
  { // the model named no door: NEXA assumes one and will not count it; the person asking for a door makes that one theirs
    UnderstandingResult v = u;
    auto& parts = v.validated.graph.parts; parts.erase(std::remove_if(parts.begin(), parts.end(), [](const PhysicalPart& p) { return p.id == "door"; }), parts.end());
    auto& rels = v.validated.graph.relationships; rels.erase(std::remove_if(rels.begin(), rels.end(), [](const PhysicalRelation& r) { return r.from == "door" || r.to == "door"; }), rels.end());
    v.validated = WorldPlanningService::revalidate(v.validated);
    const Built first = planBuild(v, 20);
    bool assumedDoor = false; for (const auto& p : v.validated.graph.parts) if (p.provenance == Provenance::ProviderDefault && p.role == PartRole::Opening) assumedDoor = true;
    h.check("P7_without_a_door_nexa_assumes_one_and_does_not_count_it", !first.admitted && assumedDoor, first.reasons);
    Amendment a; const Built b = amendAndBuild(v, "add a door in the walls", 21, a);
    int doors = 0; bool theirs = true;
    for (const auto& p : v.validated.graph.parts) if (p.role == PartRole::Opening && nexa::planning::vocabulary::hasWord(p.name, {"door"})) { doors += p.count; theirs = theirs && p.provenance == Provenance::UserStated; }
    h.check("P7_asking_for_a_door_makes_the_assumed_one_yours_and_the_home_is_built_with_one_door", a.applied && doors == 1 && theirs && b.admitted && partsNamed(b.w, "door") == 1,
            Join(a.explanation) + " / " + b.reasons + " doors=" + std::to_string(doors)); }
  { UnderstandingResult v = asBuilt(); Amendment a;
    const Built b = amendAndBuild(v, "add a kitchen on the ground floor", 15, a);
    const PhysicalPart* k = v.validated.graph.part("kitchen");
    h.check("P8_a_kitchen_on_the_ground_floor_is_a_room_of_that_floor", a.applied && k && k->role == PartRole::Space && k->parent == "ground_floor"
            && Find(v.validated.graph, RelationType::Contains, "ground_floor", "kitchen"), Join(a.explanation));
    h.check("P8_and_it_is_built_as_a_room", b.admitted && partsNamed(b.w, "kitchen") >= 1, b.reasons + " " + b.o.detail); }
  // ---- a part this home does not have (2026-10-02: the owner typed "make the roop flat"; NEXA ran the model on a "Roop")
  { UnderstandingResult v = asBuilt(); Amendment a;
    amendAndBuild(v, "make the roop flat", 14, a);
    h.check("T1_a_near_miss_is_answered_with_the_part_meant_and_the_sentence_to_say", a.understood && !a.applied && a.reply_is_final
            && a.problem.find("has no part called 'roop'") != std::string::npos && a.problem.find("Did you mean the Roof?") != std::string::npos
            && a.suggestion == "make the Roof flat", a.problem + " | " + a.suggestion);
    Amendment s; const Built c = amendAndBuild(v, a.suggestion.empty() ? std::string("make the Roof flat") : a.suggestion, 15, s);
    const PhysicalPart* roof = v.validated.graph.part("roof_2");
    int gables = 0, decks = 0; for (const auto& [id, e] : c.w.entities()) { if (e.name.find("gable") != std::string::npos) ++gables; if (e.name == "roof deck") ++decks; }
    h.check("T2_saying_the_offered_sentence_makes_the_roof_flat_and_the_home_is_built_with_a_flat_roof", s.applied && roof && roof->shape == Shape::Plate && c.admitted
            && gables == 0 && decks == 1, s.problem + " / " + c.reasons + " gables=" + std::to_string(gables) + " decks=" + std::to_string(decks)); }
  { UnderstandingResult v = asBuilt(); Amendment a;
    amendAndBuild(v, "make the zzzz flat", 16, a);
    h.check("T3_with_nothing_close_the_parts_are_listed_and_nothing_is_offered", a.understood && !a.applied && a.reply_is_final && a.suggestion.empty()
            && a.problem.find("has no part called 'zzzz'") != std::string::npos && a.problem.find("Its parts are:") != std::string::npos, a.problem); }
  // ---- the owner's third run of 2026-10-02 (11:48): one mechanism for every way of asking for a change of size, and
  //      quotation marks are not words. Each is judged on what was READ (the structure), then on what NEXA says.
  { UnderstandingResult v = asBuilt(); Amendment a;
    amendAndBuild(v, "\xE2\x80\x9CMake the ground-floor walls bigger.\xE2\x80\x9D", 20, a);   // in curly quotes, as pasted
    h.check("I1_a_sentence_in_quotation_marks_is_read_as_the_words_inside_them", a.understood && a.intent.verb == "resize" && a.intent.measure == "size"
            && a.problem.find("do not know the word") == std::string::npos && (a.applied || a.problem.find("no size is known for the Walls") != std::string::npos),
            a.intent.verb + " " + a.intent.target + " / " + a.problem); }
  { UnderstandingResult v = asBuilt(); Amendment a;
    amendAndBuild(v, "Increase the height of the ground-floor walls by 0.5 m.", 21, a);
    h.check("I2_increase_the_height_of_by_an_amount_is_a_change_of_height_by_that_much", a.understood && a.intent.verb == "resize" && a.intent.measure == "height"
            && a.intent.amount_kind == "delta" && std::abs(a.intent.amount - 0.5) < 1e-9 && a.problem.find("do not know the word") == std::string::npos
            && (a.applied || a.problem.find("no height is known for the Walls") != std::string::npos), a.intent.verb + " " + a.intent.measure + " " + a.intent.amount_kind + " / " + a.problem); }
  { UnderstandingResult v = asBuilt(); Amendment a;
    const Built b = amendAndBuild(v, "add 0.5 m to the height of the ground floor", 22, a);
    const PhysicalDimension* h2 = nullptr; for (const auto& d : v.validated.graph.dimensions) if (d.part == "ground_floor" && d.measure == Measure::Height) h2 = &d;
    h.check("I3_add_an_amount_to_a_measure_is_not_a_part_added_but_that_measure_grown", a.understood && a.applied && a.intent.verb == "resize" && a.intent.measure == "height"
            && a.intent.amount_kind == "delta" && h2 && std::abs(h2->si() - 3.5) < 1e-6 && b.admitted && v.validated.graph.parts.size() == 10, Join(a.explanation) + " / " + a.problem); }
  { UnderstandingResult v = asBuilt(); Amendment a;
    amendAndBuild(v, "raise the height of the first floor by 20 cm", 23, a);
    h.check("I4_raise_with_a_measure_noun_is_a_change_of_that_measure_not_a_move", a.understood && a.intent.verb == "resize" && a.intent.measure == "height"
            && a.intent.amount_kind == "delta" && std::abs(a.intent.amount - 0.2) < 1e-9 && a.applied, a.intent.verb + " " + a.intent.measure + " / " + a.problem); }
  { UnderstandingResult v = asBuilt(); Amendment a;
    amendAndBuild(v, "reduce the width of the door by 10 cm", 24, a);
    h.check("I5_reduce_the_width_of_by_an_amount_is_a_change_of_width_by_minus_that_much", a.understood && a.intent.verb == "resize" && a.intent.measure == "width"
            && a.intent.amount_kind == "delta" && std::abs(a.intent.amount + 0.1) < 1e-9, a.intent.verb + " " + a.intent.measure + " " + std::to_string(a.intent.amount) + " / " + a.problem); }
  { UnderstandingResult v = asBuilt(); Amendment a;
    amendAndBuild(v, "make the ground floor walls 3 m tall", 25, a);
    h.check("I6_a_part_named_with_a_place_is_the_part_and_the_place_is_said_to_be_beyond_nexa_yet", a.understood && a.applied && a.part_id == "walls_2"
            && Has(a.explanation, "'ground floor' says where. NEXA cannot yet change the Walls there only"), Join(a.explanation) + " / " + a.problem); }

  // ---- the owner's own run of 2026-10-02 10:27: "remove the roop", "add 2 window in first floor in back side of home"
  { UnderstandingResult v = asBuilt(); Amendment a;
    amendAndBuild(v, "remove the roop", 17, a);
    h.check("R1_taking_away_a_part_that_is_not_there_names_the_part_meant", a.understood && !a.applied && a.reply_is_final && a.suggestion.empty()
            && a.problem.find("has no part called 'roop'") != std::string::npos && a.problem.find("Did you mean the Roof?") != std::string::npos, a.problem);
    Amendment r; amendAndBuild(v, "remove the roof", 18, r);
    h.check("R2_taking_a_part_away_is_refused_plainly_and_the_part_stays", r.understood && !r.applied && r.reply_is_final && v.validated.graph.part("roof_2")
            && r.problem.find("cannot take a part away yet") != std::string::npos && r.problem.find("The Roof stays") != std::string::npos, r.problem); }
  { UnderstandingResult v = asBuilt(); Amendment a;
    const Built b = amendAndBuild(v, "add 2 window in first floor in back side of home", 19, a);
    // the floor is where, the wall is what it is in: the window already in the Walls gains two, nothing goes through a floor
    const PhysicalPart* win = v.validated.graph.part("window");
    bool inWalls = false, inFloor = false;
    for (const auto& r : v.validated.graph.relationships) if (r.type == RelationType::OpensThrough && r.from.rfind("window", 0) == 0) { if (r.to == "walls_2") inWalls = true; if (r.to == "first_floor") inFloor = true; }
    h.check("W3_a_window_asked_for_on_a_floor_is_in_the_wall_said_so_and_the_home_is_built", a.applied && win && win->count == 3 && inWalls && !inFloor && b.admitted && b.why.empty()
            && partsNamed(b.w, "window") == 3 && Has(a.explanation, "Added 2 windows in the Walls") && Has(a.explanation, "cannot yet place them exactly 'in back side of home' or choose the floor")
            && Has(a.explanation, "they go where there is space in the Walls"), Join(a.explanation) + " / " + b.reasons + " count=" + std::to_string(win ? win->count : -1)); }
  // asked, never guessed, and nothing changes: the one question each, in plain words (owner ruling 2026-10-02)
  auto asks = [&](const std::string& sentence, const std::string& needle, const std::string& label) {
    UnderstandingResult v = asBuilt(); const std::string before = toJson(v.validated.graph).dump();
    const Amendment a = amendUnderstanding(v.validated.graph, sentence);
    h.check(label, a.understood && !a.applied && a.reply_is_final && a.problem.find(needle) != std::string::npos && toJson(v.validated.graph).dump() == before, a.problem);
  };
  asks("add a chimney", "Where should it go? For example: add a chimney on the Roof.", "Q1_a_new_part_with_no_place_is_asked_where");
  asks("add a chimney on the garage", "has no part called 'garage'. Its parts are: ", "Q2_a_place_that_is_not_there_is_said_with_the_parts_there_are");
  asks("add a third floor", "NEXA cannot add a whole floor yet", "Q3_adding_a_floor_is_refused_in_plain_words");
  asks("add windows", "How many windows should NEXA add?", "Q4_a_number_left_open_is_asked");
  asks("put something between the two rooms", "What should it be?", "Q5_something_between_the_two_rooms_is_asked_what");
  asks("add a kitchen", "Which floor should it be on: the Ground Floor or the First Floor?", "Q6_a_room_with_two_floors_to_choose_from_is_asked_which_floor");
  asks("the first floor is a room", "NEXA keeps the floors you asked for", "Q7_saying_a_floor_is_a_room_cannot_change_the_floors_asked_for");
  asks("there are no windows", "NEXA cannot take a part away yet", "Q8_taking_a_part_away_is_refused_plainly");
  { UnderstandingResult v = asBuilt(); const Amendment a = amendUnderstanding(v.validated.graph, "put the door beside the window");
    h.check("Q9_put_the_door_beside_the_window_is_still_a_move_not_an_addition", !a.applied && !a.reply_is_final, a.problem); }
  // ---- save and reopen (board cells C1-W4-BE, C1-W4-QA): the amended home saved and reopened is the same understanding,
  //      it builds the same world, and every entity in that world says where it came from (zero unexplained entities)
  { UnderstandingResult v = asBuilt(); Amendment a1, a2;
    amendAndBuild(v, "add four windows in the walls", 30, a1);
    const Built b = amendAndBuild(v, "put a chimney on the roof", 31, a2);
    const std::string saved = (std::filesystem::path(result).parent_path() / "relation-amendment-saved-home.json").string();
    UnderstandingResult back; const bool wrote = NexaApplication::save(v, saved), read = wrote && app.load(saved, back);
    h.check("S1_the_amended_home_saves_and_reopens_as_the_same_understanding", a1.applied && a2.applied && read && toJson(back.validated.graph).dump() == toJson(v.validated.graph).dump(),
            wrote ? (read ? "differs after reopening" : "could not reopen") : "could not save");
    const Built again = planBuild(back, 32);
    // the same world: the same entities by name and kind, each with the same extent (revisions differ by design)
    auto shape = [](const nexa::world::World& w) {
      std::vector<std::string> rows;
      for (const auto& [id, e] : w.entities()) {
        const auto bb = nexa::world::ownBounds(w, id);
        char ext[160] = "no geometry";
        if (!bb.empty()) std::snprintf(ext, sizeof ext, "%.6f %.6f %.6f %.6f %.6f %.6f", bb.min.x, bb.min.y, bb.min.z, bb.max.x, bb.max.y, bb.max.z);
        rows.push_back(e.category + " | " + e.name + " | " + ext);
      }
      std::sort(rows.begin(), rows.end()); return rows;
    };
    h.check("S2_the_reopened_home_builds_the_same_world", b.admitted && again.admitted && !b.w.entities().empty() && shape(b.w) == shape(again.w),
            std::to_string(b.w.entities().size()) + " vs " + std::to_string(again.w.entities().size()) + " entities");
    int unexplained = 0; std::string which;
    for (const auto& [id, e] : again.w.entities()) {
      const auto o = nexa::world::originOf(again.w, id);
      const bool known = o && (o->semantic_entity_id == "root" || back.validated.graph.part(o->semantic_entity_id));
      if (!known) { ++unexplained; if (which.size() < 300) which += e.name + "; "; }
    }
    h.check("S3_every_built_entity_names_the_part_it_came_from", again.admitted && unexplained == 0, std::to_string(unexplained) + " unexplained: " + which);
    std::error_code ec; std::filesystem::remove(saved, ec); }

  // ---- the world evaluator's criteria as a gate (board cell C1-W3-QA, 2026-10-02), on every turn of the conversation and
  //      every frozen answer: each part of the understanding is an entity that says it is that part; every piece names a
  //      part that is an entity; every entity says where it came from. qa/tools/evaluate-world.py found three ways to
  //      break these the first time it was run on built homes - a part making several floors had no entity, rooms had
  //      no origin, a room's walls named a part called "layout"; these checks keep them from coming back.
  {
    using nexa::world::OriginKind;
    auto semantic = [](OriginKind k) { return k == OriginKind::UserStated || k == OriginKind::RetrievedClaim || k == OriginKind::ModelHypothesis || k == OriginKind::ValidatedDerivation; };
    int turnsBuilt = 0, turnsHeld = 0; std::string broken;
    for (const auto& run : runs) {
      UnderstandingResult v; if (!app.load((dir / (run + ".json")).string(), v)) { broken += run + " did not load; "; continue; }
      for (int turn = 0; turn <= 3; ++turn) {
        Amendment a;
        const char* said[] = {"", "add four windows in the walls", "put a chimney on the roof", "add a kitchen on the ground floor"};
        const Built bt = turn == 0 ? planBuild(v, 40) : amendAndBuild(v, said[turn], 40 + turn, a);
        if (!bt.admitted || bt.w.entities().empty()) { broken += run + " turn " + std::to_string(turn) + " not built; "; continue; }
        ++turnsBuilt;
        std::set<std::string> partsWithEntity, missing, dangling; int noOrigin = 0;
        for (const auto& [id, e] : bt.w.entities()) {
          const auto o = nexa::world::originOf(bt.w, id);
          if (!o) { ++noOrigin; continue; }
          if (semantic(o->kind)) partsWithEntity.insert(o->semantic_entity_id);
        }
        for (const auto& [id, e] : bt.w.entities()) {
          const auto o = nexa::world::originOf(bt.w, id);
          if (o && !semantic(o->kind) && o->semantic_entity_id != "root" && !partsWithEntity.count(o->semantic_entity_id)) dangling.insert(e.name);
        }
        for (const auto& p : v.validated.graph.parts) if (!partsWithEntity.count(p.id)) missing.insert(p.id);
        if (missing.empty() && dangling.empty() && noOrigin == 0) { ++turnsHeld; continue; }
        broken += run + " turn " + std::to_string(turn) + ":";
        for (const auto& m : missing) broken += " part without an entity " + m + ";";
        for (const auto& d : dangling) { broken += " piece naming nothing '" + d + "';"; if (broken.size() > 1500) break; }
        if (noOrigin) broken += " " + std::to_string(noOrigin) + " without an origin;";
        broken += " ";
      }
    }
    h.check("W1_every_turn_of_the_conversation_builds_on_every_frozen_answer", turnsBuilt == 4 * 4, std::to_string(turnsBuilt) + " of 16 built; " + broken);
    h.check("W2_every_part_is_an_entity_every_piece_names_one_and_every_entity_has_an_origin", turnsHeld == turnsBuilt && turnsBuilt > 0, broken);
  }

  { // no jargon in anything said to the person (owner ruling 2026-10-02)
    std::vector<std::string> said;
    for (const char* s : {"add four windows in the walls", "put a chimney on the roof", "add another staircase", "the door is in the walls", "add a chimney", "add a third floor",
                          "add windows", "add a kitchen", "the first floor is a room", "add a chimney on the garage"}) {
      UnderstandingResult v = asBuilt(); const Amendment a = amendUnderstanding(v.validated.graph, s);
      said.push_back(a.problem); for (const auto& e : a.explanation) said.push_back(e);
    }
    std::string jargon;
    for (const auto& line : said) for (const char* word : {"role", "level", "circulation", "gate", "storey", "admission", "provenance", "user_stated", "provider_default", "opens_through"})
      if (nexa::planning::vocabulary::hasWord(line, {word})) jargon += std::string(word) + " in: " + line + " | ";
    h.check("Q10_nothing_said_about_an_addition_uses_jargon", jargon.empty(), jargon); }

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
      // root fix 2026-10-02: the model had called the rooms SPACES; NEXA's old name rule made them floors. Now NEXA restores
      // the model's role itself, says so, and the answer has exactly the two floors the request asked for
      int floors = 0; bool roomsAreSpaces = true, said = false;
      for (const auto& q : v.validated.graph.parts) {
        if (q.role == PartRole::Level) ++floors;
        if ((q.id == "ground_floor_rooms" || q.id == "first_floor_rooms") && q.role != PartRole::Space) roomsAreSpaces = false;
      }
      for (const auto& n : v.validated.graph.uncertainties) if (n.rfind("The model called 'Ground Floor Rooms' a space", 0) == 0) said = true;
      h.check("V3_the_rooms_are_rooms_again_and_there_are_exactly_two_floors", floors == 2 && roomsAreSpaces && said,
              std::to_string(floors) + " floors");
      std::string why; const nexa::world::World w = adm.accepted ? BuildWorld(o.plan, why) : nexa::world::World{"none"};
      h.check("V4_the_live_answer_is_admitted_and_built", adm.accepted && w.entities().size() > 1 && why.empty(), adm.message() + " " + why);
      // the person saying what a part is: recorded as theirs, and NEXA's reading of names never undoes it
      { PhysicalGraph g = gv; const Amendment s = amendUnderstanding(g, "the ground floor rooms are rooms");
        nexa::application::deriveFromRoles(g);
        const PhysicalPart* rooms = g.part("ground_floor_rooms");
        h.check("V5_saying_the_rooms_are_rooms_is_recorded_as_the_persons_and_kept", s.applied && rooms && rooms->role == PartRole::Space && rooms->provenance == Provenance::UserStated
                && Has(s.explanation, "rooms now, as you said"), Join(s.explanation) + " " + s.problem); }
    }
  }

  // ---- the first live acceptance run of 2026-10-02 (04:07, qa/tests/fixtures/live-variants-20261002, hashed): the model
  //      said the Roof holds up the Structural Frame, which holds up the Walls, which hold up the Roof - a support circle
  //      the planner refused - and it called its Windows and Doors equipment. Everything the person then said was
  //      applied and nothing could be built. NEXA must settle both by knowledge and build the home without a sentence.
  if (argc > 4) {
    UnderstandingResult L; const bool ll = app.load((std::filesystem::path(argv[4]) / "live1-20261002-0407.json").string(), L);
    h.check("L0_the_live_answer_loads", ll);
    if (ll) {
      h.check("L0_as_the_model_answered_it_holds_a_support_circle", !nexa::application::supportCircle(L.validated.graph).empty());
      const Built lb = planBuild(L, 50);
      bool circleSaid = false, openingsSaid = false; int openings = 0, hosted = 0;
      for (const auto& n : L.validated.graph.uncertainties) {
        if (n.find("a circle in which each part would carry itself") != std::string::npos && n.find("removed 'the Roof holds up the Structural Frame'") != std::string::npos) circleSaid = true;
        if (n.rfind("The model called the Windows", 0) == 0) openingsSaid = true;
      }
      for (const auto& p : L.validated.graph.parts) if (p.role == PartRole::Opening) {
        ++openings; for (const auto& r : L.validated.graph.relationships) if (r.from == p.id && r.type == RelationType::OpensThrough) { ++hosted; break; }
      }
      h.check("L1_nexa_breaks_the_support_circle_itself_and_says_so_plainly", nexa::application::supportCircle(L.validated.graph).empty() && circleSaid);
      h.check("L2_the_windows_and_doors_are_openings_and_in_the_only_wall", openings == 2 && hosted == 2 && openingsSaid, std::to_string(openings) + " openings, " + std::to_string(hosted) + " hosted");
      h.check("L3_the_live_answer_is_admitted_and_built_without_any_sentence", lb.admitted && lb.why.empty() && partsNamed(lb.w, "Windows") == 1 && partsNamed(lb.w, "Doors") == 1, lb.reasons + " " + lb.o.detail);
      Amendment a1, a2, a3;
      const Built b1 = amendAndBuild(L, "add four windows in the walls", 51, a1);
      const Built b2 = amendAndBuild(L, "put a chimney on the roof", 52, a2);
      const Built b3 = amendAndBuild(L, "add a kitchen on the ground floor", 53, a3);
      h.check("L4_the_three_corrections_apply_and_the_home_is_built_after_each", a1.applied && a2.applied && a3.applied && b1.admitted && b2.admitted && b3.admitted
              && partsNamed(b1.w, "Windows") == 5, a1.problem + a2.problem + a3.problem + " / " + b1.reasons + " / " + b2.reasons + " / " + b3.reasons);
    }
    // round 2, run 1 (05:25): "Floors" given the role level (three floors for two), saved as degraded with nothing removed
    UnderstandingResult M; const bool ml = app.load((std::filesystem::path(argv[4]) / "live2-20261002-0525.json").string(), M);
    h.check("L5_the_second_live_answer_loads_and_is_not_marked_as_having_lost_what_it_never_lost", ml && !M.validated.assessment.degraded && M.validated.removed_information.empty(),
            ml ? std::string(M.validated.assessment.degraded ? "still degraded" : "") : "did not load");
    if (ml) {
      const Built mb = planBuild(M, 60);
      int floors = 0; for (const auto& p : M.validated.graph.parts) if (p.role == PartRole::Level) ++floors;
      const PhysicalPart* fl = M.validated.graph.part("floors_2");
      bool said = false; for (const auto& n : M.validated.graph.uncertainties) if (n.rfind("The model called the Floors a floor", 0) == 0) said = true;
      h.check("L6_floors_with_no_number_is_the_floor_structure_and_the_home_has_the_two_floors_asked_for", floors == 2 && fl && fl->role == PartRole::StructuralElement && said, std::to_string(floors) + " floors");
      h.check("L7_it_is_admitted_and_built_without_a_sentence", mb.admitted && mb.why.empty(), mb.reasons + " " + mb.o.detail);
      Amendment m1, m2, m3;
      const Built c1 = amendAndBuild(M, "add four windows in the walls", 61, m1);
      const Built c2 = amendAndBuild(M, "put a chimney on the roof", 62, m2);
      const Built c3 = amendAndBuild(M, "add a kitchen on the ground floor", 63, m3);
      h.check("L7_and_after_each_of_the_three_corrections", m1.applied && m2.applied && m3.applied && c1.admitted && c2.admitted && c3.admitted && partsNamed(c1.w, "window") == 5,
              m1.problem + m2.problem + m3.problem + " / " + c1.reasons + " / " + c2.reasons + " / " + c3.reasons);
    }
  }

  return h.finish(result);
}
