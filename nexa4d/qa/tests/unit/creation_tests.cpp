// Phase 6 — progressive 4D synthesis. Frozen before the run.
//
// What the roadmap asks this phase to show:
//   - a first meaningful preview inside the workload tier limit (T1 2 s, T2 5 s, T3 10 s)
//   - refinement preserves entity identity
//   - edits the person makes during generation are not overwritten
//   - a failed provider does not destroy completed work
#include <algorithm>
#include <chrono>
#include <string>
#include <vector>

#include "nexa/creation/synthesis.hpp"
#include "nexa/world/world.hpp"
#include "../support/harness.hpp"

using nexa::foundation::Id;
using nexa::foundation::Json;
using namespace nexa::creation;
using nexa::planning::CreationPlan;

// A sink over a plain transaction log: the same interface the live kernel presents, with no renderer and no threads.
struct LogSink final : IWorldSink {
  nexa::world::World world;
  nexa::transactions::TransactionLog log;
  int fail_after = -1;            // -1 never fails; otherwise fail once this many submissions have succeeded
  int submissions = 0;
  nexa::foundation::Result<nexa::transactions::AppliedChange> submit(const nexa::transactions::WorldChangeSet& cs) override {
    if (fail_after >= 0 && submissions >= fail_after) { submissions++; return nexa::foundation::Result<nexa::transactions::AppliedChange>::failure("PROVIDER_FAILED", "injected"); }
    submissions++;
    return log.apply(world, cs);
  }
};

// A plan for a small mechanism: one assembly, two systems, two parts under one of them, links, a real shape per
// part, a material, a limit, and one motion. Nothing here names a domain.
static CreationPlan mechanismPlan() {
  CreationPlan p;
  p.purpose = "turn fuel into motion";
  p.strategy = "parametric-assembly";
  p.provider_id = "test-provider";
  p.entities.push_back({"root", "engine", "physical.assembly", "",
    Json{{"bounding", {{"x", 0.6}, {"y", 0.4}, {"z", 0.5}}}}});
  p.entities.push_back({"block", "block", "physical.part", "root",
    Json{{"bounding", {{"x", 0.5}, {"y", 0.3}, {"z", 0.35}}},
         {"geometry", {{"primitive", "box"}, {"x", 0.5}, {"y", 0.3}, {"z", 0.35}}},
         {"material", {{"name", "cast_iron"}}}}});
  p.entities.push_back({"crank", "crankshaft", "physical.part", "root",
    Json{{"geometry", {{"primitive", "cylinder"}, {"radius", 0.03}, {"height", 0.5}}}}});
  p.entities.push_back({"piston_1", "piston 1", "physical.part", "block",
    Json{{"geometry", {{"primitive", "cylinder"}, {"radius", 0.04}, {"height", 0.06}}},
         {"detail", {{"finish", "machined"}}}}});
  p.entities.push_back({"piston_2", "piston 2", "physical.part", "block",
    Json{{"geometry", {{"primitive", "cylinder"}, {"radius", 0.04}, {"height", 0.06}}}}});
  p.relations.push_back({"drives", "crank", "piston_1", {}});
  p.behaviours = Json::array({Json{{"target_key", "crank"}, {"type", "Rotate"}, {"state_var", "angle_deg"},
                                   {"initial", 0.0}, {"params", {{"rate_deg_per_s", 720.0}}}}});
  p.constraints = Json::array({Json{{"entity_key", "crank"}, {"type", "Range"}, {"path", "state.angle_deg"},
                                    {"min", 0.0}, {"max", 360.0}, {"message", "one turn"}}});
  return p;
}

static Id idOf(const SynthesisState& s, const std::string& key) {
  auto it = s.ids.find(key);
  return it == s.ids.end() ? nexa::foundation::kNoId : it->second;
}

