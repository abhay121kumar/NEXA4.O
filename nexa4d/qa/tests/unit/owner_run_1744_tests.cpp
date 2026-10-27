// The owner's run of 2026-10-24 17:44 (docs/baseline/OWNER-RUN-2026-10-24-1744-RECORD.md), on the owner's own home:
//   G1  "create only ground floor house where" was refused "I could not tell what to make from that": "only" before the
//       thing was read as "show only ...", which left nothing to make; a "where" with nothing after it joined the thing
//   G2  "delete chimini" and "remove door" said again after the part was taken away were answered "This house has no
//       part called ...", as if it had never been there
//   G3  "add 100 door" added one door called "100 door": a count of three digits was read as part of the name
//   G4  "remove front door" took away the door on the right ("NEXA chose which") and said "There is now 1 doors": a side
//       said before the part's name was not read. Found with it: "remove ground floor window" took away the whole
//       Ground Floor, since floors can be taken away (2026-10-23 22:55), because the floor's name was matched first
//   G5  a block stood on the flat roof: the model said the Roof supports the Ceiling, a room, and the room was both laid
//       out inside the storey and stood on the roof as a 0.6 m by 0.6 m by 1.5 m block
// Every check reads through the one path the Studio and the CLI share (the sentence readers, the change path, the plan).
// Checks that must stay as they were are named "kept_".
//
//   argv[1] result json   argv[2] qa/tests/fixtures/owner-20261024-1744-ground-floor
//   argv[3] qa/tests/fixtures/owner-20261023-2255-two-storey
#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/application/request_anchor.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/creation/standard_providers.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/intent/compiler.hpp"
#include "nexa/intent/interpreter.hpp"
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
using nexa::application::builtSizesOf;

namespace {
bool has(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }
std::string joined(const std::vector<std::string>& v) { std::string s; for (const auto& x : v) s += x + " "; return s; }
int levelsIn(const nexa::knowledge::PhysicalGraph& g) {
  return static_cast<int>(std::count_if(g.parts.begin(), g.parts.end(), [](const nexa::knowledge::PhysicalPart& p) { return p.role == nexa::knowledge::PartRole::Level; }));
}
int countOf(const nexa::knowledge::PhysicalGraph& g, const std::string& id) { const auto* p = g.part(id); return p ? p->count : 0; }
bool takenAt(const nexa::knowledge::PhysicalGraph& g, const std::string& id, const std::string& level, const std::string& side) {
  const auto* p = g.part(id);
  return p && std::any_of(p->taken.begin(), p->taken.end(), [&](const nexa::knowledge::PartPlacement& t) { return (level.empty() || t.level == level) && (side.empty() || t.side == side); });
}
struct RevisionSink final : nexa::revision::IRevisionWorld {
  nexa::world::World world{"owner-run-1744"};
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
  const std::string result = argc > 1 ? argv[1] : "owner-run-1744-result.json";
  if (argc < 4) { h.check("fixture_folders_given", false, "argv[2] and argv[3] must be the two fixture folders"); return h.finish(result); }
  WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
  const nexa::revision::Planner plan = [&](nexa::knowledge::ValidatedPhysicalGraph& g, int rev) { CompletionReport r; return service.planWithCompletion(g, {}, {}, r, rev); };
  NexaApplication app(nullptr);

  // ---- G1: the first sentence, read by the creation path's reader and by the anchor the understanding starts from
  { nexa::intent::Interpreter interpreter;
    nexa::intent::IntentCompiler compiler(interpreter);
    const auto c = compiler.compile("create only ground floor house where");
    h.check("G1_create_only_ground_floor_house_where_is_read_as_a_ground_floor_house", c.ok && c.document.subject == "ground floor house",
            c.document.subject + " | " + joined(c.errors));
    h.check("G1_and_the_where_with_nothing_after_it_is_said_as_not_understood",
            std::find(c.document.unrecognised.begin(), c.document.unrecognised.end(), "where") != c.document.unrecognised.end(), joined(c.document.unrecognised));
    const auto anchor = nexa::application::anchorFor(std::string("create only ground floor house where"));
    h.check("G1_the_understandings_anchor_reads_the_same_thing", anchor.requested_subject == "ground floor house", anchor.requested_subject);
    const auto just = compiler.compile("make just a wooden stool");
    h.check("G1_make_just_a_wooden_stool_is_a_stool", just.ok && just.document.subject == "stool", just.document.subject + " | " + joined(just.errors));
    const auto engine = compiler.compile("make a car, only the engine");
    h.check("kept_only_after_the_thing_still_shows_only_that_part",
            engine.ok && engine.document.subject == "car" && engine.document.visibility.size() == 1 && engine.document.visibility.front().value("part", std::string{}) == "engine",
            engine.document.subject);
    const auto house = compiler.compile("make ground floor house");
    h.check("kept_make_ground_floor_house_is_read_as_before", house.ok && house.document.subject == "ground floor house" && house.document.unrecognised.empty(), house.document.subject); }

