// The owner's run of 2026-10-23 00:11 ("make 2 floor house", then "make roof flat"), frozen as the model answered it
// (qa/tests/fixtures/owner-20261023-two-floor-house; the Roof's shape put back to the model's "box", which "make roof
// flat" had made "plate"). The model's Ceiling carries the Roof, so the builder lays it on the roof. After "make roof
// flat" the deck was flat, but the Ceiling kept two slopes at the old pitch, and the house still looked pitched; "make
// roof flat" again said "Nothing that is built changed". Through the one planning path, built into a world:
//   F1  as first built, what is laid on the pitched roof follows its two slopes (as before)
//   F2  "make roof flat" is applied and the home is admitted
//   F3  then nothing of the house stands higher than the flat roof and what lies on it
//   F4  what lies on the roof is one flat plate on the deck, not through it
//   F5  the change names every part it rebuilt - the Ceiling too - and ends "Nothing else."
//   F6  members under the roof (the answer with rafters added) slope under a pitched roof and lie flat under the deck
//
//   argv[1] result json      argv[2] the fixture folder qa/tests/fixtures/owner-20261023-two-floor-house
#include <algorithm>
#include <filesystem>
#include <string>

#include "../support/harness.hpp"
#include "nexa/application/construction_admission.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/creation/change_impact.hpp"
#include "nexa/creation/plan_diff.hpp"
#include "nexa/creation/standard_providers.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/transactions/transaction_log.hpp"
#include "nexa/world/geometry_query.hpp"
#include "nexa/world/origin.hpp"

using nexa::application::CompletionReport;
using nexa::application::NexaApplication;
using nexa::application::PlanOutcome;
using nexa::application::SemanticPlanner;
using nexa::application::UnderstandingResult;
using nexa::application::WorldPlanningService;
using nexa::foundation::Aabb;
using nexa::knowledge::PartRole;
using nexa::knowledge::Provenance;

