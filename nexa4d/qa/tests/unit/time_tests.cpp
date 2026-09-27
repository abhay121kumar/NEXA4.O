// Phase 8 — behaviour, constraints and time. Frozen before the implementation was run.
//
// What the roadmap asks this phase to show:
//   - a piston assembly operates through time
//   - a building changes across construction or usage states
//   - a body system can be inspected across defined states
//   - a modification can change future behaviour, not only current geometry
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "nexa/behaviour/states.hpp"
#include "nexa/constraints/solve.hpp"
#include "nexa/runtime/kernel.hpp"
#include "nexa/runtime/simulation.hpp"
#include "nexa/transactions/solve.hpp"
#include "../support/harness.hpp"

using nexa::foundation::Id;
using nexa::foundation::Json;
using nexa::foundation::metres;
using nexa::foundation::PropertyBag;
using nexa::world::World;
namespace ops = nexa::transactions::ops;

// A crank whose angle is driven by a rotate behaviour, and a piston whose height depends on that angle.
struct Engine { World world{"engine"}; Id root = 0, crank = 0, piston = 0; Id rotate = 0, rule = 0; };

static Engine engineWorld() {
  Engine e;
  e.root = e.world.addEntity("engine", "physical.assembly");
  e.crank = e.world.addEntity("crankshaft", "physical.part", e.root);
  e.piston = e.world.addEntity("piston", "physical.part", e.root);
  PropertyBag g; g.set("primitive", std::string("cylinder")); g.set("radius", metres(0.04)); g.set("height", metres(0.06));
  e.world.addComponent(e.piston, "geometry", g);
  e.world.entity(e.crank).state.set("angle_deg", 0.0);
  e.world.entity(e.piston).state.set("lift_m", 0.0);
  e.rotate = e.world.addBehaviour(e.crank, nexa::world::BehaviourType::Rotate, "angle_deg", {{"rate_deg_per_s", 720.0}});
  nexa::world::DependencyRule r;
  r.source_entity = e.crank; r.source_path = "state.angle_deg";
  r.dependent_entity = e.piston; r.dependent_path = "state.lift_m";
  r.factor = 0.0002; r.offset = 0.0;
  e.rule = e.world.addDependency(r);
  e.world.setDuration(2.0);
  return e;
}

static double angleAt(const World& w, Id crank, double t) {
  auto snapshot = nexa::behaviour::stateAt(w, t);
  double out = -1.0;
  const auto* p = snapshot.states.at(crank).find("angle_deg");
  if (p) nexa::foundation::propertyNumber(*p, out);
  return out;
}

