// The owner's run of 2026-10-22 12:46 ("make ground floor house"), frozen as the model answered it
// (qa/tests/fixtures/owner-20261022-ground-floor-house): nothing in the answer said what carries the ground floor, the
// builder's own design had chosen it, and the person was asked "What carries the ground floor?" - against the owner's
// process of that day (never ask first: assume by a reason, build, say it). Through the one planning path the Studio and
// the CLI run (WorldPlanningService::planWithCompletion):
//   D1  the home is built and admitted, and no question is left for the person
//   D2  the link NEXA took is in the understanding as its own (derived, worked out by NEXA), with the builder's reason
//   D3  it is said in the account after the build, point-wise
//   D4  the evidence check itself is unchanged: the plain plan of the answer as it was still misses the support path
//   D5  a link that settles nothing is not kept: the understanding is left as it was
//   D6  a foundation the answer left carrying nothing carries the lowest storey by the builder's choice, said (2026-10-31)
//
//   argv[1] result json      argv[2] the fixture folder qa/tests/fixtures/owner-20261022-ground-floor-house
#include <algorithm>
#include <filesystem>
#include <string>

#include "../support/harness.hpp"
#include "nexa/application/assumptions_account.hpp"
#include "nexa/application/construction_admission.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/open_questions.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/creation/standard_providers.hpp"

using nexa::application::CompletionReport;
using nexa::application::NexaApplication;
using nexa::application::PlanOutcome;
using nexa::application::SemanticPlanner;
using nexa::application::UnderstandingResult;
using nexa::application::WorldPlanningService;
using nexa::knowledge::PartRole;
using nexa::knowledge::Provenance;
using nexa::knowledge::RelationType;

