// Step A3 of the owner's learning plan (2026-10-23): learning from experience. Success, in the owner's words: "The
// agent learns a useful route by interacting with the environment."
//
// The agent is handed only the environment's numbers (state, reward, ended); the map and the planner are used by the
// TEST alone, to judge what it learned.
//   Q1 after learning, its own greedy route through a maze reaches the goal and is as short as the planner's
//   Q2 what it earns rises with experience: the last episodes return more than the first
//   Q3 it explores first and exploits later: the share of random actions falls from most to few
//   Q4 its values make sense: along its route the best value rises step by step towards the goal, and at the start
//      it is the discounted return of the shortest route, worked out by hand from the rewards
//   Q5 the same seed learns the same table, number for number
//   Q6 on a slippery cliff - every step may slip sideways, and below the shortest way lies a row of hazards - it learns
//      a route that reaches the goal far more often than walking the shortest way along the edge
// Controls: an agent that never updates, and an agent that acts at random, do not find the route.
//
//   argv[1] result json
#include <climits>
#include <cstdio>
#include <cmath>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/learning/agent/q_learning.hpp"
#include "nexa/learning/agent/search.hpp"

using namespace nexa::learning::agent;

namespace {
const std::vector<std::string> kMaze = {
    "#########",
    "#S..#...#",
    "#.#.#.#.#",
    "#.#...#.#",
    "#.#####.#",
    "#...#...#",
    "###.#.#.#",
    "#.....#G#",
    "#########",
};
const std::vector<std::string> kCliff = {
    "#########",
    "#.......#",
    "#.......#",
    "#.......#",
    "#SXXXXXG#",
    "#########",
};
// how often a policy (state -> action) reaches the goal in `n` episodes of a slippery world
template <typename Policy>
double successRate(const std::vector<std::string>& rows, double slip, const Policy& policy, int n, std::uint64_t seed) {
  Rules r; r.slip = slip; r.max_steps = 200;
  GridWorld w = GridWorld::parse(rows, {}, r, seed);
  int good = 0;
  for (int e = 0; e < n; ++e) {
    int s = w.reset();
    for (;;) { const Observation o = w.step(policy(s)); s = o.state; if (o.ended) { if (w.state().reached_goal) ++good; break; } }
  }
  return static_cast<double>(good) / n;
}
}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "agent-q-learning-result.json";

  GridWorld maze = GridWorld::parse(kMaze);
  const SearchResult plan = planRoute(maze, maze.start());   // for judging only
  const int shortest = static_cast<int>(plan.actions.size());
  QLearningConfig cfg; cfg.episodes = 400; cfg.alpha = 0.5; cfg.gamma = 0.95; cfg.seed = 7;
  QTable q(maze.states(), maze.actions());
  const LearningReport rep = qLearn(maze, q, cfg);
  const Rollout route = greedyRollout(maze, q, 200);

  // ---- Q1
  h.check("Q1_its_own_route_reaches_the_goal_as_short_as_the_planners", plan.found && route.ended_well && static_cast<int>(route.actions.size()) == shortest,
          std::to_string(route.actions.size()) + " steps, shortest " + std::to_string(shortest));
  // ---- Q2
  { const std::size_t n = rep.episodes.size();
    const double first = rep.meanReturn(0, 50), last = rep.meanReturn(n - 50, n);
    std::printf("INFO Q2 mean return: first 50 episodes %.2f, last 50 %.2f\n", first, last);
    h.check("Q2_what_it_earns_rises_with_experience", last > first + 20.0, "first 50 episodes " + std::to_string(first) + ", last 50 " + std::to_string(last)); }
  // ---- Q3
  { const std::size_t n = rep.episodes.size();
    const double early = rep.exploredShare(0, n / 10), late = rep.exploredShare(n - n / 10, n);
    std::printf("INFO Q3 share of random actions: first tenth %.3f, last tenth %.3f\n", early, late);
    h.check("Q3_it_explores_first_and_exploits_later", early > 0.8 && late < 0.15, "random actions: first tenth " + std::to_string(early) + ", last tenth " + std::to_string(late)); }
  // ---- Q4
  { bool rising = route.states.size() >= 2;
    for (std::size_t i = 1; i + 1 < route.states.size(); ++i) if (!(q.best(route.states[i]) > q.best(route.states[i - 1]))) rising = false;
    h.check("Q4_along_its_route_the_value_rises_towards_the_goal", rising);
    // the shortest route's return, by hand from the rewards: (shortest - 1) steps of -1, then +10, each discounted
    double v = 0.0; for (int k = 0; k < shortest - 1; ++k) v += std::pow(cfg.gamma, k) * -1.0; v += std::pow(cfg.gamma, shortest - 1) * 10.0;
    const double atStart = q.best(maze.index(maze.start()));
    std::printf("INFO Q4 value at the start: learned %.4f, worked out %.4f (shortest route %d steps)\n", atStart, v, shortest);
    h.check("Q4_the_value_at_the_start_is_the_shortest_routes_discounted_return", std::fabs(atStart - v) < 0.25, "learned " + std::to_string(atStart) + ", worked out " + std::to_string(v)); }
  // ---- Q5
  { GridWorld again = GridWorld::parse(kMaze);
    QTable q2(again.states(), again.actions());
    qLearn(again, q2, cfg);
    h.check("Q5_the_same_seed_learns_the_same_table", q2.q == q.q); }
  // ---- Q6
  { Rules slippery; slippery.slip = 0.2; slippery.max_steps = 200;
    GridWorld cliff = GridWorld::parse(kCliff, {}, slippery, 11);
    QLearningConfig c; c.episodes = 4000; c.alpha = 0.1; c.gamma = 0.95; c.epsilon_start = 1.0; c.epsilon_end = 0.05; c.seed = 3;
    QTable qc(cliff.states(), cliff.actions());
    qLearn(cliff, qc, c);
    const double learned = successRate(kCliff, 0.2, [&qc](int s) { return qc.greedy(s); }, 1000, 99);
    // the shortest way, whatever slips: from every cell, the action that the rules say gets nearest the goal
    const GridWorld still = GridWorld::parse(kCliff);
    std::vector<int> towards(static_cast<std::size_t>(still.states()), 0);
    for (int s = 0; s < still.states(); ++s) {
      const Pos p = still.at(s); if (!still.passable(p) || still.terminal(p)) continue;
      const SearchResult r = planRoute(still, p); if (r.found && !r.actions.empty()) towards[static_cast<std::size_t>(s)] = r.actions.front();
    }
    const double edge = successRate(kCliff, 0.2, [&towards](int s) { return towards[static_cast<std::size_t>(s)]; }, 1000, 99);
    std::printf("INFO Q6 reached the goal in 1000 slippery episodes: learned route %.3f, shortest way along the edge %.3f\n", learned, edge);
    h.check("Q6_on_a_slippery_cliff_it_learns_a_route_that_reaches_the_goal_far_more_often_than_the_edge", learned > 0.8 && learned > edge + 0.2,
            "learned " + std::to_string(learned) + ", shortest way along the edge " + std::to_string(edge)); }

  // ---- controls
  { GridWorld m = GridWorld::parse(kMaze);
    QLearningConfig none = cfg; none.alpha = 0.0;   // it acts, but never updates a value
    QTable qn(m.states(), m.actions());
    qLearn(m, qn, none);
    const Rollout r = greedyRollout(m, qn, 200);
    h.control("control_an_agent_that_never_updates_does_not_find_the_route", !(r.ended_well && static_cast<int>(r.actions.size()) == shortest), std::to_string(r.actions.size()) + " steps");
    GridWorld m2 = GridWorld::parse(kMaze, {}, {}, 5);
    Random rng(5); int good = 0, steps = 0; const int n = 200;
    for (int e = 0; e < n; ++e) { m2.reset(); for (;;) { const Observation o = m2.step(rng.below(4)); if (o.ended) { if (m2.state().reached_goal) { ++good; steps += m2.state().steps; } break; } } }
    h.control("control_an_agent_acting_at_random_does_not_find_the_route", good == 0 || steps / std::max(1, good) > 3 * shortest,
              std::to_string(good) + " of " + std::to_string(n) + " reached the goal, " + std::to_string(good ? steps / good : 0) + " steps on average"); }
  return h.finish(result);
}