int main(int argc, char** argv) {
  nexa::test::Harness h;

  // ---- 1. a piston assembly operates through time
  {
    Engine e = engineWorld();
    const double a0 = angleAt(e.world, e.crank, 0.0);
    const double a1 = angleAt(e.world, e.crank, 0.25);
    const double a2 = angleAt(e.world, e.crank, 0.50);
    h.check("P8_1_the_crank_turns_as_time_passes", std::fabs(a0) < 1e-9 && std::fabs(a1 - 180.0) < 1e-6 && std::fabs(a2) < 1e-6,
            "angles " + std::to_string(a0) + ", " + std::to_string(a1) + ", " + std::to_string(a2));
    h.check("P8_2_the_motion_is_periodic", std::fabs(angleAt(e.world, e.crank, 1.0) - a0) < 1e-6 &&
            std::fabs(angleAt(e.world, e.crank, 1.25) - a1) < 1e-6);
    // reading the world at a time never changes the world
    const auto hashBefore = e.world.contentHash();
    for (double t = 0.0; t < 1.0; t += 0.05) (void)nexa::behaviour::stateAt(e.world, t);
    h.check("P8_3_inspecting_time_does_not_change_the_world", e.world.contentHash() == hashBefore);
    // deterministic playback: the same times sampled in a different order give the same numbers
    std::vector<double> times{0.03, 0.71, 0.19, 0.5, 0.88, 0.42};
    std::vector<double> forward, shuffled;
    for (double t : times) forward.push_back(angleAt(e.world, e.crank, t));
    std::vector<double> reordered(times.rbegin(), times.rend());
    for (double t : reordered) shuffled.push_back(angleAt(e.world, e.crank, t));
    std::reverse(shuffled.begin(), shuffled.end());
    h.check("P8_4_playback_is_deterministic_and_order_independent", forward == shuffled);
    // and the dependent part follows the crank through the kernel, which is what "operates" means
    nexa::runtime::WorldKernel kernel(e.world, 1);
    nexa::transactions::WorldChangeSet turn;
    turn.ops.push_back(ops::setNumber(e.crank, "state.angle_deg", 90.0));
    const bool applied = kernel.submit(turn).ok();
    const auto lift = kernel.view().readNumber(e.piston, "state.lift_m");
    h.check("P8_5_the_dependent_part_follows_the_driver", applied && lift && std::fabs(*lift - 0.018) < 1e-9,
            "lift " + std::to_string(lift ? *lift : -1.0));
  }

  // ---- 2. a building changes across construction states
  {
    World w("building");
    Id site = w.addEntity("site", "physical.assembly");
    Id wall = w.addEntity("wall", "physical.part", site);
    PropertyBag g; g.set("primitive", std::string("box")); g.set("x", metres(6.0)); g.set("y", metres(0.3)); g.set("z", metres(0.4));
    w.addComponent(wall, "geometry", g);
    w.entity(wall).state.set("height_m", 0.4);
    nexa::runtime::WorldKernel kernel(w, 1);

    nexa::transactions::WorldChangeSet sequence;
    sequence.description = "construction sequence";
    sequence.ops.push_back(ops::setTimelineDuration(30.0));
    sequence.ops.push_back(ops::addNamedState(0.0, "foundation"));
    sequence.ops.push_back(ops::addNamedState(10.0, "frame"));
    sequence.ops.push_back(ops::addNamedState(20.0, "finished"));
    sequence.ops.push_back(ops::addKeyframe(wall, 0.0, "height_m", 0.4));
    sequence.ops.push_back(ops::addKeyframe(wall, 10.0, "height_m", 2.4));
    sequence.ops.push_back(ops::addKeyframe(wall, 20.0, "height_m", 3.0));
    const bool authored = kernel.submit(sequence).ok();
    h.check("P8_6_a_construction_sequence_can_be_authored_as_one_change", authored);

    const auto states = nexa::behaviour::namedStates(kernel.view());
    h.check("P8_7_the_named_states_are_listed_in_time_order",
            states.size() == 3 && states[0].name == "foundation" && states[2].name == "finished");
    const auto atFoundation = nexa::behaviour::readNumberAtState(kernel.view(), "foundation", wall, "height_m");
    const auto atFrame = nexa::behaviour::readNumberAtState(kernel.view(), "frame", wall, "height_m");
    const auto atFinished = nexa::behaviour::readNumberAtState(kernel.view(), "finished", wall, "height_m");
    h.check("P8_8_the_building_is_different_at_each_state",
            atFoundation && atFrame && atFinished && std::fabs(*atFoundation - 0.4) < 1e-9 &&
            std::fabs(*atFrame - 2.4) < 1e-9 && std::fabs(*atFinished - 3.0) < 1e-9);
    h.check("P8_9_the_same_part_carries_every_state", kernel.view().hasEntity(wall) && kernel.view().entities().size() == 2);
    h.control("F8_1_an_unknown_state_is_not_invented",
              !nexa::behaviour::timeOfState(kernel.view(), "demolished").has_value() &&
              !nexa::behaviour::readNumberAtState(kernel.view(), "demolished", wall, "height_m").has_value());
    h.check("P8_10_authoring_time_undoes_completely",
            kernel.undo() && nexa::behaviour::namedStates(kernel.view()).empty() &&
            kernel.view().timeline().keys.empty() && std::fabs(kernel.view().timeline().duration_s) < 1e-12);
    h.check("P8_11_and_redoes_completely",
            kernel.redo() && nexa::behaviour::namedStates(kernel.view()).size() == 3 &&
            kernel.view().timeline().keys.size() == 3);
    nexa::transactions::WorldChangeSet tooShort;
    tooShort.ops.push_back(ops::setTimelineDuration(5.0));
    h.control("F8_2_a_duration_that_would_cut_off_placed_content_is_refused", !kernel.submit(tooShort).ok());
  }

  // ---- 3. a body system inspected across defined states
  {
    World w("body");
    Id body = w.addEntity("body", "anatomy.system");
    Id skeleton = w.addEntity("skeleton", "anatomy.structure", body);
    Id tissue = w.addEntity("outer tissue", "anatomy.structure", body);
    w.entity(skeleton).state.set("visible", 1.0);
    w.entity(tissue).state.set("visible", 1.0);
    nexa::runtime::WorldKernel kernel(w, 1);
    nexa::transactions::WorldChangeSet views;
    views.ops.push_back(ops::setTimelineDuration(2.0));
    views.ops.push_back(ops::addNamedState(0.0, "whole body"));
    views.ops.push_back(ops::addNamedState(1.0, "skeleton only"));
    views.ops.push_back(ops::addKeyframe(tissue, 1.0, "visible", 0.0));
    views.ops.push_back(ops::addKeyframe(skeleton, 1.0, "visible", 1.0));
    h.check("P8_12_defined_states_can_be_authored_for_a_body_system", kernel.submit(views).ok());
    const auto tissueWhole = nexa::behaviour::readNumberAtState(kernel.view(), "whole body", tissue, "visible");
    const auto tissueBones = nexa::behaviour::readNumberAtState(kernel.view(), "skeleton only", tissue, "visible");
    const auto bonesBones = nexa::behaviour::readNumberAtState(kernel.view(), "skeleton only", skeleton, "visible");
    h.check("P8_13_the_body_reads_differently_at_each_defined_state",
            tissueWhole && tissueBones && bonesBones && std::fabs(*tissueWhole - 1.0) < 1e-9 &&
            std::fabs(*tissueBones) < 1e-9 && std::fabs(*bonesBones - 1.0) < 1e-9);
    h.check("P8_14_inspection_across_states_removes_nothing",
            kernel.view().entities().size() == 3 && kernel.view().hasEntity(tissue));
  }

  // ---- 4. a modification changes future behaviour, not only present geometry
  {
    Engine e = engineWorld();
    nexa::runtime::WorldKernel kernel(e.world, 1);
    const double before = angleAt(kernel.view(), e.crank, 0.1);
    nexa::transactions::WorldChangeSet faster;
    faster.description = "run it faster";
    faster.ops.push_back(ops::setBehaviourParam(e.rotate, "rate_deg_per_s", 1440.0));
    h.check("P8_15_a_behaviour_parameter_can_be_changed", kernel.submit(faster).ok());
    const double after = angleAt(kernel.view(), e.crank, 0.1);
    h.check("P8_16_the_future_changed_not_the_present",
            std::fabs(after - 2.0 * before) < 1e-6 && std::fabs(angleAt(kernel.view(), e.crank, 0.0)) < 1e-9,
            "before " + std::to_string(before) + " after " + std::to_string(after));
    h.check("P8_17_changing_the_future_undoes_exactly",
            kernel.undo() && std::fabs(angleAt(kernel.view(), e.crank, 0.1) - before) < 1e-9);
    kernel.redo();
    nexa::transactions::WorldChangeSet stop;
    stop.ops.push_back(ops::setBehaviourEnabled(e.rotate, false));
    const bool stopped = kernel.submit(stop).ok();
    h.check("P8_18_motion_can_be_switched_off_without_deleting_it",
            stopped && std::fabs(angleAt(kernel.view(), e.crank, 0.4)) < 1e-9 &&
            kernel.view().behaviours().size() == 1);
    nexa::transactions::WorldChangeSet ghost;
    ghost.ops.push_back(ops::setBehaviourParam(9999, "rate_deg_per_s", 10.0));
    h.control("F8_3_changing_a_behaviour_that_does_not_exist_is_refused", !kernel.submit(ghost).ok());
  }

  // ---- 5. constraint solving: the most of an instruction the limits allow, and never silently
  {
    Engine e = engineWorld();
    nexa::world::Constraint limit;
    limit.type = nexa::world::ConstraintType::Range;
    limit.entity_a = e.piston; limit.path_a = "state.lift_m";
    limit.min = 0.0; limit.max = 0.05;
    limit.message = "the piston cannot lift beyond 0.05 m";
    e.world.addConstraint(limit);

    nexa::transactions::WorldChangeSet tooFar;
    tooFar.ops.push_back(ops::setNumber(e.piston, "state.lift_m", 0.2));
    auto solved = nexa::transactions::solve(e.world, tooFar);
    h.check("P8_19_a_value_beyond_a_limit_is_brought_to_the_limit",
            solved.feasible && solved.adjustments.size() == 1 &&
            std::fabs(solved.changes.ops.front().number - 0.05) < 1e-12);
    h.check("P8_20_the_adjustment_is_explained_and_names_the_limit",
            !solved.explanation.empty() &&
            solved.explanation.front().find("cannot lift beyond") != std::string::npos &&
            solved.adjustments.front().constraint != nexa::foundation::kNoId &&
            std::fabs(solved.adjustments.front().requested - 0.2) < 1e-12);
    nexa::transactions::WorldChangeSet allowed;
    allowed.ops.push_back(ops::setNumber(e.piston, "state.lift_m", 0.02));
    auto untouched = nexa::transactions::solve(e.world, allowed);
    h.control("F8_4_a_value_inside_the_limits_is_left_alone",
              untouched.feasible && untouched.adjustments.empty() &&
              std::fabs(untouched.changes.ops.front().number - 0.02) < 1e-12);
    // a violation the change never named cannot be solved, and is reported rather than guessed
    nexa::transactions::WorldChangeSet indirect;
    indirect.ops.push_back(ops::setNumber(e.crank, "state.angle_deg", 100000.0));   // drives lift far past its limit
    auto unsolvable = nexa::transactions::solve(e.world, indirect);
    h.control("F8_5_an_indirect_violation_is_reported_not_approximated",
              !unsolvable.feasible && unsolvable.error_code == "CONSTRAINT_VIOLATION" && !unsolvable.detail.empty());
    h.check("P8_21_solving_never_touched_the_world", e.world.readNumber(e.piston, "state.lift_m").has_value() &&
            std::fabs(*e.world.readNumber(e.piston, "state.lift_m")) < 1e-12);
  }

  // ---- 6. an outside simulator is an adapter, and it can only propose
  {
    struct Settling final : nexa::runtime::ISimulationAdapter {
      Id target;
      explicit Settling(Id t) : target(t) {}
      std::string name() const override { return "settling"; }
      nexa::foundation::Result<nexa::transactions::WorldChangeSet> advance(const World& world, double from_t, double to_t) override {
        auto current = world.readNumber(target, "state.lift_m");
        if (!current) return nexa::foundation::Result<nexa::transactions::WorldChangeSet>::failure("NO_VALUE", "state.lift_m");
        nexa::transactions::WorldChangeSet cs;
        cs.description = "settling";
        cs.ops.push_back(ops::setNumber(target, "state.lift_m", *current + (to_t - from_t) * 0.01));
        return nexa::foundation::Result<nexa::transactions::WorldChangeSet>::success(cs);
      }
    };
    Engine e = engineWorld();
    nexa::runtime::WorldKernel kernel(e.world, 1);
    Settling adapter(e.piston);
    auto proposal = adapter.advance(kernel.view(), 0.0, 1.0);
    h.check("P8_22_an_adapter_returns_a_change_set_it_cannot_apply_itself",
            proposal.ok() && proposal.value().ops.size() == 1 &&
            std::fabs(*kernel.view().readNumber(e.piston, "state.lift_m")) < 1e-12);
    h.check("P8_23_the_adapters_proposal_goes_through_the_normal_path",
            kernel.submit(proposal.value()).ok() &&
            std::fabs(*kernel.view().readNumber(e.piston, "state.lift_m") - 0.01) < 1e-9);
    h.check("P8_24_an_adapters_change_is_undoable_like_any_other",
            kernel.undo() && std::fabs(*kernel.view().readNumber(e.piston, "state.lift_m")) < 1e-12);
    Engine plain = engineWorld();
    h.control("F8_6_the_world_still_moves_with_no_adapter_present",
              std::fabs(angleAt(plain.world, plain.crank, 0.25) - 180.0) < 1e-6);
  }

  // ---- 7. events are the record of what happened, in order
  {
    World w("sequence");
    Id machine = w.addEntity("machine", "physical.assembly");
    nexa::runtime::WorldKernel kernel(w, 1);
    nexa::transactions::WorldChangeSet operation;
    operation.ops.push_back(ops::setTimelineDuration(10.0));
    operation.ops.push_back(ops::addEvent(1.0, "start", machine));
    operation.ops.push_back(ops::addEvent(4.0, "load", machine, Json{{"kg", 20}}));
    operation.ops.push_back(ops::addEvent(9.0, "stop", machine));
    h.check("P8_25_an_operational_sequence_can_be_authored", kernel.submit(operation).ok());
    const auto early = nexa::behaviour::eventsUpTo(kernel.view(), 2.0);
    const auto all = nexa::behaviour::eventsUpTo(kernel.view(), 10.0);
    h.check("P8_26_only_events_up_to_the_inspected_time_are_reported",
            early.size() == 1 && early.front().type == "start" && all.size() == 3 && all.back().type == "stop");
    h.check("P8_27_event_detail_is_preserved", all[1].payload.contains("kg") && all[1].payload.at("kg").get<int>() == 20);
    nexa::transactions::WorldChangeSet ghost;
    ghost.ops.push_back(ops::addEvent(1.0, "start", 4242));
    h.control("F8_7_an_event_on_a_thing_that_does_not_exist_is_refused", !kernel.submit(ghost).ok());
    nexa::transactions::WorldChangeSet nameless;
    nameless.ops.push_back(ops::addEvent(1.0, "", machine));
    h.control("F8_8_an_event_with_no_type_is_refused", !kernel.submit(nameless).ok());
  }

  return h.finish(argc > 1 ? argv[1] : "time-result.json");
}
