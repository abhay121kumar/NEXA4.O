// nexa::learning::agent — step A3 of the owner's learning plan (2026-10-23): learning from experience.
//
// The owner's words: "Learn from experience. Implement tabular Q-learning, rewards, exploration and exploitation.
// Success: The agent learns a useful route by interacting with the environment."
//
//   action values - a table with one number per state and action: how much reward the agent expects from taking that
//                   action there and acting well afterwards (Q)
//   learning      - after every step, the number for the action just taken moves towards what happened: the reward,
//                   plus the discounted best value of where it landed (the Q-learning update, Watkins 1989):
//                     Q(s,a) <- Q(s,a) + alpha * (r + gamma * max_b Q(s',b) - Q(s,a))
//                   and at a real end (goal, hazard) nothing comes after, so the target is the reward alone
//   exploration   - with probability epsilon the agent tries an action at random, to find out what it does
//   exploitation  - otherwise it takes the action with the highest value it has learned; epsilon falls over the
//                   episodes, from mostly trying to mostly using what was learned
//
// The agent sees only `IEnvironment`: a state number, the reward and whether the episode ended. It is never told the
// map, the rules or a route. Every random choice comes from a seed. Header-only standard C++20.
#pragma once

#include <algorithm>
#include <cstdint>
#include <limits>
#include <vector>

#include "nexa/learning/agent/grid_world.hpp"

namespace nexa::learning::agent {

/** One number per state and action, all starting at `init`. */
struct QTable {
  int states = 0, actions = 0;
  std::vector<double> q;
  QTable() = default;
  QTable(int s, int a, double init = 0.0) : states(s), actions(a), q(static_cast<std::size_t>(s) * static_cast<std::size_t>(a), init) {}
  double& at(int s, int a) { return q[static_cast<std::size_t>(s) * static_cast<std::size_t>(actions) + static_cast<std::size_t>(a)]; }
  double at(int s, int a) const { return q[static_cast<std::size_t>(s) * static_cast<std::size_t>(actions) + static_cast<std::size_t>(a)]; }
  double best(int s) const { double m = -std::numeric_limits<double>::infinity(); for (int a = 0; a < actions; ++a) m = std::max(m, at(s, a)); return m; }
  /** The action with the highest value; equal values are settled by the lowest action number, so it is repeatable. */
  int greedy(int s) const { int b = 0; for (int a = 1; a < actions; ++a) if (at(s, a) > at(s, b)) b = a; return b; }
};

/** Explore with probability `epsilon` (an action at random), else exploit (the highest value; equal ones at random). */
inline int chooseEpsilonGreedy(const QTable& q, int s, double epsilon, Random& rng, bool* explored = nullptr) {
  if (rng.uniform() < epsilon) { if (explored) *explored = true; return rng.below(q.actions); }
  if (explored) *explored = false;
  const double m = q.best(s);
  int ties[16]; int n = 0;
  for (int a = 0; a < q.actions && n < 16; ++a) if (q.at(s, a) == m) ties[n++] = a;
  return ties[rng.below(n)];
}

/** The learning settings: the step size, the discount, and the exploration falling from `epsilon_start` to `epsilon_end`. */
struct QLearningConfig {
  int episodes = 400;
  double alpha = 0.5;            // how far each value moves towards what happened
  double gamma = 0.95;           // how much a reward one step later is worth now
  double epsilon_start = 1.0, epsilon_end = 0.05;
  std::uint64_t seed = 7;
};

/** What one episode came to. */
struct EpisodeStats { int steps = 0; double total_reward = 0.0; bool ended_well = false; int explored = 0; };

struct LearningReport {
  std::vector<EpisodeStats> episodes;
  long updates = 0;
  double meanReturn(std::size_t from, std::size_t to) const {
    double s = 0; std::size_t n = 0;
    for (std::size_t i = from; i < to && i < episodes.size(); ++i) { s += episodes[i].total_reward; ++n; }
    return n ? s / static_cast<double>(n) : 0.0;
  }
  double exploredShare(std::size_t from, std::size_t to) const {
    long e = 0, steps = 0;
    for (std::size_t i = from; i < to && i < episodes.size(); ++i) { e += episodes[i].explored; steps += episodes[i].steps; }
    return steps ? static_cast<double>(e) / static_cast<double>(steps) : 0.0;
  }
};

/** The exploration for episode `i` of `n`: falling in a straight line from the start value to the end value. */
inline double epsilonAt(const QLearningConfig& c, int i, int n) {
  if (n <= 1) return c.epsilon_end;
  return c.epsilon_start + (c.epsilon_end - c.epsilon_start) * static_cast<double>(i) / static_cast<double>(n - 1);
}

/** The Q-learning update for one step that was taken: the target is the reward, plus the discounted best value of the
 *  state it led to unless the episode really ended there. Returns how far the value moved. */
inline double qUpdate(QTable& q, int s, int a, const Observation& o, double alpha, double gamma) {
  const bool realEnd = o.ended && !o.cut_off;
  const double target = o.reward + (realEnd ? 0.0 : gamma * q.best(o.state));
  const double change = alpha * (target - q.at(s, a));
  q.at(s, a) += change;
  return change;
}

/** Learn by acting in `env` for `cfg.episodes` episodes. `ended_well` is an episode whose last reward was positive (the
 *  agent is told nothing more about goals than the rewards it receives). */
inline LearningReport qLearn(IEnvironment& env, QTable& q, const QLearningConfig& cfg) {
  LearningReport rep;
  Random rng(cfg.seed);
  for (int e = 0; e < cfg.episodes; ++e) {
    const double eps = epsilonAt(cfg, e, cfg.episodes);
    EpisodeStats st;
    int s = env.reset();
    for (;;) {
      bool explored = false;
      const int a = chooseEpsilonGreedy(q, s, eps, rng, &explored);
      const Observation o = env.step(a);
      qUpdate(q, s, a, o, cfg.alpha, cfg.gamma);
      ++rep.updates;
      ++st.steps; st.total_reward += o.reward; if (explored) ++st.explored;
      s = o.state;
      if (o.ended) { st.ended_well = !o.cut_off && o.reward > 0.0; break; }
    }
    rep.episodes.push_back(st);
  }
  return rep;
}

/** Follow the learned values without exploring, from a fresh episode, for at most `limit` steps. */
struct Rollout { std::vector<int> actions, states; double total_reward = 0.0; bool ended_well = false; bool ended = false; };
inline Rollout greedyRollout(IEnvironment& env, const QTable& q, int limit = 1000) {
  Rollout r;
  int s = env.reset(); r.states.push_back(s);
  for (int i = 0; i < limit; ++i) {
    const int a = q.greedy(s);
    const Observation o = env.step(a);
    r.actions.push_back(a); r.states.push_back(o.state); r.total_reward += o.reward;
    s = o.state;
    if (o.ended) { r.ended = true; r.ended_well = !o.cut_off && o.reward > 0.0; break; }
  }
  return r;
}

}  // namespace nexa::learning::agent
