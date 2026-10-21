// ASK-NOT-GUESS step 1 (2026-10-19): the question NEXA asks before it adds an opening, on the frozen home - the owner's
// own sentences of 2026-10-19 13:04 and 15:35, frozen in the plan (section 1), and the N7/N8 sentences that must stay.
//
//   argv[1] result json      argv[2] the fixture folder qa/tests/fixtures/baseline-v4-20261001
#include <filesystem>
#include <string>

#include "../support/harness.hpp"
#include "nexa/application/ask_decider.hpp"
#include "nexa/application/construction_admission.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/pending_ask.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/creation/standard_providers.hpp"

using nexa::application::Amendment;
using nexa::application::NexaApplication;
using nexa::application::PendingAsk;
using nexa::application::PlanOutcome;
using nexa::application::SemanticPlanner;
using nexa::application::UnderstandingResult;
using nexa::application::WorldPlanningService;
using nexa::application::amendUnderstanding;
using nexa::application::answerAsk;
using nexa::knowledge::PartRole;

namespace {
int windowsIn(const nexa::knowledge::PhysicalGraph& g) { int n = 0; for (const auto& p : g.parts) if (p.role == PartRole::Opening && p.name.find("indow") != std::string::npos) n += std::max(1, p.count); return n; }
bool placedOn(const nexa::knowledge::PhysicalGraph& g, const std::string& level, const std::string& side, int count) {
  for (const auto& p : g.parts) for (const auto& pl : p.placed) if (pl.count == count && g.part(pl.level) && g.part(pl.level)->name == level && pl.side == side) return true;
  return false;
}
bool has(const std::string& s, const char* what) { return s.find(what) != std::string::npos; }
}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "asking-result.json";
  if (argc < 3) { h.check("fixture_folder_given", false, "argv[2] must be qa/tests/fixtures/baseline-v4-20261001"); return h.finish(result); }
  const std::filesystem::path dir = argv[2];
  WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
  NexaApplication app(nullptr);
  UnderstandingResult u; const bool loaded = app.load((dir / "run1-20261001-0054.json").string(), u);
  h.check("A0_the_frozen_answer_loads", loaded);
  if (!loaded) return h.finish(result);
  nexa::application::CompletionReport r; PlanOutcome planned = service.planWithCompletion(u.validated, {}, {}, r, 1);
  nexa::application::admitConstruction(u.validated, planned);
  const nexa::application::BuiltSizes built = nexa::application::builtSizesOf(planned.plan);
  const int windowsBefore = windowsIn(u.validated.graph);

  // ---- A1: "add window 2", "add windows 2": a question, not a wall of NEXA's choosing; nothing is added
  for (const char* said : {"add window 2", "add windows 2", "add 2 windows", "add two windows"}) {
    UnderstandingResult g = u;
    const Amendment a = amendUnderstanding(g.validated.graph, said, &built);
    h.check(std::string("A1_") + said + "_is_asked_which_floor_and_which_side",
            !a.applied && a.ask.open() && has(a.problem, "You asked to add") && has(a.problem, "but not where") && has(a.problem, "Ground Floor and First Floor")
            && has(a.problem, "Which floor, and which side?") && has(a.problem, "For example: add 2 windows on the ground floor at the back")
            && a.ask.missing.size() == 2 && a.ask.floors.size() == 2 && a.ask.floors[0] == "Ground Floor" && a.ask.sides.size() == 4 && a.suggestion == a.ask.example
            && windowsIn(g.validated.graph) == windowsBefore, a.problem);
  }
  // ---- A2: the floor said by its order, in words or digits; then the side is the one question left
  { UnderstandingResult g = u;
    const Amendment a = amendUnderstanding(g.validated.graph, "add 2 window at 1st floors", &built);
    h.check("A2_1st_floors_is_the_First_Floor_and_the_side_is_asked", !a.applied && a.ask.open() && has(a.problem, "Which side of the First Floor: front, back, left or right?")
            && has(a.problem, "For example: add 2 windows on the first floor at the back") && a.ask.missing.size() == 1 && a.ask.missing[0] == "side", a.problem);
    UnderstandingResult g2 = u;
    const Amendment b = amendUnderstanding(g2.validated.graph, "add 2 window at 2nd floor", &built);
    h.check("A2_2nd_floor_is_the_First_Floor_counted_from_the_ground_and_said_so", !b.applied && b.ask.open() && has(b.problem, "The 2nd floor counted from the ground is the First Floor.")
            && has(b.problem, "Which side of the First Floor"), b.problem);
    UnderstandingResult g3 = u;
    const Amendment c = amendUnderstanding(g3.validated.graph, "add a window upstairs", &built);
    h.check("A2_upstairs_with_two_floors_is_the_upper_one", !c.applied && c.ask.open() && has(c.problem, "Which side of the First Floor"), c.problem);
  }
  // ---- A3: the answer to the question: "first floor, back" completes the sentence; the two windows stand there
  { UnderstandingResult g = u;
    const Amendment a = amendUnderstanding(g.validated.graph, "add windows 2", &built);
    std::string found;
    const std::string completed = answerAsk(a.ask, "first floor, back", &found);
    h.check("A3_a_short_answer_completes_the_sentence", completed == "add windows 2 on the First Floor at the back", completed + " | " + found);
    const Amendment b = amendUnderstanding(g.validated.graph, completed, &built);
    h.check("A3_the_completed_sentence_places_two_windows_on_the_First_Floor_at_the_back", b.applied && !b.ask.open() && windowsIn(g.validated.graph) == windowsBefore + 2 && placedOn(g.validated.graph, "First Floor", "back", 2),
            b.problem.empty() ? std::string("applied") : b.problem);
    // the answer may give only the floor: the side is asked next, one question at a time
    UnderstandingResult g2 = u;
    const Amendment a2 = amendUnderstanding(g2.validated.graph, "add 2 windows", &built);
    const std::string halfway = answerAsk(a2.ask, "ground floor");
    const Amendment b2 = amendUnderstanding(g2.validated.graph, halfway, &built);
    h.check("A3_an_answer_with_the_floor_alone_is_asked_the_side_next", halfway == "add 2 windows on the Ground Floor" && !b2.applied && b2.ask.open() && b2.ask.missing.size() == 1 && b2.ask.missing[0] == "side", b2.problem);
    const std::string done = answerAsk(b2.ask, "the front");
    const Amendment b3 = amendUnderstanding(g2.validated.graph, done, &built);
    h.check("A3_then_the_side_completes_it", b3.applied && placedOn(g2.validated.graph, "Ground Floor", "front", 2), done + " | " + b3.problem);
    // "yes" takes the example; "2nd floor" counted from the ground; words of a new instruction answer nothing
    h.check("A3_yes_takes_the_example", answerAsk(a.ask, "yes") == a.ask.example && answerAsk(a.ask, "ok, do it") == a.ask.example);
    h.check("A3_2nd_floor_in_the_answer_is_the_First_Floor", answerAsk(a.ask, "2nd floor, left side") == "add windows 2 on the First Floor on the left side");
    h.check("A3_a_new_instruction_answers_nothing_and_drops_the_question", answerAsk(a.ask, "make the back wall taller").empty() && answerAsk(a.ask, "add a kitchen on the ground floor").empty() && answerAsk(a.ask, "hello").empty());
  }
  // ---- A4: what is not asked - the sentences N7 and N8 froze, unchanged
  { UnderstandingResult g = u;
    const Amendment a = amendUnderstanding(g.validated.graph, "add four windows in the walls", &built);
    h.check("A4_four_windows_in_the_walls_are_one_on_each_side_and_not_asked", a.applied && !a.ask.open() && windowsIn(g.validated.graph) == windowsBefore + 4, a.problem);
    UnderstandingResult g2 = u;
    const Amendment b = amendUnderstanding(g2.validated.graph, "add 2 window in first floor in back side of home", &built);
    h.check("A4_the_N8_sentence_with_floor_and_side_is_placed_and_not_asked", b.applied && !b.ask.open() && placedOn(g2.validated.graph, "First Floor", "back", 2), b.problem);
    UnderstandingResult g3 = u;
    const Amendment c = amendUnderstanding(g3.validated.graph, "put a chimney on the roof", &built);
    h.check("A4_a_chimney_on_the_one_roof_is_not_asked", c.applied && !c.ask.open(), c.problem);
    UnderstandingResult g4 = u;
    const Amendment d = amendUnderstanding(g4.validated.graph, "add a kitchen on the ground floor", &built);
    h.check("A4_a_room_on_a_named_floor_is_not_asked", d.applied && !d.ask.open(), d.problem);
  }
  // ---- D1-D4 (plan 4b): the decision is learned from the owner's rulings; the rule stands when no parameters exist
  { using nexa::application::AskDecider; using nexa::application::AddReading; using nexa::application::Decision;
    const auto seed = AskDecider::seed();
    nexa::learning::TrainingConfig cfg; cfg.hidden = {8}; cfg.epochs = 800; cfg.rate = 0.03; cfg.holdout = 0.0;
    nexa::learning::TrainingReport rep; nexa::learning::Network n = nexa::learning::train(seed, cfg, rep);
    std::size_t agree = 0; for (const auto& e : seed.items) if (nexa::learning::right(n, e)) ++agree;
    h.check("D1_the_learned_parameters_give_every_one_of_the_owners_rulings_back", agree == seed.items.size() && rep.last_loss < rep.first_loss, rep.line() + " | " + std::to_string(agree) + " of " + std::to_string(seed.items.size()));
    const std::string file = (std::filesystem::current_path() / "nexa-ask-decider-test.json").string();   // the build folder on D:, never the user profile
    n.save(file);
    AskDecider& d = AskDecider::instance();
    h.check("D1_the_parameters_load_into_the_decider", d.load(file) && d.loaded());
    auto reading = [](int count, int floors, bool floorSaid, bool sideSaid, bool host, bool opening, bool exists, int copies) { AddReading r; r.count = count; r.count_said = count > 0; r.floors = floors; r.floor_said = floorSaid; r.side_said = sideSaid; r.host_named = host; r.is_opening = opening; r.exists = exists; r.copies = copies; r.sides = 4; r.count_equals_sides = count == 4; return r; };
    const auto ask2 = d.decide(reading(2, 2, false, false, false, true, true, 8)), act4 = d.decide(reading(4, 2, false, false, true, true, true, 8)), actPlaced = d.decide(reading(2, 2, true, true, false, true, true, 8)), askDoor = d.decide(reading(1, 2, false, false, false, true, true, 1));
    h.check("D2_the_decider_asks_for_two_windows_with_no_place_and_acts_on_four_in_the_walls_and_on_a_placed_pair",
            ask2.decision == Decision::Ask && ask2.from_model && act4.decision == Decision::Act && actPlaced.decision == Decision::Act && askDoor.decision == Decision::Ask, ask2.why + " | " + act4.why + " | " + actPlaced.why);
    // cases no example states outright: three floors with a placed window; a single-floor home with a side said
    const auto unseenAct = d.decide(reading(1, 3, true, true, false, true, true, 12)), unseenAsk = d.decide(reading(2, 3, false, false, false, true, true, 12)), oneFloor = d.decide(reading(1, 1, false, true, false, true, true, 4));
    h.check("D3_the_decider_generalises_to_cases_the_rulings_only_imply", unseenAct.decision == Decision::Act && unseenAsk.decision == Decision::Ask && oneFloor.decision == Decision::Act, unseenAct.why + " | " + unseenAsk.why + " | " + oneFloor.why);
    // through the reader itself, with the parameters loaded: the same questions as A1, now by the learned decision
    { UnderstandingResult g = u; const Amendment a = amendUnderstanding(g.validated.graph, "add windows 2", &built);
      h.check("D2_through_the_reader_the_learned_decision_asks", !a.applied && a.ask.open() && a.decision.from_model && a.decision.decision == Decision::Ask && a.has_reading, a.decision.why); }
    d.unload();
    const auto byRule = d.decide(reading(2, 2, false, false, false, true, true, 8));
    h.check("D4_without_parameters_the_rule_decides_and_says_so", !d.loaded() && byRule.decision == Decision::Ask && !byRule.from_model && byRule.why.find("rule") != std::string::npos);
    std::error_code ec; std::filesystem::remove(file, ec);
  }
  // ---- A5: "add a door" when NEXA itself assumed the one door claims that door (N7, approved: not asked); one more
  //      door with no place said is asked which floor and which side (a door is an opening; NEXA cannot move it later)
  { UnderstandingResult g = u;
    const Amendment a = amendUnderstanding(g.validated.graph, "add a door", &built);
    // on the frozen answer the door was worked out by completion, not assumed by NEXA's own convention: a door with no
    // place is asked (the claim of NEXA's own assumed door is proved on its fixture in relation_amendment_tests P7)
    h.check("A5_a_door_with_no_place_is_asked", !a.applied && a.ask.open() && has(a.problem, "Which floor, and which side?"), a.problem);
    UnderstandingResult g2 = u;
    const Amendment b = amendUnderstanding(g2.validated.graph, "add another door", &built);
    h.check("A5_another_door_with_no_place_is_asked", !b.applied && b.ask.open() && has(b.problem, "Which floor, and which side?") && has(b.problem, "For example: add a door on the ground floor at the back"), b.problem);
  }
  return h.finish(result);
}