static double geometryNumber(const nexa::world::World& w, Id entity, const char* key) {
  auto comps = w.componentsOf(entity, "geometry");
  if (comps.empty()) return -1.0;
  double out = -1.0;
  const auto* p = w.component(comps.front()).props.find(key);
  if (p) nexa::foundation::propertyNumber(*p, out);
  return out;
}

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const CreationPlan plan = mechanismPlan();

  // ---- 1. a first preview must exist immediately, before any refinement
  {
    LogSink sink; UserEdits none; SynthesisState state;
    Synthesiser syn(plan, sink, none);
    const auto t0 = std::chrono::steady_clock::now();
    StageOutcome first = syn.runNext(state);
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    h.timing("first_preview_ms", ms);
    const Id root = idOf(state, "root");
    const bool visible = root != nexa::foundation::kNoId && !sink.world.componentsOf(root, "geometry").empty();
    h.check("P6_1_first_stage_produces_something_visible", first.ok && first.stage == Stage::Bounding && visible);
    h.check("P6_2_first_preview_within_the_tightest_tier_limit", ms <= 2000.0,
            "T1 allows 2 s; measured " + std::to_string(ms) + " ms");
    h.check("P6_3_first_preview_is_coarse_not_final",
            geometryNumber(sink.world, root, "x") > 0.0 && sink.world.entities().size() == 1);
  }

  // ---- 2. identity survives every later stage, and refinement replaces the coarse shape in place
  {
    LogSink sink; UserEdits none; SynthesisState state;
    Synthesiser syn(plan, sink, none);
    syn.runNext(state); syn.runNext(state); syn.runNext(state);   // bounding, systems, semantic parts
    std::vector<std::pair<std::string, Id>> before(state.ids.begin(), state.ids.end());
    const std::size_t entitiesAfterStructure = sink.world.entities().size();
    const auto rest = syn.runAll(state);
    bool everyStageOk = true;
    for (const auto& o : rest) if (!o.ok) everyStageOk = false;
    std::vector<std::pair<std::string, Id>> after(state.ids.begin(), state.ids.end());
    h.check("P6_4_all_nine_stages_complete", everyStageOk && state.done() && state.outcomes.size() == 9);
    h.check("P6_5_refinement_preserves_entity_identity", before == after && sink.world.entities().size() == entitiesAfterStructure);
    h.check("P6_6_structure_matches_the_plan",
            sink.world.entities().size() == plan.entities.size() &&
            sink.world.entity(idOf(state, "piston_1")).parent == idOf(state, "block") &&
            sink.world.entity(idOf(state, "block")).parent == idOf(state, "root"));
    const Id crank = idOf(state, "crank");
    h.check("P6_7_real_geometry_replaced_the_coarse_box",
            geometryNumber(sink.world, crank, "radius") > 0.029 && geometryNumber(sink.world, crank, "radius") < 0.031 &&
            sink.world.componentsOf(crank, "geometry").size() == 1);
    h.check("P6_8_materials_constraints_behaviour_and_state_all_arrived",
            !sink.world.componentsOf(idOf(state, "block"), "material").empty() &&
            sink.world.constraints().size() == 1 && sink.world.behaviours().size() == 1 &&
            sink.world.entity(crank).state.has("angle_deg"));
    h.check("P6_9_links_between_parts_exist", sink.world.relations().size() == 1);
  }

  // ---- 3. an edit made during generation is never overwritten
  {
    LogSink sink; UserEdits edits; SynthesisState state;
    Synthesiser build(plan, sink, edits);
    build.runNext(state); build.runNext(state); build.runNext(state);
    const Id block = idOf(state, "block");
    // the person widens the block while the rest is still being generated
    nexa::transactions::WorldChangeSet mine;
    mine.description = "person widens the block";
    mine.ops.push_back(nexa::transactions::ops::setComponentPropertyByType(block, "geometry", "x", nexa::foundation::metres(0.9)));
    const bool mineApplied = sink.submit(mine).ok();
    edits.record(block, "component:geometry.x");
    Synthesiser rest(plan, sink, edits);   // same state, now aware of the edit
    rest.runAll(state);
    const double x = geometryNumber(sink.world, block, "x");
    const double y = geometryNumber(sink.world, block, "y");
    h.check("P6_10_user_edit_during_generation_is_not_overwritten", mineApplied && x > 0.89 && x < 0.91,
            "expected 0.9, found " + std::to_string(x));
    h.check("P6_11_unprotected_properties_are_still_refined", y > 0.29 && y < 0.31,
            "expected 0.3, found " + std::to_string(y));
    std::size_t skipped = 0;
    for (const auto& o : state.outcomes) skipped += o.protected_skipped;
    h.check("P6_12_the_skip_is_recorded_not_silent", skipped >= 1);
  }

  // ---- 4. detection controls: the protection must be what saved the value, and failure must be visible
  {
    LogSink sink; UserEdits noEdits; SynthesisState state;
    Synthesiser build(plan, sink, noEdits);
    build.runNext(state); build.runNext(state); build.runNext(state);
    const Id block = idOf(state, "block");
    nexa::transactions::WorldChangeSet mine;
    mine.ops.push_back(nexa::transactions::ops::setComponentPropertyByType(block, "geometry", "x", nexa::foundation::metres(0.9)));
    sink.submit(mine);
    build.runAll(state);                       // nothing recorded as protected
    const double x = geometryNumber(sink.world, block, "x");
    h.control("F6_1_without_protection_the_edit_would_be_lost", x > 0.49 && x < 0.51,
              "expected synthesis to overwrite with 0.5, found " + std::to_string(x));
  }

  {
    LogSink sink; UserEdits none; SynthesisState state;
    Synthesiser syn(plan, sink, none);
    syn.runNext(state);                                   // bounding succeeds
    const std::size_t afterFirst = sink.world.entities().size();
    const auto snapshot = sink.world.contentHash();
    sink.fail_after = sink.submissions;                   // the next provider call fails
    StageOutcome bad = syn.runNext(state);
    h.control("F6_2_a_failed_stage_is_reported_with_its_cause",
              !bad.ok && bad.error_code == "PROVIDER_FAILED" && state.failed);
    h.check("P6_13_completed_work_survives_a_failed_stage",
            sink.world.entities().size() == afterFirst && sink.world.contentHash() == snapshot);
    h.check("P6_14_a_failed_stage_is_not_marked_done", state.next_stage == 1 && !state.done());

    // ---- 5. and the run resumes from exactly where it stopped, creating nothing twice
    sink.fail_after = -1;
    const Json carried = state.toJson();
    SynthesisState resumed = SynthesisState::fromJson(carried);
    Synthesiser again(plan, sink, none);
    again.runAll(resumed);
    h.check("P6_15_resume_completes_the_remaining_stages", resumed.done());
    h.check("P6_16_resume_creates_nothing_twice", sink.world.entities().size() == plan.entities.size(),
            "expected " + std::to_string(plan.entities.size()) + " parts, found " + std::to_string(sink.world.entities().size()));
    h.check("P6_17_resumed_state_kept_the_identities_it_already_had",
            resumed.ids.at("root") == state.ids.at("root"));
  }

  // ---- 6. a plan that asks for nothing at a stage skips it rather than failing
  {
    CreationPlan bare;
    bare.purpose = "hold one thing"; bare.strategy = "procedural"; bare.provider_id = "test-provider";
    bare.entities.push_back({"only", "thing", "physical.assembly", "", Json::object()});
    LogSink sink; UserEdits none; SynthesisState state;
    Synthesiser syn(bare, sink, none);
    syn.runAll(state);
    std::size_t skippedStages = 0;
    for (const auto& o : state.outcomes) if (o.skipped_empty) skippedStages++;
    h.check("P6_18_stages_with_nothing_to_do_are_skipped_cleanly",
            state.done() && skippedStages == 8 && sink.world.entities().size() == 1);
  }

  return h.finish(argc > 1 ? argv[1] : "creation-result.json");
}
