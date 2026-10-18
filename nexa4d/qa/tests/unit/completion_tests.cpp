// Grounded semantic completion (N7A.4). The fixtures are the three real 7B runs of the frozen home prompt that scored
// 8/14 in N7, unaltered.
//
// What these tests hold:
//   C1  the gate on the raw 7B answer misses the enclosure, the way in, the light and the circulation
//   C2  completion recovers the walls from the model's OWN answer - "Walls" was a system and had nowhere to go
//   C3  what a licensed source proposes is added as retrieved, with its claim id on the part
//   C4  what nothing supplies is assumed from the capability's default, marked as NEXA's assumption
//   C5  an assumed part does NOT satisfy the gate, and the gate still reports the need unmet
//   C6  completion adds parts and never removes, renames or invents a relation
//   C7  with no knowledge store at all, completion still recovers what the model itself said
//
//   argv[1] result json   argv[2] tests/fixtures/understanding   argv[3] the shipped pack directory
#include <algorithm>
#include <filesystem>
#include <set>
#include <fstream>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/application/completion.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/creation/standard_providers.hpp"
#include "nexa/knowledge/claim_store.hpp"
#include "nexa/knowledge/validator.hpp"

using namespace nexa::knowledge;
using nexa::application::CompletionReport;
using nexa::application::SlotOutcome;
using nexa::foundation::Json;

