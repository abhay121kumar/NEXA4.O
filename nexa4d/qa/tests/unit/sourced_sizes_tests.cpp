// What stands, held against what the documents NEXA read say (owner's process of 2026-10-22, plan
// docs/roadmap/NEXA-UNDERSTAND-ASSUME-BUILD-EXPLAIN-PLAN-2026-10-22.md step S4), through the one planning path the
// Studio and the CLI run (WorldPlanningService::planWithCompletion with the requirements pack's size rules):
//   R1  on the owner's home, with the pack NEXA's model read: the foundation's thickness meets the regulation's minimum
//       and is said with its document and page; the wall rules for other cases (three storeys, under 3.5 m, over 9 m)
//       are not used; nothing that stands changes
//   R2  a size nobody stated that breaks a rule is set to the rule's number, built so, and said with where it came from
//   R3  a size the person stated is kept, and said beside the rule it breaks
//   R4  a rule is used only for the case it is for (storeys), and the walls are built as thick as it sets
//   R5  a rule reaches a part by the part's own name only
//   R6  several rules on one measure: the strictest decides; rules that cannot all hold change nothing
//   R7  with no rules, planning is exactly as before
//   R8  where the requirements pack is found: named, switched off, shipped
//
//   argv[1] result json   argv[2] the owner's home folder (qa/tests/fixtures/owner-20261021-chimney-windows)
//   argv[3] the frozen requirements pack (qa/tests/fixtures/knowledge/requirements-from-documents-v1.json)
#include <cmath>
#include <filesystem>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/application/assumptions_account.hpp"
#include "nexa/application/construction_admission.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/application/sourced_sizes.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/creation/standard_providers.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/knowledge/pack_location.hpp"
#include "nexa/revision/change_by_diff.hpp"
#include "nexa/transactions/transaction_log.hpp"

using nexa::application::CompletionReport;
using nexa::application::NexaApplication;
using nexa::application::PlanOutcome;
using nexa::application::SemanticPlanner;
using nexa::application::SourcedCheck;
using nexa::application::UnderstandingResult;
using nexa::application::WorldPlanningService;
using nexa::application::builtSizesOf;
using nexa::knowledge::NormalizedClaim;