  UnderstandingResult home;
  const bool loaded = app.load((std::filesystem::path(argv[2]) / "understanding.json").string(), home);
  h.check("the_owners_ground_floor_house_loads", loaded);
  if (!loaded) return h.finish(result);
  PlanOutcome first = plan(home.validated, 1);   // completion writes the floor it adds into the understanding, as the Studio's
  h.check("the_owners_ground_floor_house_is_built", first.ok && first.gate.passed, first.detail);
  if (!first.ok) return h.finish(result);
  std::string roofId; for (const auto& p : home.validated.graph.parts) if (p.name == "Roof") roofId = p.id;

  // ---- G5: a room is never a block on the roof
  { bool ceilingOnRoof = false, ceilingRoom = false;
    for (const auto& e : first.plan.entities) {
      if ((e.key == "ceiling" || e.key.rfind("ceiling#", 0) == 0) && e.parent_key == roofId) ceilingOnRoof = true;
      if (e.name == "Ceiling" && e.parent_key != roofId) ceilingRoom = true;
    }
    bool sizedAsABlock = false;
    for (const auto& a : first.plan.assumed) if (a.value("about", std::string{}) == "ceiling" && a.value("what", std::string{}) == "size") sizedAsABlock = true;
    h.check("G5_the_Ceiling_the_model_called_a_room_does_not_stand_on_the_roof", !roofId.empty() && !ceilingOnRoof && !sizedAsABlock);
    h.check("G5_and_it_is_still_laid_out_inside_the_storey", ceilingRoom); }

  // the owner's conversation, through the change path the Studio and the CLI run
  RevisionSink w; nexa::creation::UserEdits none; nexa::creation::SynthesisState s0;
  { nexa::creation::Synthesiser synth(first.plan, w, none); synth.runAll(s0); }
  nexa::revision::Revisions revs;
  revs.start({"", home, first.plan, s0, {}, w.log.newest()});
  int rev = 1;
  struct Said { Amendment a; nexa::revision::ChangeOutcome change; std::uint64_t hashBefore = 0; };
  auto say = [&](const std::string& s) {
    Said out; const auto& now = revs.current();
    out.hashBefore = w.world.contentHash();
    const nexa::application::BuiltSizes built = builtSizesOf(now.plan);
    UnderstandingResult t = now.understanding;
    out.a = amendUnderstanding(t.validated.graph, s, &built);
    if (!out.a.applied) return out;
    nexa::revision::revalidateAmended(t.validated);
    out.change = nexa::revision::changeByDiff(s, t, ++rev, plan, revs, w, none);
    return out;
  };
  auto graph = [&]() -> const nexa::knowledge::PhysicalGraph& { return revs.current().understanding.validated.graph; };

  // ---- G2: a part said again after it was taken away
  { const Said never = say("remove chimini");
    h.check("kept_a_part_that_was_never_there_is_still_no_part_called", !never.a.applied && has(never.a.problem, "no part called 'chimini'"), never.a.problem);
    const Said flat = say("make roof flat"), added = say("add chimini"), gone = say("delete chimini");
    h.check("G2_the_owners_chimini_is_made_and_taken_away", flat.change.applied() && added.change.applied() && gone.change.applied(), gone.a.problem + gone.change.message);
    const Said again = say("delete chimini");
    h.check("G2_delete_chimini_again_says_it_was_already_taken_away_and_by_which_words",
            !again.a.applied && has(again.a.problem, "already taken away") && has(again.a.problem, "\"delete chimini\"") && !has(again.a.problem, "no part called"), again.a.problem);
    h.check("G2_and_nothing_changes", w.world.contentHash() == again.hashBefore); }

