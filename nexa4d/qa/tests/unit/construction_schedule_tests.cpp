// N9 step 1 (2026-10-18): the construction schedule of the frozen home, derived from what carries what.
//
// On the frozen Week-0 answer run1, planned and admitted as the Studio does it: every drawn piece is scheduled; the
// order is valid (nothing before what carries, contains or hosts it; no storey's structure before the one below; the
// roof after the top storey; openings after their walls); the same plan gives the same schedule; the stage names are
// the plan's own part names; a plan that moves by itself is left alone; built into a world, nothing stands at t = 0,
// everything at the end, and `built` never decreases with time. The 4D gate refuses a static world.
//
//   argv[1] result json      argv[2] the fixture folder qa/tests/fixtures/baseline-v4-20261001
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/application/construction_admission.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/behaviour/evaluate.hpp"
#include "nexa/behaviour/states.hpp"
#include "nexa/creation/construction_schedule.hpp"
#include "nexa/creation/standard_providers.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/intent/play_request.hpp"
#include "nexa/transactions/transaction_log.hpp"
#include "nexa/world/world.hpp"

using nexa::application::CompletionReport;
using nexa::application::NexaApplication;
using nexa::application::PlanOutcome;
using nexa::application::SemanticPlanner;
using nexa::application::UnderstandingResult;
using nexa::application::WorldPlanningService;
using nexa::creation::ConstructionSchedule;
using nexa::foundation::Id;
using nexa::foundation::Json;
using nexa::planning::CreationPlan;
using nexa::planning::PlannedEntity;

