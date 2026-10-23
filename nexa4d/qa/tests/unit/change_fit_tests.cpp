// The gaps of the owner's run of 2026-10-21 22:28 (record docs/baseline/OWNER-RUN-2026-10-21-2228-RECORD.md), on the
// owner's own home frozen as the model answered it (qa/tests/fixtures/owner-20261021-chimney-windows), through the one
// change path the Studio and the CLI run (nexa::revision):
//   F1  a part counted twice on the roof is built twice ("add one more chimini on the roof" counted 2 and built 1)
//   F2  an add that does not fit is refused in plain words with the number that does, offered; nothing changes, and
//       nothing on another floor moves when one that fits is made
//   F3  a window a person placed is never moved to a side they did not say
//   F4  "means" teaches only when something NEXA can do follows it
//   F5  the local model is asked only about a sentence that could change something
//   F6  a soft requirement a supported provider left out is not asked as a question
//
//   argv[1] result json      argv[2] the fixture folder qa/tests/fixtures/owner-20261021-chimney-windows
#include <cmath>
#include <filesystem>
#include <map>
#include <string>

#include "../support/harness.hpp"
#include "nexa/application/closed_reading.hpp"
#include "nexa/application/construction_admission.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/open_questions.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/application/sentence_reading.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/creation/procedural/storey_planner.hpp"
#include "nexa/creation/procedural/storey_solver.hpp"
#include "nexa/creation/standard_providers.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/revision/change_by_diff.hpp"
#include "nexa/transactions/transaction_log.hpp"

using nexa::application::Amendment;
using nexa::application::CompletionReport;
using nexa::application::NexaApplication;
using nexa::application::PlanOutcome;
using nexa::application::SemanticPlanner;
using nexa::application::UnderstandingResult;
using nexa::application::WorldPlanningService;
using nexa::application::amendUnderstanding;

