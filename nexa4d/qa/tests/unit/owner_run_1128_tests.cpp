// The owner's run of 2026-10-23 11:28 (docs/baseline/OWNER-RUN-2026-10-23-1128-RECORD.md), on a frozen two-floor home
// (qa/tests/fixtures/owner-20261021-chimney-windows), through the one reading function the Studio and the CLI both call:
//   D4  "take bake", "take nake", "now take bake" are read as "take back", and NEXA says how it read them; a word nothing
//       reads ("take photo"), a sentence the rules read, and a misspelt part (whose question stays, until the owner
//       rules) are left exactly as they were
//   D5  "... so nexa save this into your model that take bake means undo my previous suggestion" teaches "take bake",
//       meaning "undo" - not the whole sentence before "means"; "scrap that means undo" and "take back means ... undo"
//       are taught and answered as before
//   D6  a change names each part once: a part some of whose pieces changed and some were added is said once, as
//       rebuilt ("6 pieces become 12"), on the owner's own kind of change ("add 2 windows on the ground floor at the
//       front"), and the words of a change that only changed, only added or rebuilt are as before
//   D9  "add 2 windows in the fron 1st floor": "fron" was ignored and the reply said NEXA chose the side; a word NEXA does
//       not know, one letter from exactly one word that says where (a side, a floor), is read as that word when it
//       fills what NEXA would otherwise have assumed - and said; nothing else moves
//
//   argv[1] result json      argv[2] the fixture folder qa/tests/fixtures/owner-20261021-chimney-windows
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <string>

#include "../support/harness.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/application/sentence_reading.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/creation/change_impact.hpp"
#include "nexa/creation/plan_diff.hpp"
#include "nexa/creation/standard_providers.hpp"

using nexa::application::CompletionReport;
using nexa::application::NexaApplication;
using nexa::application::PlanOutcome;
using nexa::application::SemanticPlanner;
using nexa::application::UnderstandingResult;
using nexa::application::WorldPlanningService;

