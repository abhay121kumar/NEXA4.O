// The owner's run of 2026-10-20 07:17 ("create two floors house"), frozen as it came from the model: one part "Floors"
// with the role level for the two floors asked for, and Windows and Doors mounted in the Walls yet asked "Is it in
// the Walls?". The two derivations that repair it (derivations.hpp rules 0e and 1b), on the frozen answer and on the
// cases they must leave alone.
//
//   argv[1] result json      argv[2] qa/tests/fixtures/owner-20261020-two-floors/understanding.json
#include <algorithm>
#include <string>

#include "../support/harness.hpp"
#include "nexa/application/construction_admission.hpp"
#include "nexa/application/derivations.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/open_questions.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/creation/standard_providers.hpp"

using namespace nexa::knowledge;
using nexa::application::NexaApplication;
using nexa::application::PlanOutcome;
using nexa::application::SemanticPlanner;
using nexa::application::UnderstandingResult;
using nexa::application::WorldPlanningService;

namespace {
std::vector<std::string> levelNames(const PhysicalGraph& g) { std::vector<std::string> v; for (const auto& p : g.parts) if (p.role == PartRole::Level) v.push_back(p.name); return v; }
bool has(const std::string& s, const char* what) { return s.find(what) != std::string::npos; }
bool hosted(const PhysicalGraph& g, const std::string& opening, const std::string& host) {
  for (const auto& r : g.relationships) if (r.type == RelationType::OpensThrough && r.from == opening && r.to == host) return true;
  return false;
}
PhysicalPart part(const std::string& id, const std::string& name, PartRole role, const std::string& parent = {}) {
  PhysicalPart p; p.id = id; p.name = name; p.role = role; p.parent = parent; p.system = "s"; return p;
}
}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "derivation-result.json";
  if (argc < 3) { h.check("fixture_given", false, "argv[2] must be the frozen understanding"); return h.finish(result); }
  WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
  NexaApplication app(nullptr);
  UnderstandingResult u; const bool loaded = app.load(argv[2], u);
  h.check("F0_the_owners_answer_loads_as_it_came_from_the_model", loaded && levelNames(u.validated.graph) == std::vector<std::string>{"Floors"}
          && u.validated.graph.part("windows") && u.validated.graph.part("windows")->parent == "walls_2" && !hosted(u.validated.graph, "windows", "walls_2"));
  if (!loaded) return h.finish(result);

  // ---- F1: the two derivations on the frozen answer
  { PhysicalGraph g = u.validated.graph;
    const int changed = nexa::application::deriveFromRoles(g);
    const auto names = levelNames(g);
    h.check("F1_the_one_part_Floors_becomes_the_two_floors_asked_for", changed > 0 && names.size() == 2 && names[0] == "Ground Floor" && names[1] == "First Floor"
            && g.part("floors_2") && g.part("floors_2")->name == "Ground Floor" && g.part("first_floor") && g.part("first_floor")->provenance == Provenance::Derived,
            std::to_string(names.size()) + " levels: " + (names.empty() ? "" : names[0]));
    h.check("F1_what_the_answer_put_on_the_floors_stays_on_the_ground_floor", g.part("kitchen") && g.part("kitchen")->parent == "floors_2" && g.part("bedrooms") && g.part("bedrooms")->parent == "floors_2");
    bool above = false; for (const auto& r : g.relationships) if (r.type == RelationType::Above && r.from == "first_floor" && r.to == "floors_2") above = true;
    h.check("F1_the_first_floor_stands_above_the_ground_floor", above);
    h.check("F1_the_windows_and_doors_open_through_the_walls_the_answer_put_them_in", hosted(g, "windows", "walls_2") && hosted(g, "doors", "walls_2"));
    bool said = false; for (const auto& n : g.uncertainties) if (has(n, "one part 'Floors' for the 2 floors you asked for") && has(n, "Ground Floor and First Floor")) said = true;
    h.check("F1_the_derivation_is_said_in_plain_words", said);
    h.check("F1_derived_twice_changes_nothing_more", nexa::application::deriveFromRoles(g) == 0 && levelNames(g).size() == 2);
    // which structural part realises a storey stays an open relation the provider's design settles, never a question
    // to the person; what must be gone is the hosting question the owner was asked
    { std::string whys; std::size_t hosting = 0;
      for (const auto& q : openRelationQuestions(g)) if (q.kind == RelationQuestion::Kind::Hosting) { ++hosting; whys += q.why + " | "; }
      h.check("F1_no_hosting_question_is_left", hosting == 0, whys); }
  }
  // ---- F2: through the planning service: built, admitted, two storeys, nothing asked
  { UnderstandingResult v = u;
    nexa::application::CompletionReport r; PlanOutcome o = service.planWithCompletion(v.validated, {}, {}, r, 1);
    const auto admitted = nexa::application::admitConstruction(v.validated, o);
    bool twoStoreys = false; for (const auto& p : o.gate.present) if (has(p, "2 storeys")) twoStoreys = true;
    h.check("F2_the_home_is_built_with_two_storeys_and_admitted", o.ok && o.gate.passed && admitted.accepted && twoStoreys, o.ok ? o.gate.toJson().dump() : o.detail);
    h.check("F2_no_question_is_asked_of_the_person", nexa::application::openQuestions(v.validated, o, admitted).empty());
    h.check("F2_the_floor_count_is_no_longer_missing", levelNames(v.validated.graph).size() == 2);
    // the owner's own question, after the fix: a true answer about the floors
    const auto a = nexa::application::amendUnderstanding(v.validated.graph, "i said two floors but you make 1 floor onyl why?");
    h.check("F2_asked_about_the_floors_NEXA_says_there_are_two", !a.applied && !a.answer.empty() && has(a.answer, "2") && has(a.answer, "Ground Floor") && has(a.answer, "First Floor"), a.answer + a.problem);
  }
  // ---- F3: what the rules must leave alone
  { PhysicalGraph g; g.source_prompt = "create two floors house";
    g.parts.push_back(part("floors", "Floors", PartRole::Level)); g.parts.back().count = 1; g.parts.back().count_stated = true;
    nexa::application::deriveFromRoles(g);
    h.check("F3_a_floor_part_whose_count_someone_stated_is_not_split", levelNames(g) == std::vector<std::string>{"Floors"});
    PhysicalGraph g2; g2.source_prompt = "create a house";
    g2.parts.push_back(part("floors", "Floors", PartRole::Level));
    nexa::application::deriveFromRoles(g2);
    h.check("F3_with_no_count_in_the_request_nothing_is_made", levelNames(g2) == std::vector<std::string>{"Floors"});
    PhysicalGraph g3; g3.source_prompt = "create two floors house";
    g3.parts.push_back(part("floors", "Floors", PartRole::Level)); g3.parts.push_back(part("first_floor", "First Floor", PartRole::Level));
    nexa::application::deriveFromRoles(g3);
    h.check("F3_with_two_floors_already_nothing_is_made", levelNames(g3).size() == 2 && levelNames(g3)[0] == "Floors");
    PhysicalGraph g4; g4.source_prompt = "create a car";
    g4.parts.push_back(part("body", "Body", PartRole::StructuralElement)); g4.parts.push_back(part("doors", "Doors", PartRole::Opening, "body"));
    nexa::application::deriveFromRoles(g4);
    h.check("F4_an_opening_in_a_solid_part_opens_through_it_whatever_the_thing_is", hosted(g4, "doors", "body"));
    PhysicalGraph g5; g5.source_prompt = "create two floors house";
    g5.parts.push_back(part("ground_floor", "Ground Floor", PartRole::Level)); g5.parts.push_back(part("first_floor", "First Floor", PartRole::Level));
    g5.parts.push_back(part("windows", "Windows", PartRole::Opening, "first_floor"));
    nexa::application::deriveFromRoles(g5);
    h.check("F4_an_opening_the_answer_put_in_a_storey_is_not_hosted_by_it", !hosted(g5, "windows", "first_floor") && g5.relationships.size() == 1);
    PhysicalGraph g6; g6.source_prompt = "create a house";
    g6.parts.push_back(part("floor_slabs", "Floor Slabs", PartRole::StructuralElement)); g6.parts.push_back(part("windows", "Windows", PartRole::Opening, "floor_slabs"));
    nexa::application::deriveFromRoles(g6);
    h.check("F4_an_opening_the_answer_put_in_the_floor_structure_is_not_hosted_by_it", !hosted(g6, "windows", "floor_slabs"));
    PhysicalGraph g7; g7.source_prompt = "create a house";
    g7.parts.push_back(part("walls", "Walls", PartRole::StructuralElement)); g7.parts.push_back(part("window", "Window", PartRole::Opening));
    PhysicalRelation at; at.from = "window"; at.to = "walls"; at.type = RelationType::AttachedTo; g7.relationships.push_back(at);
    nexa::application::deriveFromRoles(g7);
    h.check("F4_attachment_alone_is_still_not_rewritten_as_hosting_N7R1", !hosted(g7, "window", "walls"));
  }
  return h.finish(result);
}
