// ASK-NOT-GUESS step 1 (2026-10-19), turned by the owner's ruling of 2026-10-22 - never ask first: what an add leaves
// unsaid (the floor, the side, how many) NEXA assumes by a reason it says, makes the change, and holds what it assumed
// open, so the person's next words re-do it (`Amendment::assumed`, read with answerAsk). On the frozen home: the owner's
// own sentences of 2026-10-19 13:04 and 15:35 and the N7/N8 sentences that must stay. The learned decider is still
// trained and checked (D1-D4); the reader logs what it would have decided and acts.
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

  // ---- A1: "add window 2", "add windows 2": made at once, where there are the fewest windows (every side of every floor
  //      has one, so the lowest floor's front), and said with its reason; nothing is asked
  for (const char* said : {"add window 2", "add windows 2", "add 2 windows", "add two windows"}) {
    UnderstandingResult g = u;
    const Amendment a = amendUnderstanding(g.validated.graph, said, &built);
    std::string words; for (const auto& l : a.explanation) words += l + " ";
    h.check(std::string("A1_") + said + "_is_made_where_NEXA_reasons_and_said_why",
            a.applied && !a.ask.open() && a.assumed.open() && a.assumed.missing.size() == 2 && a.assumed.floors.size() == 2 && a.assumed.floors[0] == "Ground Floor"
            && has(words, "NEXA chose where: every side of every floor has as many windows, so NEXA started from the lowest floor and the front.")
            && windowsIn(g.validated.graph) == windowsBefore + 2 && placedOn(g.validated.graph, "Ground Floor", "front", 2), words + a.problem);
  }
  // ---- A2: the floor said by its order, in words or digits; then the side is what NEXA assumes, and says
  { UnderstandingResult g = u;
    const Amendment a = amendUnderstanding(g.validated.graph, "add 2 window at 1st floors", &built);
    std::string words; for (const auto& l : a.explanation) words += l + " ";
    h.check("A2_1st_floors_is_the_First_Floor_and_the_side_is_assumed", a.applied && a.assumed.open() && a.assumed.missing.size() == 1 && a.assumed.missing[0] == "side"
            && has(words, "NEXA chose where: ") && placedOn(g.validated.graph, "First Floor", "front", 2), words + a.problem);
    UnderstandingResult g2 = u;
    const Amendment b = amendUnderstanding(g2.validated.graph, "add 2 window at 2nd floor", &built);
    std::string words2; for (const auto& l : b.explanation) words2 += l + " ";
    h.check("A2_2nd_floor_is_the_First_Floor_counted_from_the_ground_and_said_so", b.applied && has(words2, "The 2nd floor counted from the ground is the First Floor.")
            && has(words2, "NEXA chose where: ") && placedOn(g2.validated.graph, "First Floor", "front", 2), words2 + b.problem);
    UnderstandingResult g3 = u;
    const Amendment c = amendUnderstanding(g3.validated.graph, "add a window upstairs", &built);
    h.check("A2_upstairs_with_two_floors_is_the_upper_one", c.applied && c.assumed.open() && placedOn(g3.validated.graph, "First Floor", "front", 1), c.problem);
  }
  // ---- A3: the next words change what NEXA assumed: "first floor, back" re-makes the sentence there (the composition
  //      root takes the assumed change back first); a floor alone leaves the side to NEXA again, said again
  { UnderstandingResult g = u;
    const Amendment a = amendUnderstanding(g.validated.graph, "add windows 2", &built);
    std::string found;
    const std::string again = answerAsk(a.assumed, "first floor, back", &found);
    h.check("A3_a_short_answer_re_makes_the_sentence_where_it_says", again == "add windows 2 on the First Floor at the back", again + " | " + found);
    UnderstandingResult fresh = u;
    const Amendment b = amendUnderstanding(fresh.validated.graph, again, &built);
    h.check("A3_the_re_made_sentence_places_two_windows_on_the_First_Floor_at_the_back_and_assumes_nothing", b.applied && !b.assumed.open() && windowsIn(fresh.validated.graph) == windowsBefore + 2
            && placedOn(fresh.validated.graph, "First Floor", "back", 2), b.problem.empty() ? std::string("applied") : b.problem);
    UnderstandingResult g2 = u;
    const Amendment a2 = amendUnderstanding(g2.validated.graph, "add 2 windows", &built);
    const std::string halfway = answerAsk(a2.assumed, "ground floor");
    UnderstandingResult g2b = u;
    const Amendment b2 = amendUnderstanding(g2b.validated.graph, halfway, &built);
    h.check("A3_a_floor_alone_leaves_the_side_to_NEXA_said_again", halfway == "add 2 windows on the Ground Floor" && b2.applied && b2.assumed.open() && b2.assumed.missing.size() == 1
            && b2.assumed.missing[0] == "side" && placedOn(g2b.validated.graph, "Ground Floor", "front", 2), b2.problem);
    // "yes" keeps it (the root says so; the words fold into nothing); "2nd floor" counted from the ground; words of a
    // new instruction change nothing of what NEXA assumed
    h.check("A3_yes_keeps_it", nexa::application::asking::isAssent(nexa::application::asking::wordsOf(nexa::application::asking::foldWords("yes")))
            && nexa::application::asking::isAssent(nexa::application::asking::wordsOf(nexa::application::asking::foldWords("ok, do it"))) && a.assumed.example.empty());
    h.check("A3_2nd_floor_in_the_answer_is_the_First_Floor", answerAsk(a.assumed, "2nd floor, left side") == "add windows 2 on the First Floor on the left side");
    h.check("A3_a_new_instruction_changes_nothing_of_it", answerAsk(a.assumed, "make the back wall taller").empty() && answerAsk(a.assumed, "add a kitchen on the ground floor").empty() && answerAsk(a.assumed, "hello").empty());
    // how many, when nobody said: two, the fewest more than one can be, said; "three" makes it three
    UnderstandingResult g4 = u;
    const Amendment c = amendUnderstanding(g4.validated.graph, "add windows on the first floor at the back", &built);
    std::string words; for (const auto& l : c.explanation) words += l + " ";
    h.check("A3_a_plural_with_no_number_is_two_said_and_three_makes_it_three", c.applied && has(words, "Nobody said how many, so NEXA added two") && placedOn(g4.validated.graph, "First Floor", "back", 2)
            && answerAsk(c.assumed, "three") == "add 3 windows on the first floor at the back", words + " | " + answerAsk(c.assumed, "three"));
  }
  // ---- A4: what is not assumed - the sentences N7 and N8 froze, unchanged
  { UnderstandingResult g = u;
    const Amendment a = amendUnderstanding(g.validated.graph, "add four windows in the walls", &built);
    h.check("A4_four_windows_in_the_walls_are_one_on_each_side_and_nothing_is_assumed", a.applied && !a.ask.open() && !a.assumed.open() && windowsIn(g.validated.graph) == windowsBefore + 4, a.problem);
    UnderstandingResult g2 = u;
    const Amendment b = amendUnderstanding(g2.validated.graph, "add 2 window in first floor in back side of home", &built);
    h.check("A4_the_N8_sentence_with_floor_and_side_is_placed_and_nothing_is_assumed", b.applied && !b.assumed.open() && placedOn(g2.validated.graph, "First Floor", "back", 2), b.problem);
    UnderstandingResult g3 = u;
    const Amendment c = amendUnderstanding(g3.validated.graph, "put a chimney on the roof", &built);
    h.check("A4_a_chimney_on_the_one_roof_assumes_nothing", c.applied && !c.ask.open() && !c.assumed.open(), c.problem);
    UnderstandingResult g4 = u;
    const Amendment d = amendUnderstanding(g4.validated.graph, "add a kitchen on the ground floor", &built);
    h.check("A4_a_room_on_a_named_floor_assumes_nothing", d.applied && !d.ask.open() && !d.assumed.open(), d.problem);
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
    // through the reader itself, with the parameters loaded: the owner's ruling of 2026-10-22 acts, and what the learned
    // decision alone would have done is kept in the reason the log shows
    { UnderstandingResult g = u; const Amendment a = amendUnderstanding(g.validated.graph, "add windows 2", &built);
      h.check("D2_through_the_reader_NEXA_acts_and_logs_that_the_learned_decision_would_have_asked", a.applied && a.decision.from_model && a.decision.decision == Decision::Act
              && a.decision.why.find("would have asked") != std::string::npos && a.has_reading, a.decision.why); }
    d.unload();
    const auto byRule = d.decide(reading(2, 2, false, false, false, true, true, 8));
    h.check("D4_without_parameters_the_rule_decides_and_says_so", !d.loaded() && byRule.decision == Decision::Ask && !byRule.from_model && byRule.why.find("rule") != std::string::npos);
    std::error_code ec; std::filesystem::remove(file, ec);
  }
  // ---- A5: a door with no place is made where NEXA reasons (the door stands at the Ground Floor's front, so another
  //      side or floor), and said; asking for THE door NEXA itself assumed claims it (N7; relation_amendment_tests P7)
  { UnderstandingResult g = u;
    const Amendment a = amendUnderstanding(g.validated.graph, "add a door", &built);
    std::string words; for (const auto& l : a.explanation) words += l + " ";
    h.check("A5_a_door_with_no_place_is_made_where_NEXA_reasons_and_said", a.applied && a.assumed.open() && has(words, "NEXA chose where: "), words + a.problem);
    UnderstandingResult g2 = u;
    const Amendment b = amendUnderstanding(g2.validated.graph, "add another door", &built);
    std::string words2; for (const auto& l : b.explanation) words2 += l + " ";
    h.check("A5_another_door_is_made_where_there_are_none_yet_and_said", b.applied && b.assumed.open() && has(words2, "NEXA chose where: ") && !placedOn(g2.validated.graph, "Ground Floor", "front", 1),
            words2 + b.problem);
  }
  return h.finish(result);
}
