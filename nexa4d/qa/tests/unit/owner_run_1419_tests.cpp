// The owner's run of 2026-10-23 14:19 (docs/baseline/OWNER-RUN-2026-10-23-1419-RECORD.md):
//   E1  "nexa create ground floor house only" was refused as "a nexa create ground floor house": a sentence that opens by
//       addressing NEXA by name is the rest of the sentence; the name alone, or used later in it, is left as said
//   E2  "make ground floor": the model's answer (frozen: qa/tests/fixtures/owner-20261023-ground-floor) has no foundation
//       and calls one part, the 'Air Conditioning Unit', equipment. NEXA asked four questions and built nothing, against
//       the owner's ruling of 2026-10-22 (never ask first: assume, build, say why). Now, through the one planning path:
//       it is built and admitted; the foundation NEXA added is its own worked-out part, said with its reason; a part the
//       answer calls equipment is one device, whatever its name ends with; no question is left
//   E3  "add one more cimini" after "add chimini" added a new part "cimini": "one more" speaks of one that exists, so a
//       name one letter from exactly one part's is that part; a thing never named is still added as a new part
// Controls: a part named like a group and given no role is still an empty group; an unknown verb after the name is not
// made a request.
//
//   argv[1] result json   argv[2] qa/tests/fixtures/owner-20261023-ground-floor   argv[3] qa/tests/fixtures/owner-20261021-chimney-windows
#include <algorithm>
#include <filesystem>
#include <string>

#include "../support/harness.hpp"
#include "nexa/application/assumptions_account.hpp"
#include "nexa/application/construction_admission.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/open_questions.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/application/sentence_reading.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/creation/standard_providers.hpp"
#include "nexa/knowledge/validator.hpp"

using nexa::application::CompletionReport;
using nexa::application::NexaApplication;
using nexa::application::PlanOutcome;
using nexa::application::SemanticPlanner;
using nexa::application::UnderstandingResult;
using nexa::application::WorldPlanningService;

