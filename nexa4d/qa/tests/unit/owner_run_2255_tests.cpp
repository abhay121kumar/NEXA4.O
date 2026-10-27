// The owner's run of 2026-10-23 22:55 (docs/baseline/OWNER-RUN-2026-10-23-2255-RECORD.md), on the owner's own homes:
//   F2  "why you have added three different size of chimini ? ..." is answered from what was built: the copies of one
//       part are said to be the same size, with each copy's size
//   F3  "remove the rood": a near miss of one part's name is read with that name, applied, and said - never asked
//   F4  "remove first floor": the floor is taken away with what stands only on it, the home is planned with the floor
//       left, and the first sentence's number of floors does not put it back; the only floor is not taken
//   F5  "remove fornt door": a change that leaves the home without something it needs says so, with the builder's reason
//   F6  "you done wrong because if you remove the front door then how user can enter into the room house?": a part the
//       person took away, named in a question, is answered about
//   F7  the ground floor's 100 m by 50 m (the model's sizes, labelled "unknown") is said in the account of what NEXA assumed
// Every check reads through the one path the Studio and the CLI share (the reader, sentenceToRead, the change path, the
// account). Checks that must stay as they were are named "kept_".
//
//   argv[1] result json   argv[2] qa/tests/fixtures/owner-20261023-2255-two-storey
//   argv[3] qa/tests/fixtures/owner-20261023-2255-door-taken   argv[4] qa/tests/fixtures/owner-20261023-ground-floor
//   argv[5] qa/tests/fixtures/live-variants-20261002/live1-20261002-0407.json (a live answer whose floors hang under "Floors")
#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/application/assumptions_account.hpp"
#include "nexa/application/construction_admission.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/open_questions.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/application/sentence_reading.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/creation/standard_providers.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/revision/change_by_diff.hpp"
#include "nexa/transactions/transaction_log.hpp"

using nexa::application::CompletionReport;
using nexa::application::NexaApplication;
using nexa::application::PlanOutcome;
using nexa::application::SemanticPlanner;
using nexa::application::UnderstandingResult;
using nexa::application::WorldPlanningService;
using nexa::application::amendUnderstanding;
using nexa::application::builtSizesOf;

