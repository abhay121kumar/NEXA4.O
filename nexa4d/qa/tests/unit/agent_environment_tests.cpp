// Step A1 of the owner's learning plan (2026-10-23): the environment. Success, in the owner's words: "You can reset the
// world, execute an action and inspect the resulting state."
//
//   E1 reset gives the start: no steps, nothing earned, not ended; reset after moving gives it again
//   E2 an action moves one cell; a wall and the edge keep the agent where it is, and say so; every step costs the step
//      reward
//   E3 the goal ends the episode with the goal reward; a hazard ends it with the hazard penalty; after the end nothing
//      moves
//   E4 the step limit ends an episode and says it was cut off
//   E5 hidden rules work as written: a push cell moves the agent on; an action map moves "up" another way
//   E6 slipping: the same seed gives the same episode; the share of slipped moves is the slip probability
//   E7 the state can be read back: the drawing, and the agent's view (state number, reward, ended) agree with it
//   E8 a map that is not a world is refused, with why
// Controls: each check is shown to go red on a world built to break it (a wall left open, a goal that pays nothing).
//
//   argv[1] result json
#include <cmath>
#include <string>

#include "../support/harness.hpp"
#include "nexa/learning/agent/grid_world.hpp"

using namespace nexa::learning::agent;

namespace {
const std::vector<std::string> kMap = {
    "#######",
    "#S..#G#",
    "#.#.#.#",
    "#.#...#",
    "#...#X#",
    "#######",
};
bool wallBlocks(GridWorld w) {   // from the start, "up" runs into the wall row
  w.reset(); const StepResult r = w.act(Action::Up);
  return r.bumped && r.state.at == w.start() && r.reward == w.rewards().step && r.state.steps == 1;
}
// the experiment's goal reward is 10: checked against that number, never against the world's own setting, or a world
// that pays nothing would pass too (the first version of this check did, and its control said so)
bool goalPays(GridWorld w, const std::vector<Action>& route) {
  w.reset(); StepResult r; for (Action a : route) r = w.act(a);
  return r.ended && r.state.reached_goal && r.reward == 10.0;
}
}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "agent-environment-result.json";
  GridWorld w = GridWorld::parse(kMap);

  // ---- E1
  { const int s = w.reset();
    const State& st = w.state();
    h.check("E1_reset_gives_the_start_with_nothing_taken_or_earned", s == w.index(w.start()) && st.at == Pos{1, 1} && st.steps == 0 && st.total_reward == 0.0 && !st.ended);
    w.act(Action::Right); w.act(Action::Right);
    const int again = w.reset();
    h.check("E1_reset_after_moving_gives_the_start_again", again == w.index(w.start()) && w.state().steps == 0 && w.state().total_reward == 0.0, w.render());
  }

  // ---- E2
  { w.reset();
    const StepResult r = w.act(Action::Right);
    h.check("E2_an_action_moves_one_cell_and_costs_the_step", r.state.at == Pos{1, 2} && !r.bumped && r.reward == -1.0 && r.state.steps == 1 && !r.ended);
    h.check("E2_a_wall_keeps_the_agent_where_it_is_and_says_so", wallBlocks(w));
    GridWorld edge = GridWorld::parse({"S.G"});
    const StepResult e = edge.act(Action::Left);
    h.check("E2_the_edge_keeps_the_agent_where_it_is", e.bumped && e.state.at == Pos{0, 0});
    GridWorld open = GridWorld::parse({"#.#####", "#S..#G#", "#######"});   // the wall above the start opened
    h.control("E2_control_a_wall_left_open_is_seen", !wallBlocks(open));
  }

  // ---- E3
  { const std::vector<Action> toGoal = {Action::Right, Action::Right, Action::Down, Action::Down, Action::Right, Action::Right, Action::Up, Action::Up};
    h.check("E3_the_goal_ends_the_episode_with_the_goal_reward", goalPays(w, toGoal), w.render());
    w.reset(); for (Action a : toGoal) w.act(a);
    const State endState = w.state();
    const StepResult after = w.act(Action::Down);
    h.check("E3_after_the_end_nothing_moves_and_nothing_is_earned", after.ended && after.state.at == endState.at && after.state.steps == endState.steps && after.state.total_reward == endState.total_reward);
    h.check("E3_the_total_is_the_sum_of_the_rewards", std::fabs(endState.total_reward - (7 * -1.0 + 10.0)) < 1e-12, std::to_string(endState.total_reward));
    w.reset();
    StepResult hz; for (Action a : {Action::Down, Action::Down, Action::Down, Action::Right, Action::Right, Action::Up, Action::Right, Action::Right, Action::Down}) hz = w.act(a);
    h.check("E3_a_hazard_ends_the_episode_with_the_penalty", hz.ended && hz.state.in_hazard && hz.reward == -10.0 && !hz.state.reached_goal, w.render());
    Rewards nothing; nothing.goal = 0.0;
    h.control("E3_control_a_goal_that_pays_nothing_is_seen", !goalPays(GridWorld::parse(kMap, nothing), toGoal));
  }

  // ---- E4
  { Rules short_; short_.max_steps = 3;
    GridWorld s = GridWorld::parse(kMap, {}, short_);
    StepResult r; for (int i = 0; i < 3; ++i) r = s.act(Action::Up);
    h.check("E4_the_step_limit_ends_the_episode_and_says_it_was_cut_off", r.ended && r.state.cut_off && !r.state.reached_goal && r.state.steps == 3);
  }

  // ---- E5
  { GridWorld p = GridWorld::parse({"S>..G"});
    const StepResult r = p.act(Action::Right);
    h.check("E5_a_push_cell_moves_the_agent_on_by_one", r.pushed && r.state.at == Pos{0, 2}, p.render());
    Rules turned; turned.action_map = {3, 0, 1, 2};   // "up" moves left, "right" moves up, "down" moves right, "left" moves down
    GridWorld t = GridWorld::parse({"...", ".S.", "..G"}, {}, turned);
    const StepResult u = t.act(Action::Up);
    h.check("E5_an_action_map_moves_an_action_another_way", u.moved_as == Action::Left && u.state.at == Pos{1, 0}, t.render());
    h.check("E5_the_rules_for_a_planner_say_the_same", t.next({1, 1}, Action::Up) == Pos{1, 0} && p.next({0, 0}, Action::Right) == Pos{0, 2});
  }

  // ---- E6
  { Rules slippery; slippery.slip = 0.2; slippery.max_steps = 100000;
    // the goal sits behind a wall, so sideways slips never end the episode and every one of the n moves counts
    GridWorld a = GridWorld::parse({"S.....#G"}, {}, slippery, 42), b = GridWorld::parse({"S.....#G"}, {}, slippery, 42);
    bool same = true; int slipped = 0; const int n = 4000;
    for (int i = 0; i < n; ++i) {
      const Action act = (i % 2) ? Action::Up : Action::Down;   // into the edges: the episode never ends
      const StepResult x = a.act(act), y = b.act(act);
      if (x.state.at != y.state.at || x.slipped != y.slipped) same = false;
      if (x.slipped) ++slipped;
    }
    h.check("E6_the_same_seed_gives_the_same_episode", same);
    const double share = static_cast<double>(slipped) / n;
    h.check("E6_the_share_of_slipped_moves_is_the_slip_probability", std::fabs(share - 0.2) < 0.03, std::to_string(share));
  }

  // ---- E7
  { w.reset(); w.act(Action::Down);
    const std::string drawn = w.render();
    h.check("E7_the_drawing_shows_the_agent_where_the_state_says", drawn.substr(static_cast<std::size_t>(2 * 8 + 1), 1) == "A" && w.state().at == Pos{2, 1}, drawn);
    IEnvironment& env = w;
    const int s0 = env.reset();
    const Observation o = env.step(static_cast<int>(Action::Right));
    h.check("E7_the_agents_view_agrees_with_the_state", s0 == w.index(w.start()) && o.state == w.index(w.state().at) && o.reward == -1.0 && !o.ended
            && env.states() == 42 && env.actions() == 4);
  }

  // ---- E8
  { auto refused = [](const std::vector<std::string>& rows) { try { GridWorld::parse(rows); return std::string(); } catch (const std::invalid_argument& e) { return std::string(e.what()); } };
    h.check("E8_two_starts_are_refused", refused({"SSG"}).find("exactly one start") != std::string::npos);
    h.check("E8_no_goal_is_refused", refused({"S.."}).find("goal") != std::string::npos);
    h.check("E8_ragged_rows_are_refused", refused({"S..", "G."}).find("as long as") != std::string::npos);
    h.check("E8_an_unknown_cell_is_refused", refused({"S?G"}).find("unknown cell") != std::string::npos);
  }
  return h.finish(result);
}