namespace {
bool has(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }
std::size_t occurrences(const std::string& s, const std::string& part) {
  std::size_t n = 0; for (std::size_t at = s.find(part); at != std::string::npos; at = s.find(part, at + part.size())) ++n;
  return n;
}
}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "owner-run-1128-result.json";
  if (argc < 3) { h.check("fixture_folder_given", false, "argv[2] must be qa/tests/fixtures/owner-20261021-chimney-windows"); return h.finish(result); }
  WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
  NexaApplication app(nullptr);
  UnderstandingResult u;
  const bool loaded = app.load((std::filesystem::path(argv[2]) / "understanding.json").string(), u);
  h.check("F0_the_frozen_home_loads", loaded);
  if (!loaded) return h.finish(result);
  CompletionReport r0; const PlanOutcome first = service.planWithCompletion(u.validated, {}, {}, r0, 1);
  h.check("F0_it_is_built", first.ok, first.detail);
  const nexa::application::BuiltSizes built = nexa::application::builtSizesOf(first.plan);
  const auto& g = u.validated.graph;

  // ---- D4: a slip where the reader expects a word of its own phrase
  { nexa::application::TaughtWords none;
    for (const std::string said : {"take bake", "take nake", "now take bake"}) {
      const auto r = nexa::application::sentenceToRead(g, said, none, &built);
      const auto m = nexa::intent::ModificationInterpreter::read(r.sentence);
      h.check("D4_" + said + "_is_read_as_take_back_and_said", m.understood && m.verb == "undo" && has(r.note, "Read as \"") && has(r.note, "take back"),
              "read as \"" + r.sentence + "\" | " + r.note);
    }
    // what must not move
    const auto photo = nexa::application::sentenceToRead(g, "take photo", none, &built);
    h.check("D4_a_word_nothing_reads_is_left_as_said", photo.sentence == "take photo" && photo.note.empty(), photo.sentence + " | " + photo.note);
    const auto nice = nexa::application::sentenceToRead(g, "make it nice", none, &built);
    h.check("D4_a_word_close_only_to_a_change_is_never_turned_into_that_change", nice.sentence == "make it nice" && nice.note.empty(), nice.sentence + " | " + nice.note);
    const auto plain = nexa::application::sentenceToRead(g, "make roof flat", none, &built);
    h.check("D4_a_sentence_the_rules_read_is_read_as_said", plain.sentence == "make roof flat" && plain.note.empty(), plain.sentence);
    // Until 2026-10-23 22:55 this held the near-miss question open "until the owner rules". In the run of 22:55 the owner
    // met it again ("remove the rood" -> "Did you mean the Roof?"), said the sentence again, and asked for every issue to
    // be fixed: with the ruling of 22 Oct (never ask first) the part meant is read and said (OWNER-RUN-2026-10-23-2255).
    const auto roop = nexa::application::sentenceToRead(g, "make the roop flat", none, &built);
    h.check("D4_a_misspelt_part_is_read_as_the_part_meant_and_said_never_asked", roop.sentence == "make the Roof flat" && has(roop.note, "Read as \"make the Roof flat\""), roop.sentence + " | " + roop.note);
    const auto back = nexa::application::sentenceToRead(g, "take back", none, &built);
    h.check("D4_take_back_itself_is_read_as_said", back.sentence == "take back" && back.note.empty(), back.sentence);
  }

  // ---- D9: a slip in the word that says WHERE, in a sentence NEXA otherwise reads: read as the word it is a slip of, and
  //      said, when that fills exactly what NEXA would have had to assume ("fron" was ignored in the owner's run, and the
  //      reply said NEXA chose the side because nobody said it)
  { nexa::application::TaughtWords none;
    const std::string said = "add 2 windows in the fron 1st floor";
    const auto r = nexa::application::sentenceToRead(g, said, none, &built);
    h.check("D9_fron_is_read_as_front_and_said", r.sentence == "add 2 windows in the front 1st floor" && has(r.note, "Read as \"add 2 windows in the front 1st floor\""), r.sentence + " | " + r.note);
    nexa::knowledge::PhysicalGraph trial = g;
    const auto a = nexa::application::amendUnderstanding(trial, r.sentence, &built);
    std::string words; for (const auto& l : a.explanation) words += l + " ";
    h.check("D9_and_the_side_is_then_the_persons_not_an_assumption", a.applied && !(a.assumed.open() && std::find(a.assumed.missing.begin(), a.assumed.missing.end(), "side") != a.assumed.missing.end())
            && has(words, "at the front"), words);
    // what must not move: a word that is not near any word for a place; a sentence that said every place itself
    const auto far = nexa::application::sentenceToRead(g, "add 2 windows in the zzzz 1st floor", none, &built);
    h.check("D9_a_word_near_no_place_word_is_left_as_said", far.sentence == "add 2 windows in the zzzz 1st floor" && far.note.empty(), far.sentence + " | " + far.note);
    const auto full = nexa::application::sentenceToRead(g, "add 2 windows on the first floor at the back", none, &built);
    h.check("D9_a_sentence_that_said_where_is_read_as_said", full.sentence == "add 2 windows on the first floor at the back" && full.note.empty(), full.sentence + " | " + full.note);
  }

  // ---- D5: the phrase taught is the words just before "means", not the sentence they stand in
  { nexa::application::TaughtWords taught;
    const std::string owner = "hmm you don't know about the take bake ? so nexa save this into your model that take bake means undo my previous suggestion";
    const auto r = nexa::application::sentenceToRead(g, owner, taught, &built);
    h.check("D5_the_owners_lesson_teaches_take_bake_meaning_undo", r.teaching.is_teaching && r.teaching.learned && r.teaching.phrase == "take bake" && r.teaching.meaning == "undo"
            && taught.meaning.size() == 1 && taught.meaning.count("take bake"), "phrase \"" + r.teaching.phrase + "\" meaning \"" + r.teaching.meaning + "\" | " + r.teaching.reply);
    const auto again = nexa::application::sentenceToRead(g, "take bake", taught, &built);
    h.check("D5_and_the_phrase_is_then_read_as_taught", nexa::intent::ModificationInterpreter::read(again.sentence).verb == "undo", again.sentence + " | " + again.note);
    nexa::application::TaughtWords t2;
    const auto scrap = nexa::application::readTeaching(g, "scrap that means undo", t2, &built);
    h.check("D5_a_phrase_ending_in_that_is_taught_whole_as_before", scrap.learned && scrap.phrase == "scrap that" && scrap.meaning == "undo", scrap.phrase + " -> " + scrap.meaning);
    const auto known = nexa::application::readTeaching(g, "take back means what ever previous recent pompt i have given you need to undo", t2, &built);
    h.check("D5_take_back_is_still_known_already", known.is_teaching && !known.learned && has(known.reply, "already reads \"take back\""), known.reply);
    const auto by = nexa::application::readTeaching(g, "by flatten the roof i mean make the roof flat", t2, &built);
    h.check("D5_by_X_i_mean_Y_is_taught_as_before", by.learned && by.phrase == "flatten the roof" && by.meaning == "make the roof flat", by.phrase + " -> " + by.meaning);
  }

  // ---- D6: each part once in what a change did
  { nexa::creation::ChangeImpact mixed;
    mixed.groups.push_back({"Walls", {"Ground Floor"}, 6, 6, 0});
    mixed.groups.push_back({"window", {"Ground Floor"}, 1, 2, 0});
    mixed.groups.push_back({"door", {"Ground Floor"}, 1, 0, 0});
    const std::string w = mixed.words();
    h.check("D6_a_part_changed_and_added_is_said_once_as_rebuilt", w == "This changed the door on the Ground Floor (1 piece), and rebuilt the Walls on the Ground Floor (6 pieces become 12) and the window on the Ground Floor (1 piece becomes 3). Nothing else.", w);
    nexa::creation::ChangeImpact same;
    same.groups.push_back({"Walls", {"First Floor"}, 19, 0, 0});
    same.groups.push_back({"Roof", {}, 12, 0, 0});
    h.check("D6_a_change_that_only_changed_is_said_as_before", same.words() == "This changed the Walls on the First Floor (19 pieces) and the Roof (12 pieces). Nothing else.", same.words());
    nexa::creation::ChangeImpact roof;
    roof.groups.push_back({"Roof", {}, 0, 1, 64});
    h.check("D6_a_part_that_went_and_came_back_is_rebuilt_as_before", roof.words() == "This rebuilt the Roof (64 pieces become 1). Nothing else.", roof.words());
    nexa::creation::ChangeImpact add;
    add.groups.push_back({"cimini", {}, 0, 1, 0});
    h.check("D6_an_add_is_said_as_before", add.words() == "This added the cimini (1 piece). Nothing else.", add.words());
    h.check("D6_and_said_of_a_change_not_yet_made", mixed.words(true) == "This would change the door on the Ground Floor (1 piece), and rebuild the Walls on the Ground Floor (6 pieces become 12) and the window on the Ground Floor (1 piece becomes 3). Nothing else.", mixed.words(true));

    // the owner's own kind of change, through the one planning path
    UnderstandingResult v = u;
    const auto a = nexa::application::amendUnderstanding(v.validated.graph, "add 2 windows on the ground floor at the front", &built);
    v.validated = WorldPlanningService::revalidate(v.validated);
    CompletionReport r1; const PlanOutcome after = service.planWithCompletion(v.validated, {}, {}, r1, 2);
    const auto diff6 = nexa::creation::diffPlans(first.plan, after.plan);
    const auto impact = nexa::creation::impactOf(diff6, first.plan, after.plan);
    const std::string said = impact.words();
    std::string changedKeys; for (const auto& c : diff6.changed) changedKeys += c.key + "; ";
    std::printf("D6 CHANGED %s\n", changedKeys.c_str());
    bool once = !impact.groups.empty();
    // the words leave out a storey the part's own name already says ("the Ground Floor (1 piece)", change_impact.hpp phrase,
    // 2026-10-30); the phrase looked for follows the same rule (2026-11-05: a piece of the Ground Floor itself - furniture
    // keeping clear of the door the new windows moved - was named once and the test looked for "the Ground Floor on the
    // Ground Floor")
    // ("the Ground Floor (" also stands inside "the door on the Ground Floor (1 piece)", so a part said with no storey is
    // counted where it is not the storey another part is on)
    for (const auto& grp : impact.groups) {
      const bool onAStorey = !grp.storeys.empty() && grp.part.find(grp.storeys.front()) == std::string::npos;
      const std::size_t n = onAStorey ? occurrences(said, "the " + grp.part + " on the " + grp.storeys.front())
                                      : occurrences(said, "the " + grp.part + " (") - occurrences(said, "on the " + grp.part + " (");
      if (n != 1) once = false;
    }
    h.check("D6_the_owners_add_of_windows_names_each_part_once", a.applied && after.ok && once && has(said, "Nothing else."), said);
  }
  return h.finish(result);
}