namespace {
bool has(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }
std::string joined(const std::vector<std::string>& v) { std::string s; for (const auto& x : v) s += x + " "; return s; }
int levelsIn(const nexa::knowledge::PhysicalGraph& g) {
  return static_cast<int>(std::count_if(g.parts.begin(), g.parts.end(), [](const nexa::knowledge::PhysicalPart& p) { return p.role == nexa::knowledge::PartRole::Level; }));
}
bool takenAway(const nexa::knowledge::PhysicalGraph& g, const std::string& id) {
  return std::any_of(g.taken_away.begin(), g.taken_away.end(), [&](const nexa::knowledge::TakenAway& t) { return t.part.id == id; });
}
struct RevisionSink final : nexa::revision::IRevisionWorld {
  nexa::world::World world{"owner-run-2255"};
  nexa::transactions::TransactionLog log;
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override { return log.apply(world, cs, nullptr); }
  const nexa::world::World* view() const override { return &world; }
  bool undoGroup(const std::vector<std::uint64_t>& n) override { return log.undoGroup(world, n).has_value(); }
  bool redoGroup(const std::vector<std::uint64_t>& n) override { return log.redoGroup(world, n).has_value(); }
  bool canRedoGroup(const std::vector<std::uint64_t>& n) const override { return log.nextToRedo(n); }
  std::uint64_t newestTransaction() const override { return log.newest(); }
};
}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "owner-run-2255-result.json";
  if (argc < 5) { h.check("fixture_folders_given", false, "argv[2], argv[3] and argv[4] must be the three fixture folders"); return h.finish(result); }
  WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
  const nexa::revision::Planner plan = [&](nexa::knowledge::ValidatedPhysicalGraph& g, int rev) { CompletionReport r; return service.planWithCompletion(g, {}, {}, r, rev); };
  NexaApplication app(nullptr);
  nexa::application::TaughtWords none;

  UnderstandingResult home;
  const bool loaded = app.load((std::filesystem::path(argv[2]) / "understanding.json").string(), home);
  h.check("the_owners_two_storey_home_loads", loaded);
  if (!loaded) return h.finish(result);
  const PlanOutcome first = plan(home.validated, 1);
  const auto built = builtSizesOf(first.plan);
  h.check("the_owners_two_storey_home_is_built", first.ok && first.gate.passed, first.detail);

  // ---- F2: a question about the copies of one part, answered from what was built
  { UnderstandingResult u = home;
    auto& g = u.validated.graph;
    const bool made = amendUnderstanding(g, "make roof flat", &built).applied && amendUnderstanding(g, "add 3 chimini", &built).applied;
    nexa::revision::revalidateAmended(u.validated);
    const PlanOutcome o = plan(u.validated, 2);
    const auto b2 = builtSizesOf(o.plan);
    const std::string asked = "why you have added three different size of chimini ? why not same size? when i am seeing the demision size then that is same but in original in ui you can see size is differ.";
    const auto a = amendUnderstanding(g, asked, &b2);
    h.check("F2_three_chiminis_are_said_to_be_all_the_same_size_with_each_ones_size", made && o.ok && !a.applied && has(a.answer, "all the same size") && has(a.answer, "0.6 m"), a.answer);
    const auto door = amendUnderstanding(g, "how big is the door", &b2);
    h.check("kept_one_part_asked_about_is_not_called_all_the_same_size", has(door.answer, "0.9") && !has(door.answer, "all the same size"), door.answer); }

  // ---- F3: a near miss of one part's name is read with the name, never asked
  { const auto r = nexa::application::sentenceToRead(home.validated.graph, "remove the rood", none, &built);
    h.check("F3_remove_the_rood_is_read_as_remove_the_Roof", r.sentence == "remove the Roof" && has(r.note, "Read as \"remove the Roof\""), r.sentence + " | " + r.note);
    UnderstandingResult u = home;
    const auto a = amendUnderstanding(u.validated.graph, r.sentence, &built);
    h.check("F3_and_the_Roof_is_then_taken_away", a.applied && takenAway(u.validated.graph, "roof_2"), a.problem);
    const auto roop = nexa::application::sentenceToRead(home.validated.graph, "make the roop flat", none, &built);
    h.check("F3_make_the_roop_flat_is_read_as_make_the_Roof_flat", roop.sentence == "make the Roof flat" && has(roop.note, "Read as"), roop.sentence + " | " + roop.note);
    const auto banana = nexa::application::sentenceToRead(home.validated.graph, "remove the banana", none, &built);
    h.check("kept_a_name_close_to_no_part_is_left_as_said", banana.sentence == "remove the banana" && banana.note.empty(), banana.sentence + " | " + banana.note);
    const auto plain = nexa::application::sentenceToRead(home.validated.graph, "remove the Roof", none, &built);
    h.check("kept_a_sentence_without_a_slip_is_left_as_said", plain.sentence == "remove the Roof" && plain.note.empty(), plain.sentence + " | " + plain.note); }

  // ---- F4: a floor taken away, with what stands only on it
  { UnderstandingResult u = home;
    auto& g = u.validated.graph;
    const int windowsBefore = g.part("window") ? g.part("window")->count : 0;
    const auto a = amendUnderstanding(g, "remove first floor", &built);
    const auto* window = g.part("window");
    h.check("F4_remove_first_floor_takes_the_First_Floor_away", a.applied && !g.part("first_floor") && takenAway(g, "first_floor") && levelsIn(g) == 1, a.problem + " | " + joined(a.explanation));
    h.check("F4_with_the_windows_that_stood_on_it_and_the_staircase_that_joined_it", window && windowsBefore == 8 && window->count == 4 && !g.part("staircase") && takenAway(g, "staircase"),
            (window ? std::to_string(window->count) : std::string("no window part")) + " windows | " + joined(a.explanation));
    h.check("F4_and_it_says_what_went_with_it", has(joined(a.explanation), "First Floor") && has(joined(a.explanation), "staircase"), joined(a.explanation));
    nexa::revision::revalidateAmended(u.validated);
    PlanOutcome o = plan(u.validated, 2);
    h.check("F4_the_home_is_planned_and_passes_its_gate_with_one_floor", o.ok && o.gate.passed, o.detail + " | missing: " + joined(o.gate.missing));
    h.check("F4_and_the_first_sentences_two_floors_do_not_put_it_back", levelsIn(u.validated.graph) == 1 && !u.validated.graph.part("first_floor"), std::to_string(levelsIn(u.validated.graph)) + " floors after planning");
    // found while building F4 (CLI, 23:37): the check of what the first sentence named still asked for the First Floor
    std::string requested; for (const auto& d : u.validated.diagnostics) if (d.code == "REQUESTED_PART_MISSING") requested += d.detail + " | ";
    h.check("F4_what_the_first_sentence_named_and_the_person_took_away_is_not_asked_for", requested.empty(), requested);
    const auto admission = nexa::application::admitConstruction(u.validated, o);
    const auto questions = nexa::application::openQuestions(u.validated, o, admission);
    h.check("F4_and_no_question_is_left", admission.accepted && questions.empty(), questions.empty() ? std::string("not admitted") : questions.front().ask);
    const auto last = amendUnderstanding(u.validated.graph, "remove ground floor", &built);
    h.check("F4_the_only_floor_left_is_not_taken_away", !last.applied && has(last.problem, "only"), last.problem); }

  // ---- F4 on a live answer whose floors hang under one "Floors" part that the model says connects both (2026-10-02
  //      live round): the floor structure joins floors but is no way between them, so it stays (the CLI script of
  //      2026-10-24 01:04 found "remove the first floor" refused there: "part 'ground_floor' has parent 'floors_2', which
  //      does not exist")
  if (argc > 5) {
    UnderstandingResult u;
    const bool ok = app.load(argv[5], u);
    const PlanOutcome f0 = ok ? plan(u.validated, 1) : PlanOutcome{};
    const auto b0 = builtSizesOf(f0.plan);
    const auto a = amendUnderstanding(u.validated.graph, "remove the first floor", &b0);
    nexa::revision::revalidateAmended(u.validated);
    PlanOutcome o = plan(u.validated, 2);
    const auto admitted = nexa::application::admitConstruction(u.validated, o);
    std::string orphans; for (const auto& p : u.validated.graph.parts) if (!p.parent.empty() && !u.validated.graph.part(p.parent)) orphans += p.id + " ";
    h.check("F4_a_floor_structure_that_joins_both_floors_stays_and_the_home_still_builds",
            ok && a.applied && u.validated.graph.part("floors_2") && orphans.empty() && o.ok && admitted.accepted, joined(a.explanation) + a.problem + " | orphans: " + orphans + " | " + o.detail);
  }

  // ---- F4 through the one change path after windows were added (the replay of 2026-10-24 01:37 and the CLI: "add 4
  //      windows" then "remove first floor" failed "TARGET_NOT_FOUND reparent" - window copies the new plan keeps had
  //      stood in the first floor's walls, and removing those walls took them along); take back gives the home back
  { RevisionSink w; nexa::creation::UserEdits edits; nexa::creation::SynthesisState s0;
    { nexa::creation::Synthesiser synth(first.plan, w, edits); synth.runAll(s0); }
    nexa::revision::Revisions revs; revs.start({"", home, first.plan, s0, {}, w.log.newest()});
    auto change = [&](const std::string& sentence) {
      UnderstandingResult t = revs.current().understanding;
      const auto a = amendUnderstanding(t.validated.graph, sentence, &built);
      if (!a.applied) return std::string("NOT READ: ") + a.problem;
      nexa::revision::revalidateAmended(t.validated);
      const auto c = nexa::revision::changeByDiff(sentence, t, static_cast<int>(revs.size()) + 1, plan, revs, w, edits);
      return c.applied() ? joined(a.explanation) + c.words : "NOT APPLIED: " + c.message + c.refusal;
    };
    const std::string added = change("add 4 windows");
    const std::uint64_t withWindows = w.world.contentHash();
    const std::string floor = change("remove first floor");
    h.check("F4_a_floor_taken_away_after_windows_were_added_is_changed_as_a_difference", !has(added, "NOT ") && !has(floor, "NOT ") && has(floor, "Took away the First Floor"), added.substr(0, 120) + " || " + floor);
    const auto back = nexa::application::undoRevision(revs, w);
    h.check("F4_and_take_back_gives_the_home_with_both_floors_back", back.moved() && w.world.contentHash() == withWindows, std::to_string(w.world.contentHash()) + " vs " + std::to_string(withWindows)); }

  // ---- F5: a change that leaves the home without something it needs says so (through the one change path)
  { RevisionSink w; nexa::creation::UserEdits edits; nexa::creation::SynthesisState s0;
    { nexa::creation::Synthesiser synth(first.plan, w, edits); synth.runAll(s0); }
    nexa::revision::Revisions revs; revs.start({"", home, first.plan, s0, {}, w.log.newest()});
    auto say = [&](const std::string& sentence) {
      UnderstandingResult t = revs.current().understanding;
      const auto a = amendUnderstanding(t.validated.graph, sentence, &built);
      if (!a.applied) return std::string("NOT READ: ") + a.problem;
      nexa::revision::revalidateAmended(t.validated);
      const auto c = nexa::revision::changeByDiff(sentence, t, static_cast<int>(revs.size()) + 1, plan, revs, w, edits);
      return c.applied() ? c.words : "NOT APPLIED: " + c.message + c.refusal;
    };
    const std::string windows = say("add 2 windows");
    h.check("kept_a_change_that_leaves_every_need_met_says_nothing_of_one", !has(windows, "NOT ") && !has(windows, "now has no") && !has(windows, "people "), windows);
    const std::string door = say("remove fornt door");
    h.check("F5_taking_the_only_door_away_says_the_home_now_has_no_way_in_and_why", !has(door, "NOT ") && has(door, "people go in and out of it"), door);
    // the owner's complaint right after it, with the roof still standing: "room" is one letter from "Roof", and the door's
    // name said in full must win (found by Studio P10_35 on 2026-10-24; the door-taken fixture below has no roof either)
    { UnderstandingResult now = revs.current().understanding;
      const auto c = amendUnderstanding(now.validated.graph, "you done wrong because if you remove the front door then how user can enter into the room house?", &built);
      h.check("F6_the_complaint_is_answered_about_the_door_with_the_roof_still_standing", !c.applied && has(c.answer, "taken away") && has(c.answer, "door"), c.answer); }
    const std::string roof = say("remove the roof");
    h.check("F5_then_taking_the_roof_away_says_the_roofs_reason_and_not_the_doors_again", !has(roof, "NOT ") && has(roof, "people live under it") && !has(roof, "people go in and out of it"), roof); }

  // ---- F6: a part the person took away, named in a question, is answered about
  { UnderstandingResult u;
    const bool taken = app.load((std::filesystem::path(argv[3]) / "understanding.json").string(), u);
    const PlanOutcome o = taken ? plan(u.validated, 1) : PlanOutcome{};
    const auto b = builtSizesOf(o.plan);
    const auto a = amendUnderstanding(u.validated.graph, "you done wrong because if you remove the front door then how user can enter into the room house?", &b);
    h.check("F6_the_owners_complaint_is_answered_about_the_door_that_was_taken_away", taken && !a.applied && has(a.answer, "door") && has(a.answer, "taken away") && !has(a.answer, "I can say how many"), a.answer); }

  // ---- F7: the model's sizes the build used are said, whatever label the model put on them
  { UnderstandingResult u;
    const bool ground = app.load((std::filesystem::path(argv[4]) / "understanding.json").string(), u);
    const PlanOutcome o = ground ? plan(u.validated, 1) : PlanOutcome{};
    const std::string account = o.ok ? nexa::application::assumptionsAccount(u.validated.graph, o.plan.assumed, builtSizesOf(o.plan)) : std::string();
    h.check("F7_the_ground_floors_100_m_by_50_m_is_said", has(account, "100 m long") && has(account, "50 m wide"), account.substr(0, 600));
    const std::string two = nexa::application::assumptionsAccount(home.validated.graph, first.plan.assumed, built);
    h.check("kept_the_two_storey_homes_estimates_are_said_as_before", has(two, "Foundation 10 m long, 8 m wide"), two.substr(0, 600)); }

  return h.finish(result);
}
