// What NEXA assumed, said after it builds (owner's process of 2026-10-22, plan
// docs/roadmap/NEXA-UNDERSTAND-ASSUME-BUILD-EXPLAIN-PLAN-2026-10-22.md step S3): NEXA does not ask first; it assumes
// what nobody said, builds, then says point-wise and short what it assumed and why, and any of it can be said otherwise.
// On the owner's own home frozen as the model answered it (qa/tests/fixtures/owner-20261021-chimney-windows) and on the
// stool (a thing that is not a building), through the one account the Studio and the CLI give
// (nexa::application::assumptionsAccount) and the one change path they run (nexa::revision):
//   A1  every value the provider chose that nobody said is carried as a complete layer: whose, which, what, why, basis
//   A2  the account is a few short points, and every assumption is in it
//   A3  only what stands is said: a model's estimate the build replaced is not called an assumption of the built thing
//   A4  a size the person states is theirs, and leaves the account
//   A5  every sentence the account offers, said, is made - or refused with its reason and nothing changed
//   A6  the account is generic: on the stool it says the stool's own estimates and no building word
//   A7  nothing assumed, nothing said
//
//   argv[1] result json      argv[2] the fixture folder qa/tests/fixtures/owner-20261021-chimney-windows
//   argv[3] the stool fixture qa/tests/fixtures/understanding/stool-four-legs-fixture.json
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/application/assumptions_account.hpp"
#include "nexa/application/construction_admission.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/creation/standard_providers.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/revision/change_by_diff.hpp"
#include "nexa/transactions/transaction_log.hpp"

using nexa::application::AssumedPoint;
using nexa::application::CompletionReport;
using nexa::application::NexaApplication;
using nexa::application::PlanOutcome;
using nexa::application::SemanticPlanner;
using nexa::application::UnderstandingResult;
using nexa::application::WorldPlanningService;
using nexa::application::amendUnderstanding;
using nexa::application::assumptionsAccount;
using nexa::application::assumptionsOf;
using nexa::application::builtSizesOf;

