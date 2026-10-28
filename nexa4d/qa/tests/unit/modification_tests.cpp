// N8, step 1 (N8-ENGINEERING-PLAN-2026-10-03.md, cells C2-S1-BE and C2-S1-QA): a change reaches the world as the
// DIFFERENCE between the plan it was built from and the plan after the sentence - unchanged pieces stay the same
// entities, changed ones are changed in place, removed ones removed, added ones created - and the kill test of
// Cycle 2 (the owner's instruction, programme plan 2026-09-29):
//
//   "Make the first floor 50 cm taller" changes the first-floor walls, roof, stairs and upper openings and nothing
//   else; undo restores the previous world.
//
// Judged on the BUILT world, on the frozen Week-0 answer run1 through the product's own loader, planner, admission and
// synthesiser; the kill test compares the world before and after by plan key (the same piece) and by metres.
//
//   argv[1] result json      argv[2] the fixture folder qa/tests/fixtures/baseline-v4-20261001
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/application/closed_reading.hpp"
#include "nexa/application/construction_admission.hpp"
#include "nexa/application/nexa_application.hpp"
#include "nexa/application/planning_service.hpp"
#include "nexa/application/revision_history.hpp"
#include "nexa/application/understanding_amendment.hpp"
#include "nexa/intent/modification_interpreter.hpp"
#include "nexa/behaviour/evaluate.hpp"
#include "nexa/behaviour/states.hpp"
#include "nexa/creation/change_impact.hpp"
#include "nexa/creation/construction_schedule.hpp"
#include "nexa/creation/plan_diff.hpp"
#include "nexa/creation/standard_providers.hpp"
#include "nexa/creation/synthesis.hpp"
#include "nexa/revision/change_by_diff.hpp"
#include "nexa/revision/what_would_change.hpp"
#include "nexa/transactions/transaction_log.hpp"
#include "nexa/world/geometry_query.hpp"

using namespace nexa::knowledge;
using nexa::application::Amendment;
using nexa::application::amendUnderstanding;
using nexa::application::CompletionReport;
using nexa::application::NexaApplication;
using nexa::application::PlanOutcome;
using nexa::application::SemanticPlanner;
using nexa::application::UnderstandingResult;
using nexa::application::WorldPlanningService;
using nexa::creation::PlanDiff;
using nexa::foundation::Id;

