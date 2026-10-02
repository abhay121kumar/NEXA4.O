// Board cell C1-W3-BE (2026-10-02): what NEXA asks when admission refuses a build - OPEN-QUESTIONS-INTERFACE-v2.md.
//
// On the frozen Week-0 answer run1 (qa/tests/fixtures/baseline-v4-20261001), through the product's own loader,
// planner, gate, completion and admission:
//   - a home NEXA can build has no question at all;
//   - a door or a window NEXA only guessed is one question each, with an example that asks for it - and answering by
//     that example builds the home;
//   - with three floors, what the staircase joins is asked, and so is which floor is not one;
//   - an extra "Floors" (what the floors are made of) is settled by NEXA without a question; a "Mezzanine Floor" is asked;
//   - every example offered was tried and applies; none is offered that does not; nothing said uses jargon.
//
//   argv[1] result json      argv[2] the fixture folder qa/tests/fixtures/baseline-v4-20261001
#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/application/construction_admission.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/open_questions.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/creation/standard_providers.hpp"
#include "nexa/planning/vocabulary.hpp"

using namespace nexa::knowledge;
using nexa::application::Amendment;
using nexa::application::amendUnderstanding;
using nexa::application::CompletionReport;
using nexa::application::NexaApplication;
using nexa::application::OpenQuestion;
using nexa::application::PlanOutcome;
using nexa::application::SemanticPlanner;
using nexa::application::UnderstandingResult;
using nexa::application::WorldPlanningService;

