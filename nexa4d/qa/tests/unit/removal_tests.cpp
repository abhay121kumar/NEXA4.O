// The gaps of the owner's run of 2026-10-19 18:51 (plan docs/roadmap/OWNER-RUN-2026-10-19-1851-GAPS-PLAN.md), on the
// frozen home: taking a part (or a copy of one) away, the instruction inside a longer sentence, "take back", a phrase
// the person teaches, the local model's closed form for remove and undo, and the add question's wording.
//
//   argv[1] result json      argv[2] the fixture folder qa/tests/fixtures/baseline-v4-20261001
#include <filesystem>
#include <map>
#include <set>
#include <string>

#include "../support/harness.hpp"
#include "nexa/application/closed_reading.hpp"
#include "nexa/application/construction_admission.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/application/sentence_reading.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/creation/standard_providers.hpp"

using nexa::application::Amendment;
using nexa::application::NexaApplication;
using nexa::application::PlanOutcome;
using nexa::application::SemanticPlanner;
using nexa::application::UnderstandingResult;
using nexa::application::WorldPlanningService;
using nexa::application::amendUnderstanding;
using nexa::knowledge::PartRole;

namespace {
bool has(const std::string& s, const char* what) { return s.find(what) != std::string::npos; }
const nexa::knowledge::PhysicalPart* named(const nexa::knowledge::PhysicalGraph& g, const std::string& name) { for (const auto& p : g.parts) if (p.name == name) return &p; return nullptr; }
/** Every planned piece of an opening part (its key holds the part id): key -> placement. */
std::map<std::string, std::string> piecesOf(const nexa::planning::CreationPlan& plan, const std::string& partId) {
  std::map<std::string, std::string> out;
  for (const auto& e : plan.entities) {
    const std::string base = e.key.substr(0, e.key.find('#'));
    if (base == partId && e.components.contains("placement")) out[e.key] = e.components.at("placement").dump();
  }
  return out;
}
bool anyNameHas(const nexa::planning::CreationPlan& plan, const char* word) { for (const auto& e : plan.entities) if (has(e.name, word) || has(e.key, word)) return true; return false; }
}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "removal-result.json";
  if (argc < 3) { h.check("fixture_folder_given", false, "argv[2] must be qa/tests/fixtures/baseline-v4-20261001"); return h.finish(result); }
  const std::filesystem::path dir = argv[2];
  WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
  NexaApplication app(nullptr);
  UnderstandingResult u; const bool loaded = app.load((dir / "run1-20261001-0054.json").string(), u);
  h.check("R0_the_frozen_answer_loads", loaded);
  if (!loaded) return h.finish(result);
  auto planned = [&](UnderstandingResult& v, int rev) { nexa::application::CompletionReport r; PlanOutcome o = service.planWithCompletion(v.validated, {}, {}, r, rev); return o; };
  PlanOutcome first = planned(u, 1);
  const bool firstAdmitted = nexa::application::admitConstruction(u.validated, first).accepted;
  h.check("R0_the_frozen_home_is_built", first.ok && first.gate.passed && firstAdmitted, first.detail);
  const nexa::application::BuiltSizes built = nexa::application::builtSizesOf(first.plan);
  const auto* win = named(u.validated.graph, "window");
  h.check("R0_the_home_has_counted_windows", win && win->count > 4, win ? std::to_string(win->count) : "no window part");
  if (!win) return h.finish(result);
  const std::string windowId = win->id; const int windowsBefore = win->count;
  auto amendedPlan = [&](UnderstandingResult& g, Amendment& a, const std::string& said) {
    a = amendUnderstanding(g.validated.graph, said, &built);
    g.validated = WorldPlanningService::revalidate(g.validated);
    return planned(g, 2);
  };

  // ---- R1: one window, by floor and side: that copy goes; no other window moves; the home is still built
  { UnderstandingResult g = u; Amendment a;
    PlanOutcome after = amendedPlan(g, a, "remove 1 window in front of house ground floor");
    const auto* w = named(g.validated.graph, "window");
    h.check("R1_one_window_on_the_ground_floor_front_is_taken_away", a.applied && w && w->count == windowsBefore - 1 && w->taken.size() == 1 && w->taken[0].count == 1
            && w->taken[0].side == "front" && g.validated.graph.part(w->taken[0].level) && g.validated.graph.part(w->taken[0].level)->name == "Ground Floor"
            && has(a.explanation.front(), "Took away a window on the Ground Floor at the front") && has(a.explanation.front(), "There are now"), a.explanation.empty() ? a.problem : a.explanation.front());
    const auto before = piecesOf(first.plan, windowId), now = piecesOf(after.plan, windowId);
    int gone = 0, moved = 0; for (const auto& [k, p] : before) { auto it = now.find(k); if (it == now.end()) ++gone; else if (it->second != p) ++moved; }
    h.check("R1_exactly_one_window_piece_is_gone_and_none_moved", gone == 1 && moved == 0 && now.size() + 1 == before.size(), std::to_string(before.size()) + " -> " + std::to_string(now.size()) + ", moved " + std::to_string(moved));
    h.check("R1_the_home_is_still_built_and_admitted", after.ok && after.gate.passed && nexa::application::admitConstruction(g.validated, after).accepted, after.detail);
    // the record survives saving: the copy stays taken away
    nexa::knowledge::PhysicalGraph back; const auto read = nexa::knowledge::fromJson(nexa::knowledge::toJson(g.validated.graph), back);
    const auto* wb = named(back, "window");
    h.check("R1_what_was_taken_is_saved_and_read_back", read.ok && wb && wb->taken.size() == 1 && wb->taken[0].side == "front", read.problems.empty() ? "" : read.problems.front());
  }
  // ---- R2: "remove the window" with windows on every side of both floors: one is taken - every place has as many, so the
  //      last the builder placed (the First Floor's left) - and NEXA says which and why (owner's ruling 2026-10-22; it was
  //      asked from 2026-10-19); the next words name another, and that one is taken instead
  { UnderstandingResult g = u;
    const Amendment a = amendUnderstanding(g.validated.graph, "remove the window", &built);
    std::string words; for (const auto& l : a.explanation) words += l + " ";
    h.check("R2_which_window_is_assumed_said_and_taken", a.applied && !a.ask.open() && a.assumed.open() && has(words, "Took away a window on the First Floor on the left side")
            && has(words, "NEXA chose which: every place has as many, so NEXA took the last one placed.") && named(g.validated.graph, "window")->count == windowsBefore - 1, words + a.problem);
    const std::string folded = nexa::application::answerAsk(a.assumed, "first floor, back");
    UnderstandingResult t2 = u;
    const Amendment ans = amendUnderstanding(t2.validated.graph, folded, &built);
    h.check("R2_the_answer_first_floor_back_completes_it", ans.applied && has(ans.explanation.front(), "First Floor at the back"), folded + " -> " + (ans.applied ? ans.explanation.front() : ans.problem));
  }
  // ---- R3: the floor said, the side not, and the floor holds windows on four sides: the side is the one thing assumed
  { UnderstandingResult g = u;
    const Amendment a = amendUnderstanding(g.validated.graph, "remove 1 window from the first floor", &built);
    h.check("R3_the_side_is_the_one_thing_assumed", a.applied && a.assumed.open() && a.assumed.missing.size() == 1 && a.assumed.missing[0] == "side", a.applied ? a.explanation.front() : a.problem);
    UnderstandingResult g2 = u;
    const Amendment b = amendUnderstanding(g2.validated.graph, "remove the windows on the ground floor", &built);
    h.check("R3_the_windows_on_a_floor_are_all_of_them_there", b.applied && named(g2.validated.graph, "window")->count == windowsBefore - 4, b.applied ? b.explanation.front() : b.problem);
    UnderstandingResult g3 = u;
    const Amendment c = amendUnderstanding(g3.validated.graph, "remove 9 windows on the ground floor", &built);
    h.check("R3_more_than_stand_there_is_said_plainly", !c.applied && has(c.problem, "There are only 4 windows on the Ground Floor"), c.problem);
  }
  // ---- R4: the roof: taken away, the gate met by the person's word, no roof (assumed or not) built, the rest stands
  { UnderstandingResult g = u; Amendment a;
    PlanOutcome after = amendedPlan(g, a, "remove roof");
    h.check("R4_the_roof_is_taken_away_and_kept_as_taken", a.applied && !named(g.validated.graph, "Roof") && g.validated.graph.taken_away.size() == 1 && g.validated.graph.taken_away[0].part.name == "Roof"
            && has(a.explanation.front(), "Took away the Roof"), a.applied ? a.explanation.front() : a.problem);
    bool gateSaysSo = false; for (const auto& p : after.gate.present) if (has(p, "the person took it away")) gateSaysSo = true;
    h.check("R4_the_gate_passes_by_the_persons_word", after.ok && after.gate.passed && gateSaysSo && nexa::application::admitConstruction(g.validated, after).accepted, after.gate.toJson().dump());
    h.check("R4_no_roof_is_built_not_even_an_assumed_one", !anyNameHas(after.plan, "roof") && !anyNameHas(after.plan, "Roof"), "");
    h.check("R4_completion_does_not_put_a_roof_back", !named(g.validated.graph, "roof") && !named(g.validated.graph, "Roof"), "");
    h.check("R4_the_windows_stand_as_before", piecesOf(after.plan, windowId) == piecesOf(first.plan, windowId), "");
  }
  // ---- R5: the walls hold the doors and windows: taken with them at once, and said ("take that back" returns all of it;
  //      owner's ruling 2026-10-22 - from 2026-10-19 NEXA asked "Should all of it go?" first)
  { UnderstandingResult g = u;
    const Amendment a = amendUnderstanding(g.validated.graph, "remove the walls", &built);
    std::string words; for (const auto& l : a.explanation) words += l + " ";
    h.check("R5_the_walls_go_with_what_they_hold_and_it_is_said", a.applied && !a.ask.open() && has(words, "The Walls held") && has(words, "went too") && has(words, "take that back")
            && !named(g.validated.graph, "Walls") && !named(g.validated.graph, "window") && g.validated.graph.taken_away.size() >= 3, words + a.problem);
  }
  // ---- R6: a floor is taken away with what stood only on it, and said (the owner's runs of 2026-10-19 18:51 and
  //      2026-10-23 22:55 asked for it; until then it was refused "as a floor is not added"); the only floor is not;
  //      a part that is not there gets the near miss from the reader (sentenceToRead reads it, owner_run_2255_tests)
  { UnderstandingResult g = u;
    const Amendment a = amendUnderstanding(g.validated.graph, "remove the first floor", &built);
    std::string words; for (const auto& l : a.explanation) words += l + " ";
    int levels = 0; for (const auto& p : g.validated.graph.parts) if (p.role == nexa::knowledge::PartRole::Level) ++levels;
    h.check("R6_a_floor_is_taken_away_and_said", a.applied && a.understood && has(words, "Took away the") && has(words, "take that back") && levels == 1, words + a.problem);
    const Amendment last = amendUnderstanding(g.validated.graph, "remove the ground floor", &built);
    h.check("R6_the_only_floor_is_not_taken_away", !last.applied && last.understood && has(last.problem, "only"), last.problem);
    UnderstandingResult r = u;
    const Amendment b = amendUnderstanding(r.validated.graph, "remove rood", &built);
    h.check("R6_rood_is_offered_as_the_Roof", !b.applied && has(b.problem, "Did you mean the Roof?") && b.corrected && b.suggestion == "remove Roof", b.problem + " | " + b.suggestion);
  }
  // ---- R7: the door NEXA added: "remove the door" takes it; no assumed door appears in its place
  { UnderstandingResult g = u; Amendment a;
    PlanOutcome after = amendedPlan(g, a, "remove the door");
    h.check("R7_the_door_is_taken_away_and_none_assumed", a.applied && !named(g.validated.graph, "door") && after.ok && after.gate.passed && !anyNameHas(after.plan, "assumed door"),
            a.applied ? a.explanation.front() + " | " + after.gate.toJson().dump() : a.problem);
  }
  // ---- R8: the instruction inside the owner's sentence; never a negated one
  { const auto& g = u.validated.graph;
    const std::string said = "no i wanted do it, remove the roof i want to see how it look , after then i will take back";
    h.check("R8_the_instruction_inside_is_remove_the_roof", nexa::application::instructionWithin(g, said, &built) == "remove the roof", nexa::application::instructionWithin(g, said, &built));
    h.check("R8_a_negated_instruction_is_never_found", nexa::application::instructionWithin(g, "please do not remove the roof", &built).empty(), "");
    nexa::application::TaughtWords none;
    const auto r = nexa::application::sentenceToRead(g, said, none, &built);
    h.check("R8_the_sentence_to_read_says_how_it_was_read", r.sentence == "remove the roof" && has(r.note, "Read as \"remove the roof\""), r.sentence + " | " + r.note);
    const auto plain = nexa::application::sentenceToRead(g, "make roof flat", none, &built);
    h.check("R8_a_sentence_the_rules_read_is_read_as_said", plain.sentence == "make roof flat" && plain.note.empty(), plain.sentence);
  }
  // ---- R9: "take back" is taking back, as "take that back" is
  { const auto m = nexa::intent::ModificationInterpreter::read("take back");
    const auto p = nexa::intent::ModificationInterpreter::read("put back");
    const auto t = nexa::intent::ModificationInterpreter::read("take that back");
    h.check("R9_take_back_is_undo_put_back_is_redo", m.understood && m.verb == "undo" && p.understood && p.verb == "redo" && t.verb == "undo", m.verb + "/" + p.verb);
  }
  // ---- R10: a phrase the person teaches
  { const auto& g = u.validated.graph;
    nexa::application::TaughtWords taught;
    const auto known = nexa::application::readTeaching(g, "take back means what ever previous recent pompt i have given you need to undo", taught, &built);
    h.check("R10_take_back_is_known_already_and_said_so_nothing_undone", known.is_teaching && !known.learned && has(known.reply, "already reads \"take back\"") && has(known.reply, "takes back your last change"), known.reply);
    const auto learned = nexa::application::readTeaching(g, "scrap that means undo", taught, &built);
    h.check("R10_a_new_phrase_is_kept", learned.is_teaching && learned.learned && taught.meaning.count("scrap that") && has(learned.reply, "From now on"), learned.reply);
    const auto r = nexa::application::sentenceToRead(g, "scrap that", taught, &built);
    h.check("R10_the_taught_phrase_is_read_as_its_meaning", r.sentence == "undo" && has(r.note, "taught"), r.sentence);
    const auto not1 = nexa::application::readTeaching(g, "remove the roof, i mean the top", taught, &built);
    h.check("R10_i_mean_after_a_sentence_is_a_correction_not_a_teaching", !not1.is_teaching, not1.reply);
    const auto by = nexa::application::readTeaching(g, "by flatten the roof i mean make the roof flat", taught, &built);
    h.check("R10_by_X_i_mean_Y_teaches", by.is_teaching && by.learned && by.phrase == "flatten the roof" && by.meaning == "make the roof flat", by.reply);
    const std::filesystem::path file = std::filesystem::path(result).parent_path() / "taught-words-test.json";
    nexa::application::TaughtWords back;
    h.check("R10_taught_words_are_saved_and_read_back", taught.save(file) && back.load(file) && back.meaning == taught.meaning, file.string());
  }
  // ---- R11: "add door in back": the side said is kept, and the floor is the one thing assumed, said with why
  { UnderstandingResult g = u;
    const Amendment a = amendUnderstanding(g.validated.graph, "add door in back", &built);
    std::string words; for (const auto& l : a.explanation) words += l + " ";
    h.check("R11_the_side_said_is_kept_and_only_the_floor_is_assumed", a.applied && has(words, "It goes on the Ground Floor, at the back.") && has(words, "NEXA chose where: ")
            && a.assumed.missing.size() == 1 && a.assumed.missing[0] == "level", words + a.problem);
  }
  // ---- R12: the local model's closed form offers remove and undo; its refusal is one sentence
  { const auto& g = u.validated.graph;
    const auto q = nexa::application::closedQuestionFor(g, "take back");
    const std::string actions = q.schema.at("properties").at("action").dump();
    h.check("R12_the_closed_form_offers_remove_and_undo", has(actions, "\"remove\"") && has(actions, "\"undo\""), actions);
    const auto undo = nexa::application::readClosedAnswer(g, R"({"action":"undo","part":"none","measure":"none","direction":"none","amount":0,"unit":"none","shape":"none","count":0})");
    const auto offer = nexa::application::offerReading("take back", undo, g, &built, "say it");
    h.check("R12_undo_is_read_and_offered", undo.ok && undo.sentence == "take that back" && offer.offered, offer.reply);
    const auto rm = nexa::application::readClosedAnswer(g, R"({"action":"remove","part":"roof_2","measure":"none","direction":"none","amount":0,"unit":"none","shape":"none","count":0})");
    h.check("R12_remove_is_read_as_a_sentence_the_rules_read", rm.ok && rm.sentence == "remove the Roof", rm.sentence + rm.why);
    nexa::application::ClosedReading none; none.ok = false; none.why = "it found nothing to change in those words";
    const auto o = nexa::application::offerReading("take back", none, g, &built, "say it");
    h.check("R12_the_refusal_is_one_plain_sentence", has(o.reply, "either: it found nothing to change in those words. Nothing has changed.") && !has(o.reply, "either ("), o.reply);
  }
  // ---- R13 (owner's run 2026-10-19 21:47): "add bathroom" is put on the floor with the fewest rooms (the lowest among
  //      equals), said, and held open; "ground flor" puts it there (owner's ruling 2026-10-22; it was asked before)
  { UnderstandingResult g = u;
    const Amendment a = amendUnderstanding(g.validated.graph, "add bathroom", &built);
    std::string words; for (const auto& l : a.explanation) words += l + " ";
    h.check("R13_a_room_with_two_floors_is_put_on_one_said_and_held_open", a.applied && a.assumed.open() && a.assumed.missing.size() == 1 && a.assumed.missing[0] == "level"
            && has(words, "Added a bathroom on the") && has(words, "NEXA chose the") && !a.has_reading, words + a.problem);
    const std::string folded = nexa::application::answerAsk(a.assumed, "ground flor");
    UnderstandingResult t = u;
    const Amendment b = amendUnderstanding(t.validated.graph, folded, &built);
    h.check("R13_ground_flor_answers_it_and_the_bathroom_is_on_the_ground_floor", b.applied && has(folded, "on the Ground Floor"), folded + " -> " + (b.applied ? b.explanation.front() : b.problem));
  }
  // ---- R14: the model's "take that back" is refused when it names a part or the words name something of the home
  { const auto& g = u.validated.graph;
    const auto named = nexa::application::readClosedAnswer(g, R"({"action":"undo","part":"ground_floor","measure":"none","direction":"none","amount":0,"unit":"none","shape":"none","count":0})", "ground flor");
    const auto words = nexa::application::readClosedAnswer(g, R"({"action":"undo","part":"none","measure":"none","direction":"none","amount":0,"unit":"none","shape":"none","count":0})", "ground flor");
    const auto plain = nexa::application::readClosedAnswer(g, R"({"action":"undo","part":"none","measure":"none","direction":"none","amount":0,"unit":"none","shape":"none","count":0})", "scrap my last thing");
    h.check("R14_ground_flor_is_never_read_as_take_that_back", !named.ok && !words.ok && plain.ok && plain.sentence == "take that back", named.why + " | " + words.why);
  }
  return h.finish(result);
}
