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

  // 2026-10-15, the owner's "make two floor house": the model put the windows IN a floor. The question must offer the
  // answer that settles it (the wall), not the model's own statement, which left the home unbuilt whatever was clicked.
  { UnderstandingResult v = u; auto& g = v.validated.graph;
    std::string win; for (const auto& p : g.parts) if (p.role == PartRole::Opening && p.name.find("indow") != std::string::npos) win = p.id;
    std::string level; for (const auto& p : g.parts) if (p.role == PartRole::Level) { level = p.id; break; }
    for (auto& r : g.relationships) if (r.from == win && r.type == RelationType::OpensThrough) r.to = level;
    for (auto& p : g.parts) if (p.id == win) p.parent = level;
    v.validated = WorldPlanningService::revalidate(v.validated);
    const auto [ok, qs] = questionsFor(v, 7);
    const OpenQuestion* q = nullptr; for (const auto& x : qs) if (!x.about.empty() && x.about.front() == win) q = &x;
    std::string walls; for (const auto& p : g.parts) if (p.role == PartRole::StructuralElement && nexa::planning::vocabulary::namesWalls(p.name)) walls = p.name;
    const std::string winName = g.part(win) ? g.part(win)->name : std::string();
    h.check("Q9_an_opening_the_model_put_in_a_floor_is_asked_for_its_wall_and_the_offered_answer_is_the_wall",
            !ok && q && !walls.empty() && q->example == "the " + winName + " is in the " + walls && q->ask.find("Is it in the " + walls + "?") != std::string::npos && q->answerable_now,
            Join(qs));
    every.insert(every.end(), qs.begin(), qs.end()); }

  { // the model named no door: a home is entered through one, so NEXA works it out, counts it and builds; no question
    // (owner ruling 2026-10-03, decision X4; until then "Should the home have this door?" was asked)
    UnderstandingResult v = u; Remove(v, "door");
    const auto [ok, qs] = questionsFor(v, 2); every.insert(every.end(), qs.begin(), qs.end());
    const PhysicalPart* door = nullptr; for (const auto& p : v.validated.graph.parts) if (p.role == PartRole::Opening && p.name.find("door") != std::string::npos) door = &p;
    h.check("Q2_a_door_nobody_named_is_worked_out_by_nexa_and_the_home_is_built_with_no_question", ok && qs.empty() && door && door->provenance == Provenance::Derived
            && door->source.rfind("worked out by NEXA", 0) == 0, Join(qs) + (door ? " | " + door->source : " | no door"));
    // asking for it makes NEXA's door the person's, still one door
    const Amendment a = amendUnderstanding(v.validated.graph, "add a door in the walls");
    v.validated = WorldPlanningService::revalidate(v.validated);
    int doors = 0; bool theirs = true;
    for (const auto& p : v.validated.graph.parts) if (p.role == PartRole::Opening && p.name.find("door") != std::string::npos) { doors += p.count; theirs = theirs && p.provenance == Provenance::UserStated; }
    const auto [ok2, qs2] = questionsFor(v, 3);
    std::string said; for (const auto& e : a.explanation) said += (said.empty() ? "" : " | ") + e;
    h.check("Q2_asking_for_the_door_makes_nexas_door_yours_and_the_home_stays_built", a.applied && doors == 1 && theirs && ok2 && qs2.empty(), said + " / " + Join(qs2));
  }
  { // no door and no window: both worked out by NEXA, both counted, the home built with no question
    UnderstandingResult v = u; Remove(v, "door"); Remove(v, "window");
    const auto [ok, qs] = questionsFor(v, 4); every.insert(every.end(), qs.begin(), qs.end());
    int worked = 0; for (const auto& p : v.validated.graph.parts) if (p.role == PartRole::Opening && p.provenance == Provenance::Derived) ++worked;
    h.check("Q3_a_door_and_a_window_nobody_named_are_both_worked_out_and_the_home_is_built", ok && qs.empty() && worked == 2, Join(qs) + " worked=" + std::to_string(worked));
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
  { // an answer that lost a piece, with all that remains passing every check: built from what remains, and what was
    // left out is said as a note of the admission, never as a question (owner ruling 2026-10-03, decision X5; until
    // then it was refused with "this result remains degraded")
    UnderstandingResult v = u; v.validated.markDegraded({}, {"a test removal"});
    CompletionReport r; PlanOutcome o = service.planWithCompletion(v.validated, {}, {}, r, 7);
    const auto adm = nexa::application::admitConstruction(v.validated, o);
    const auto qs = nexa::application::openQuestions(v.validated, o, adm); every.insert(every.end(), qs.begin(), qs.end());
    h.check("Q5_an_answer_that_lost_a_piece_is_built_from_what_remains_and_the_loss_is_said_not_asked", adm.accepted && qs.empty() && adm.notes.size() == 1
            && adm.notes[0].find("left it out and built the rest: a test removal") != std::string::npos && adm.notes[0].find("Say what is wrong") != std::string::npos,
            Join(qs) + " | " + (adm.notes.empty() ? std::string("no note") : adm.notes[0]));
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
  // four questions remain since a door and a window nobody named are worked out rather than asked (owner, 2026-10-03)
  h.check("Q6_something_was_asked", every.size() >= 4, std::to_string(every.size()));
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