namespace {
bool has(const std::string& s, const std::string& what) { return s.find(what) != std::string::npos; }
// the world as the shared change path needs it: written through the log, a whole change undone or redone as one
struct RevisionSink final : nexa::revision::IRevisionWorld {
  nexa::world::World world{"change-fit"};
  nexa::transactions::TransactionLog log;
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override { return log.apply(world, cs, nullptr); }
  const nexa::world::World* view() const override { return &world; }
  bool undoGroup(const std::vector<std::uint64_t>& n) override { return log.undoGroup(world, n).has_value(); }
  bool redoGroup(const std::vector<std::uint64_t>& n) override { return log.redoGroup(world, n).has_value(); }
  bool canRedoGroup(const std::vector<std::uint64_t>& n) const override { return log.nextToRedo(n); }
  std::uint64_t newestTransaction() const override { return log.newest(); }
};
const nexa::planning::PlannedEntity* entity(const nexa::planning::CreationPlan& plan, const std::string& key) {
  for (const auto& e : plan.entities) if (e.key == key) return &e;
  return nullptr;
}
std::string storeyOf(const nexa::planning::CreationPlan& plan, const std::string& key) {
  const auto* e = entity(plan, key);
  return e && e->components.contains("on_storey") && e->components.at("on_storey").is_string() ? e->components.at("on_storey").get<std::string>() : std::string();
}
/** Every piece the change touched that stands on `storey` (changed or added in the new plan, removed from the old). */
std::vector<std::string> touchedOn(const nexa::creation::PlanDiff& d, const nexa::planning::CreationPlan& before, const nexa::planning::CreationPlan& after, const std::string& storey) {
  std::vector<std::string> out;
  for (const auto& c : d.changed) if (storeyOf(after, c.key) == storey) out.push_back(c.key);
  for (const auto& k : d.added) if (storeyOf(after, k) == storey) out.push_back(k);
  for (const auto& k : d.removed) if (storeyOf(before, k) == storey) out.push_back(k);
  return out;
}
double at(const nexa::planning::PlannedEntity* e, const char* axis) { return e && e->components.contains("placement") ? e->components.at("placement").value(axis, 0.0) : 0.0; }
std::string joined(const std::vector<std::string>& v) { std::string s; for (const auto& x : v) s += (s.empty() ? "" : ", ") + x; return s; }
}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "change-fit-result.json";
  if (argc < 3) { h.check("fixture_folder_given", false, "argv[2] must be qa/tests/fixtures/owner-20261021-chimney-windows"); return h.finish(result); }
  const std::filesystem::path dir = argv[2];
  WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
  const nexa::revision::Planner plan = [&](nexa::knowledge::ValidatedPhysicalGraph& g, int rev) { CompletionReport r; return service.planWithCompletion(g, {}, {}, r, rev); };
  NexaApplication app(nullptr);
  UnderstandingResult u; const bool loaded = app.load((dir / "understanding.json").string(), u);
  h.check("F0_the_owners_answer_loads", loaded);
  if (!loaded) return h.finish(result);
  PlanOutcome first = plan(u.validated, 1);   // completion writes the door, the windows and the staircase it adds into u, as the CLI's
  const bool admitted = nexa::application::admitConstruction(u.validated, first).accepted;
  h.check("F0_the_owners_home_is_built", first.ok && first.gate.passed && admitted, first.detail);
  if (!first.ok || !admitted) return h.finish(result);

  RevisionSink w; nexa::creation::UserEdits none; nexa::creation::SynthesisState s0;
  { nexa::creation::Synthesiser synth(first.plan, w, none); synth.runAll(s0); }
  nexa::revision::Revisions revs;
  revs.start({"", u, first.plan, s0, {}, w.log.newest()});
  int rev = 1;
  struct Said { Amendment a; nexa::revision::ChangeOutcome change; nexa::planning::CreationPlan before; std::uint64_t hashBefore = 0; std::size_t revisionsBefore = 0; };
  auto say = [&](const std::string& s) {
    Said out; const auto& now = revs.current();
    out.before = now.plan; out.hashBefore = w.world.contentHash(); out.revisionsBefore = revs.size();
    const nexa::application::BuiltSizes built = nexa::application::builtSizesOf(now.plan);
    UnderstandingResult t = now.understanding;
    out.a = amendUnderstanding(t.validated.graph, s, &built);
    if (!out.a.applied) return out;
    nexa::revision::revalidateAmended(t.validated);
    out.change = nexa::revision::changeByDiff(s, t, ++rev, plan, revs, w, none);
    return out;
  };
  auto refusedCleanly = [&](const Said& s) { return s.change.result == nexa::revision::ChangeOutcome::Result::Refused && w.world.contentHash() == s.hashBefore && revs.size() == s.revisionsBefore; };
  auto plainWords = [](const std::string& r) { return !has(r, "#") && !has(r, "walls_") && !has(r, "_overlapping") && !has(r, "_bounds") && !has(r, "No plan") && !has(r, "construction refused"); };
  std::string groundFloor, roofKey;
  for (const auto& p : u.validated.graph.parts) { if (p.name == "Ground Floor") groundFloor = p.id; if (p.name == "Roof") roofKey = p.id; }

  // ---- F1: a counted part on the roof is built once per copy, each on a place of its own
  { // on the pitched roof the home was built with, tried on a copy: four chiminis, three on the east slope and one on the west
    UnderstandingResult t = u; const nexa::application::BuiltSizes built = nexa::application::builtSizesOf(first.plan);
    const Amendment a0 = amendUnderstanding(t.validated.graph, "add a chimini on the roof", &built);
    const Amendment a1 = amendUnderstanding(t.validated.graph, "add 3 chiminis on the roof", &built);
    const bool a = a0.applied && a1.applied && t.validated.graph.part("chimini") && t.validated.graph.part("chimini")->count == 4;
    nexa::revision::revalidateAmended(t.validated);
    PlanOutcome o = plan(t.validated, 50);
    const auto *c1 = entity(o.plan, "chimini"), *c2 = entity(o.plan, "chimini#2"), *c3 = entity(o.plan, "chimini#3"), *c4 = entity(o.plan, "chimini#4");
    h.check("F1_four_chiminis_asked_for_on_a_pitched_roof_are_four_blocks_on_the_roof", a && o.ok && c1 && c2 && c3 && c4 && !entity(o.plan, "chimini#5")
            && c1->parent_key == roofKey && c4->parent_key == roofKey && c2->name == "chimini 2" && c4->name == "chimini 4", o.ok ? "" : o.detail);
    h.check("F1_the_first_three_stand_along_the_east_slope_and_the_fourth_on_the_west_at_the_same_height",
            c1 && c2 && c3 && c4 && at(c1, "x") > 0.0 && std::abs(at(c1, "x") - at(c2, "x")) < 1e-9 && std::abs(at(c1, "y") - at(c2, "y")) > 0.5 && std::abs(at(c2, "y") - at(c3, "y")) > 0.5
            && at(c4, "x") < 0.0 && std::abs(at(c4, "x") + at(c1, "x")) < 1e-9 && std::abs(at(c4, "z") - at(c1, "z")) < 1e-9,
            c1 && c4 ? "x " + std::to_string(at(c1, "x")) + " / " + std::to_string(at(c4, "x")) + ", z " + std::to_string(at(c1, "z")) + " / " + std::to_string(at(c4, "z")) : "missing");
    // the model's own count beyond the roof's places is built up to them, and the plan says how many were left out
    UnderstandingResult m = u;
    nexa::knowledge::PhysicalPart panel; panel.id = "solar_panel"; panel.name = "solar panel"; panel.role = nexa::knowledge::PartRole::Equipment; panel.count = 8; panel.count_stated = true;
    panel.provenance = nexa::knowledge::Provenance::ModelInferred; panel.system = m.validated.graph.parts.front().system;
    m.validated.graph.parts.push_back(panel);
    nexa::knowledge::PhysicalRelation on; on.from = "solar_panel"; on.to = roofKey; on.type = nexa::knowledge::RelationType::AttachedTo; on.provenance = nexa::knowledge::Provenance::ModelInferred;
    m.validated.graph.relationships.push_back(on);
    nexa::revision::revalidateAmended(m.validated);
    PlanOutcome mo = plan(m.validated, 51);
    bool said = false; for (const auto& l : mo.plan.limitations) if (has(l, "6 of the 8 solar panel stand on the Roof")) said = true;
    h.check("F1_the_models_count_beyond_the_places_is_built_up_to_them_and_said", mo.ok && entity(mo.plan, "solar_panel#6") && !entity(mo.plan, "solar_panel#7") && said, mo.ok ? joined(mo.plan.limitations) : mo.detail);
  }
  { // the owner's sentences, through the change path, on the flat roof
    const Said flat = say("make roof flat");
    const Said one = say("add a chimini on the Roof");
    const Said more = say("add one more chimini on the roof");
    const auto& now = revs.current().plan;
    const auto *c1 = entity(now, "chimini"), *c2 = entity(now, "chimini#2");
    h.check("F1_one_more_chimini_on_the_roof_is_built_a_second_block_beside_the_first",
            flat.change.applied() && one.change.applied() && more.change.applied() && c1 && c2 && c2->parent_key == roofKey
            && std::abs(at(c1, "y") - at(c2, "y")) > 0.5 && std::abs(at(c1, "z") - at(c2, "z")) < 1e-9
            && std::find(more.change.regeneration.diff.added.begin(), more.change.regeneration.diff.added.end(), "chimini#2") != more.change.regeneration.diff.added.end(),
            more.change.message + " | " + more.change.words);
    h.check("F1_and_the_reply_no_longer_says_nothing_that_is_built_changed", has(more.change.words, "chimini") && !has(more.change.words, "Nothing that is built changed"), more.change.words);
    // more than the flat roof's nine places, said by the person: refused with how many fit, nothing changed
    const Said many = say("add 8 chiminis on the roof");
    h.check("F1_eight_more_chiminis_on_a_roof_with_room_for_seven_more_are_refused_with_seven_offered",
            refusedCleanly(many) && many.change.planRefused() && many.change.fits.asked == 8 && many.change.fits.fits == 7 && many.change.fits.sentence == "add 7 chiminis on the roof"
            && many.change.refusal == "Only 7 more chiminis fit there, so NEXA has not added 8. Nothing has changed. For example: add 7 chiminis on the roof.", many.change.refusal + " | " + many.change.message);
  }

  // ---- F2/F3: windows at the front of the First Floor, as the owner said them
  {
    const Said door = say("add door on the first floor at the front");
    const Said two = say("add 2 windows on the first floor at the front");
    h.check("F2_the_door_and_two_windows_at_the_front_of_the_first_floor_are_made", door.change.applied() && two.change.applied(), door.change.message + " | " + two.change.message);
    const auto groundTwo = touchedOn(two.change.regeneration.diff, two.before, revs.current().plan, groundFloor);
    h.check("F2_two_windows_on_the_first_floor_touch_nothing_on_the_ground_floor", two.change.applied() && groundTwo.empty(), joined(groundTwo));
    const Said four = say("add 4 window on the first floor at the front");
    h.check("F2_four_more_where_two_fit_is_refused_and_nothing_changes", refusedCleanly(four) && four.change.planRefused(), four.change.message);
    h.check("F2_the_reply_says_how_many_fit_in_plain_words_and_offers_that_sentence",
            four.change.fits.asked == 4 && four.change.fits.fits == 2 && four.change.fits.sentence == "add 2 windows on the first floor at the front"
            && four.change.refusal == "Only 2 more windows fit there, so NEXA has not added 4. Nothing has changed. For example: add 2 windows on the first floor at the front.",
            four.change.refusal);
    const Said fifty = say("add 50 windows on the first floor at the front");
    h.check("F2_fifty_is_refused_the_same_way_with_the_same_two_offered", refusedCleanly(fifty) && fifty.change.fits.fits == 2 && fifty.change.fits.sentence == "add 2 windows on the first floor at the front"
            && plainWords(fifty.change.refusal), fifty.change.refusal);
    // F6: the refused plan's questions are not the soft requirement the provider left out
    { UnderstandingResult t = revs.current().understanding; const nexa::application::BuiltSizes built = nexa::application::builtSizesOf(revs.current().plan);
      amendUnderstanding(t.validated.graph, "add 50 windows on the first floor at the front", &built);
      nexa::revision::revalidateAmended(t.validated);
      PlanOutcome o = plan(t.validated, 60);
      const auto adm = nexa::application::admitConstruction(t.validated, o, nullptr, nexa::application::AdmissionFor::Sketch);
      std::string asked; bool soft = false;
      for (const auto& q : nexa::application::openQuestions(t.validated, o, adm)) { asked += q.ask + " | "; if (has(q.ask, "fitted precision")) soft = true; }
      h.check("F6_a_soft_requirement_left_out_is_not_asked_beside_a_refused_build", !o.ok && !soft && o.construction.kind == nexa::planning::ProviderSelection::Kind::Supported, asked); }
    const Said offered = say(fifty.change.fits.sentence);
    const auto groundOffered = touchedOn(offered.change.regeneration.diff, offered.before, revs.current().plan, groundFloor);
    h.check("F2_the_offered_sentence_is_made_and_touches_nothing_on_the_ground_floor", offered.change.applied() && groundOffered.empty(), offered.change.message + " | " + joined(groundOffered));
    // F3: every window a person placed at the front stands at the front of the First Floor
    { int front = 0, elsewhere = 0;
      for (const auto& e : revs.current().plan.entities) {
        if (e.semantic_type != "understood.part" || e.key.rfind("window#", 0) != 0) continue;
        const int n = std::stoi(e.key.substr(7));
        if (n < 9) continue;   // the copies the person added: the 9th on (8 by the convention before them)
        if (has(e.parent_key, "/south_1")) ++front; else ++elsewhere;
      }
      h.check("F3_every_window_the_person_placed_stands_at_the_front_of_the_first_floor", front == 4 && elsewhere == 0, std::to_string(front) + " at the front, " + std::to_string(elsewhere) + " elsewhere"); }
    const Said full = say("add a window on the first floor at the front");
    h.check("F2_one_more_on_a_full_front_is_refused_with_the_reason_in_plain_words",
            refusedCleanly(full) && full.change.fits.found() && full.change.fits.fits == 0 && has(full.change.refusal, "NEXA cannot add that: ") && has(full.change.refusal, "does not fit on the front of the First Floor")
            && has(full.change.refusal, "Nothing has changed.") && plainWords(full.change.refusal), full.change.refusal);
    // F3 in the solver itself: a person's openings that do not fit stay on their run and the plan is refused, never moved
    { UnderstandingResult t = revs.current().understanding; const nexa::application::BuiltSizes built = nexa::application::builtSizesOf(revs.current().plan);
      amendUnderstanding(t.validated.graph, "add 3 windows on the first floor at the front", &built);
      nexa::revision::revalidateAmended(t.validated);
      PlanOutcome o = plan(t.validated, 61);
      const auto system = o.system;
      auto cp = nexa::creation::procedural::planConstruction(system);
      const auto report = nexa::creation::procedural::solveConstruction(cp, system);
      int placed = 0, moved = 0; for (const auto& op : cp.openings) if (op.placed_by_person) { if (op.kind == "window") ++placed; if (!has(op.wall_id, "/south_1")) ++moved; }
      h.check("F3_the_solver_moves_no_opening_a_person_placed_and_refuses_what_does_not_fit", !o.ok && !report.hardSatisfied() && placed == 7 && moved == 0
              && report.find("opening_in_wall_bounds") && has(report.find("opening_in_wall_bounds")->explanation, "do not fit on the front of the First Floor"),
              std::to_string(placed) + " placed, " + std::to_string(moved) + " moved; " + (report.find("opening_in_wall_bounds") ? report.find("opening_in_wall_bounds")->explanation : std::string("no such constraint"))); }
  }

  // ---- F4: "means" teaches only when something NEXA can do follows it
  { const auto& g = revs.current().understanding.validated.graph; const nexa::application::BuiltSizes built = nexa::application::builtSizesOf(revs.current().plan);
    nexa::application::TaughtWords taught;
    const std::string complaint = "you are saying wrong i said one more means total 2 chiminis but in the 4d model only 1 showing";
    const auto t = nexa::application::readTeaching(g, complaint, taught, &built);
    h.check("F4_the_owners_complaint_with_means_in_it_is_not_a_phrase_being_taught", !t.is_teaching && t.reply.empty() && taught.meaning.empty(), t.reply);
    const auto r = nexa::application::sentenceToRead(g, complaint, taught, &built);
    h.check("F4_it_is_read_as_any_other_sentence", !r.teaching.is_teaching && r.sentence == complaint, r.sentence + " | " + r.note);
    const auto lesson = nexa::application::readTeaching(g, "scrap that means undo", taught, &built);
    h.check("F4_a_phrase_with_something_to_do_after_means_is_still_taught", lesson.is_teaching && lesson.learned && taught.meaning.count("scrap that"), lesson.reply); }

  // ---- F5: the local model is asked only about a sentence that could change something
  { const auto& g = revs.current().understanding.validated.graph;
    h.check("F5_a_sentence_that_asks_for_nothing_and_names_nothing_is_not_asked_of_the_model", !nexa::application::worthAskingTheModel(g, "good i am checking that how you respond"));
    const std::string reply = nexa::application::nothingToAskAbout(g, "good i am checking that how you respond");
    h.check("F5_it_is_answered_plainly_saying_back_what_was_said_and_what_can_be_said",
            has(reply, "NEXA found nothing to change in \"good i am checking that how you respond\"") && has(reply, "asks for nothing to be changed and names no part of this")
            && has(reply, "nothing has changed") && has(reply, "For example: make the"), reply);
    h.check("F5_a_size_word_a_part_a_slip_or_an_action_is_still_asked",
            nexa::application::worthAskingTheModel(g, "I'd like the upstairs a bit higher") && nexa::application::worthAskingTheModel(g, "the chimini looks odd")
            && nexa::application::worthAskingTheModel(g, "biger please") && nexa::application::worthAskingTheModel(g, "take it away")); }

  return h.finish(result);
}