namespace {
/** A world written through the transaction log, as the product writes it; the log is kept so the change can be undone. */
struct LogSink final : nexa::creation::IWorldSink {
  nexa::world::World world{"modification"};
  nexa::transactions::TransactionLog log;
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override { return log.apply(world, cs, nullptr); }
  const nexa::world::World* view() const override { return &world; }
};
// the world as the shared change path (nexa::revision) needs it: writes through the log, and a whole change undone or
// redone as one through the same log (N8 step 3) - what the Studio's kernel and the CLI's sink also meet
struct RevisionSink final : nexa::revision::IRevisionWorld {
  nexa::world::World world{"modification"};
  nexa::transactions::TransactionLog log;
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override { return log.apply(world, cs, nullptr); }
  const nexa::world::World* view() const override { return &world; }
  bool undoGroup(const std::vector<std::uint64_t>& n) override { return log.undoGroup(world, n).has_value(); }
  bool redoGroup(const std::vector<std::uint64_t>& n) override { return log.redoGroup(world, n).has_value(); }
  bool canRedoGroup(const std::vector<std::uint64_t>& n) const override { return log.nextToRedo(n); }
  std::uint64_t newestTransaction() const override { return log.newest(); }
};
// a world that refuses the Nth write of a change (a full disk, a refused op): what the change path must then undo
struct FailingSink final : nexa::revision::IRevisionWorld {
  RevisionSink& inner; int failAt; int submits = 0;
  FailingSink(RevisionSink& i, int at) : inner(i), failAt(at) {}
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override {
    if (++submits == failAt) return nexa::foundation::Result<nexa::transactions::AppliedChange>::failure("TEST_WORLD_REFUSED", "the world refused this write on purpose");
    return inner.submit(cs);
  }
  const nexa::world::World* view() const override { return inner.view(); }
  bool undoGroup(const std::vector<std::uint64_t>& n) override { return inner.undoGroup(n); }
  bool redoGroup(const std::vector<std::uint64_t>& n) override { return inner.redoGroup(n); }
  bool canRedoGroup(const std::vector<std::uint64_t>& n) const override { return inner.canRedoGroup(n); }
  std::uint64_t newestTransaction() const override { return inner.newestTransaction(); }
};
std::string Round(double v) { char b[32]; std::snprintf(b, sizeof b, "%.3f", v); return b; }
/** The world as a person would compare two of them: every entity by its path of names, with its components and
 *  relations in canonical form, ids left out. Two worlds built from the same plan have the same structure. */
std::string Structure(const nexa::world::World& w) {
  std::map<Id, std::string> path;
  std::function<std::string(Id)> pathOf = [&](Id id) -> std::string {
    auto it = path.find(id); if (it != path.end()) return it->second;
    const auto& e = w.entity(id);
    const std::string p = (e.parent == nexa::foundation::kNoId || !w.hasEntity(e.parent) ? std::string() : pathOf(e.parent) + "/") + e.name;
    path[id] = p; return p;
  };
  std::vector<std::string> lines;
  for (const auto& [id, e] : w.entities()) {
    nexa::foundation::Json comps = nexa::foundation::Json::array();
    // the origin component carries the plan's revision number, which a rebuild changes by design: not part of the structure
    for (Id c : w.componentsOf(id)) { if (w.component(c).type == "origin") continue; auto j = nexa::world::World::componentToJson(w.component(c)); j.erase("id"); j.erase("owner"); comps.push_back(j); }
    lines.push_back(pathOf(id) + " [" + e.category + "] " + comps.dump());
  }
  for (const auto& [rid, r] : w.relations()) if (w.hasEntity(r.from) && w.hasEntity(r.to)) lines.push_back("rel " + pathOf(r.from) + " -> " + pathOf(r.to) + " " + std::to_string(static_cast<int>(r.type)));
  std::sort(lines.begin(), lines.end());
  std::string out; for (const auto& l : lines) out += l + "\n"; return out;
}
Id ByName(const nexa::world::World& w, const std::string& name) { for (const auto& [id, e] : w.entities()) if (e.name == name) return id; return nexa::foundation::kNoId; }
}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "modification-result.json";
  if (argc < 3) { h.check("fixture_folder_given", false, "argv[2] must be qa/tests/fixtures/baseline-v4-20261001"); return h.finish(result); }
  const std::filesystem::path dir = argv[2];
  WorldPlanningService service(std::make_shared<SemanticPlanner>(), nexa::creation::standardRegistry());
  NexaApplication app(nullptr);
  UnderstandingResult u; const bool loaded = app.load((dir / "run1-20261001-0054.json").string(), u);
  h.check("M0_the_frozen_answer_loads", loaded);
  if (!loaded) return h.finish(result);

  // the home as the Studio builds it: planned with completion, admitted, synthesised into a world through the log
  auto planned = [&](UnderstandingResult& v, int rev) { CompletionReport r; PlanOutcome o = service.planWithCompletion(v.validated, {}, {}, r, rev); nexa::application::admitConstruction(v.validated, o); return o; };
  PlanOutcome before = planned(u, 1);
  h.check("M1_the_home_is_admitted_before_any_sentence", before.ok && before.gate.passed, before.detail);
  LogSink sink; nexa::creation::UserEdits none; nexa::creation::SynthesisState state;
  { nexa::creation::Synthesiser synth(before.plan, sink, none); for (const auto& o : synth.runAll(state)) h.check("M1_stage_" + std::string(nexa::creation::stageName(o.stage)) + "_builds", o.ok, o.detail); }
  const std::uint64_t hashBefore = sink.world.contentHash();
  const std::string structureBefore = Structure(sink.world);
  const std::map<std::string, Id> idsBefore = state.ids;
  const std::size_t transactionsBefore = sink.log.size();

  // ---- the diff of two plans
  { const PlanDiff d = nexa::creation::diffPlans(before.plan, before.plan);
    h.check("D1_a_plan_differs_from_itself_in_nothing", d.empty() && d.unchanged.size() == before.plan.entities.size(), d.toJson().dump()); }

  // ---- the kill sentence, read and planned
  UnderstandingResult v = u;
  const nexa::application::BuiltSizes built = nexa::application::builtSizesOf(before.plan);
  const Amendment a = amendUnderstanding(v.validated.graph, "Make the first floor 50 cm taller.", &built);
  v.validated = WorldPlanningService::revalidate(v.validated);
  const PhysicalPart* first = v.validated.graph.part("first_floor");
  double firstHeight = 0.0; for (const auto& dm : v.validated.graph.dimensions) if (dm.part == "first_floor" && dm.measure == Measure::Height) firstHeight = dm.value;
  h.check("K0_the_kill_sentence_is_read_as_half_a_metre_more_height_on_the_first_floor", a.applied && a.part_id == "first_floor" && a.measure == "height" && first && std::fabs(firstHeight - 3.5) < 1e-6,
          a.problem + " | " + a.part_id + "." + a.measure + " = " + Round(firstHeight));
  PlanOutcome after = planned(v, 2);
  h.check("K0_and_the_home_is_still_admitted", after.ok && after.gate.passed, after.detail);
  const PlanDiff diff = nexa::creation::diffPlans(before.plan, after.plan);
  std::printf("DIFF %s\n", diff.toJson().dump().c_str());
  h.check("D2_the_kill_sentence_changes_some_pieces_and_leaves_others_untouched_adding_and_removing_nothing",
          !diff.empty() && diff.added.empty() && diff.removed.empty() && !diff.changed.empty() && !diff.unchanged.empty(), diff.toJson().dump());
  bool groundRunUnchanged = false, firstRunChanged = false, roofChanged = false, stairChanged = false, foundationUnchanged = false;
  for (const auto& e : after.plan.entities) {
    const bool ch = diff.isChanged(e.key);
    if (e.name.find("wall, Ground Floor") != std::string::npos && !ch) groundRunUnchanged = true;
    if (e.name.find("wall, First Floor") != std::string::npos && ch) firstRunChanged = true;
    if (e.name == "Roof" && ch) roofChanged = true;
    if (e.name == "staircase" && ch) stairChanged = true;
    if (e.name == "Foundation" && !ch) foundationUnchanged = true;
  }
  // The first floor is the upper storey: its walls grow and the roof on them rises. The staircase climbs from the
  // ground floor to the first floor's level, which has not moved, so it is unchanged - it changes when the GROUND floor
  // is made taller (K2 below). The kill text's "stairs and upper openings" is tested there, where it is physically so.
  h.check("D2_the_diff_names_the_first_floors_walls_and_the_roof_and_not_the_staircase_the_ground_floors_walls_or_the_foundation",
          groundRunUnchanged && firstRunChanged && roofChanged && !stairChanged && foundationUnchanged,
          std::string("ground run unchanged=") + (groundRunUnchanged ? "y" : "n") + " first run changed=" + (firstRunChanged ? "y" : "n") + " roof=" + (roofChanged ? "y" : "n")
          + " stair=" + (stairChanged ? "y" : "n") + " foundation unchanged=" + (foundationUnchanged ? "y" : "n"));

  // ---- the diff applied to the standing world: the same world a full build of the new plan gives, with the
  //      unchanged pieces the same entities
  const auto regen = nexa::creation::regenerate(before.plan, after.plan, state, sink, none);
  h.check("R1_the_diff_is_applied_in_full", regen.ok && regen.diff.touched() == diff.touched() && !regen.transactions.empty(), regen.error_code + " " + regen.detail);
  std::string fullStructure;
  { LogSink full; nexa::creation::SynthesisState s2; nexa::creation::Synthesiser synth(after.plan, full, none); synth.runAll(s2); fullStructure = Structure(full.world); }
  h.check("R1_the_regenerated_world_has_the_structure_of_a_full_build_of_the_new_plan", Structure(sink.world) == fullStructure,
          "regenerated " + std::to_string(sink.world.entities().size()) + " entities, full build has the structure of " + std::to_string(std::count(fullStructure.begin(), fullStructure.end(), '\n')) + " lines");
  bool idsKept = true; std::string lost;
  auto sameId = [&](const std::string& key) { const auto o = idsBefore.find(key); const auto n = state.ids.find(key); return o != idsBefore.end() && n != state.ids.end() && o->second == n->second; };
  for (const auto& key : diff.unchanged) if (!sameId(key)) { idsKept = false; lost += key + " "; }
  for (const auto& c : diff.changed) if (!sameId(c.key)) { idsKept = false; lost += c.key + " "; }
  h.check("R2_unchanged_and_changed_pieces_keep_their_identity", idsKept, lost);

  // a part's bounds are those of everything built under it (a wall run is a container of segments, a roof of slopes)
  auto bounds = [&](const nexa::world::World& w, const std::string& name) {
    nexa::foundation::Aabb all; const Id id = ByName(w, name);
    if (id == nexa::foundation::kNoId) return all;
    for (const auto& b : nexa::world::occupancy(w, id)) all.add(b);
    return all;
  };
  auto samePlace = [](const nexa::foundation::Aabb& a, const nexa::foundation::Aabb& b) {
    return !a.empty() && !b.empty() && nexa::foundation::approx(a.min, b.min, 1e-6) && nexa::foundation::approx(a.max, b.max, 1e-6);
  };
  auto higherBy = [](const nexa::foundation::Aabb& a, const nexa::foundation::Aabb& b, double by) {
    return !a.empty() && !b.empty() && std::fabs((b.min.z - a.min.z) - by) < 1e-6 && std::fabs(b.sizeZ() - a.sizeZ()) < 1e-6;
  };
  auto isWindowOrDoor = [](const nexa::world::Entity& e) { return e.category == "understood.part" && (e.name == "window" || e.name.rfind("window ", 0) == 0 || e.name == "door"); };

  // ---- the kill test on the built world: the first floor's walls 0.5 m taller and the roof 0.5 m higher; the ground
  //      floor's pieces, the staircase to the first floor and every window the same pieces in the same places
  {
    LogSink was; nexa::creation::SynthesisState s0; { nexa::creation::Synthesiser synth(before.plan, was, none); synth.runAll(s0); }
    const nexa::world::World& w0 = was.world; const nexa::world::World& w1 = sink.world;
    int firstRuns = 0, firstRunsTaller = 0, groundRuns = 0, groundRunsSame = 0;
    for (const auto& e : after.plan.entities) {
      if (e.name.find("wall, First Floor") != std::string::npos) { ++firstRuns; const auto b0 = bounds(w0, e.name), b1 = bounds(w1, e.name); if (!b0.empty() && !b1.empty() && std::fabs((b1.sizeZ() - b0.sizeZ()) - 0.5) < 1e-6) ++firstRunsTaller; }
      if (e.name.find("wall, Ground Floor") != std::string::npos) { ++groundRuns; if (samePlace(bounds(w0, e.name), bounds(w1, e.name))) ++groundRunsSame; }
    }
    h.check("K1_every_wall_piece_of_the_first_floor_is_half_a_metre_taller", firstRuns > 0 && firstRunsTaller == firstRuns, std::to_string(firstRunsTaller) + " of " + std::to_string(firstRuns));
    h.check("K1_every_wall_piece_of_the_ground_floor_is_the_same_size_in_the_same_place", groundRuns > 0 && groundRunsSame == groundRuns, std::to_string(groundRunsSame) + " of " + std::to_string(groundRuns));
    const auto r0 = bounds(w0, "Roof"), r1 = bounds(w1, "Roof");
    h.check("K1_the_roof_stands_half_a_metre_higher", !r0.empty() && !r1.empty() && std::fabs((r1.min.z - r0.min.z) - 0.5) < 1e-6 && std::fabs(r1.sizeZ() - r0.sizeZ()) < 1e-6, Round(r0.min.z) + " -> " + Round(r1.min.z));
    const auto s0b = bounds(w0, "staircase"), s1b = bounds(w1, "staircase");
    h.check("K1_the_staircase_from_the_ground_floor_to_the_first_stays_as_it_is", samePlace(s0b, s1b), Round(s0b.min.z) + ".." + Round(s0b.max.z) + " -> " + Round(s1b.min.z) + ".." + Round(s1b.max.z));
    const auto f0 = bounds(w0, "Foundation"), f1 = bounds(w1, "Foundation");
    h.check("K1_the_foundation_is_the_same_piece_in_the_same_place", samePlace(f0, f1) && ByName(w1, "Foundation") == idsBefore.at(std::find_if(after.plan.entities.begin(), after.plan.entities.end(), [](const nexa::planning::PlannedEntity& e) { return e.name == "Foundation"; })->key),
            Round(f0.min.z) + ".." + Round(f0.max.z) + " -> " + Round(f1.min.z) + ".." + Round(f1.max.z));
    // the openings: a window keeps its sill height above its floor, and neither floor's level moved, so every window
    // and the door stay exactly where they were; what changed above the first floor's windows is the wall over them
    int upper = 0, upperSame = 0, lower = 0, lowerSame = 0;
    for (const auto& [id, e] : w0.entities()) {
      if (!isWindowOrDoor(e)) continue;
      const auto b0 = nexa::world::ownBounds(w0, id), b1 = bounds(w1, e.name);
      if (b0.empty() || b1.empty()) continue;
      if (b0.min.z >= 3.0 - 1e-6) { ++upper; if (samePlace(b0, b1)) ++upperSame; } else { ++lower; if (samePlace(b0, b1)) ++lowerSame; }
    }
    h.check("K1_every_window_and_the_door_stay_where_they_were", upper > 0 && upperSame == upper && lower > 0 && lowerSame == lower,
            "upper " + std::to_string(upperSame) + "/" + std::to_string(upper) + ", lower " + std::to_string(lowerSame) + "/" + std::to_string(lower));
    // the pieces over the windows share a name across the floors ("head 1 of the south wall"), so they are found by key
    int heads = 0, headsTaller = 0;
    for (const auto& e : after.plan.entities)
      if (e.key.find("_1/head") != std::string::npos && s0.ids.count(e.key) && state.ids.count(e.key)) {
        ++heads; const auto b0 = nexa::world::ownBounds(w0, s0.ids.at(e.key)), b1 = nexa::world::ownBounds(w1, state.ids.at(e.key));
        if (!b0.empty() && !b1.empty() && std::fabs((b1.sizeZ() - b0.sizeZ()) - 0.5) < 1e-6) ++headsTaller;
      }
    h.check("K1_the_wall_above_each_first_floor_window_is_half_a_metre_taller", heads > 0 && headsTaller == heads, std::to_string(headsTaller) + " of " + std::to_string(heads));
  }

  // ---- K2, the ground floor taller: this is the change that moves what stands on it - the first floor and its
  //      windows, the roof, and the staircase that must now climb higher - and leaves the ground floor's own windows,
  //      its door and the foundation as they are (the kill text's "stairs and upper openings", where it is physically so)
  {
    UnderstandingResult g = u;
    const Amendment a2 = amendUnderstanding(g.validated.graph, "Make the ground floor 50 cm taller.", &built);
    g.validated = WorldPlanningService::revalidate(g.validated);
    const PlanOutcome after2 = planned(g, 3);
    h.check("K2_the_ground_floor_sentence_is_read_and_the_home_admitted", a2.applied && a2.part_id == "ground_floor" && after2.ok && after2.gate.passed, a2.problem + " " + after2.detail);
    LogSink was; nexa::creation::SynthesisState s0; { nexa::creation::Synthesiser synth(before.plan, was, none); synth.runAll(s0); }
    LogSink now; nexa::creation::SynthesisState s1; { nexa::creation::Synthesiser synth(after2.plan, now, none); synth.runAll(s1); }
    const nexa::world::World& w0 = was.world; const nexa::world::World& w2 = now.world;
    int groundRuns = 0, groundRunsTaller = 0, firstRuns = 0, firstRunsHigher = 0;
    for (const auto& e : after2.plan.entities) {
      if (e.name.find("wall, Ground Floor") != std::string::npos) { ++groundRuns; const auto b0 = bounds(w0, e.name), b2 = bounds(w2, e.name); if (!b0.empty() && !b2.empty() && std::fabs((b2.sizeZ() - b0.sizeZ()) - 0.5) < 1e-6) ++groundRunsTaller; }
      if (e.name.find("wall, First Floor") != std::string::npos) { ++firstRuns; if (higherBy(bounds(w0, e.name), bounds(w2, e.name), 0.5)) ++firstRunsHigher; }
    }
    h.check("K2_every_ground_floor_wall_is_half_a_metre_taller", groundRuns > 0 && groundRunsTaller == groundRuns, std::to_string(groundRunsTaller) + " of " + std::to_string(groundRuns));
    h.check("K2_every_first_floor_wall_stands_half_a_metre_higher_at_the_same_size", firstRuns > 0 && firstRunsHigher == firstRuns, std::to_string(firstRunsHigher) + " of " + std::to_string(firstRuns));
    h.check("K2_the_roof_stands_half_a_metre_higher", higherBy(bounds(w0, "Roof"), bounds(w2, "Roof"), 0.5), Round(bounds(w0, "Roof").min.z) + " -> " + Round(bounds(w2, "Roof").min.z));
    // the staircase is one sloped slab 0.2 m thick: its box's lowest corner lies a few centimetres below the floor and
    // moves by millimetres as the slope steepens (-0.071 -> -0.065 m), and its top reaches the raised floor (0.494 m
    // higher here). Judged to the centimetre at the foot and to a step's height at the top.
    const auto s0b = bounds(w0, "staircase"), s2b = bounds(w2, "staircase");
    h.check("K2_the_staircase_reaches_about_half_a_metre_higher_from_the_same_foot", !s0b.empty() && !s2b.empty() && std::fabs((s2b.max.z - s0b.max.z) - 0.5) < 0.2 && std::fabs(s2b.min.z - s0b.min.z) < 0.02,
            "foot " + Round(s0b.min.z) + " -> " + Round(s2b.min.z) + ", top " + Round(s0b.max.z) + " -> " + Round(s2b.max.z));
    int upper = 0, upperHigher = 0, lower = 0, lowerSame = 0;
    for (const auto& [id, e] : w0.entities()) {
      if (!isWindowOrDoor(e)) continue;
      const auto b0 = nexa::world::ownBounds(w0, id), b2 = bounds(w2, e.name);
      if (b0.empty() || b2.empty()) continue;
      if (b0.min.z >= 3.0 - 1e-6) { ++upper; if (higherBy(b0, b2, 0.5)) ++upperHigher; } else { ++lower; if (samePlace(b0, b2)) ++lowerSame; }
    }
    h.check("K2_the_first_floors_windows_stand_half_a_metre_higher_and_the_ground_floors_openings_stay", upper > 0 && upperHigher == upper && lower > 0 && lowerSame == lower,
            "upper " + std::to_string(upperHigher) + "/" + std::to_string(upper) + ", lower " + std::to_string(lowerSame) + "/" + std::to_string(lower));
    h.check("K2_the_foundation_stays_as_it_is", samePlace(bounds(w0, "Foundation"), bounds(w2, "Foundation")));
  }

  // ---- K3, one floor bigger on its own (N8 step 2, C2-S2-BE): "make the ground floor bigger" grows the ground floor's
  //      pieces and what rests on their edge (the foundation); the first floor keeps the size it was built at, and
  //      NEXA says so; the staircase, which must stand inside both floors, stays. Then "make the walls bigger" is the
  //      whole house: both floors grow with the walls. In N7 the first sentence grew both floors.
  {
    UnderstandingResult g = u;
    const Amendment a3 = amendUnderstanding(g.validated.graph, "make the ground floor bigger", &built);
    std::string said; for (const auto& l : a3.explanation) said += l + " ";
    std::printf("K3 SAID %s\n", said.c_str());
    h.check("K3_the_ground_floor_sentence_is_read_and_says_the_first_floor_stays_as_built", a3.applied && a3.part_id == "ground_floor" && said.find("First Floor stays") != std::string::npos, a3.problem + " | " + said);
    h.check("K3_and_that_its_height_stays_and_how_to_change_it", said.find("Its height stays") != std::string::npos && said.find("taller") != std::string::npos, said);
    g.validated = WorldPlanningService::revalidate(g.validated);
    const PlanOutcome after3 = planned(g, 4);
    h.check("K3_the_home_is_admitted", after3.ok && after3.gate.passed, after3.detail);
    LogSink was; nexa::creation::SynthesisState s0; { nexa::creation::Synthesiser synth(before.plan, was, none); synth.runAll(s0); }
    LogSink now; nexa::creation::SynthesisState s3; { nexa::creation::Synthesiser synth(after3.plan, now, none); synth.runAll(s3); }
    const nexa::world::World& w0 = was.world; const nexa::world::World& w3 = now.world;
    auto sameSize = [](const nexa::foundation::Aabb& a, const nexa::foundation::Aabb& b) { return !a.empty() && !b.empty() && std::fabs(a.sizeX() - b.sizeX()) < 1e-6 && std::fabs(a.sizeY() - b.sizeY()) < 1e-6 && std::fabs(a.sizeZ() - b.sizeZ()) < 1e-6; };
    auto widerBy = [](const nexa::foundation::Aabb& a, const nexa::foundation::Aabb& b, double factor) {
      const double la = std::max(a.sizeX(), a.sizeY()), lb = std::max(b.sizeX(), b.sizeY());
      return !a.empty() && !b.empty() && std::fabs(lb - la * factor) < 1e-6;
    };
    int groundRuns = 0, groundRunsWider = 0, firstRuns = 0, firstRunsSame = 0;
    for (const auto& e : after3.plan.entities) {
      // the Walls' own runs, by side: a room's partition is the room's wall, laid out within the plan (2026-10-27)
      const bool side = e.name.rfind("south ", 0) == 0 || e.name.rfind("north ", 0) == 0 || e.name.rfind("east ", 0) == 0 || e.name.rfind("west ", 0) == 0;
      if (side && e.name.find("wall, Ground Floor") != std::string::npos) { ++groundRuns; if (widerBy(bounds(w0, e.name), bounds(w3, e.name), 1.2)) ++groundRunsWider; }
      if (side && e.name.find("wall, First Floor") != std::string::npos) { ++firstRuns; if (sameSize(bounds(w0, e.name), bounds(w3, e.name))) ++firstRunsSame; }
    }
    h.check("K3_every_ground_floor_wall_is_a_fifth_longer", groundRuns > 0 && groundRunsWider == groundRuns, std::to_string(groundRunsWider) + " of " + std::to_string(groundRuns));
    h.check("K3_every_first_floor_wall_keeps_its_size", firstRuns > 0 && firstRunsSame == firstRuns, std::to_string(firstRunsSame) + " of " + std::to_string(firstRuns));
    const auto gf3 = bounds(w3, "Ground Floor"), ff3 = bounds(w3, "First Floor");
    // judged on the floors' own plan sizes as built (a floor's box also holds its slab, which now covers the floor below)
    const nexa::application::BuiltSizes b0 = nexa::application::builtSizesOf(before.plan), b3 = nexa::application::builtSizesOf(after3.plan);
    auto planOf = [](const nexa::application::BuiltSizes& b, const char* id) { const auto it = b.find(id); return it != b.end() && it->second.has("length") && it->second.has("width") ? std::make_pair(it->second.m.at("length"), it->second.m.at("width")) : std::make_pair(0.0, 0.0); };
    const auto g0p = planOf(b0, "ground_floor"), g3p = planOf(b3, "ground_floor"), f0p = planOf(b0, "first_floor"), f3p = planOf(b3, "first_floor");
    h.check("K3_the_ground_floor_is_a_fifth_longer_and_wider_and_the_first_floor_the_same_plan_size",
            g0p.first > 0.0 && std::fabs(g3p.first - g0p.first * 1.2) < 1e-6 && std::fabs(g3p.second - g0p.second * 1.2) < 1e-6 && std::fabs(f3p.first - f0p.first) < 1e-6 && std::fabs(f3p.second - f0p.second) < 1e-6,
            "ground " + Round(g0p.first) + "x" + Round(g0p.second) + " -> " + Round(g3p.first) + "x" + Round(g3p.second) + ", first " + Round(f0p.first) + "x" + Round(f0p.second) + " -> " + Round(f3p.first) + "x" + Round(f3p.second));
    const auto st0 = bounds(w0, "staircase"), st3 = bounds(w3, "staircase");
    h.check("K3_the_staircase_stands_where_it_stood", samePlace(st0, st3), Round(st0.min.x) + "," + Round(st0.min.y) + "," + Round(st0.min.z) + " -> " + Round(st3.min.x) + "," + Round(st3.min.y) + "," + Round(st3.min.z));
    h.check("K3_the_roof_stands_where_it_stood", samePlace(bounds(w0, "Roof"), bounds(w3, "Roof")));
    // where the ground floor now reaches past the first floor, the first floor's slab covers it: a flat terrace, not a
    // storey open to the sky (the 21:01 pictures of 2026-10-03)
    bool saysTerrace = false; for (const auto& l : after3.plan.assumptions) if (l.find("as a flat terrace") != std::string::npos) saysTerrace = true;
    h.check("K3_the_ground_floors_outer_part_is_covered_by_the_first_floors_slab_as_a_terrace", saysTerrace && ff3.sizeX() >= gf3.sizeX() - 1e-6 && ff3.sizeY() >= gf3.sizeY() - 1e-6,
            "first floor's box " + Round(ff3.sizeX()) + "x" + Round(ff3.sizeY()) + " over a ground floor of " + Round(gf3.sizeX()) + "x" + Round(gf3.sizeY()));
    h.check("K3_the_foundation_under_the_ground_floor_grows_with_it", widerBy(bounds(w0, "Foundation"), bounds(w3, "Foundation"), 1.2) || std::fabs(bounds(w3, "Foundation").sizeX() - (gf3.sizeX() + 0.4)) < 1e-6, Round(bounds(w3, "Foundation").sizeX()));
    // the whole house's walls, afterwards: both floors grow with them
    const nexa::application::BuiltSizes built3 = nexa::application::builtSizesOf(after3.plan);
    const Amendment a4 = amendUnderstanding(g.validated.graph, "make the walls bigger", &built3);
    said.clear(); for (const auto& l : a4.explanation) said += l + " ";
    h.check("K3_the_walls_sentence_says_the_floors_change_with_them", a4.applied && said.find("with them") != std::string::npos, a4.problem + " | " + said);
    g.validated = WorldPlanningService::revalidate(g.validated);
    const PlanOutcome after4 = planned(g, 5);
    // judged on the floors' built plan sizes (an upper floor's box also holds its slab's 0.15 m reach past its walls)
    const nexa::application::BuiltSizes built4 = nexa::application::builtSizesOf(after4.plan);
    auto lengthOf = [](const nexa::application::BuiltSizes& b, const char* id) { const auto it = b.find(id); return it != b.end() && it->second.has("length") ? it->second.m.at("length") : 0.0; };
    const double g3 = lengthOf(built3, "ground_floor"), g4 = lengthOf(built4, "ground_floor"), f3 = lengthOf(built3, "first_floor"), f4 = lengthOf(built4, "first_floor");
    h.check("K3_after_the_walls_sentence_both_floors_are_a_fifth_longer_than_before_it", after4.ok && g3 > 0.0 && f3 > 0.0 && std::fabs(g4 - g3 * 1.2) < 1e-6 && std::fabs(f4 - f3 * 1.2) < 1e-6,
            after4.detail + " ground " + Round(g3) + " -> " + Round(g4) + ", first " + Round(f3) + " -> " + Round(f4));
  }

  // ---- K5, a size NEXA would not build is refused in words and nothing changes (the frozen script's negative control):
  //      the planner builds a storey 2 m to 6 m tall and used to put the 2.7 m default in place of anything else, so
  //      "50 metres taller" would have made the first floor SHORTER without a word. A size it does build still goes through.
  {
    UnderstandingResult g = u;
    const std::string was = toJson(g.validated.graph).dump();
    const Amendment a6 = amendUnderstanding(g.validated.graph, "make the first floor 50 metres taller", &built);
    h.check("K5_fifty_metres_taller_is_refused_as_too_tall_and_nothing_in_the_understanding_changes",
            !a6.applied && a6.reply_is_final && a6.problem.find("too tall") != std::string::npos && a6.problem.find("between 2 m and 6 m") != std::string::npos
            && a6.suggestion == "make the First Floor 6 m tall" && toJson(g.validated.graph).dump() == was, a6.problem + " | " + a6.suggestion);
    const Amendment a7 = amendUnderstanding(g.validated.graph, "make the ground floor 1 m tall", &built);
    h.check("K5_one_metre_tall_is_refused_as_too_short", !a7.applied && a7.problem.find("too short") != std::string::npos && toJson(g.validated.graph).dump() == was, a7.problem);
    const Amendment a8 = amendUnderstanding(g.validated.graph, "make the first floor 6 m tall", &built);
    h.check("K5_a_size_at_the_edge_of_the_range_is_applied", a8.applied, a8.problem);
  }

  // ---- K4, a room's card shows the room's size (N8 step 2): "add a kitchen on the ground floor" lays the kitchen out
  //      within its floor; its built size is the room's, not the house's (N7: the kitchen's card read 12 m by 9.6 m)
  {
    UnderstandingResult g = u;
    const Amendment a5 = amendUnderstanding(g.validated.graph, "add a kitchen on the ground floor", &built);
    g.validated = WorldPlanningService::revalidate(g.validated);
    const PlanOutcome after5 = planned(g, 6);
    h.check("K4_the_kitchen_is_added_and_the_home_admitted", a5.applied && after5.ok && after5.gate.passed, a5.problem + " " + after5.detail);
    const nexa::application::BuiltSizes built5 = nexa::application::builtSizesOf(after5.plan);
    const auto k = built5.find("kitchen");
    // the room as the layout gave it: its region in the plan's own layout report
    double rx = 0.0, ry = 0.0;
    if (after5.plan.solver_report.contains("space_layout"))
      for (const auto& r : after5.plan.solver_report["space_layout"]["regions"]) if (r.value("part_id", std::string()) == "kitchen") { rx = r.value("x1", 0.0) - r.value("x0", 0.0); ry = r.value("y1", 0.0) - r.value("y0", 0.0); }
    const auto gf = built5.find("ground_floor");
    const double floorArea = gf != built5.end() && gf->second.has("length") && gf->second.has("width") ? gf->second.m.at("length") * gf->second.m.at("width") : 0.0;
    h.check("K4_the_kitchens_built_size_is_its_laid_out_room_smaller_than_its_floor", k != built5.end() && rx > 0.0 && ry > 0.0 && k->second.has("length") && k->second.has("width")
            && std::fabs(k->second.m.at("length") - rx) < 1e-6 && std::fabs(k->second.m.at("width") - ry) < 1e-6 && rx * ry < floorArea - 1.0 && k->second.set_by.count("height"),
            k == built5.end() ? "no built size for the kitchen" : Round(k->second.m.count("length") ? k->second.m.at("length") : 0) + " x " + Round(k->second.m.count("width") ? k->second.m.at("width") : 0) + " (laid out " + Round(rx) + " x " + Round(ry) + ", floor area " + Round(floorArea) + ")");
    bool houseSizedContainer = false, partitionUnderTheRoom = false;
    for (const auto& e : after5.plan.entities) {
      if (e.key == "kitchen") houseSizedContainer = true;
      if (e.key.rfind("layout/kitchen#1/", 0) == 0 && e.parent_key == "kitchen#1") partitionUnderTheRoom = true;
    }
    h.check("K4_the_kitchens_walls_belong_to_the_room_and_no_house_sized_kitchen_stands_at_the_root", !houseSizedContainer && partitionUnderTheRoom);
    // and they reach the floor above: as tall as the storey they stand on (they stood 2.7 m in a 3 m storey until 2026-10-03)
    double partitionTall = 0.0;
    for (const auto& e : after5.plan.entities)
      if (e.key == "layout/kitchen#1/access") {
        const auto& c = e.components;
        partitionTall = c.contains("bounding") ? c["bounding"].value("z", 0.0) : c.contains("geometry") ? c["geometry"].value("z", 0.0) : 0.0;
      }
    const double groundTall = gf != built5.end() && gf->second.has("height") ? gf->second.m.at("height") : 0.0;
    h.check("K4_the_kitchens_walls_are_as_tall_as_its_floor", partitionTall > 0.0 && std::fabs(partitionTall - groundTall) < 1e-6, Round(partitionTall) + " m in a " + Round(groundTall) + " m storey");
  }

  // ---- back: the reverse diff gives the previous structure; undoing the change's transactions gives the previous
  //      world exactly, ids included (the kill test's "undo restores the previous world")
  {
    LogSink again; nexa::creation::SynthesisState s3; { nexa::creation::Synthesiser synth(before.plan, again, none); synth.runAll(s3); }
    const auto fwd = nexa::creation::regenerate(before.plan, after.plan, s3, again, none);
    const std::size_t n = fwd.transactions.size();
    for (std::size_t i = 0; i < n; ++i) again.log.undo(again.world);
    h.check("U1_undoing_the_changes_transactions_restores_the_previous_world_exactly", fwd.ok && n > 0 && again.world.contentHash() == hashBefore,
            std::to_string(n) + " transactions undone; hash " + std::to_string(again.world.contentHash()) + " vs " + std::to_string(hashBefore));
    const auto back = nexa::creation::regenerate(after.plan, before.plan, state, sink, none);
    h.check("U2_the_reverse_diff_gives_the_previous_structure", back.ok && Structure(sink.world) == structureBefore, back.error_code + " " + back.detail);
  }
  // ---- S, the owner's 13:04 sentences (2026-10-02) said one after another and applied as differences, the way the
  //      Studio applies them: after every one the standing world must have the structure a full build of the same
  //      understanding gives. The pictures of 2026-10-03 (owner1304-1920x1080-20261003-182950, step 4 on) showed a
  //      white piece beside a window that the full rebuild of 2026-10-02 never had: this is the check that finds it.
  {
    static const char* kOwnerSentences[] = {"make the walls bigger", "add four windows in the walls", "put a chimney on the roof",
                                            "add a kitchen on the ground floor", "make the Roof flat", "Increase the height of the ground floor by 0.5 m.",
                                            "Make the ground-floor walls bigger.", "add 2 window in first floor in back side of home", "make the chimney bigger"};
    auto onlyIn = [](const std::string& a, const std::string& b) {   // lines of a that b lacks, the first few
      std::set<std::string> have; std::size_t p = 0; while (p < b.size()) { const std::size_t e = b.find('\n', p); have.insert(b.substr(p, e - p)); if (e == std::string::npos) break; p = e + 1; }
      std::string out; int n = 0; p = 0;
      while (p < a.size() && n < 4) { const std::size_t e = a.find('\n', p); const std::string line = a.substr(p, e - p); if (!have.count(line)) { out += "  " + line.substr(0, 220) + "\n"; ++n; } if (e == std::string::npos) break; p = e + 1; }
      return out;
    };
    UnderstandingResult cur = u;
    LogSink live; nexa::creation::SynthesisState ls; { nexa::creation::Synthesiser synth(before.plan, live, none); synth.runAll(ls); }
    nexa::planning::CreationPlan livePlan = before.plan;
    int rev = 10, turn = 0;
    for (const char* s : kOwnerSentences) {
      ++turn;
      const nexa::application::BuiltSizes b = nexa::application::builtSizesOf(livePlan);
      UnderstandingResult trial = cur;
      const Amendment am = amendUnderstanding(trial.validated.graph, s, &b);
      const std::string tag = "S" + std::to_string(turn) + "_" + std::string(s).substr(0, 24);
      if (!am.applied) { h.check(tag + "_is_applied", false, am.problem); continue; }
      trial.validated = WorldPlanningService::revalidate(trial.validated);
      const PlanOutcome o = planned(trial, ++rev);
      if (!o.ok || !o.gate.passed) { h.check(tag + "_is_admitted", false, o.detail); continue; }
      const auto rg = nexa::creation::regenerate(livePlan, o.plan, ls, live, none);
      LogSink full; nexa::creation::SynthesisState fs; { nexa::creation::Synthesiser synth(o.plan, full, none); synth.runAll(fs); }
      const std::string A = Structure(live.world), B = Structure(full.world);
      h.check(tag + "_applied_as_a_difference_gives_the_world_a_full_build_gives", rg.ok && A == B,
              rg.error_code + rg.detail + " | " + std::to_string(rg.diff.added.size()) + " added, " + std::to_string(rg.diff.removed.size()) + " removed, " + std::to_string(rg.diff.changed.size()) + " changed, "
              + std::to_string(rg.diff.repositioned.size()) + " repositioned\n only in the regenerated world:\n" + onlyIn(A, B) + " only in the full build:\n" + onlyIn(B, A));
      cur = trial; livePlan = o.plan;
    }
  }
  // ---- U3-U6, N8 step 3: the revisions of what NEXA understood, and the world's log taking a whole change back and
  //      putting it back - the way the Studio and `nexa converse` do it
  {
    LogSink w; nexa::creation::SynthesisState s0; { nexa::creation::Synthesiser synth(before.plan, w, none); synth.runAll(s0); }
    nexa::application::RevisionHistory<nexa::creation::SynthesisState> revs(4);
    revs.start({"", u, before.plan, s0, {}, w.log.newest()});
    const std::uint64_t h0 = w.world.contentHash();
    const std::string u0 = toJson(u.validated.graph).dump();
    h.check("U3_with_only_the_first_build_there_is_nothing_to_take_back_or_put_back", revs.toTakeBack() == nullptr && revs.toPutBack() == nullptr);
    nexa::creation::SynthesisState s1 = revs.current().built;
    const auto fwd = nexa::creation::regenerate(before.plan, after.plan, s1, w, none);
    revs.push({"Make the first floor 50 cm taller.", v, after.plan, s1, fwd.transactions, w.log.newest()});
    const std::uint64_t h1 = w.world.contentHash();
    const auto* leaving = revs.toTakeBack();
    const bool undone = leaving && w.log.undoGroup(w.world, leaving->transactions).has_value();
    if (undone) revs.tookBack();
    h.check("U3_taking_the_sentence_back_undoes_its_whole_change_the_world_is_exactly_as_before_and_so_is_what_nexa_understands",
            fwd.ok && undone && w.world.contentHash() == h0 && revs.cursor() == 0 && toJson(revs.current().understanding.validated.graph).dump() == u0,
            std::to_string(fwd.transactions.size()) + " transactions; hash " + std::to_string(w.world.contentHash()) + " vs " + std::to_string(h0));
    const auto* returning = revs.toPutBack();
    const bool redone = returning && w.log.redoGroup(w.world, returning->transactions).has_value();
    if (redone) revs.putBack();
    h.check("U4_putting_it_back_redoes_it_and_the_world_is_exactly_as_after_it", redone && w.world.contentHash() == h1 && revs.cursor() == 1 && w.log.newest() == revs.current().log_top);
    // something changed on the world after the sentence: taking the sentence back would undo that too, so nothing moves
    {
      nexa::transactions::WorldChangeSet cs; cs.description = "a change made on the world itself";
      cs.ops.push_back(nexa::transactions::ops::rename(revs.current().built.ids.begin()->second, "renamed by hand"));
      const bool applied = w.log.apply(w.world, cs).ok();
      const std::uint64_t h2 = w.world.contentHash();
      h.check("U5_a_change_that_is_not_the_newest_is_not_taken_back_and_nothing_moves",
              applied && w.log.newest() != revs.current().log_top && !w.log.undoGroup(w.world, revs.current().transactions).has_value() && w.world.contentHash() == h2);
      w.log.undo(w.world);
      h.check("U5_once_the_newer_change_is_undone_the_sentence_is_the_newest_again", w.log.onTop(revs.current().transactions) && w.log.newest() == revs.current().log_top && w.world.contentHash() == h1);
    }
    // a new sentence after taking one back drops what was taken back, as every undo history does
    {
      const auto* again = revs.toTakeBack();
      const bool back = again && w.log.undoGroup(w.world, again->transactions).has_value();
      if (back) revs.tookBack();
      nexa::creation::SynthesisState s3 = revs.current().built;
      UnderstandingResult g = u; amendUnderstanding(g.validated.graph, "Make the ground floor 50 cm taller.", &built);
      g.validated = WorldPlanningService::revalidate(g.validated);
      const PlanOutcome other = planned(g, 40);
      const auto r3 = nexa::creation::regenerate(before.plan, other.plan, s3, w, none);
      revs.push({"Make the ground floor 50 cm taller.", g, other.plan, s3, r3.transactions, w.log.newest()});
      h.check("U6_a_new_sentence_after_taking_one_back_drops_what_was_taken_back", back && r3.ok && revs.toPutBack() == nullptr && revs.size() == 2 && w.log.redoSize() == 0);
    }
    // the kept revisions are bounded: the oldest go first
    {
      for (int i = 0; i < 6; ++i) { nexa::application::RevisionHistory<nexa::creation::SynthesisState>::Revision r; r.sentence = "sentence " + std::to_string(i); revs.push(r); }
      h.check("U6_at_most_the_kept_number_of_revisions_is_held", revs.size() == 4 && revs.cursor() == 3 && revs.current().sentence == "sentence 5" && revs.toTakeBack() != nullptr);
    }
  }
  // ---- P1-P3, N8 step 5: a window put where the person says. The owner's own sentence of 2026-10-02, "add 2 window in
  //      first floor in back side of home", was answered "NEXA cannot yet place them exactly ... or choose the floor".
  //      Now the two new windows stand in the first floor's back wall, every other window stays where it was, and the
  //      change touches the first floor's back wall and nothing else.
  {
    std::string winId; for (const auto& p : u.validated.graph.parts) if (p.role == PartRole::Opening && p.name.find("indow") != std::string::npos) winId = p.id;
    auto copiesOf = [&](const nexa::planning::CreationPlan& plan) {
      std::map<std::string, std::string> parentOf;   // copy key -> the run it stands in
      for (const auto& e : plan.entities) if (e.key == winId || e.key.rfind(winId + "#", 0) == 0) parentOf[e.key] = e.parent_key;
      return parentOf;
    };
    UnderstandingResult g = u;
    const Amendment ap = amendUnderstanding(g.validated.graph, "add 2 window in first floor in back side of home", &built);
    std::string said; for (const auto& l : ap.explanation) said += l + " ";
    h.check("P1_the_owners_sentence_is_read_with_its_floor_and_side", ap.applied && said.find("They go on the First Floor, at the back.") != std::string::npos && said.find("cannot yet") == std::string::npos, ap.problem + " | " + said);
    g.validated = WorldPlanningService::revalidate(g.validated);
    const PlanOutcome placedPlan = planned(g, 60);
    const auto was = copiesOf(before.plan), now = copiesOf(placedPlan.plan);
    int newOnBack = 0, keptWhere = 0, moved = 0;
    for (const auto& [key, run] : now) {
      const auto w = was.find(key);
      if (w == was.end()) { if (run.size() >= 8 && run.compare(run.size() - 8, 8, "/north_1") == 0) ++newOnBack; }
      else if (w->second == run) ++keptWhere; else ++moved;
    }
    h.check("P1_the_two_new_windows_stand_in_the_first_floors_back_wall_and_every_other_window_where_it_was",
            placedPlan.ok && newOnBack == 2 && moved == 0 && keptWhere == static_cast<int>(was.size()) && !winId.empty(),
            winId + ": " + std::to_string(newOnBack) + " new on the back of the first floor, " + std::to_string(keptWhere) + " kept, " + std::to_string(moved) + " moved");
    // P1b (owner's runs of 2026-10-19 13:04 and 15:35): "add window 2" is two windows, read exactly as "add 2 window";
    // no part called "window 2" is made. Said with the floor and the side, both are placed alike; said with neither,
    // NEXA ASKS which floor and which side - it never picks a wall on a two-floor, four-sided home (the mistakes file,
    // 2026-10-19: a test that asserts "applied" on an under-specified sentence is a wrong test)
    {
      auto windowsIn = [&](const nexa::knowledge::PhysicalGraph& gr) { int n = 0; for (const auto& p : gr.parts) if (p.role == PartRole::Opening && p.name.find("indow") != std::string::npos) n += std::max(1, p.count); return n; };
      auto hasPartNamed = [&](const nexa::knowledge::PhysicalGraph& gr, const std::string& nm) { for (const auto& p : gr.parts) if (p.name == nm) return true; return false; };
      UnderstandingResult ga = u, gb = u;
      const Amendment aa = amendUnderstanding(ga.validated.graph, "add window 2 in first floor in back side of home", &built);
      const Amendment ab = amendUnderstanding(gb.validated.graph, "add 2 window in first floor in back side of home", &built);
      std::string saidA; for (const auto& l : aa.explanation) saidA += l + " ";
      h.check("P1b_a_number_after_the_thing_is_its_count", aa.applied && ab.applied && windowsIn(ga.validated.graph) == windowsIn(gb.validated.graph) && windowsIn(ga.validated.graph) == windowsIn(u.validated.graph) + 2
              && !hasPartNamed(ga.validated.graph, "window 2") && saidA.find("They go on the First Floor, at the back.") != std::string::npos, saidA);
      UnderstandingResult gc = u;
      const Amendment ac = amendUnderstanding(gc.validated.graph, "add window 2", &built);
      std::string saidC; for (const auto& l : ac.explanation) saidC += l + " ";
      h.check("P1b_add_window_2_alone_is_made_where_NEXA_reasons_and_said_why_owner_ruling_2026_10_22",
              ac.applied && !ac.ask.open() && ac.assumed.open() && saidC.find("NEXA chose where: ") != std::string::npos
              && windowsIn(gc.validated.graph) == windowsIn(u.validated.graph) + 2, saidC + ac.problem);
    }
    const PlanDiff pd = nexa::creation::diffPlans(before.plan, placedPlan.plan);
    bool onlyThere = !pd.empty();
    std::map<std::string, const nexa::planning::PlannedEntity*> after6; for (const auto& e : placedPlan.plan.entities) after6[e.key] = &e;
    auto onTheBackWall = [&](const std::string& key) { const auto it = after6.find(key); return key.find("/north_1") != std::string::npos || (it != after6.end() && it->second->parent_key.find("/north_1") != std::string::npos); };
    std::string elsewhere;
    for (const auto& c : pd.changed) if (!onTheBackWall(c.key)) { onlyThere = false; elsewhere += c.key + " "; }
    for (const auto& k : pd.added) if (!onTheBackWall(k)) { onlyThere = false; elsewhere += k + " "; }
    h.check("P2_the_change_touches_the_first_floors_back_wall_and_nothing_else", onlyThere && pd.removed.empty(), elsewhere);
    // saved and read back, the placement is still there (the understanding carries it, not the Studio)
    const nexa::knowledge::PhysicalGraph& gg = g.validated.graph; PhysicalGraph back;
    const auto readBack = nexa::knowledge::fromJson(nexa::knowledge::toJson(gg), back);
    const PhysicalPart* wb = back.part(winId);
    h.check("P3_the_placement_is_kept_in_what_nexa_understands_and_survives_saving", readBack.problems.empty() && wb && wb->placed.size() == 1 && wb->placed[0].count == 2
            && wb->placed[0].level == "first_floor" && wb->placed[0].side == "back");
    // a side alone, on a home with two floors: the side said is kept and the floor is what NEXA assumes, and says (the
    // owner's ruling of 2026-10-22; from 2026-10-19 until then it was asked)
    UnderstandingResult s = u;
    const Amendment as = amendUnderstanding(s.validated.graph, "add a window at the back", &built);
    std::string saidS; for (const auto& l : as.explanation) saidS += l + " ";
    h.check("P3_a_side_alone_keeps_the_side_and_the_floor_is_assumed_and_said", as.applied && as.assumed.open() && as.assumed.missing.size() == 1 && as.assumed.missing[0] == "level"
            && saidS.find("at the back.") != std::string::npos && saidS.find("NEXA chose where: ") != std::string::npos, saidS + as.problem);
  }

  // ---- C1-C4, N8 step 5: a sentence the rules do not read, asked of the model in a closed form. A stand-in model gives
  //      the answers here (the real one is measured on the 7B, see the weekly file); what is proven is the form - every
  //      answer a choice from lists built from the understanding - and that only a sentence the rules apply comes back.
  {
    struct Canned final : nexa::intent::IStructuredTextModel {
      std::string answer; nexa::foundation::Json lastSchema; std::string lastUser;
      nexa::intent::ModelResponse completeJson(const std::string&, const std::string& user) override { lastUser = user; return {true, answer, "", ""}; }
      nexa::intent::ModelResponse completeJson(const std::string& i, const std::string& user, const nexa::foundation::Json& schema) override { lastSchema = schema; return completeJson(i, user); }
    } model;
    const PhysicalGraph& gr = u.validated.graph;
    const std::string unread = "I'd like the upstairs to sit half a metre higher";
    UnderstandingResult probe = u;
    const Amendment ar = amendUnderstanding(probe.validated.graph, unread, &built);
    h.check("C1_the_sentence_is_one_the_rules_do_not_read", !ar.understood && !ar.applied, ar.problem);
    model.answer = R"({"action":"resize","part":"first_floor","measure":"height","direction":"more","amount":50,"unit":"cm","shape":"none","count":0})";
    const auto r1 = nexa::application::askClosed(model, gr, unread);
    std::size_t enumParts = 0; bool everyPart = true;
    if (model.lastSchema.contains("properties")) { const auto& e = model.lastSchema["properties"]["part"]["enum"]; enumParts = e.size(); for (const auto& p : gr.parts) if (std::find(e.begin(), e.end(), p.id) == e.end()) everyPart = false; }
    h.check("C2_every_answer_is_a_choice_the_part_one_of_the_parts_there_are", enumParts == gr.parts.size() + 1 && everyPart && model.lastSchema["required"].size() == 8, std::to_string(enumParts));
    UnderstandingResult c = u;
    const Amendment ac = r1.ok ? amendUnderstanding(c.validated.graph, r1.sentence, &built) : Amendment{};
    h.check("C3_the_reading_is_a_sentence_the_rules_apply", r1.ok && r1.sentence == "make the First Floor 50 cm taller" && ac.applied && ac.part_id == "first_floor", r1.why + " | " + r1.sentence + " | " + ac.problem);
    model.answer = R"({"action":"resize","part":"a_new_garage","measure":"size","direction":"more","amount":0,"unit":"none","shape":"none","count":0})";
    const auto r2 = nexa::application::askClosed(model, gr, unread);
    model.answer = R"({"action":"none","part":"none","measure":"none","direction":"none","amount":0,"unit":"none","shape":"none","count":0})";
    const auto r3 = nexa::application::askClosed(model, gr, "build me a car");
    model.answer = "Sure! I think you want the first floor higher.";
    const auto r4 = nexa::application::askClosed(model, gr, unread);
    h.check("C4_a_part_that_is_not_there_no_change_or_free_text_gives_no_reading_and_never_a_new_thing", !r2.ok && !r3.ok && !r4.ok, r2.why + " | " + r3.why + " | " + r4.why);
  }

  // ---- I1-I4, N8 step 4: what a change did, in a person's words - the parts and floors it touched, and "Nothing else."
  {
    const std::string kill = nexa::creation::impactOf(diff, before.plan, after.plan).words();
    std::printf("IMPACT %s\n", kill.c_str());
    h.check("I1_the_kill_sentence_is_said_as_the_first_floors_walls_and_the_roof_and_nothing_else",
            kill.find("the Walls on the First Floor") != std::string::npos && kill.find("the Roof") != std::string::npos && kill.find("Ground Floor") == std::string::npos
            && kill.size() >= std::string("Nothing else.").size() && kill.compare(kill.size() - std::string("Nothing else.").size(), std::string::npos, "Nothing else.") == 0, kill);
    // no plan key, no number sign, no word of the code reaches the person
    bool plain = kill.find('_') == std::string::npos && kill.find('#') == std::string::npos && kill.find('/') == std::string::npos;
    for (const char* jargon : {"entity", "entities", "storey", "level", "plan", "key", "diff", "component", "transaction"})
      if (nexa::planning::vocabulary::hasWord(kill, {jargon})) plain = false;
    h.check("I2_the_words_are_plain", plain, kill);
    UnderstandingResult g = u; amendUnderstanding(g.validated.graph, "Make the ground floor 50 cm taller.", &built);
    g.validated = WorldPlanningService::revalidate(g.validated);
    const PlanOutcome ground = planned(g, 50);
    const std::string moved = nexa::creation::impactOf(nexa::creation::diffPlans(before.plan, ground.plan), before.plan, ground.plan).words();
    std::printf("IMPACT %s\n", moved.c_str());
    h.check("I3_the_ground_floor_taller_names_both_floors_walls_the_staircase_and_the_roof",
            moved.find("the Walls on the Ground Floor and the First Floor") != std::string::npos && moved.find("staircase") != std::string::npos && moved.find("the Roof") != std::string::npos, moved);
    const std::string would = nexa::creation::impactOf(diff, before.plan, after.plan).words(true);
    h.check("I3_a_change_not_yet_made_is_said_as_one_that_would_be", would.rfind("This would change ", 0) == 0, would);
    // a room's walls are said as the room: "the kitchen", never the name of one of its walls (the CLI run of 20:51)
    {
      UnderstandingResult k = u; amendUnderstanding(k.validated.graph, "add a kitchen on the ground floor", &built);
      k.validated = WorldPlanningService::revalidate(k.validated);
      const PlanOutcome withKitchen = planned(k, 51);
      const nexa::application::BuiltSizes builtK = nexa::application::builtSizesOf(withKitchen.plan);
      UnderstandingResult k2 = k; amendUnderstanding(k2.validated.graph, "Make the ground floor 50 cm taller.", &builtK);
      k2.validated = WorldPlanningService::revalidate(k2.validated);
      const PlanOutcome taller = planned(k2, 52);
      const std::string room = nexa::creation::impactOf(nexa::creation::diffPlans(withKitchen.plan, taller.plan), withKitchen.plan, taller.plan).words();
      std::printf("IMPACT %s\n", room.c_str());
      h.check("I5_a_rooms_walls_are_said_as_the_room", room.find("kitchen on the Ground Floor") != std::string::npos && room.find("interior wall") == std::string::npos, room);
    }
    h.check("I4_what_would_change_if_gives_back_the_change_it_asks_about",
            nexa::intent::hypotheticalChange("What would change if I make the first floor 50 cm taller?") == "make the first floor 50 cm taller"
            && nexa::intent::hypotheticalChange("what happens if we were to add a chimney on the roof") == "add a chimney on the roof"
            && nexa::intent::hypotheticalChange("what if the roof is flat") == "the roof is flat"
            && nexa::intent::hypotheticalChange("make the first floor 50 cm taller").empty() && nexa::intent::hypotheticalChange("what is the roof made of").empty());
  }
  // ---- V1-V7 (2026-10-14): the ONE change path the Studio and the CLI run (nexa::revision) - a sentence applied as a
  //      difference, taken back and put back, refused without a trace, undone as one when the world fails part-way;
  //      "what would change if" and the model's reading answered from a copy and offered, never applied
  {
    const nexa::revision::Planner plan = [&](nexa::knowledge::ValidatedPhysicalGraph& g, int rev) { CompletionReport r; return service.planWithCompletion(g, {}, {}, r, rev); };
    RevisionSink w; nexa::creation::SynthesisState s0; { nexa::creation::Synthesiser synth(before.plan, w, none); synth.runAll(s0); }
    nexa::revision::Revisions revs;
    revs.start({"", u, before.plan, s0, {}, w.log.newest()});
    const std::uint64_t h0 = w.world.contentHash();
    const std::string u0 = toJson(u.validated.graph).dump();
    UnderstandingResult t1 = u; amendUnderstanding(t1.validated.graph, "Make the first floor 50 cm taller.", &built);
    nexa::revision::revalidateAmended(t1.validated);
    const nexa::revision::ChangeOutcome c1 = nexa::revision::changeByDiff("Make the first floor 50 cm taller.", t1, 2, plan, revs, w, none);
    const std::uint64_t h1 = w.world.contentHash();
    h.check("V1_the_shared_change_path_applies_the_kill_sentence_as_a_difference_and_keeps_a_revision",
            c1.applied() && h1 != h0 && revs.size() == 2 && revs.cursor() == 1 && c1.words.find("the Walls on the First Floor") != std::string::npos
            && c1.words.find("Nothing else.") != std::string::npos && c1.regeneration.diff.added.empty() && !c1.regeneration.transactions.empty() && revs.current().log_top == w.log.newest(),
            c1.message + " | " + c1.words);
    const nexa::application::RevisionMove back = nexa::application::undoRevision(revs, w);
    h.check("V2_taking_it_back_through_the_shared_function_gives_the_exact_world_and_understanding_before",
            back.moved() && back.sentence == "Make the first floor 50 cm taller" && back.transactions == c1.regeneration.transactions.size() && w.world.contentHash() == h0 && revs.cursor() == 0
            && toJson(revs.current().understanding.validated.graph).dump() == u0
            && nexa::application::takenBackWords(back.sentence) == "Taken back: \"Make the first floor 50 cm taller\". The home is as it was.",
            "hash " + std::to_string(w.world.contentHash()) + " vs " + std::to_string(h0));
    const nexa::application::RevisionMove fwd = nexa::application::redoRevision(revs, w);
    h.check("V2_putting_it_back_gives_the_exact_world_after", fwd.moved() && w.world.contentHash() == h1 && revs.cursor() == 1 && nexa::application::putBackWords(fwd.sentence) == "Put back: \"Make the first floor 50 cm taller\".");
    h.check("V2_with_nothing_more_to_put_back_nothing_moves", nexa::application::redoRevision(revs, w).result == nexa::application::RevisionMove::Result::NothingToMove && w.world.contentHash() == h1);
    {   // something changed on the world after the sentence: the sentence is not the newest, and nothing moves
      nexa::transactions::WorldChangeSet cs; cs.description = "a change made on the world itself";
      cs.ops.push_back(nexa::transactions::ops::rename(revs.current().built.ids.begin()->second, "renamed by hand"));
      const bool applied = w.log.apply(w.world, cs).ok(); const std::uint64_t h2 = w.world.contentHash();
      const nexa::application::RevisionMove blocked = nexa::application::undoRevision(revs, w);
      h.check("V3_a_sentence_that_is_not_the_newest_change_is_not_taken_back_and_nothing_moves",
              applied && blocked.result == nexa::application::RevisionMove::Result::NotNewest && w.world.contentHash() == h2 && revs.cursor() == 1);
      w.log.undo(w.world);
      h.check("V3_once_the_newer_change_is_undone_the_sentence_is_the_newest_again", w.world.contentHash() == h1 && w.log.newest() == revs.current().log_top);
    }
    {   // a plan that is refused changes nothing and keeps no revision
      UnderstandingResult t2 = revs.current().understanding; amendUnderstanding(t2.validated.graph, "Make the ground floor 50 cm taller.", &built);
      nexa::revision::revalidateAmended(t2.validated);
      const nexa::revision::Planner refusing = [&](nexa::knowledge::ValidatedPhysicalGraph& g, int rev) { PlanOutcome o = plan(g, rev); o.ok = false; o.detail = "refused on purpose"; return o; };
      const nexa::revision::ChangeOutcome c2 = nexa::revision::changeByDiff("Make the ground floor 50 cm taller.", t2, 3, refusing, revs, w, none);
      h.check("V4_a_refused_plan_changes_nothing_and_keeps_no_revision",
              c2.result == nexa::revision::ChangeOutcome::Result::Refused && c2.message.find("refused on purpose") != std::string::npos && w.world.contentHash() == h1 && revs.size() == 2 && revs.cursor() == 1, c2.message);
    }
    {   // the world fails part-way through a change of several transactions: what was applied is undone as one
      UnderstandingResult t3 = revs.current().understanding; amendUnderstanding(t3.validated.graph, "add a kitchen on the ground floor", &built);
      nexa::revision::revalidateAmended(t3.validated);
      FailingSink failing(w, 3);   // the third write of the regeneration is refused; two had been applied
      const nexa::revision::ChangeOutcome c3 = nexa::revision::changeByDiff("add a kitchen on the ground floor", t3, 4, plan, revs, failing, none);
      h.check("V5_a_change_the_world_fails_part_way_is_undone_as_one_and_the_home_is_exactly_as_it_was",
              c3.result == nexa::revision::ChangeOutcome::Result::NotApplied && c3.rolled_back && failing.submits == 3 && c3.regeneration.transactions.size() == 2
              && w.world.contentHash() == h1 && revs.size() == 2 && revs.cursor() == 1 && w.log.newest() == revs.current().log_top,
              c3.message + " | writes " + std::to_string(failing.submits) + ", applied " + std::to_string(c3.regeneration.transactions.size()) + " | hash " + std::to_string(w.world.contentHash()) + " vs " + std::to_string(h1));
      UnderstandingResult t4 = revs.current().understanding; amendUnderstanding(t4.validated.graph, "add a kitchen on the ground floor", &built);
      nexa::revision::revalidateAmended(t4.validated);
      const nexa::revision::ChangeOutcome c4 = nexa::revision::changeByDiff("add a kitchen on the ground floor", t4, 5, plan, revs, w, none);
      h.check("V5_the_same_change_on_a_world_that_does_not_fail_is_applied_in_full_afterwards",
              c4.applied() && c4.regeneration.transactions.size() >= 3 && revs.size() == 3 && c4.words.find("kitchen") != std::string::npos, c4.message + " | " + c4.words);
      nexa::application::undoRevision(revs, w);
      h.check("V5_and_taken_back_again_exactly", w.world.contentHash() == h1 && revs.cursor() == 1);
    }
    {   // "what would change if": answered from a copy, the sentence offered, nothing changed
      const auto& now = revs.current();
      const nexa::revision::WhatWouldChange ww = nexa::revision::whatWouldChange("make the ground floor 50 cm taller", now.understanding, now.plan, nexa::application::builtSizesOf(now.plan), 9, plan);
      h.check("V6_what_would_change_if_answers_from_a_copy_offers_the_sentence_and_changes_nothing",
              ww.wouldApply() && ww.offered == "make the ground floor 50 cm taller" && ww.reply.find("Nothing has changed yet") != std::string::npos && ww.reply.find("the Roof") != std::string::npos
              && !ww.diff.changed.empty() && w.world.contentHash() == h1 && revs.cursor() == 1 && revs.toPutBack() != nullptr   // the kitchen taken back above is still there to put back: a question drops nothing
              && toJson(revs.current().understanding.validated.graph).dump() == toJson(now.understanding.validated.graph).dump(),
              ww.reply);
      const nexa::revision::WhatWouldChange refused = nexa::revision::whatWouldChange("make the first floor 50 metres taller", now.understanding, now.plan, nexa::application::builtSizesOf(now.plan), 9, plan);
      h.check("V6_a_change_nexa_would_refuse_is_answered_with_the_refusal_and_not_offered",
              !refused.wouldApply() && refused.reply.find("would answer") != std::string::npos && refused.reply.find("too tall") != std::string::npos && w.world.contentHash() == h1, refused.reply);
    }
    {   // the model's reading: checked by the rules on a copy and offered, never applied
      const auto& now = revs.current(); const nexa::application::BuiltSizes b = nexa::application::builtSizesOf(now.plan);
      nexa::application::ClosedReading r; r.ok = true; r.sentence = "make the First Floor 50 cm taller";
      const nexa::application::ReadingOffer o1 = nexa::application::offerReading("buddy make the first floor 50 cm taller", r, now.understanding.validated.graph, &b, "click it");
      nexa::application::ClosedReading bad; bad.ok = false; bad.why = "the model could not tell what to change either";
      const nexa::application::ReadingOffer o2 = nexa::application::offerReading("make it house without roof", bad, now.understanding.validated.graph, &b, "click it");
      nexa::application::ClosedReading tall; tall.ok = true; tall.sentence = "make the First Floor 50 metres taller";
      const nexa::application::ReadingOffer o3 = nexa::application::offerReading("fifty metres more please", tall, now.understanding.validated.graph, &b, "say it");
      h.check("V7_the_models_reading_is_checked_by_the_rules_on_a_copy_and_offered_never_applied",
              o1.offered && !o1.refusal && o1.sentence == r.sentence
              && o1.reply == "NEXA's reading of \"buddy make the first floor 50 cm taller\": make the First Floor 50 cm taller. Nothing has changed yet; click it to make the change."
              && !o2.offered && o2.refusal && o2.reply.find("could not tell what you meant") != std::string::npos
              && !o3.offered && o3.refusal && o3.reply.find("NEXA cannot do that") != std::string::npos && o3.reply.find("too tall") != std::string::npos
              && w.world.contentHash() == h1 && toJson(now.understanding.validated.graph).dump() == toJson(revs.current().understanding.validated.graph).dump(),
              o1.reply + " | " + o2.reply + " | " + o3.reply);
    }
    {   // a part that goes and comes back in another form is said as rebuilt; a change already so is said so and not offered
      const auto& now = revs.current(); const nexa::application::BuiltSizes b = nexa::application::builtSizesOf(now.plan);
      UnderstandingResult flatU = now.understanding; amendUnderstanding(flatU.validated.graph, "make the roof flat", &b);
      nexa::revision::revalidateAmended(flatU.validated);
      const PlanOutcome flat = plan(flatU.validated, 70);
      const std::string rebuilt = nexa::creation::impactOf(nexa::creation::diffPlans(now.plan, flat.plan), now.plan, flat.plan).words(true);
      h.check("V8_a_roof_made_flat_is_said_as_rebuilt_not_added_and_removed",
              flat.ok && rebuilt.find("rebuild the Roof (") != std::string::npos && rebuilt.find(" become ") != std::string::npos && rebuilt.find("add the Roof") == std::string::npos && rebuilt.find("Nothing else.") != std::string::npos, rebuilt);
      const nexa::revision::WhatWouldChange already = nexa::revision::whatWouldChange("make the roof flat", flatU, flat.plan, nexa::application::builtSizesOf(flat.plan), 71, plan);
      h.check("V8_what_would_change_if_on_something_already_so_says_so_and_offers_nothing",
              !already.wouldApply() && already.reply.find("already") != std::string::npos && already.reply.find("nothing that is built would change") != std::string::npos, already.reply);
    }
    {   // N9 step 2 (2026-10-18): a change by difference keeps the build story; what moved moves in it; take back restores it
      auto worldZ = [&](Id id) { double z = 0.0; int guard = 0; while (id != nexa::foundation::kNoId && w.world.hasEntity(id) && guard++ < 64) { const auto& e = w.world.entity(id); z += e.local.position.z; id = e.parent; } return z; };
      auto keysOf = [&](Id id) { std::vector<std::pair<double, double>> ks; for (const auto& k : w.world.timeline().keys) if (k.target == id && k.var == "built") { double v = 0.0; nexa::foundation::propertyNumber(k.value, v); ks.push_back({k.t, v}); } std::sort(ks.begin(), ks.end()); return ks; };
      auto builtAt = [&](Id id, double t) { const auto snap = nexa::behaviour::stateAt(w.world, t); const auto it = snap.states.find(id); if (it == snap.states.end()) return -1.0; const auto* v = it->second.find("built"); double x = -1.0; if (v) nexa::foundation::propertyNumber(*v, x); return x; };
      const auto& now = revs.current();
      std::string roofKey, groundWallKey, upperWallKey;
      for (const auto& e : now.plan.entities) {
        if (!e.components.contains("geometry") || !e.components.contains("construction")) continue;
        const std::string part = nexa::creation::schedule_detail::partOf(e);
        if (part == "roof_2" && roofKey.empty()) roofKey = e.key;
        if (part == "walls_2" && e.components.value("on_storey", std::string()) == "ground_floor" && groundWallKey.empty()) groundWallKey = e.key;
        if (part == "walls_2" && e.components.value("on_storey", std::string()) == "first_floor" && upperWallKey.empty()) upperWallKey = e.key;
      }
      const bool found = !roofKey.empty() && !groundWallKey.empty() && !upperWallKey.empty() && now.built.ids.count(roofKey) && now.built.ids.count(groundWallKey) && now.built.ids.count(upperWallKey);
      h.check("V9_the_built_home_has_a_roof_piece_and_wall_pieces_on_both_storeys_with_slots", found, roofKey + " " + groundWallKey + " " + upperWallKey);
      if (found) {
        const Id roof = now.built.ids.at(roofKey), gw = now.built.ids.at(groundWallKey), uw = now.built.ids.at(upperWallKey);
        const double roofZBefore = worldZ(roof); const auto roofKeysBefore = keysOf(roof), gwKeysBefore = keysOf(gw);
        const std::uint64_t hBefore = w.world.contentHash();
        h.check("V9_every_scheduled_piece_has_three_built_keys_in_the_world", roofKeysBefore.size() == 3 && gwKeysBefore.size() == 3 && roofKeysBefore[0].first == 0.0 && roofKeysBefore[2].second == 1.0,
                std::to_string(roofKeysBefore.size()) + " / " + std::to_string(gwKeysBefore.size()));
        const nexa::application::BuiltSizes built5n = nexa::application::builtSizesOf(now.plan);
        UnderstandingResult t5 = now.understanding; amendUnderstanding(t5.validated.graph, "Make the ground floor 50 cm taller.", &built5n);
        nexa::revision::revalidateAmended(t5.validated);
        const nexa::revision::ChangeOutcome c5 = nexa::revision::changeByDiff("Make the ground floor 50 cm taller.", t5, 80, plan, revs, w, none);
        const auto uwSlot = [&]() { for (const auto& e : revs.current().plan.entities) if (e.key == upperWallKey) return e.components.value("construction", Json()); return Json(); }();
        const double mid = uwSlot.is_object() ? (uwSlot.value("start_s", 0.0) + uwSlot.value("end_s", 0.0)) / 2.0 : -1.0;
        h.check("V9_after_the_ground_floor_grows_the_roof_stands_half_a_metre_higher_in_the_same_slot_of_the_build",
                c5.applied() && std::fabs(worldZ(roof) - roofZBefore - 0.5) < 1e-6 && keysOf(roof) == roofKeysBefore && keysOf(gw) == gwKeysBefore,
                c5.message + " | roof z " + std::to_string(roofZBefore) + " -> " + std::to_string(worldZ(roof)) + " | roof keys " + std::to_string(keysOf(roof).size()));
        h.check("V9_half_way_through_its_slot_an_upper_wall_piece_is_half_built", mid > 0.0 && std::fabs(builtAt(uw, mid) - 0.5) < 1e-6, std::to_string(builtAt(uw, mid)) + " at " + std::to_string(mid));
        h.check("V9_the_world_still_tells_its_build_story_after_the_change", nexa::creation::hasConstructionStory(w.world));
        const nexa::application::RevisionMove back5 = nexa::application::undoRevision(revs, w);
        h.check("V9_taking_the_change_back_restores_the_story_exactly", back5.moved() && w.world.contentHash() == hBefore && keysOf(roof) == roofKeysBefore && std::fabs(worldZ(roof) - roofZBefore) < 1e-9,
                "hash " + std::to_string(w.world.contentHash()) + " vs " + std::to_string(hBefore));
        const nexa::application::BuiltSizes built6n = nexa::application::builtSizesOf(revs.current().plan);
        UnderstandingResult t6 = revs.current().understanding; amendUnderstanding(t6.validated.graph, "add 2 window in first floor in back side of home", &built6n);
        nexa::revision::revalidateAmended(t6.validated);
        const nexa::revision::ChangeOutcome c6 = nexa::revision::changeByDiff("add 2 window in first floor in back side of home", t6, 81, plan, revs, w, none);
        const auto states6 = nexa::behaviour::namedStates(w.world);
        const double lastStage = states6.empty() ? 0.0 : states6.back().t;
        // the two windows themselves are openings: built in the last stage; the wall pieces re-cut around them belong to
        // their wall's storey stage; every added drawn piece has a slot, and none ends after the build
        bool openingsInLastStage = true, everyPieceHasASlot = true;
        std::size_t newWithKeys = 0, newOpenings = 0;
        for (const auto& k : c6.regeneration.diff.added) {
          const auto it = revs.current().built.ids.find(k); if (it == revs.current().built.ids.end()) continue;
          const nexa::planning::PlannedEntity* pe = nullptr; for (const auto& e : revs.current().plan.entities) if (e.key == k) pe = &e;
          if (!pe || !nexa::creation::schedule_detail::drawn(*pe)) continue;
          const auto ks = keysOf(it->second); if (ks.empty()) { everyPieceHasASlot = false; continue; }
          ++newWithKeys; if (ks.back().first > w.world.timeline().duration_s + 1e-9) everyPieceHasASlot = false;
          const bool opening = pe->components.contains("construction") && pe->components.at("construction").value("stage", -1) == static_cast<int>(states6.size()) - 1;
          if (pe->semantic_type.find("window") != std::string::npos || pe->name.find("window") != std::string::npos) { ++newOpenings; if (!opening || ks.back().first < lastStage) openingsInLastStage = false; }
        }
        h.check("V9_pieces_added_later_get_their_slot_in_the_last_stage_of_the_build", c6.applied() && newOpenings >= 2 && openingsInLastStage && everyPieceHasASlot && newWithKeys >= newOpenings,
                c6.message + " | added " + std::to_string(c6.regeneration.diff.added.size()) + ", drawn with keys " + std::to_string(newWithKeys) + ", windows " + std::to_string(newOpenings) + ", last stage at " + std::to_string(lastStage));
      }
    }
  }
  (void)transactionsBefore;
  return h.finish(result);
}