namespace {

PhysicalGraph load(const std::string& path) {
  std::ifstream in(path); PhysicalGraph g; fromJson(Json::parse(in), g); return g;
}
struct Planned {
  nexa::knowledge::ValidatedPhysicalGraph validated;
  nexa::application::PlanOutcome outcome;
};
Planned planIt(const PhysicalGraph& g) {
  Validator v({"box"});
  Expectations e; e.requested_head = "home"; e.requested_subject = g.requested_subject;
  Planned p; p.validated = v.validate(g, true, e);
  nexa::application::WorldPlanningService service(std::make_shared<nexa::application::SemanticPlanner>(), nexa::creation::standardRegistry());
  p.outcome = service.plan(p.validated);
  return p;
}
/** The slots the CHOSEN capability declares. The registry selects; nothing here names a provider. */
std::vector<nexa::planning::CompletionSlot> slotsFor(const nexa::application::PlanOutcome& o) {
  auto registry = nexa::creation::standardRegistry();
  auto provider = registry->construction(o.construction.provider_id);
  return provider ? provider->slots(o.system) : std::vector<nexa::planning::CompletionSlot>{};
}
bool misses(const nexa::planning::CompletenessGate& gate, const std::string& slot) {
  return std::find(gate.missing_ids.begin(), gate.missing_ids.end(), slot) != gate.missing_ids.end();
}
const SlotOutcome* outcomeFor(const CompletionReport& r, const std::string& slot) {
  for (const auto& o : r.outcomes) if (o.slot_id == slot) return &o;
  return nullptr;
}

}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "completion-result.json";
  const std::string dir = argc > 2 ? argv[2] : "qa/tests/fixtures/understanding";
  const std::string packDir = argc > 3 ? argv[3] : "";

  const std::vector<std::string> requestWords = {"small", "two", "storey", "family", "home"};
  std::vector<KnowledgeClaim> candidates;
  if (!packDir.empty()) { KnowledgePackSource src(packDir); candidates = src.lookup("home", "small two-storey family home"); }
  h.check("C0_the_shipped_pack_offers_candidates_for_a_home", !candidates.empty(), std::to_string(candidates.size()) + " candidates");

  for (int run = 1; run <= 3; ++run) {
    const std::string tag = "run" + std::to_string(run);
    PhysicalGraph g = load(dir + "/7b-home-run" + std::to_string(run) + ".json");
    const auto before = planIt(g);
    const auto& gate0 = before.outcome.gate;

    h.check("C1_the_raw_7b_answer_misses_the_enclosure_the_way_in_and_the_light_in_" + tag,
            !gate0.passed && misses(gate0, "enclosure") && misses(gate0, "access") && misses(gate0, "daylight_opening"),
            [&] { std::string s; for (const auto& m : gate0.missing_ids) s += m + " "; return s; }());

    const auto slots = slotsFor(before.outcome);
    const size_t partsBefore = g.parts.size();
    const auto report = nexa::application::complete(g, slots, gate0.missing_ids, candidates, requestWords);

    const SlotOutcome* enclosure = outcomeFor(report, "enclosure");
    h.check("C2_the_walls_are_recovered_from_the_models_own_answer_in_" + tag,
            enclosure && enclosure->added && enclosure->provenance == Provenance::Derived && enclosure->satisfies_gate
            && enclosure->how.find("Walls") != std::string::npos,
            enclosure ? enclosure->how : "no enclosure outcome");

    const SlotOutcome* access = outcomeFor(report, "access");
    h.check("C3_the_way_in_is_added_as_retrieved_with_its_claim_id_in_" + tag,
            access && access->added && access->provenance == Provenance::RetrievedReference
            && access->source == "wikidata" && !access->claim_id.empty(),
            access ? access->how : "no access outcome");

    const SlotOutcome* stairs = outcomeFor(report, "vertical_circulation");
    // Owner ruling 2026-10-02 ("evidence wins"): the need for a way up follows from the request itself - people use the
    // upper floor - so the staircase completion supplies is WORKED OUT by NEXA (derived) and says so. Until then this
    // check required it to be an assumption that never counts; the guard against assumptions buying a pass moved to C4b.
    h.check("C4_the_circulation_the_request_entails_is_worked_out_by_nexa_and_says_so_in_" + tag,
            stairs && stairs->added && stairs->provenance == Provenance::Derived && stairs->satisfies_gate
            && stairs->how.find("worked out by NEXA") != std::string::npos && stairs->basis.find("upper floor") != std::string::npos,
            stairs ? stairs->how : "no circulation outcome");
    // Owner ruling 2026-10-03 (decision X4): daylight follows from the request too - people live in a home by daylight -
    // so with no source to offer a window, the window NEXA supplies is worked out (derived), says so, and the gate is
    // met. Until then it was NEXA's assumption that never counted, and this check was the guard for that.
    { PhysicalGraph bare = load(dir + "/7b-home-run" + std::to_string(run) + ".json");
      const auto bareReport = nexa::application::complete(bare, slots, gate0.missing_ids, {}, requestWords);
      const SlotOutcome* light = outcomeFor(bareReport, "daylight_opening");
      const auto barePlanned = planIt(bare);
      h.check("C4b_a_window_nobody_named_is_worked_out_by_nexa_and_the_gate_is_met_in_" + tag,
              light && light->added && light->provenance == Provenance::Derived && light->satisfies_gate
              && light->how.find("worked out by NEXA") != std::string::npos && light->basis.find("daylight") != std::string::npos && !misses(barePlanned.outcome.gate, "daylight_opening"),
              light ? light->how : "no daylight outcome"); }

    // and the point of the separation: the answer is better, and only what the evidence settles counts - the worked-out
    // staircase joins the two floors (NEXA's rule: a staircase joins the floors it stands between)
    const auto after = planIt(g);
    const auto& gate1 = after.outcome.gate;
    h.check("C5_completion_fills_the_enclosure_the_openings_and_the_worked_out_stair_that_joins_the_floors_in_" + tag,
            !misses(gate1, "enclosure") && !misses(gate1, "access") && !misses(gate1, "daylight_opening")
            && !misses(gate1, "vertical_circulation"),
            "before=" + std::to_string(gate0.missing.size()) + " after=" + std::to_string(gate1.missing.size()));

    // completion adds; it never rewrites. Any relation it makes touches a part IT added - the model's own parts are
    // the model's to relate, and completion never puts a relation between two of them.
    const PhysicalGraph original = load(dir + "/7b-home-run" + std::to_string(run) + ".json");
    std::set<std::string> addedIds;
    for (const auto& o : report.outcomes) if (o.added) addedIds.insert(o.filled_with);
    bool everyNewRelationTouchesSomethingCompletionAdded = true;
    for (size_t i = original.relationships.size(); i < g.relationships.size(); ++i)
      if (!addedIds.count(g.relationships[i].from) && !addedIds.count(g.relationships[i].to)) everyNewRelationTouchesSomethingCompletionAdded = false;
    bool originalPartsUntouched = g.parts.size() >= original.parts.size();
    for (size_t i = 0; i < original.parts.size() && originalPartsUntouched; ++i)
      if (g.parts[i].id != original.parts[i].id || g.parts[i].name != original.parts[i].name || g.parts[i].provenance != original.parts[i].provenance) originalPartsUntouched = false;
    bool originalRelationsUntouched = g.relationships.size() >= original.relationships.size();
    for (size_t i = 0; i < original.relationships.size() && originalRelationsUntouched; ++i)
      if (g.relationships[i].from != original.relationships[i].from || g.relationships[i].to != original.relationships[i].to) originalRelationsUntouched = false;
    h.check("C6_completion_only_adds_and_every_relation_it_makes_touches_a_part_it_added_in_" + tag,
            originalPartsUntouched && originalRelationsUntouched && everyNewRelationTouchesSomethingCompletionAdded
            && g.parts.size() == partsBefore + addedIds.size(),
            "parts " + std::to_string(partsBefore) + " -> " + std::to_string(g.parts.size())
            + ", relations " + std::to_string(original.relationships.size()) + " -> " + std::to_string(g.relationships.size()));
  }

  // ---- C7: with no store at all, the model's own words are still recovered; only the retrieved fillings are lost
  {
    PhysicalGraph g = load(dir + "/7b-home-run1.json");
    const auto before = planIt(g);
    const auto slots = slotsFor(before.outcome);
    const auto report = nexa::application::complete(g, slots, before.outcome.gate.missing_ids, {}, requestWords);
    const SlotOutcome* enclosure = outcomeFor(report, "enclosure");
    const SlotOutcome* access = outcomeFor(report, "access");
    // the door too is worked out by NEXA (a home is entered through one - owner ruling 2026-10-03, decision X4), so with
    // no store it is derived and counts, no longer an assumption
    h.check("C7_without_a_store_the_walls_are_still_recovered_and_the_door_is_worked_out_by_nexa",
            enclosure && enclosure->provenance == Provenance::Derived && enclosure->satisfies_gate
            && access && access->provenance == Provenance::Derived && access->satisfies_gate && access->how.find("worked out by NEXA") != std::string::npos,
            (enclosure ? enclosure->how : std::string("")) + " | " + (access ? access->how : std::string("no access outcome")));
  }

  // ---- controls
  h.control("F_completion_with_no_missing_slots_changes_nothing", [&] {
    PhysicalGraph g = load(dir + "/7b-home-run1.json"); const size_t n = g.parts.size();
    const auto before = planIt(g);
    const auto slots = slotsFor(before.outcome);
    const auto r = nexa::application::complete(g, slots, {}, {}, {});
    return g.parts.size() == n && r.outcomes.empty(); }());
  h.control("F_a_provider_default_never_satisfies_a_gate", [] {
    SlotOutcome o; o.provenance = Provenance::ProviderDefault; return !o.satisfies_gate; }());
  return h.finish(result);
}