namespace {

struct LogSink final : nexa::creation::IWorldSink {
  nexa::world::World world{"roof-shape-proof"};
  nexa::transactions::TransactionLog log;
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override { return log.apply(world, cs); }
};

nexa::world::World Build(const nexa::planning::CreationPlan& plan, std::string& why) {
  LogSink sink; nexa::creation::UserEdits none; nexa::creation::SynthesisState state; nexa::creation::Synthesiser synth(plan, sink, none);
  for (const auto& o : synth.runAll(state)) if (!o.ok) { why = o.detail; break; }
  return sink.world;
}

// the solid pieces of one understood part, as built
std::vector<Aabb> PiecesOf(const nexa::world::World& w, const std::string& part) {
  std::vector<Aabb> out;
  for (const auto& [id, e] : w.entities()) {
    const auto o = nexa::world::originOf(w, id); if (!o || o->semantic_entity_id != part) continue;
    const Aabb b = nexa::world::ownBounds(w, id); if (!b.empty()) out.push_back(b);
  }
  return out;
}
double Highest(const nexa::world::World& w) {
  double z = -1e9; for (const auto& [id, e] : w.entities()) { const Aabb b = nexa::world::ownBounds(w, id); if (!b.empty()) z = std::max(z, b.max.z); } return z;
}
double Top(const std::vector<Aabb>& v) { double z = -1e9; for (const auto& b : v) z = std::max(z, b.max.z); return z; }
double Bottom(const std::vector<Aabb>& v) { double z = 1e9; for (const auto& b : v) z = std::min(z, b.min.z); return z; }
bool AllTallerThan(const std::vector<Aabb>& v, double t) { return !v.empty() && std::all_of(v.begin(), v.end(), [&](const Aabb& b) { return b.max.z - b.min.z > t; }); }
bool AllNoTallerThan(const std::vector<Aabb>& v, double t) { return !v.empty() && std::all_of(v.begin(), v.end(), [&](const Aabb& b) { return b.max.z - b.min.z <= t; }); }
std::string Joined(const std::vector<std::string>& v) { std::string s; for (const auto& x : v) s += (s.empty() ? "" : " | ") + x; return s; }

}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "roof-shape-result.json";
  if (argc < 3) { h.check("fixture_folder_given", false, "argv[2] must be qa/tests/fixtures/owner-20261023-two-floor-house"); return h.finish(result); }
  WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
  NexaApplication app(nullptr);
  UnderstandingResult u; const bool loaded = app.load((std::filesystem::path(argv[2]) / "understanding.json").string(), u);
  h.check("F0_the_owners_answer_loads", loaded);
  if (!loaded) return h.finish(result);
  const std::string roof = "roof_2", ceiling = "ceiling";   // the fixture's Roof, and the Ceiling the model said carries it
  h.check("F0_the_ceiling_carries_the_roof_in_the_answer", std::any_of(u.validated.graph.relationships.begin(), u.validated.graph.relationships.end(),
          [&](const auto& r) { return r.from == ceiling && r.to == roof && r.type == nexa::knowledge::RelationType::Supports; }));

  // ---- F1: as first built
  CompletionReport r1; PlanOutcome first = service.planWithCompletion(u.validated, {}, {}, r1, 1);
  std::string why1; const auto w1 = Build(first.plan, why1);
  const auto ceiling1 = PiecesOf(w1, ceiling);
  h.check("F1_the_pitched_home_is_built", first.ok && why1.empty(), first.detail + why1);
  h.check("F1_what_lies_on_the_pitched_roof_follows_its_two_slopes", ceiling1.size() == 2 && AllTallerThan(ceiling1, 1.0), std::to_string(ceiling1.size()) + " pieces");

  // ---- F2: "make roof flat", as the owner said it
  const auto a = nexa::application::amendUnderstanding(u.validated.graph, "make roof flat");
  u.validated = WorldPlanningService::revalidate(u.validated);
  CompletionReport r2; PlanOutcome flat = service.planWithCompletion(u.validated, {}, {}, r2, 2);
  const auto adm = nexa::application::admitConstruction(u.validated, flat);
  h.check("F2_make_roof_flat_is_applied_and_the_home_admitted", a.applied && flat.ok && adm.accepted, Joined(a.explanation) + " / " + Joined(adm.reasons));
  std::string why2; const auto w2 = Build(flat.plan, why2);
  const auto roof2 = PiecesOf(w2, roof), ceiling2 = PiecesOf(w2, ceiling);
  const double deckTop = Top(roof2), highest = Highest(w2);

  // ---- F3, F4: flat means nothing stands above the deck but what lies on it
  h.check("F3_nothing_of_the_house_stands_higher_than_the_flat_roof_and_what_lies_on_it", why2.empty() && !roof2.empty() && highest <= deckTop + 0.06,
          "deck top " + std::to_string(deckTop) + ", highest " + std::to_string(highest));
  h.check("F4_what_lies_on_the_flat_roof_is_one_flat_plate_on_the_deck", ceiling2.size() == 1 && AllNoTallerThan(ceiling2, 0.05) && Bottom(ceiling2) >= deckTop - 1e-6,
          std::to_string(ceiling2.size()) + " pieces, bottom " + std::to_string(ceiling2.empty() ? 0.0 : Bottom(ceiling2)));

  // ---- F5: the reply is made from the difference, so it names the Ceiling as well as the Roof
  const std::string said = nexa::creation::impactOf(nexa::creation::diffPlans(first.plan, flat.plan), first.plan, flat.plan).words();
  const std::string end = "Nothing else.";
  h.check("F5_the_change_names_the_roof_and_what_lies_on_it_and_nothing_else", said.find("the Roof") != std::string::npos && said.find("the Ceiling") != std::string::npos
          && said.size() >= end.size() && said.compare(said.size() - end.size(), end.size(), end) == 0, said);

  // ---- F6: members under the roof follow it too (the owner's answer with rafters added under the Roof)
  { UnderstandingResult v; app.load((std::filesystem::path(argv[2]) / "understanding.json").string(), v);
    nexa::knowledge::PhysicalPart rafters; rafters.id = "rafters"; rafters.name = "Rafters"; rafters.role = PartRole::StructuralElement;
    rafters.provenance = Provenance::UserStated; rafters.parent = roof; rafters.system = v.validated.graph.part(roof) ? v.validated.graph.part(roof)->system : std::string();
    v.validated.graph.parts.push_back(rafters);
    v.validated = WorldPlanningService::revalidate(v.validated);
    CompletionReport rp; PlanOutcome pitched = service.planWithCompletion(v.validated, {}, {}, rp, 1);
    std::string whyP; const auto wp = Build(pitched.plan, whyP);
    const auto under = PiecesOf(wp, "rafters");
    h.check("F6_members_slope_under_a_pitched_roof", whyP.empty() && AllTallerThan(under, 0.5), std::to_string(under.size()) + " pieces " + whyP);
    nexa::application::amendUnderstanding(v.validated.graph, "make roof flat");
    v.validated = WorldPlanningService::revalidate(v.validated);
    CompletionReport rf; PlanOutcome flatter = service.planWithCompletion(v.validated, {}, {}, rf, 2);
    std::string whyF; const auto wf = Build(flatter.plan, whyF);
    const auto underFlat = PiecesOf(wf, "rafters"), deck = PiecesOf(wf, roof);
    h.check("F6_members_lie_flat_under_a_flat_deck", whyF.empty() && AllNoTallerThan(underFlat, 0.21) && Top(underFlat) <= Bottom(deck) + 1e-6,
            std::to_string(underFlat.size()) + " pieces, top " + std::to_string(underFlat.empty() ? 0.0 : Top(underFlat)) + ", deck bottom " + std::to_string(deck.empty() ? 0.0 : Bottom(deck))); }
  return h.finish(result);
}