namespace {
struct LogSink final : nexa::creation::IWorldSink {
  nexa::world::World world{"schedule"};
  nexa::transactions::TransactionLog log;
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override { return log.apply(world, cs, nullptr); }
  const nexa::world::World* view() const override { return &world; }
};
const PlannedEntity* find(const CreationPlan& p, const std::string& key) { for (const auto& e : p.entities) if (e.key == key) return &e; return nullptr; }
std::string partOf(const PlannedEntity& e) { return nexa::creation::schedule_detail::partOf(e); }
int stageOf(const CreationPlan& p, const std::string& key) { const auto* e = find(p, key); return e && e->components.contains("construction") ? e->components.at("construction").value("stage", -1) : -1; }
std::string stageNames(const ConstructionSchedule& s) { std::string out; for (const auto& st : s.stages) out += (out.empty() ? "" : " | ") + st.name + " [" + std::to_string(st.keys.size()) + "]"; return out; }
}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "construction-schedule-result.json";
  if (argc < 3) { h.check("fixture_folder_given", false, "argv[2] must be qa/tests/fixtures/baseline-v4-20261001"); return h.finish(result); }
  WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
  NexaApplication app(nullptr);
  UnderstandingResult u; const bool loaded = app.load((std::filesystem::path(argv[2]) / "run1-20261001-0054.json").string(), u);
  h.check("S0_the_frozen_answer_loads", loaded);
  if (!loaded) return h.finish(result);
  auto planned = [&](UnderstandingResult& v, int rev) { CompletionReport r; PlanOutcome o = service.planWithCompletion(v.validated, {}, {}, r, rev); nexa::application::admitConstruction(v.validated, o); return o; };
  PlanOutcome home = planned(u, 1);
  h.check("S0_the_home_is_admitted", home.ok && home.gate.passed, home.detail);
  if (!home.ok) return h.finish(result);

  // ---- S1: every plan from the registry already carries its schedule (the decorator), and the schedule is the same when derived again
  const Json timeline = home.plan.timeline;
  std::size_t drawn = 0, scheduled = 0;
  for (const auto& e : home.plan.entities) if (nexa::creation::schedule_detail::drawn(e)) { ++drawn; if (e.components.contains("construction")) ++scheduled; }
  h.check("S1_every_drawn_piece_of_the_plan_carries_its_construction_slot", drawn > 50 && scheduled == drawn, std::to_string(scheduled) + " of " + std::to_string(drawn));
  h.check("S1_the_plan_has_a_timeline_with_states_and_built_keys",
          timeline.value("duration_s", 0.0) > 1.0 && timeline.contains("states") && timeline.at("states").size() >= 4 && timeline.contains("keys") && timeline.at("keys").size() == 3 * drawn,
          timeline.dump().substr(0, 300));
  CreationPlan again = home.plan;
  const ConstructionSchedule s = nexa::creation::scheduleConstruction(again);
  h.check("S1_deriving_the_schedule_again_gives_the_same_plan", again.timeline == timeline && std::all_of(again.entities.begin(), again.entities.end(), [&](const PlannedEntity& e) {
    const auto* o = find(home.plan, e.key); return o && o->components.value("construction", Json()) == e.components.value("construction", Json()); }), stageNames(s));
  std::printf("STAGES %s\n", stageNames(s).c_str());

  // ---- S2: the order is valid
  std::map<std::string, std::set<std::string>> before;
  std::set<std::string> openings;
  for (const auto& r : home.plan.relations) {
    if (r.type == "supports" || r.type == "contains") before[r.target_key].insert(r.source_key);
    else if (r.type == "opens_through") { before[r.source_key].insert(r.target_key); openings.insert(r.source_key); }
    else if (r.type == "above" || r.type == "connects") before[r.source_key].insert(r.target_key);
  }
  auto marker = [](const PlannedEntity& e) { return e.components.contains("state") && e.components.at("state").is_object() && e.components.at("state").value("placed_inside", false); };
  std::map<std::string, int> firstStageOfPart, lastStageOfPart;
  for (const auto& e : home.plan.entities) {
    if (!e.components.contains("construction") || marker(e)) continue;   // a part drawn only as a marker is finish, whatever carries it
    // what is inside the home (a fitting, a pipe, an assumed room's walls) is laid after the structure and is not what carries a part (2026-10-27)
    if (e.components.contains("construction_hint") || e.key.rfind("assumed ", 0) == 0 || e.key.rfind("layout/assumed ", 0) == 0) continue;
    const std::string part = partOf(e); const int st = e.components.at("construction").value("stage", -1);
    firstStageOfPart[part] = firstStageOfPart.count(part) ? std::min(firstStageOfPart[part], st) : st;
    lastStageOfPart[part] = lastStageOfPart.count(part) ? std::max(lastStageOfPart[part], st) : st;
  }
  std::string violations;
  for (const auto& [part, prereqs] : before)
    for (const auto& pre : prereqs)
      if (firstStageOfPart.count(part) && firstStageOfPart.count(pre) && firstStageOfPart[pre] > firstStageOfPart[part])
        violations += part + " before its prerequisite " + pre + "; ";
  h.check("S2_no_part_begins_before_what_carries_contains_or_hosts_it", violations.empty(), violations);
  // the storeys: the one below is finished before the one above begins; the roof (what the top storey carries) comes after
  std::vector<std::pair<double, std::string>> storeys;
  for (const auto& e : home.plan.entities) if (e.components.contains("state") && e.components.at("state").is_object() && e.components.at("state").contains("storey_height_m")) storeys.push_back({e.components.at("state").value("elevation_m", 0.0), e.key});
  std::sort(storeys.begin(), storeys.end());
  h.check("S2_the_frozen_home_has_two_storeys", storeys.size() == 2, std::to_string(storeys.size()));
  int lowerLast = -1, upperFirst = -1, roofFirst = -1, openingsFirst = -1, foundationStage = -1;
  for (const auto& e : home.plan.entities) {
    if (!e.components.contains("construction")) continue;
    const int st = e.components.at("construction").value("stage", -1);
    const std::string storey = e.components.value("on_storey", std::string());
    const std::string part = partOf(e);
    if (marker(e)) continue;
    // what is inside the home (a fitting, a pipe) is not the storey's structure: it is laid after the structure stands (2026-10-27)
    if (e.components.contains("construction_hint")) continue;
    if (openings.count(part)) { openingsFirst = openingsFirst < 0 ? st : std::min(openingsFirst, st); continue; }
    if (storeys.size() == 2 && storey == storeys[0].second) lowerLast = std::max(lowerLast, st);
    if (storeys.size() == 2 && storey == storeys[1].second) upperFirst = upperFirst < 0 ? st : std::min(upperFirst, st);
    if (part == "roof_2") roofFirst = roofFirst < 0 ? st : std::min(roofFirst, st);
    if (part == "foundation_2") foundationStage = st;
  }
  h.check("S2_the_lower_storeys_structure_is_done_before_the_upper_begins", lowerLast >= 0 && upperFirst > lowerLast, std::to_string(lowerLast) + " < " + std::to_string(upperFirst));
  h.check("S2_the_roof_comes_after_the_top_storey_and_the_foundation_first", foundationStage == 1 && roofFirst > upperFirst, std::to_string(foundationStage) + " .. " + std::to_string(upperFirst) + " .. " + std::to_string(roofFirst));
  h.check("S2_the_openings_are_the_last_stage", openingsFirst >= 0 && openingsFirst >= roofFirst && openingsFirst == static_cast<int>(s.stages.size()) - 1, std::to_string(openingsFirst));
  // ---- S3: the stage names are the plan's own words
  h.check("S3_the_stages_are_named_from_the_plans_parts_and_storeys",
          s.stages.size() >= 5 && s.stages[0].name == "site" && s.stages[1].name == find(home.plan, "foundation_2")->name
          && s.stages[2].name == find(home.plan, storeys[0].second)->name + " structure" && s.stages[3].name == find(home.plan, storeys[1].second)->name + " structure"
          && s.stages.back().name.find("openings") != std::string::npos, stageNames(s));
  // ---- S4: a plan that moves by itself is left alone
  { CreationPlan moving = home.plan; moving.behaviours = Json::array({Json{{"target_key", "roof_2"}, {"type", "Rotate"}, {"state_var", "angle_deg"}}}); moving.timeline = Json{{"duration_s", 3.0}, {"states", Json::array({Json{{"name", "as understood"}, {"t", 0.0}}})}};
    h.check("S4_a_plan_with_its_own_behaviour_is_not_a_static_plan", !nexa::creation::isStaticPlan(moving)); }

  // ---- S5: built into a world, the story reads back through the world's own evaluation
  LogSink sink; nexa::creation::UserEdits none; nexa::creation::SynthesisState state;
  { nexa::creation::Synthesiser synth(home.plan, sink, none); for (const auto& o : synth.runAll(state)) h.check("S5_stage_" + std::string(nexa::creation::stageName(o.stage)) + "_builds", o.ok, o.detail); }
  const nexa::world::World& w = sink.world;
  h.check("S5_the_world_passes_the_4d_gate", nexa::creation::hasConstructionStory(w));
  const auto states = nexa::behaviour::namedStates(w);
  h.check("S5_the_world_carries_the_named_stages_in_order", states.size() == s.stages.size() && states.front().name == "site" && std::is_sorted(states.begin(), states.end(), [](const auto& a, const auto& b) { return a.t < b.t; }), std::to_string(states.size()));
  auto builtAt = [&](double t) {
    std::size_t up = 0, down = 0; const auto snap = nexa::behaviour::stateAt(w, t);
    for (const auto& [id, bag] : snap.states) { const auto* v = bag.find("built"); double x = 0.0; if (v && nexa::foundation::propertyNumber(*v, x)) { if (x >= 1.0 - 1e-9) ++up; else if (x <= 1e-9) ++down; } }
    return std::make_pair(up, down);
  };
  const auto start = builtAt(0.0), end = builtAt(w.timeline().duration_s);
  h.check("S5_nothing_stands_at_the_start_and_everything_at_the_end", start.first == 0 && start.second == drawn && end.first == drawn, std::to_string(start.first) + "/" + std::to_string(start.second) + " .. " + std::to_string(end.first));
  bool monotone = true; std::size_t lastUp = 0;
  for (int i = 0; i <= 40; ++i) { const auto b = builtAt(w.timeline().duration_s * i / 40.0); if (b.first < lastUp) monotone = false; lastUp = b.first; }
  h.check("S5_built_never_decreases_with_time", monotone);
  const std::uint64_t hash = w.contentHash();
  (void)nexa::behaviour::stateAt(w, 1.0); (void)nexa::behaviour::stateAt(w, 0.0);
  h.check("S5_reading_the_world_at_any_time_changes_nothing", w.contentHash() == hash);
  { nexa::world::World plain{"static"}; h.check("S6_a_static_world_does_not_pass_the_4d_gate", !nexa::creation::hasConstructionStory(plain)); }
  // ---- S7: the sentence that asks to see the thing over time, and the ones that do not
  h.check("S7_the_frozen_sentence_and_plain_variants_ask_to_play",
          nexa::intent::playRequest("Show the home being constructed from foundation to roof.") && nexa::intent::playRequest("show the home being built from foundation to roof")
          && nexa::intent::playRequest("play the construction") && nexa::intent::playRequest("show it being made step by step") && nexa::intent::playRequest("watch the house assembled over time"));
  h.check("S7_a_view_or_a_change_does_not_ask_to_play",
          !nexa::intent::playRequest("show only the roof") && !nexa::intent::playRequest("make the roof flat") && !nexa::intent::playRequest("What would change if I make the roof flat?")
          && !nexa::intent::playRequest("add a chimney in the roof") && !nexa::intent::playRequest("show all"));
  // ---- S8 (inside the home, 2026-10-27): the sentences that ask to see inside, to see the outside again, and the ones that are neither
  h.check("S8_plain_sentences_ask_to_see_inside",
          nexa::intent::insideViewRequest("show inside") == 1 && nexa::intent::insideViewRequest("see inside the house") == 1 && nexa::intent::insideViewRequest("look inside") == 1
          && nexa::intent::insideViewRequest("see through the walls") == 1 && nexa::intent::insideViewRequest("transparent view") == 1 && nexa::intent::insideViewRequest("show me the internal structure") == 1
          && nexa::intent::insideViewRequest("x-ray view") == 1 && nexa::intent::insideViewRequest("inside") == 1);
  h.check("S8_plain_sentences_ask_for_the_outside_again",
          nexa::intent::insideViewRequest("real view") == -1 && nexa::intent::insideViewRequest("show the outside") == -1 && nexa::intent::insideViewRequest("stop seeing inside") == -1
          && nexa::intent::insideViewRequest("show it from the outside") == -1);
  h.check("S8_a_change_or_a_part_view_is_neither",
          nexa::intent::insideViewRequest("add a fan inside the bedroom") == 0 && nexa::intent::insideViewRequest("show only the roof") == 0 && nexa::intent::insideViewRequest("hide the walls") == 0
          && nexa::intent::insideViewRequest("make the roof flat") == 0 && nexa::intent::insideViewRequest("put a sofa inside the living room") == 0);
  return h.finish(result);
}