  // ---- G3: a count of three digits
  { const Said hundred = say("add 100 door");
    h.check("G3_add_100_door_is_read_as_a_hundred_doors_and_refused_with_how_many_fit",
            hundred.a.applied && hundred.change.result == nexa::revision::ChangeOutcome::Result::Refused && hundred.change.fits.asked == 100
            && has(hundred.change.refusal, "more doors fit there, so NEXA has not added 100"), hundred.a.problem + " | " + joined(hundred.a.explanation) + " | " + hundred.change.refusal);
    h.check("G3_and_no_part_is_called_100_door", !graph().part("100_door") && std::none_of(graph().parts.begin(), graph().parts.end(), [](const nexa::knowledge::PhysicalPart& p) { return has(p.name, "100"); }));
    const Said windows = say("add 100 windows");
    h.check("G3_add_100_windows_is_refused_the_same_way", windows.change.fits.asked == 100 && has(windows.change.refusal, "more windows fit there, so NEXA has not added 100"), windows.change.refusal); }

  // ---- G4: a side said before the part's name; "1 door"
  { const Said one = say("add a door");
    h.check("G4_a_second_door_is_added", one.change.applied() && countOf(graph(), "doors") == 2, one.a.problem + one.change.message);
    const Said back = say("remove the back door");
    h.check("G4_remove_the_back_door_says_there_is_none_at_the_back", !back.a.applied && has(back.a.problem, "There is no door at the back"), back.a.problem + " | " + joined(back.a.explanation));
    const Said front = say("remove front door");
    h.check("G4_remove_front_door_takes_the_door_at_the_front", front.change.applied() && takenAt(graph(), "doors", "", "front") && countOf(graph(), "doors") == 1,
            joined(front.a.explanation));
    h.check("G4_and_says_there_is_now_1_door_not_1_doors", has(joined(front.a.explanation), "There is now 1 door.") && !has(joined(front.a.explanation), "1 doors"), joined(front.a.explanation));
    const Said last = say("remove door");
    h.check("kept_remove_door_takes_the_last_door_away_whole", last.change.applied() && !graph().part("doors"), joined(last.a.explanation));
    const Said again = say("remove door");
    h.check("G2_remove_door_again_says_the_Doors_were_already_taken_away",
            !again.a.applied && has(again.a.problem, "already taken away") && has(again.a.problem, "\"remove door\"") && !has(again.a.problem, "no part called"), again.a.problem); }

  // ---- G4: a floor said before the part's name is where the part is, never the floor itself
  { UnderstandingResult two;
    const bool ok = app.load((std::filesystem::path(argv[3]) / "understanding.json").string(), two);
    h.check("the_owners_two_storey_home_loads", ok);
    if (ok) {
      const PlanOutcome o = plan(two.validated, 1);
      const auto built = builtSizesOf(o.plan);
      { auto g = two.validated.graph;
        const auto a = amendUnderstanding(g, "remove ground floor window", &built);
        h.check("G4_remove_ground_floor_window_takes_one_window_and_keeps_both_floors",
                a.applied && levelsIn(g) == 2 && g.part("ground_floor") && countOf(g, "window") == 7 && takenAt(g, "window", "ground_floor", ""), a.problem + " | " + joined(a.explanation)); }
      { auto g = two.validated.graph;
        const auto a = amendUnderstanding(g, "remove the ground floor windows", &built);
        h.check("G4_remove_the_ground_floor_windows_takes_the_four_on_the_ground_floor_and_keeps_both_floors",
                a.applied && levelsIn(g) == 2 && countOf(g, "window") == 4 && takenAt(g, "window", "ground_floor", "") && !takenAt(g, "window", "first_floor", ""), a.problem + " | " + joined(a.explanation)); }
      { auto g = two.validated.graph;
        const auto a = amendUnderstanding(g, "remove first floor", &built);
        h.check("kept_remove_first_floor_still_takes_the_First_Floor_away", a.applied && levelsIn(g) == 1 && !g.part("first_floor"), a.problem + " | " + joined(a.explanation)); }
      { auto g = two.validated.graph;
        const auto a = amendUnderstanding(g, "remove the window on the first floor at the front", &built);
        h.check("kept_a_floor_and_side_said_after_the_part_are_read_as_before", a.applied && countOf(g, "window") == 7 && takenAt(g, "window", "first_floor", "front"), a.problem + " | " + joined(a.explanation)); }
    } }
  return h.finish(result);
}