namespace {
bool has(const std::string& s, const std::string& w) { return s.find(w) != std::string::npos; }
std::string joined(const std::vector<std::string>& v) { std::string s; for (const auto& x : v) s += (s.empty() ? "" : " | ") + x; return s; }
}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "open-design-result.json";
  if (argc < 3) { h.check("fixture_folder_given", false, "argv[2] must be qa/tests/fixtures/owner-20261022-ground-floor-house"); return h.finish(result); }
  const std::filesystem::path dir = argv[2];
  WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
  NexaApplication app(nullptr);
  UnderstandingResult u; const bool loaded = app.load((dir / "understanding.json").string(), u);
  h.check("D0_the_owners_answer_loads", loaded);
  if (!loaded) return h.finish(result);
  std::string level; for (const auto& p : u.validated.graph.parts) if (p.role == PartRole::Level) level = p.id;
  h.check("D0_the_answer_has_one_floor_and_nothing_says_what_it_stands_on", !level.empty()
          && std::none_of(u.validated.graph.relationships.begin(), u.validated.graph.relationships.end(), [&](const auto& r) { return r.from == level || r.to == level; }));

  // ---- D4: the plain plan of the answer as it was still misses the support path (the evidence check is unchanged)
  { const UnderstandingResult before = u;
    const PlanOutcome plain = service.plan(before.validated, 1);
    bool missing = false; for (const auto& m : plain.gate.missing) if (has(m, "support path")) missing = true;
    h.check("D4_the_plain_plan_still_misses_the_support_path", plain.ok && !plain.gate.passed && missing, joined(plain.gate.missing)); }

  // ---- D1-D3: through the one planning path
  UnderstandingResult t = u; CompletionReport r;
  PlanOutcome o = service.planWithCompletion(t.validated, {}, {}, r, 1);
  const auto adm = nexa::application::admitConstruction(t.validated, o);
  const auto questions = nexa::application::openQuestions(t.validated, o, adm);
  std::string asked; for (const auto& q : questions) asked += q.ask + " | ";
  h.check("D1_the_home_is_built_and_admitted", o.ok && o.gate.passed && adm.accepted, joined(o.gate.missing) + " / " + joined(adm.reasons));
  h.check("D1_no_question_is_left_for_the_person", questions.empty(), asked);
  const nexa::knowledge::PhysicalRelation* taken = nullptr;
  for (const auto& rel : t.validated.graph.relationships) if (rel.from == level && rel.type == RelationType::RealizedBy) taken = &rel;
  h.check("D2_the_link_is_in_the_understanding_as_nexas_own_with_its_reason",
          taken && taken->provenance == Provenance::Derived && taken->source.rfind("worked out by NEXA", 0) == 0 && t.validated.graph.part(taken->to)
          && t.validated.graph.part(taken->to)->role == PartRole::StructuralElement, taken ? taken->source : "no link from the floor");
  const std::string account = nexa::application::assumptionsAccount(t.validated.graph, o.plan.assumed, nexa::application::builtSizesOf(o.plan));
  h.check("D3_the_account_says_what_the_floor_stands_on", taken && has(account, "stands on: the " + t.validated.graph.part(taken->to)->name), account);

  // ---- D5: a link that settles nothing is not kept - the builder's choices cannot give the home the door and windows the
  //      answer does not have (an assumed one does not count), so its choice for the floor is not taken. Until 2026-10-31
  //      the case was a foundation with its links taken away; the builder now raises the lowest storey on such a
  //      foundation, which settles it (D6).
  { UnderstandingResult v = u;
    auto& g = v.validated.graph;
    std::vector<std::string> openings; for (const auto& p : g.parts) if (p.role == PartRole::Opening) openings.push_back(p.id);
    auto isOpening = [&](const std::string& id) { return std::find(openings.begin(), openings.end(), id) != openings.end(); };
    g.relationships.erase(std::remove_if(g.relationships.begin(), g.relationships.end(), [&](const auto& x) { return isOpening(x.from) || isOpening(x.to); }), g.relationships.end());
    g.parts.erase(std::remove_if(g.parts.begin(), g.parts.end(), [&](const auto& p) { return isOpening(p.id); }), g.parts.end());
    const auto relationsBefore = g.relationships.size();
    CompletionReport r5; PlanOutcome o5 = service.planWithCompletion(v.validated, {}, {}, r5, 1);
    bool realisedByNexa = false; for (const auto& rel : v.validated.graph.relationships) if (rel.from == level && rel.type == RelationType::RealizedBy && rel.provenance == Provenance::Derived) realisedByNexa = true;
    h.check("D5_a_link_that_settles_nothing_is_not_kept", !openings.empty() && !o5.gate.passed && !realisedByNexa,
            std::to_string(openings.size()) + " openings taken away, relations " + std::to_string(relationsBefore) + " -> " + std::to_string(v.validated.graph.relationships.size()) + " / " + joined(o5.gate.missing)); }
  // ---- D6 (2026-10-31, the live run of the owner's exact example at 04:59): a foundation the answer left with no links
  //      carries the lowest storey by the builder's choice - what it already builds - and the account says so
  { UnderstandingResult kept = u;
    auto& g = kept.validated.graph;
    std::string foundation; for (const auto& rel : g.relationships) if (rel.type == RelationType::Supports && std::none_of(g.relationships.begin(), g.relationships.end(), [&](const auto& x) { return x.type == RelationType::Supports && x.to == rel.from; })) foundation = rel.from;
    g.relationships.erase(std::remove_if(g.relationships.begin(), g.relationships.end(), [&](const auto& x) { return x.from == foundation || x.to == foundation; }), g.relationships.end());
    CompletionReport r6; PlanOutcome o6 = service.planWithCompletion(kept.validated, {}, {}, r6, 1);
    bool carriedByNexa = false; for (const auto& rel : kept.validated.graph.relationships) if (rel.from == foundation && rel.type == RelationType::Supports && rel.provenance == Provenance::Derived) carriedByNexa = true;
    const std::string account6 = nexa::application::assumptionsAccount(kept.validated.graph, o6.plan.assumed, nexa::application::builtSizesOf(o6.plan));
    h.check("D6_a_foundation_that_carries_nothing_carries_the_lowest_storey_by_the_builders_choice_and_that_is_said",
            !foundation.empty() && o6.ok && o6.gate.passed && carriedByNexa && has(account6, "supports: the "), joined(o6.gate.missing) + " / " + account6.substr(0, 600)); }
  return h.finish(result);
}