namespace {
bool has(const std::string& s, const std::string& w) { return s.find(w) != std::string::npos; }
NormalizedClaim rule(const std::string& subject, const std::string& measure, const std::string& bound, double si, std::vector<std::string> when = {}) {
  NormalizedClaim c;
  c.claim_id = "test/" + subject + "/" + measure + "/" + bound + "/" + std::to_string(si);
  c.subject = subject; c.part_a = subject; c.predicate = "has_dimension"; c.object = measure;
  c.value = nexa::foundation::Json{{"measure", measure}, {"si", si}, {"unit", "m"}, {"bound", bound}};
  c.claim_class = nexa::knowledge::ClaimClass::NormativeRequirement; c.basis = "Test rule book, page 1";
  c.source = "test"; c.source_url = "file:///test#page=1"; c.applicability = std::move(when); c.confidence = 0.6;
  c.known_limitations = {"jurisdiction: England"};   // a rule book for one place, as every document's own notes say (checkpoint E)
  return c;
}
const nexa::knowledge::PhysicalDimension* dim(const nexa::knowledge::PhysicalGraph& g, const std::string& part, nexa::knowledge::Measure m) {
  for (const auto& d : g.dimensions) if (d.part == part && d.measure == m) return &d;
  return nullptr;
}
std::string idNamed(const nexa::knowledge::PhysicalGraph& g, const std::string& name) { for (const auto& p : g.parts) if (p.name == name) return p.id; return {}; }
double builtOf(const PlanOutcome& o, const std::string& id, const char* key) { const auto b = builtSizesOf(o.plan); const auto it = b.find(id); return it != b.end() && it->second.has(key) ? it->second.m.at(key) : -1.0; }
std::string layers(const PlanOutcome& o) { std::string s; for (const auto& a : o.plan.assumed) if (a.value("basis", std::string()) == "sourced" || a.value("basis", std::string()) == "checked") s += a.dump() + " | "; return s; }
struct Sink final : nexa::creation::IWorldSink {
  nexa::world::World world{"sourced"};
  nexa::transactions::TransactionLog log;
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override { return log.apply(world, cs, nullptr); }
  const nexa::world::World* view() const override { return &world; }
};
std::uint64_t worldHash(const nexa::planning::CreationPlan& plan) {
  Sink s; nexa::creation::UserEdits none; nexa::creation::SynthesisState st;
  nexa::creation::Synthesiser synth(plan, s, none); synth.runAll(st);
  return s.world.contentHash();
}
}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "sourced-sizes-result.json";
  if (argc < 4) { h.check("fixtures_given", false, "argv[2] the owner's home folder, argv[3] the frozen requirements pack"); return h.finish(result); }
  const std::filesystem::path dir = argv[2];
  NexaApplication app(nullptr);
  UnderstandingResult home; const bool loaded = app.load((dir / "understanding.json").string(), home);
  h.check("R0_the_owners_answer_loads", loaded);
  if (!loaded) return h.finish(result);
  // R1 to R6 test how a rule sizes and checks what stands, where it is the rule (checkpoint E, 2026-10-30: a document's rules
  // apply only where they are the law - the pack's Approved Documents are for use in England); R9 to R11 test where it is not
  const UnderstandingResult unplaced = home;
  home.validated.graph.brief.place.name = "England"; home.validated.graph.brief.place.in = "United Kingdom";
  auto service = [](std::vector<NormalizedClaim> rules) {
    auto s = std::make_unique<WorldPlanningService>(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
    s->useSizeRules(std::move(rules));
    return s;
  };
  auto planned = [](WorldPlanningService& s, UnderstandingResult& u) { CompletionReport r; return s.planWithCompletion(u.validated, {}, {}, r, 1); };
  const nexa::knowledge::LocalClaimStore pack(argv[3]);
  const auto rules = nexa::application::sizeRules(pack);
  h.check("R0_the_frozen_pack_loads_with_size_rules", pack.available() && !rules.empty(), pack.problems().empty() ? "no size rule" : pack.problems().front());

  // ---- R7: no rules, planning as before
  UnderstandingResult plain = home; auto none = service({});
  const PlanOutcome before = planned(*none, plain);
  h.check("R0_the_owners_home_is_built", before.ok && before.gate.passed, before.detail);
  if (!before.ok) return h.finish(result);
  { UnderstandingResult again = home; WorldPlanningService direct(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
    CompletionReport r; const PlanOutcome o = direct.planAndComplete(again.validated, {}, {}, r, 1);
    h.check("R7_with_no_rules_planning_is_exactly_as_before", o.ok && worldHash(o.plan) == worldHash(before.plan) && layers(before).empty()); }
  const std::string foundation = idNamed(home.validated.graph, "Foundation"), walls = idNamed(home.validated.graph, "Walls");

  // ---- R1: the owner's home with the pack NEXA's model read
  { UnderstandingResult u = home; auto s = service(rules);
    const PlanOutcome o = planned(*s, u);
    std::string met, other;
    for (const auto& a : o.plan.assumed) {
      if (a.value("about", std::string()) == foundation && a.value("basis", std::string()) == "checked" && has(a.value("why", std::string()), "meets at least 0.15 m")
          && has(a.value("why", std::string()), "page 38")) met = a.dump();
      const std::string basis = a.value("basis", std::string());
      if (a.value("about", std::string()) == walls && (basis == "sourced" || basis == "checked")) other += a.dump() + " | ";
    }
    h.check("R1_the_foundations_thickness_is_checked_and_meets_the_regulations_minimum_with_its_page", o.ok && !met.empty() && std::abs(builtOf(o, foundation, "thickness") - 0.5) < 1e-6, layers(o));
    h.check("R1_wall_rules_for_other_cases_are_not_used_and_not_said", o.ok && other.empty() && std::abs(builtOf(o, walls, "thickness") - 0.25) < 1e-6, other);
    h.check("R1_nothing_that_stands_changes", o.ok && worldHash(o.plan) == worldHash(before.plan));
    nexa::application::BuiltSizes b = builtSizesOf(o.plan);
    const std::string account = nexa::application::assumptionsAccount(u.validated.graph, o.plan.assumed, b);
    h.check("R1_the_account_says_it_was_checked_against_the_documents", has(account, "\n- Checked against the documents NEXA read: ") && has(account, "Foundation thickness: 0.5 m (meets at least 0.15 m"), account); }

  // ---- R2: an estimate that breaks the rule is set to it, built so, and said. The model's 0.5 m is made 0.12 m; the
  //      foundation's thickness is read from its height, so the rule is written to that measure
  { UnderstandingResult u = home;
    for (auto& d : u.validated.graph.dimensions) if (d.part == foundation && d.measure == nexa::knowledge::Measure::Height) { d.value = 0.12; d.unit = nexa::knowledge::Unit::M; }
    auto s = service(rules);
    PlanOutcome o = planned(*s, u);   // admission below takes it as one it may complete
    const auto* t = dim(u.validated.graph, foundation, nexa::knowledge::Measure::Height);
    h.check("R2_a_thickness_nobody_stated_below_the_minimum_is_built_at_the_minimum", o.ok && std::abs(builtOf(o, foundation, "thickness") - 0.15) < 1e-6, std::to_string(builtOf(o, foundation, "thickness")));
    h.check("R2_the_understanding_holds_it_as_the_documents_with_document_and_page",
            t && std::abs(t->si() - 0.15) < 1e-9 && t->provenance == nexa::knowledge::Provenance::RetrievedReference && has(t->source, "Approved Document A") && has(t->source, "page 38"), t ? t->source : "no height");
    const std::string account = nexa::application::assumptionsAccount(u.validated.graph, o.plan.assumed, builtSizesOf(o.plan));
    h.check("R2_the_account_says_it_was_set_by_the_documents_and_what_it_was",
            has(account, "\n- Set by the documents NEXA read: ") && has(account, "Foundation thickness: 0.15 m") && has(account, "it was 0.12 m, so NEXA made it 0.15 m"), account);
    h.check("R2_and_the_home_is_still_admitted", o.ok && o.gate.passed && nexa::application::admitConstruction(u.validated, o).accepted); }

  // ---- R3: the person's size is kept and said beside the rule
  { UnderstandingResult u = home; auto s = service(rules);
    const PlanOutcome first = planned(*s, u);
    const nexa::application::BuiltSizes b = builtSizesOf(first.plan);
    const auto a = nexa::application::amendUnderstanding(u.validated.graph, "make the Foundation 0.1 m thick", &b);
    nexa::revision::revalidateAmended(u.validated);
    const PlanOutcome o = planned(*s, u);
    std::string said; for (const auto& x : o.plan.assumed) if (x.value("about", std::string()) == foundation && has(x.value("why", std::string()), "you said it")) said = x.dump();
    h.check("R3_a_thickness_the_person_states_below_the_minimum_is_built_as_they_said", a.applied && o.ok && std::abs(builtOf(o, foundation, "thickness") - 0.1) < 1e-6, a.problem + " " + std::to_string(builtOf(o, foundation, "thickness")));
    h.check("R3_and_said_beside_the_rule_it_breaks", !said.empty(), layers(o)); }

  // ---- R4: a rule for its case only; the walls built as thick as it sets
  { UnderstandingResult u3 = home; auto s3 = service({rule("walls", "thickness", "at least", 0.4, {"storeys == 3"})});
    const PlanOutcome o3 = planned(*s3, u3);
    UnderstandingResult u2 = home; auto s2 = service({rule("walls", "thickness", "at least", 0.4, {"storeys == 2"})});
    const PlanOutcome o2 = planned(*s2, u2);
    double run = -1.0;
    for (const auto& e : o2.plan.entities) {   // a run: its own box, or the container of a run with openings
      if (e.parent_key != walls) continue;
      if (e.components.contains("geometry")) { run = e.components.at("geometry").value("y", -1.0); break; }
      if (e.components.contains("bounding")) { run = e.components.at("bounding").value("y", -1.0); break; }
    }
    h.check("R4_a_rule_for_three_storeys_is_not_used_on_two", o3.ok && std::abs(builtOf(o3, walls, "thickness") - 0.25) < 1e-6 && worldHash(o3.plan) == worldHash(before.plan));
    h.check("R4_a_rule_for_two_storeys_builds_the_walls_as_thick_as_it_sets", o2.ok && std::abs(builtOf(o2, walls, "thickness") - 0.4) < 1e-6 && std::abs(run - 0.4) < 1e-6,
            std::to_string(builtOf(o2, walls, "thickness")) + " / run " + std::to_string(run)); }

  // ---- R5: by the part's own name only
  { const auto b = builtSizesOf(before.plan);
    const auto checks = nexa::application::checkAgainstSources(plain.validated.graph, b, {rule("foundations", "thickness", "at least", 0.1), rule("footing", "thickness", "at least", 0.1)});
    int reached = 0, other = 0; for (const auto& c : checks) (c.part_id == foundation ? reached : other)++;
    h.check("R5_a_rule_reaches_a_part_by_its_own_name_a_plural_too_and_no_other_word", reached == 1 && other == 0, std::to_string(reached) + " reached, " + std::to_string(other) + " other"); }

  // ---- R6: the strictest decides; rules that cannot all hold change nothing
  { UnderstandingResult u = home;
    for (auto& d : u.validated.graph.dimensions) if (d.part == foundation && d.measure == nexa::knowledge::Measure::Height) { d.value = 0.12; d.unit = nexa::knowledge::Unit::M; }
    auto s = service({rule("foundation", "thickness", "at least", 0.2), rule("foundation", "thickness", "at least", 0.3)});
    const PlanOutcome o = planned(*s, u);
    h.check("R6_two_minimums_the_larger_decides", o.ok && std::abs(builtOf(o, foundation, "thickness") - 0.3) < 1e-6, std::to_string(builtOf(o, foundation, "thickness")));
    UnderstandingResult v = home;
    for (auto& d : v.validated.graph.dimensions) if (d.part == foundation && d.measure == nexa::knowledge::Measure::Height) { d.value = 0.12; d.unit = nexa::knowledge::Unit::M; }
    auto c = service({rule("foundation", "thickness", "at least", 0.4), rule("foundation", "thickness", "at most", 0.3)});
    const PlanOutcome q = planned(*c, v);
    h.check("R6_rules_that_cannot_both_hold_change_nothing_and_say_so", q.ok && std::abs(builtOf(q, foundation, "thickness") - 0.12) < 1e-6 && has(layers(q), "cannot all hold at once"), layers(q)); }

  // ---- R8: where the requirements pack is found
  { const auto off = nexa::knowledge::chooseRequirementsPack("none", {std::filesystem::current_path()});
    const auto named = nexa::knowledge::chooseRequirementsPack(argv[3], {});
    const auto lost = nexa::knowledge::chooseRequirementsPack(nullptr, {std::filesystem::path(argv[3]).parent_path()});
    h.check("R8_switched_off_named_and_not_found_are_told_apart",
            off.basis == nexa::knowledge::PackChoice::Basis::SwitchedOff && named.basis == nexa::knowledge::PackChoice::Basis::Named && named.path == argv[3]
            && (lost.basis == nexa::knowledge::PackChoice::Basis::NotFound || lost.basis == nexa::knowledge::PackChoice::Basis::Shipped)
            && has(nexa::knowledge::describeRequirementsChoice(off, nullptr, 0), "no size is checked")); }

  // ---- R9 to R11 (checkpoint E, 2026-10-30): a rule sizes and checks nothing where it is not the rule. The frozen home's
  //      foundation estimate (0.5 m) made 0.12 m, against a rule of at least 0.15 m: set by it in England (R2), and at no
  //      place, at a place of another country, or by a model for rules only, left as it stands and said as not the rule there
  { auto s = service({rule("foundation", "thickness", "at least", 0.15)});
    auto lowered = [&](UnderstandingResult u) {
      for (auto& d : u.validated.graph.dimensions) if (d.part == foundation && d.measure == nexa::knowledge::Measure::Height) { d.value = 0.12; d.unit = nexa::knowledge::Unit::M; }
      return u;
    };
    UnderstandingResult nowhere = lowered(unplaced);
    const PlanOutcome o = planned(*s, nowhere);
    const auto why = nexa::application::checkAgainstSources(nowhere.validated.graph, builtSizesOf(o.plan), {rule("foundation", "thickness", "at least", 0.15)});
    h.check("R9_with_no_place_said_no_rule_sizes_or_checks_anything_and_why_is_kept",
            o.ok && std::abs(builtOf(o, foundation, "thickness") - 0.12) < 1e-6 && layers(o).empty() && !why.empty()
                && why.front().state == SourcedCheck::State::NotForThisPlace && has(why.front().note, "where it is built is not known"),
            why.empty() ? layers(o) : why.front().note);
    UnderstandingResult odisha = lowered(unplaced);
    odisha.validated.graph.brief.place.name = "Odisha"; odisha.validated.graph.brief.place.in = "India";
    const PlanOutcome p = planned(*s, odisha);
    const auto whyThere = nexa::application::checkAgainstSources(odisha.validated.graph, builtSizesOf(p.plan), {rule("foundation", "thickness", "at least", 0.15)});
    h.check("R10_a_rule_of_england_sizes_nothing_in_odisha_and_says_whose_rule_it_is",
            p.ok && std::abs(builtOf(p, foundation, "thickness") - 0.12) < 1e-6 && layers(p).empty() && !whyThere.empty()
                && whyThere.front().state == SourcedCheck::State::NotForThisPlace && has(whyThere.front().note, "a rule of England, not of Odisha"),
            whyThere.empty() ? layers(p) : whyThere.front().note);
    NormalizedClaim modelRule = rule("foundation", "thickness", "at least", 0.15); modelRule.known_limitations = {"jurisdiction: India (a model for state bye-laws)"};
    auto m = service({modelRule});
    UnderstandingResult modelled = lowered(unplaced);
    modelled.validated.graph.brief.place.name = "Odisha"; modelled.validated.graph.brief.place.in = "India";
    const PlanOutcome q = planned(*m, modelled);
    const auto whyModel = nexa::application::checkAgainstSources(modelled.validated.graph, builtSizesOf(q.plan), {modelRule});
    h.check("R11_a_model_for_rules_is_reference_only_and_sizes_nothing_even_in_its_own_country",
            q.ok && std::abs(builtOf(q, foundation, "thickness") - 0.12) < 1e-6 && !whyModel.empty() && whyModel.front().state == SourcedCheck::State::NotForThisPlace
                && has(whyModel.front().note, "reference only"),
            whyModel.empty() ? layers(q) : whyModel.front().note);
    // the same rule in England sets it (R2's mechanism, where it is the rule): the place, and nothing else, held it back above
    UnderstandingResult england = lowered(home);
    const PlanOutcome inEngland = planned(*s, england);
    h.check("R9b_the_same_rule_in_england_sets_it_so_the_place_is_what_held_it_back", std::abs(builtOf(inEngland, foundation, "thickness") - 0.15) < 1e-6,
            std::to_string(builtOf(inEngland, foundation, "thickness")));
  }
  return h.finish(result);
}
