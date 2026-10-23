// Step A4 of the owner's learning plan (2026-10-23): learning how the world works. Success, in the owner's words: "It
// builds a model of the environment from experience and uses that model to plan."
//
// The world hides its rules: every action moves a quarter turn from where its name says ("up" moves right ...), and
// two cells push the agent on. The agent acts through the environment's numbers only; the TEST alone reads the map.
//   M1 by exploring, it tries every action in every state it can reach, and stops when nothing is left to try
//   M2 what it learned agrees with the hidden rules on every state and action it tried: the next state, the reward,
//      and whether the episode ends there
//   M3 it learned where the goal is - from the rewards alone
//   M4 the plan it makes on its model reaches the goal in the real world, as short as a planner told the true rules
//   M5 from a cell it never began from, its model plans a working route too
//   M6 in a world that slips, the model learns the odds: the move meant comes about as often as it really does
// Controls: a planner that assumes the obvious rules (up moves up, nothing pushes) makes a route that fails in this
// world, and a model that learned nothing has no plan.
//
//   argv[1] result json
#include <climits>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/learning/agent/search.hpp"
#include "nexa/learning/agent/world_model.hpp"

using namespace nexa::learning::agent;

namespace {
const std::vector<std::string> kHidden = {
    "#########",
    "#S..#...#",
    "#.#.#.#.#",
    "#.#.>.#.#",
    "#.#####.#",
    "#...#...#",
    "###.#.#.#",
    "#....<#G#",
    "#########",
};
Rules hiddenRules() { Rules r; r.action_map = {1, 2, 3, 0}; r.max_steps = 300; return r; }   // up->right, right->down, down->left, left->up

bool works(GridWorld w, Pos from, const std::vector<int>& actions) {
  w.resetAt(from);
  StepResult r;
  for (int a : actions) r = w.act(static_cast<Action>(a));
  return !actions.empty() && r.state.reached_goal && r.state.steps == static_cast<int>(actions.size());
}
}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "agent-world-model-result.json";

  GridWorld world = GridWorld::parse(kHidden, {}, hiddenRules(), 21);
  LearnedModel model(world.states(), world.actions());
  Random rng(4);
  const ExploreReport rep = explore(world, model, 200, rng);   // the agent sees `world` as IEnvironment only
  std::printf("INFO M1 explored %d episodes, %ld steps, %d state-action pairs tried\n", rep.episodes, rep.steps, rep.pairs_tried);

  // ---- M1: everything reachable was tried
  { int reachable = 0, tried = 0;
    const SearchResult all = breadthFirst(world.states(), world.index(world.start()), gridSuccessors(world), [](int) { return false; });
    for (int s = 0; s < world.states(); ++s) {
      if (all.depth[static_cast<std::size_t>(s)] < 0 || world.terminal(world.at(s))) continue;
      for (int a = 0; a < kActions; ++a) { ++reachable; if (model.tried(s, a)) ++tried; }
    }
    h.check("M1_it_tries_every_action_in_every_state_it_can_reach_and_then_stops", tried == reachable && !rep.frontier_left && rep.episodes < 200,
            std::to_string(tried) + " of " + std::to_string(reachable) + " pairs tried in " + std::to_string(rep.episodes) + " episodes"); }

  // ---- M2: the model agrees with the hidden rules wherever it tried
  { int pairs = 0, agree = 0; std::string bad;
    for (int s = 0; s < world.states(); ++s) for (int a = 0; a < kActions; ++a) {
      if (!model.tried(s, a)) continue;
      ++pairs;
      const LearnedModel::Prediction p = model.predict(s, a);
      const Pos to = world.next(world.at(s), static_cast<Action>(a));
      const bool ok = p.next == world.index(to) && p.probability == 1.0 && std::fabs(p.reward - world.rewardFor(to)) < 1e-12 && p.ends == world.terminal(to);
      if (ok) ++agree; else if (bad.size() < 200) bad += " (" + std::to_string(s) + "," + std::to_string(a) + ")";
    }
    h.check("M2_what_it_learned_agrees_with_the_hidden_rules_wherever_it_tried", pairs > 50 && agree == pairs, std::to_string(agree) + " of " + std::to_string(pairs) + bad); }

  // ---- M3: the goal, from the rewards alone
  { const auto goals = world.goals();
    h.check("M3_it_learned_where_the_goal_is_from_the_rewards", model.goals().size() == 1 && goals.size() == 1 && model.isGoal(world.index(goals.front()))); }

  // ---- M4: a plan on the model works in the real world, and is shortest
  { const SearchResult plan = planOnModel(model, world.index(world.start()));
    const SearchResult truth = planRoute(world, world.start());   // a planner TOLD the rules, for judging only
    std::printf("INFO M4 plan on the learned model: %zu actions; planner told the true rules: %zu actions\n", plan.actions.size(), truth.actions.size());
    h.check("M4_the_plan_on_its_model_reaches_the_goal_in_the_real_world", plan.found && works(world, world.start(), plan.actions), plan.why);
    h.check("M4_and_is_as_short_as_a_planner_told_the_true_rules", plan.found && truth.found && plan.actions.size() == truth.actions.size()); }

  // ---- M5: from a cell it never began from
  { const Pos other{7, 1};
    const SearchResult plan = planOnModel(model, world.index(other));
    h.check("M5_from_a_cell_it_never_began_from_its_model_plans_a_working_route", plan.found && works(world, other, plan.actions)
            && plan.actions.size() == planRoute(world, other).actions.size(), std::to_string(plan.actions.size()) + " actions"); }

  // ---- M6: the odds in a world that slips
  { Rules slippery; slippery.slip = 0.2; slippery.max_steps = 400;
    const std::vector<std::string> open = {"#######", "#S....#", "#.....#", "#.....#", "#.....#", "#....G#", "#######"};
    GridWorld w = GridWorld::parse(open, {}, slippery, 8);
    LearnedModel m(w.states(), w.actions());
    Random r2(9);
    for (int e = 0; e < 400; ++e) {   // act at random, to try every pair many times
      int s = w.reset();
      for (;;) { const int a = r2.below(4); const Observation o = w.step(a); m.record(s, a, o); s = o.state; if (o.ended) break; }
    }
    // inside the walls, the move meant and the two sideways slips lead to three different cells: the meant one comes
    // 80 % of the time, each slip 10 %
    int checked = 0, close = 0; double worst = 0.0;
    for (int s = 0; s < w.states(); ++s) {
      const Pos p = w.at(s);
      if (p.row < 2 || p.row > 4 || p.col < 2 || p.col > 4) continue;
      for (int a = 0; a < kActions; ++a) {
        if (m.tries(s, a) < 150) continue;
        ++checked;
        const LearnedModel::Prediction pr = m.predict(s, a);
        const double off = std::fabs(pr.probability - 0.8);
        worst = std::max(worst, off);
        if (pr.next == w.index(w.next(p, static_cast<Action>(a))) && off < 0.08) ++close;
      }
    }
    std::printf("INFO M6 %d pairs tried at least 150 times; %d learned the meant move at 0.8 +- 0.08 (worst off by %.3f)\n", checked, close, worst);
    h.check("M6_in_a_world_that_slips_the_model_learns_the_odds", checked >= 12 && close == checked, std::to_string(close) + " of " + std::to_string(checked) + ", worst off by " + std::to_string(worst)); }

  // ---- controls
  { Rules obvious; obvious.max_steps = 300;
    std::vector<std::string> plain = kHidden;   // the obvious reading of the map: no hidden turn, the push cells taken as open
    for (auto& row : plain) for (char& c : row) if (c == '>' || c == '<' || c == '^' || c == 'v') c = '.';
    const GridWorld naive = GridWorld::parse(plain, {}, obvious);
    const SearchResult guess = planRoute(naive, naive.start());
    h.control("control_a_planner_assuming_the_obvious_rules_makes_a_route_that_fails_here", guess.found && !works(world, world.start(), guess.actions), std::to_string(guess.actions.size()) + " actions");
    const LearnedModel empty(world.states(), world.actions());
    const SearchResult none = planOnModel(empty, world.index(world.start()));
    h.control("control_a_model_that_learned_nothing_has_no_plan", !none.found, none.why); }
  return h.finish(result);
}