namespace {
bool has(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }
}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "owner-run-1419-result.json";
  if (argc < 4) { h.check("fixture_folders_given", false, "argv[2] and argv[3] must be the two fixture folders"); return h.finish(result); }
  WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
  NexaApplication app(nullptr);

  // ---- E1: NEXA's own name is how the person speaks to it, not part of what they ask for
  { using nexa::application::withoutAddress;
    h.check("E1_nexa_create_is_read_as_create", withoutAddress("nexa create ground floor house only") == "create ground floor house only", withoutAddress("nexa create ground floor house only"));
    h.check("E1_hey_nexa_with_a_comma_is_read_as_the_rest", withoutAddress("Hey NEXA, make me a wooden stool") == "make me a wooden stool", withoutAddress("Hey NEXA, make me a wooden stool"));
    h.check("E1_the_name_alone_is_left_as_said", withoutAddress("nexa") == "nexa" && withoutAddress("good nexa") == "good nexa");
    h.check("E1_a_sentence_without_the_name_is_left_as_said", withoutAddress("make ground floor") == "make ground floor" && withoutAddress("nexan stool") == "nexan stool");
  }

  // ---- E2: the owner's "make ground floor"
  UnderstandingResult u;
  const bool loaded = app.load((std::filesystem::path(argv[2]) / "understanding.json").string(), u);
  h.check("E2_the_owners_answer_loads", loaded);
  if (loaded) {
    CompletionReport report; PlanOutcome o = service.planWithCompletion(u.validated, {}, {}, report, 1);
    const auto admission = nexa::application::admitConstruction(u.validated, o);
    std::string why; for (const auto& r : admission.reasons) why += r + " | ";
    h.check("E2_it_is_built_and_admitted", o.ok && o.gate.passed && admission.accepted, o.detail + " || " + why);
    const auto* foundation = [&]() -> const nexa::knowledge::PhysicalPart* {
      for (const auto& p : u.validated.graph.parts) if (p.added_by_nexa && has(p.name, "foundation")) return &p;
      return nullptr; }();
    h.check("E2_the_foundation_NEXA_added_is_its_own_worked_out_part", foundation && foundation->provenance == nexa::knowledge::Provenance::Derived && has(foundation->source, "worked out by NEXA"),
            foundation ? foundation->source : "no foundation added");
    const std::string account = nexa::application::assumptionsAccount(u.validated.graph, o.plan.assumed, nexa::application::builtSizesOf(o.plan));
    h.check("E2_and_the_reply_says_it_and_why", has(account, "Added, because nobody named them") && has(account, "foundation (every storey rests on something"), account.substr(0, 400));
    bool groupFlag = false; for (const auto& d : u.validated.diagnostics) if (d.code == "GROUP_WITHOUT_PARTS") groupFlag = true;
    const auto* ac = u.validated.graph.part("air_conditioning_unit");
    bool acHasChild = false; for (const auto& p : u.validated.graph.parts) if (p.parent == "air_conditioning_unit") acHasChild = true;
    h.check("E2_a_part_the_answer_calls_equipment_is_one_device", ac && !groupFlag && !acHasChild);
    const auto questions = nexa::application::openQuestions(u.validated, o, admission);
    h.check("E2_no_question_is_left", questions.empty(), questions.empty() ? std::string() : questions.front().ask);
  }

  // ---- E3: "one more" of a part that exists, its name slipped by one letter
  { UnderstandingResult v;
    const bool home = app.load((std::filesystem::path(argv[3]) / "understanding.json").string(), v);
    CompletionReport r0; const PlanOutcome first = service.planWithCompletion(v.validated, {}, {}, r0, 1);
    const nexa::application::BuiltSizes built = nexa::application::builtSizesOf(first.plan);
    auto& g = v.validated.graph;
    const auto a = nexa::application::amendUnderstanding(g, "add chimini", &built);
    const auto* chimini = g.part("chimini");
    h.check("E3_add_chimini_adds_one_chimini", home && a.applied && chimini && chimini->count == 1, a.problem);
    nexa::application::TaughtWords none;
    const auto r = nexa::application::sentenceToRead(g, "add one more cimini", none, &built);
    h.check("E3_one_more_cimini_is_read_as_one_more_chimini", r.sentence == "add one more chimini" && has(r.note, "Read as \"add one more chimini\""), r.sentence + " | " + r.note);
    const std::size_t partsBefore = g.parts.size();
    const auto b = nexa::application::amendUnderstanding(g, r.sentence, &built);
    h.check("E3_and_there_are_then_two_chiminis_and_no_new_part", b.applied && g.part("chimini") && g.part("chimini")->count == 2 && g.parts.size() == partsBefore && !g.part("cimini"),
            std::to_string(g.parts.size()) + " parts");
    const auto fresh = nexa::application::sentenceToRead(g, "add one more cimini lamp", none, &built);
    h.check("E3_a_thing_close_to_no_part_is_left_as_said", fresh.sentence == "add one more cimini lamp" && fresh.note.empty(), fresh.sentence + " | " + fresh.note);
    const auto plain = nexa::application::sentenceToRead(g, "add a cimini", none, &built);
    h.check("E3_without_one_more_a_new_name_is_not_changed", plain.sentence == "add a cimini" && plain.note.empty(), plain.sentence + " | " + plain.note);
  }

  // ---- the name is taken off, and nothing is added in its place
  h.check("E1_an_unknown_word_after_the_name_is_left_as_it_is", nexa::application::withoutAddress("nexa frobnicate") == "frobnicate");

  // ---- control: the empty-group check still sees an empty group that nothing says is one device
  { nexa::knowledge::PhysicalGraph g; g.subject = "engine"; g.requested_subject = "engine";
    g.completed = {nexa::knowledge::Pass::Systems, nexa::knowledge::Pass::Outline, nexa::knowledge::Pass::Hierarchy};
    g.systems = {{"combustion", "Combustion system", ""}};
    nexa::knowledge::PhysicalPart block; block.id = "block"; block.name = "Engine block"; block.system = "combustion"; block.role = nexa::knowledge::PartRole::StructuralElement; g.parts.push_back(block);
    nexa::knowledge::PhysicalPart valve; valve.id = "valve_assembly"; valve.name = "Valve assembly"; valve.system = "combustion"; valve.parent = "block"; g.parts.push_back(valve);
    nexa::knowledge::PhysicalPart heater = valve; heater.id = "heater_unit"; heater.name = "Heater unit"; heater.role = nexa::knowledge::PartRole::Equipment; g.parts.push_back(heater);
    const auto r = nexa::knowledge::Validator({"revolve", "extrude", "csg"}).validate(g, true, {});
    bool valveFlagged = false, heaterFlagged = false;
    for (const auto& d : r.diagnostics) if (d.code == "GROUP_WITHOUT_PARTS") { if (d.where == "valve_assembly") valveFlagged = true; if (d.where == "heater_unit") heaterFlagged = true; }
    h.control("control_a_group_name_with_no_role_is_still_an_empty_group", valveFlagged);
    h.check("E2_a_unit_the_answer_calls_equipment_is_not_flagged_as_an_empty_group", !heaterFlagged); }
  return h.finish(result);
}