namespace {
bool has(const std::string& s, const std::string& what) { return s.find(what) != std::string::npos; }
std::string lower(std::string s) { for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; }
int points(const std::string& account) { int n = 0; for (std::size_t at = account.find("\n- "); at != std::string::npos; at = account.find("\n- ", at + 3)) ++n; return n; }
std::size_t longestPoint(const std::string& account) {
  std::size_t longest = 0, at = account.find("\n- ");
  while (at != std::string::npos) { const std::size_t next = account.find("\n- ", at + 3); longest = std::max(longest, (next == std::string::npos ? account.size() : next) - at - 3); at = next; }
  return longest;
}
struct RevisionSink final : nexa::revision::IRevisionWorld {
  nexa::world::World world{"assumptions"};
  nexa::transactions::TransactionLog log;
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override { return log.apply(world, cs, nullptr); }
  const nexa::world::World* view() const override { return &world; }
  bool undoGroup(const std::vector<std::uint64_t>& n) override { return log.undoGroup(world, n).has_value(); }
  bool redoGroup(const std::vector<std::uint64_t>& n) override { return log.redoGroup(world, n).has_value(); }
  bool canRedoGroup(const std::vector<std::uint64_t>& n) const override { return log.nextToRedo(n); }
  std::uint64_t newestTransaction() const override { return log.newest(); }
};
/** What the account claims about a part's size that is NOT true of what stands. The model's-estimate point is read
 *  back on its own - items "<part> 10 m long, 8 m wide" separated by "; " - and each size checked against the built
 *  size, against who set it, and against the understanding's estimate. Empty when every claim holds. */
std::string untrueEstimates(const std::string& account, const nexa::knowledge::PhysicalGraph& g, const nexa::application::BuiltSizes& built) {
  using nexa::knowledge::Provenance;
  std::string wrong;
  const std::string heading = "Sizes the model estimated, because nobody gave them: ";
  for (std::size_t from = account.find(heading); from != std::string::npos; from = account.find(heading, from + heading.size())) {
  std::size_t end = account.find("\n- ", from); if (end == std::string::npos) end = account.size();
  std::string point = account.substr(from + heading.size(), end - from - heading.size());
  if (const std::size_t stop = point.find(". To change it"); stop != std::string::npos) point = point.substr(0, stop);
  if (!point.empty() && point.back() == '.') point.pop_back();
  if (point.empty()) { wrong += "a point names no size | "; continue; }
  for (std::size_t at = 0; at < point.size();) {
    std::size_t semi = point.find("; ", at); if (semi == std::string::npos) semi = point.size();
    const std::string item = point.substr(at, semi - at);
    at = semi + 2;
    const nexa::knowledge::PhysicalPart* who = nullptr;
    for (const auto& p : g.parts) if (item.rfind(p.name + " ", 0) == 0 && (!who || p.name.size() > who->name.size())) who = &p;
    if (!who) { wrong += "no part: " + item + " | "; continue; }
    const std::string rest = item.substr(who->name.size() + 1);
    for (std::size_t q = 0; q < rest.size();) {
      std::size_t comma = rest.find(", ", q); if (comma == std::string::npos) comma = rest.size();
      const std::string phrase = rest.substr(q, comma - q);
      q = comma + 2;
      const double v = std::atof(phrase.c_str());
      const std::string key = has(phrase, " m long") ? "length" : has(phrase, " m wide") ? "width" : has(phrase, " m tall") ? "height" : has(phrase, " m thick") ? "thickness" : "";
      bool estimate = false;
      for (const auto& d : g.dimensions)
        if (d.part == who->id && !key.empty() && nexa::application::account_detail::builtKey(d.measure) == key && std::abs(d.si() - v) <= 0.01
            && (d.provenance == Provenance::Estimated || d.provenance == Provenance::ModelInferred)) estimate = true;
      const auto b = built.find(who->id);
      const bool stands = !key.empty() && b != built.end() && !b->second.set_by.count(key) && b->second.has(key) && std::abs(b->second.m.at(key) - v) <= 0.01;
      if (!estimate || !stands) wrong += who->name + " " + phrase + (stands ? " (not the model's estimate)" : " (not what stands)") + " | ";
    }
  }
  }
  return wrong;
}
}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "assumptions-account-result.json";
  if (argc < 4) { h.check("fixtures_given", false, "argv[2] the owner's home fixture folder, argv[3] the stool fixture"); return h.finish(result); }
  const std::filesystem::path dir = argv[2];
  WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
  const nexa::revision::Planner plan = [&](nexa::knowledge::ValidatedPhysicalGraph& g, int rev) { CompletionReport r; return service.planWithCompletion(g, {}, {}, r, rev); };
  NexaApplication app(nullptr);
  UnderstandingResult u; const bool loaded = app.load((dir / "understanding.json").string(), u);
  h.check("A0_the_owners_answer_loads", loaded);
  if (!loaded) return h.finish(result);
  PlanOutcome first = plan(u.validated, 1);   // completion writes what it adds into u, as the CLI's and the Studio's build do
  const bool admitted = nexa::application::admitConstruction(u.validated, first).accepted;
  h.check("A0_the_owners_home_is_built", first.ok && first.gate.passed && admitted, first.detail);
  if (!first.ok || !admitted) return h.finish(result);
  const auto built = builtSizesOf(first.plan);
  const std::string account = assumptionsAccount(u.validated.graph, first.plan.assumed, built);
  const std::vector<AssumedPoint> all = assumptionsOf(u.validated.graph, first.plan.assumed, built);
  std::printf("%s\n", account.c_str());

  // ---- A1: every layer the provider chose is complete
  { std::string incomplete; int n = 0;
    for (const auto& a : first.plan.assumed) {
      ++n;
      const std::string basis = a.value("basis", std::string());
      if (a.value("about_name", std::string()).empty() || a.value("what", std::string()).empty() || a.value("value", std::string()).empty() || a.value("why", std::string()).empty()
          || (basis != "sourced" && basis != "calculated" && basis != "convention") || (basis == "sourced" && a.value("source", std::string()).empty()))
        incomplete += a.dump() + " | ";
    }
    h.check("A1_every_value_the_provider_chose_is_a_complete_layer_whose_which_what_why_basis", n > 0 && incomplete.empty(), n == 0 ? "the plan carries no assumed layer" : incomplete); }

  // ---- A2: a few short points, and every assumption in them
  h.check("A2_the_account_is_a_few_short_points", !account.empty() && points(account) >= 2 && points(account) <= 5 && longestPoint(account) <= 600,
          std::to_string(points(account)) + " points, the longest " + std::to_string(longestPoint(account)) + " characters");
  { std::string missing;
    for (const auto& p : all) if (!has(account, p.about) || !has(account, p.value.substr(0, p.value.find(',')))) missing += p.about + " " + p.what + " | ";
    h.check("A2_every_assumption_is_in_the_account", !all.empty() && missing.empty(), missing); }
  h.check("A2_the_account_says_why_and_how_to_change", has(account, "because nobody said") && has(account, "To change it, say: "), account);

  // ---- A3: only what stands is said
  h.check("A3_every_size_the_account_calls_the_models_estimate_is_the_size_that_stands", untrueEstimates(account, u.validated.graph, built).empty(), untrueEstimates(account, u.validated.graph, built));
  { // an estimate the build did not use is not said: the frame's estimated height, if the plan built another, and an
    // estimate injected far outside what stands
    UnderstandingResult t = u;
    std::string frame;   // the first built part whose height another part sets
    for (const auto& p : t.validated.graph.parts)
      if (frame.empty() && built.count(p.id) && built.at(p.id).has("height") && built.at(p.id).set_by.count("height")) frame = p.id;
    bool injected = false;
    for (auto& d : t.validated.graph.dimensions)
      if (!frame.empty() && d.part == frame && d.measure == nexa::knowledge::Measure::Height) { d.value = 7.25; d.unit = nexa::knowledge::Unit::M; injected = true; }
    if (!frame.empty() && !injected) { nexa::knowledge::PhysicalDimension d; d.part = frame; d.measure = nexa::knowledge::Measure::Height; d.value = 7.25; d.unit = nexa::knowledge::Unit::M;
      d.provenance = nexa::knowledge::Provenance::Estimated; t.validated.graph.dimensions.push_back(d); injected = true; }
    const std::string a = assumptionsAccount(t.validated.graph, first.plan.assumed, built);
    h.check("A3_a_height_another_part_sets_is_not_called_the_models_estimate", injected && !has(a, "7.25 m tall"), frame.empty() ? "no part's height is set by another part" : a);
    // detection power: the same check reads an account that does claim it as untrue
    const std::string claimed = a + "\n- Sizes the model estimated, because nobody gave them: " + t.validated.graph.part(frame)->name + " 7.25 m tall.";
    h.control("A3_control_an_account_claiming_a_replaced_estimate_is_caught", injected && !untrueEstimates(claimed, t.validated.graph, built).empty()); }

  // ---- A4: a size the person states is theirs and leaves the account
  { std::string walls; for (const auto& p : u.validated.graph.parts) if (built.count(p.id) && built.at(p.id).shared.count("length") && built.at(p.id).shared.at("length").whole) walls = p.id;
    const auto* W = u.validated.graph.part(walls);
    UnderstandingResult t = u;
    const std::string sentence = W ? "make the " + W->name + " 12 m long" : std::string();
    const auto a = W ? amendUnderstanding(t.validated.graph, sentence, &built) : nexa::application::Amendment{};
    nexa::revision::revalidateAmended(t.validated);
    PlanOutcome o = plan(t.validated, 2);
    const std::string after = o.ok ? assumptionsAccount(t.validated.graph, o.plan.assumed, builtSizesOf(o.plan)) : std::string();
    h.check("A4_a_length_the_person_states_is_not_said_as_assumed",
            W && a.applied && o.ok && !has(after, W->name + " 12 m long") && !has(after, W->name + " 10 m long") && !has(lower(after), "floor plan"), W ? sentence + " -> " + after : "no whole part holds the floor plan's length"); }

  // ---- A5: every sentence the account offers, said, changes what is built (each from the home as first built)
  { int offered = 0, changed = 0; std::string notChanged;
    for (const auto& p : all) {
      if (p.change.empty()) continue;
      ++offered;
      RevisionSink w; nexa::creation::UserEdits none; nexa::creation::SynthesisState s0;
      { nexa::creation::Synthesiser synth(first.plan, w, none); synth.runAll(s0); }
      nexa::revision::Revisions revs; revs.start({"", u, first.plan, s0, {}, w.log.newest()});
      const std::uint64_t before = w.world.contentHash();
      UnderstandingResult t = u;
      const auto a = amendUnderstanding(t.validated.graph, p.change, &built);
      if (!a.applied) { notChanged += "\"" + p.change + "\" not read: " + a.problem + " | "; continue; }
      nexa::revision::revalidateAmended(t.validated);
      const auto change = nexa::revision::changeByDiff(p.change, t, 2, plan, revs, w, none);
      // the owner's process: made if possible, else refused with the reason and nothing changed - never read and lost
      const bool made = change.applied() && w.world.contentHash() != before;
      const bool refusedWithWhy = change.result == nexa::revision::ChangeOutcome::Result::Refused && w.world.contentHash() == before && !(change.refusal.empty() && change.message.empty());
      std::printf("A5 \"%s\" -> %s %s\n", p.change.c_str(), made ? "made" : refusedWithWhy ? "refused:" : "LOST:", made ? "" : (change.refusal.empty() ? change.message : change.refusal).c_str());
      if (!made && !refusedWithWhy) notChanged += "\"" + p.change + "\": " + change.message + " " + change.refusal + " | ";
      else if (made) ++changed;
    }
    h.check("A5_every_sentence_the_account_offers_is_made_or_refused_with_its_reason", offered >= 3 && notChanged.empty(), std::to_string(offered) + " offered; " + notChanged);
    h.check("A5_most_sentences_the_account_offers_are_made", offered > 0 && changed * 2 > offered, std::to_string(changed) + " of " + std::to_string(offered) + " made"); }

  // ---- A6: generic - the stool's own estimates, and no building word
  { NexaApplication stoolApp(nullptr); UnderstandingResult s; const bool ok = stoolApp.load(argv[3], s);
    CompletionReport r6; PlanOutcome o = ok ? service.planWithCompletion(s.validated, {}, {}, r6, 1) : PlanOutcome{};
    const std::string a = o.ok ? assumptionsAccount(s.validated.graph, o.plan.assumed, builtSizesOf(o.plan)) : std::string();
    std::string building;
    for (const char* word : {"floor", "storey", "roof", "wall", "window", "door", "stair"}) {
      bool inAName = false; for (const auto& p : s.validated.graph.parts) if (has(lower(p.name), word)) inAName = true;
      if (!inAName && has(lower(a), word)) building += std::string(word) + " ";
    }
    bool ownEstimate = false; for (const auto& p : s.validated.graph.parts) if (has(a, p.name + " ")) ownEstimate = true;
    h.check("A6_on_the_stool_the_account_says_the_stools_own_estimates_and_no_building_word", ok && o.ok && building.empty() && (a.empty() || ownEstimate)
            && untrueEstimates(a, s.validated.graph, builtSizesOf(o.plan)).empty(), (o.ok ? a : o.detail) + (building.empty() ? "" : " | building words: " + building)); }

  // ---- A7: nothing assumed, nothing said
  { nexa::knowledge::PhysicalGraph g; g.subject = "box";
    nexa::knowledge::PhysicalPart p; p.id = "box"; p.name = "box"; p.provenance = nexa::knowledge::Provenance::UserStated; g.parts.push_back(p);
    nexa::knowledge::PhysicalDimension d; d.part = "box"; d.measure = nexa::knowledge::Measure::Length; d.value = 1.0; d.provenance = nexa::knowledge::Provenance::UserStated; d.source = "the request"; g.dimensions.push_back(d);
    nexa::application::BuiltSizes b; b["box"].m["length"] = 1.0;
    h.check("A7_nothing_assumed_nothing_said", assumptionsAccount(g, nexa::foundation::Json::array(), b).empty()); }

  // ---- A8 (2026-10-29): a floor NEXA added because rooms stand on one is said, and no sentence offers to remove it - the
  //      rooms would bring it back; any other part NEXA added still offers "remove the ..."
  { nexa::knowledge::PhysicalGraph g; g.subject = "house";
    nexa::knowledge::PhysicalPart floor; floor.id = "ground_floor"; floor.name = "Ground Floor"; floor.role = nexa::knowledge::PartRole::Level;
    floor.provenance = nexa::knowledge::Provenance::Derived; floor.source = "worked out by NEXA: rooms stand on a floor"; floor.added_by_nexa = true; g.parts.push_back(floor);
    nexa::knowledge::PhysicalPart door; door.id = "door"; door.name = "Door"; door.role = nexa::knowledge::PartRole::Opening;
    door.provenance = nexa::knowledge::Provenance::Derived; door.source = "worked out by NEXA: people go in and out"; door.added_by_nexa = true; g.parts.push_back(door);
    const auto points = assumptionsOf(g, nexa::foundation::Json::array(), nexa::application::BuiltSizes{});
    std::string floorChange = "?", doorChange = "?";
    for (const auto& p : points) { if (p.about == "Ground Floor" && p.what == "added") floorChange = p.change; if (p.about == "Door" && p.what == "added") doorChange = p.change; }
    h.check("A8_an_added_floor_is_said_with_no_sentence_to_remove_it_and_an_added_door_keeps_its_sentence", floorChange.empty() && doorChange == "remove the Door",
            "floor: '" + floorChange + "' door: '" + doorChange + "'"); }
  return h.finish(result);
}