namespace {
std::string Join(const std::vector<OpenQuestion>& qs) {
  std::string s; for (const auto& q : qs) s += (s.empty() ? "" : " || ") + q.id + ": " + q.ask + " [" + q.example + "]"; return s;
}
void Remove(UnderstandingResult& v, const std::string& id) {
  auto& parts = v.validated.graph.parts; parts.erase(std::remove_if(parts.begin(), parts.end(), [&](const PhysicalPart& p) { return p.id == id; }), parts.end());
  auto& rels = v.validated.graph.relationships; rels.erase(std::remove_if(rels.begin(), rels.end(), [&](const PhysicalRelation& r) { return r.from == id || r.to == id; }), rels.end());
    auto& dims = v.validated.graph.dimensions; dims.erase(std::remove_if(dims.begin(), dims.end(), [&](const PhysicalDimension& d) { return d.part == id; }), dims.end());
  v.validated = WorldPlanningService::revalidate(v.validated);
}
}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "open-questions-result.json";
  if (argc < 3) { h.check("fixture_folder_given", false, "argv[2] must be qa/tests/fixtures/baseline-v4-20261001"); return h.finish(result); }
  WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
  NexaApplication app(nullptr);
  UnderstandingResult u;
  const bool loaded = app.load((std::filesystem::path(argv[2]) / "run1-20261001-0054.json").string(), u);
  h.check("Q0_the_fixture_loads", loaded);
  if (!loaded) return h.finish(result);

  // the questions for an understanding, exactly as the Studio computes them after a final build
  auto questionsFor = [&](UnderstandingResult& v, int rev) {
    CompletionReport r; PlanOutcome o = service.planWithCompletion(v.validated, {}, {}, r, rev);
    const auto adm = nexa::application::admitConstruction(v.validated, o);
    return std::make_pair(adm.accepted, nexa::application::openQuestions(v.validated, o, adm));
  };
  std::vector<OpenQuestion> every;   // everything asked anywhere below, for the invariants at the end

  { UnderstandingResult v = u; const auto [ok, qs] = questionsFor(v, 1);
    h.check("Q1_a_home_nexa_can_build_has_no_question", ok && qs.empty(), Join(qs)); }

  { // the model named no door: NEXA's guess is one question, and its example builds the home
    UnderstandingResult v = u; Remove(v, "door");
    const auto [ok, qs] = questionsFor(v, 2); every.insert(every.end(), qs.begin(), qs.end());
    const OpenQuestion* door = nullptr; for (const auto& q : qs) if (q.kind == "missing_part" && q.ask.find("no door") != std::string::npos) door = &q;
    h.check("Q2_a_guessed_door_is_one_plain_question_with_an_example_that_applies", !ok && qs.size() == 1 && door && door->answerable_now
            && door->ask.find("a guess does not count") != std::string::npos && door->example == "add the door in the Walls" && door->settles.rfind("door (", 0) == 0, Join(qs));
    if (door) {
      const Amendment a = amendUnderstanding(v.validated.graph, door->example);
      v.validated = WorldPlanningService::revalidate(v.validated);
      const auto [ok2, qs2] = questionsFor(v, 3);
      h.check("Q2_answering_by_the_example_builds_the_home_and_leaves_no_question", a.applied && ok2 && qs2.empty(), Join(qs2));
    }
  }
  { // no door and no window: two questions, in the gate's order
    UnderstandingResult v = u; Remove(v, "door"); Remove(v, "window");
    const auto [ok, qs] = questionsFor(v, 4); every.insert(every.end(), qs.begin(), qs.end());
    h.check("Q3_two_guesses_are_two_questions_in_the_gates_order", !ok && qs.size() == 2 && qs[0].ask.find("no door") != std::string::npos && qs[1].ask.find("no window") != std::string::npos
            && qs[0].answerable_now && qs[1].answerable_now, Join(qs));
    for (const auto& q : qs) amendUnderstanding(v.validated.graph, q.example);
    v.validated = WorldPlanningService::revalidate(v.validated);
    const auto [ok2, qs2] = questionsFor(v, 5);
    h.check("Q3_answering_both_builds_the_home", ok2 && qs2.empty(), Join(qs2));
  }
  { // three floors: which two the staircase joins cannot be worked out, and one floor too many was asked for
    UnderstandingResult v = u;
    PhysicalPart second; second.id = "second_floor"; second.name = "Second Floor"; second.role = PartRole::Level; second.provenance = Provenance::ModelInferred;
    second.system = v.validated.graph.part("ground_floor") ? v.validated.graph.part("ground_floor")->system : std::string();
    v.validated.graph.parts.push_back(second);
    PhysicalRelation up; up.from = "second_floor"; up.to = "first_floor"; up.type = RelationType::Above; v.validated.graph.relationships.push_back(up);
    PhysicalRelation carried; carried.from = "floors_2"; carried.to = "second_floor"; carried.type = RelationType::Supports; v.validated.graph.relationships.push_back(carried);
    v.validated = WorldPlanningService::revalidate(v.validated);
    const auto [ok, qs] = questionsFor(v, 6); every.insert(every.end(), qs.begin(), qs.end());
    const OpenQuestion* joins = nullptr; const OpenQuestion* extra = nullptr;
    for (const auto& q : qs) { if (q.id == "gate:vertical_circulation") joins = &q; if (q.id == "fault:LEVEL_COUNT_EXCEEDED") extra = &q; }
    h.check("Q4_with_three_floors_what_the_staircase_joins_is_asked_with_the_floors_named", !ok && joins && joins->answerable_now
            && joins->ask.find("Which two does it join: the Ground Floor, the First Floor or the Second Floor?") != std::string::npos, Join(qs));
    h.check("Q4_and_one_floor_too_many_is_asked_with_an_example_that_applies", extra && extra->answerable_now && extra->ask.find("You asked for 2 floors") != std::string::npos, Join(qs));
    // the person answers each by its example, one at a time, as the card offers them: the home is then built
    if (joins && extra) {
      const std::string first = joins->example, second = extra->example;
      const Amendment a1 = amendUnderstanding(v.validated.graph, first);
      v.validated = WorldPlanningService::revalidate(v.validated);
      const auto [ok1, qs1] = questionsFor(v, 8);
      const Amendment a2 = amendUnderstanding(v.validated.graph, second);
      v.validated = WorldPlanningService::revalidate(v.validated);
      const auto [ok2, qs2] = questionsFor(v, 9);
      h.check("Q4_answering_one_then_the_other_leaves_one_question_then_builds_the_home", a1.applied && !ok1 && qs1.size() == 1 && a2.applied && ok2 && qs2.empty(),
              Join(qs1) + " / then: " + Join(qs2));
    }
  }
  { // an answer that lost information cannot be settled by one sentence: said so, with nothing to type
    UnderstandingResult v = u; Remove(v, "door"); v.validated.markDegraded({}, {"a test removal"});
    const auto [ok, qs] = questionsFor(v, 7); every.insert(every.end(), qs.begin(), qs.end());
    const OpenQuestion* lost = nullptr; for (const auto& q : qs) if (q.kind == "degraded") lost = &q;
    h.check("Q5_a_degraded_answer_is_said_plainly_and_offers_no_sentence", !ok && lost && !lost->answerable_now && lost->example.empty(), Join(qs));
  }
  { // the model gives its "Floors" - what the floors are made of - the role of a floor beside the two the request named
    // (live acceptance 2026-10-02, round 2 run 1): NEXA settles it by the name and asks nothing
    UnderstandingResult v = u;
    for (auto& p : v.validated.graph.parts) if (p.id == "floors_2") p.role = PartRole::Level;
    v.validated = WorldPlanningService::revalidate(v.validated);
    const auto [ok, qs] = questionsFor(v, 10); every.insert(every.end(), qs.begin(), qs.end());
    h.check("Q11_floors_named_only_by_what_they_are_made_of_are_settled_by_nexa_and_the_home_is_built_without_a_question", ok && qs.empty(), Join(qs));
  }
  { // any other floor too many is the person's to settle: asked, and the example names the odd one, not a named floor
    UnderstandingResult v = u;
    PhysicalPart mezz; mezz.id = "mezzanine_floor"; mezz.name = "Mezzanine Floor"; mezz.role = PartRole::Level; mezz.provenance = Provenance::ModelInferred;
    mezz.system = v.validated.graph.part("ground_floor") ? v.validated.graph.part("ground_floor")->system : std::string();
    v.validated.graph.parts.push_back(mezz);
    PhysicalRelation carried; carried.from = "floors_2"; carried.to = "mezzanine_floor"; carried.type = RelationType::Supports; v.validated.graph.relationships.push_back(carried);
    v.validated = WorldPlanningService::revalidate(v.validated);
    const auto [ok, qs] = questionsFor(v, 11); every.insert(every.end(), qs.begin(), qs.end());
    const OpenQuestion* extra = nullptr; for (const auto& q : qs) if (q.id == "fault:LEVEL_COUNT_EXCEEDED") extra = &q;
    h.check("Q12_a_mezzanine_floor_too_many_is_asked_and_the_example_is_about_it", !ok && extra && extra->answerable_now && extra->example == "the Mezzanine Floor is a room", Join(qs));
  }

  // ---- invariants over everything asked above
  h.check("Q6_something_was_asked", every.size() >= 6, std::to_string(every.size()));
  { bool held = true; std::string bad;
    for (const auto& q : every) if (q.answerable_now == q.example.empty()) { held = false; bad += q.id + " "; }
    h.check("Q7_an_example_is_offered_exactly_when_it_was_tried_and_applies", held, bad); }
  { bool held = true; std::string bad;
    for (const auto& q : every) if (q.ask.empty() || q.settles.empty() || q.id.empty() || q.kind.empty()) { held = false; bad += q.id + " "; }
    h.check("Q8_every_question_has_an_id_a_kind_what_it_asks_and_what_it_settles", held, bad); }
  { // no jargon reaches the person; the answer's own part names are not judged
    std::string jargon;
    for (const auto& q : every) {
      std::string text = q.ask + " " + q.example;
      for (const auto& p : u.validated.graph.parts) if (!p.name.empty()) for (std::size_t at; (at = text.find(p.name)) != std::string::npos;) text.erase(at, p.name.size());
      for (const char* word : {"role", "level", "circulation", "gate", "storey", "admission", "provenance", "user_stated", "provider_default", "opens_through", "slot"})
        if (nexa::planning::vocabulary::hasWord(text, {word})) jargon += std::string(word) + " in: " + q.ask + " | ";
    }
    h.check("Q9_no_question_uses_jargon", jargon.empty(), jargon); }
  { const auto j = every.empty() ? nexa::foundation::Json() : every.front().toJson();
    h.check("Q10_the_question_object_has_exactly_the_seven_fields_of_the_interface", j.is_object() && j.size() == 7 && j.contains("id") && j.contains("kind") && j.contains("about")
            && j.contains("ask") && j.contains("example") && j.contains("settles") && j.contains("answerable_now"), j.dump()); }
  return h.finish(result);
}
