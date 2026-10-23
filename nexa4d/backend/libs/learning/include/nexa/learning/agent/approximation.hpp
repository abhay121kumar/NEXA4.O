// nexa::learning::agent — step A6 of the owner's learning plan (2026-10-23): beyond a table.
//
// The owner's words: "Generalize beyond a small table. Learn linear function approximation, neural networks,
// backpropagation and eventually Deep Q-Networks (DQN). Success: The agent can estimate action values in states it has
// not individually stored in a table."
//
// A table (step A3) holds one number per state it has met; a state it has never met has nothing. Here a state is
// described by what the agent SENSES of it - numbers that mean the same in every maze - and the action values are a
// FUNCTION of those numbers, so a state never met still gets values:
//   senses       - where the goal lies, as a compass (how far across and down, scaled to the maze), and which of the
//                  four ways is walled. Not the rules, not a route, not the map
//   linear       - Q(s, a) = w_a . senses(s) + b_a: the existing network with no hidden layer IS a linear function;
//                  trained by semi-gradient Q-learning (Sutton and Barto, 2nd ed., section 10.1)
//   network      - the existing `nexa::learning::Network` with a hidden layer: forward, back propagation of the error,
//                  gradient step (backend/libs/learning/include/nexa/learning/network.hpp, checked against finite
//                  differences in learning_tests). Only the output of the action taken is corrected (per-output weights)
//   DQN          - Mnih et al., Nature 518 (2015): experiences kept in a replay buffer and learned from in random
//                  batches, so one run of correlated steps does not drag the function; the targets come from a frozen
//                  copy of the network, refreshed every `sync` updates, so the target does not move with every step
//
// The agent is trained on some mazes and judged on mazes it never saw: every state there is one it never stored.
// Seeded; header-only standard C++20.
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

#include "nexa/learning/agent/grid_world.hpp"
#include "nexa/learning/network.hpp"

namespace nexa::learning::agent {

inline constexpr std::size_t kSenses = 6;

/** What the agent senses at `p`: the goal across and down (each in [-1, 1]), then up/right/down/left walled (1) or open (0). */
inline std::vector<double> senses(const GridWorld& w, Pos p, Pos goal) {
  const double across = static_cast<double>(std::max(1, w.cols() - 1)), down = static_cast<double>(std::max(1, w.rows() - 1));
  std::vector<double> x{static_cast<double>(goal.col - p.col) / across, static_cast<double>(goal.row - p.row) / down};
  for (Action a : kAllActions) x.push_back(w.passable(moved(p, a)) ? 0.0 : 1.0);
  return x;
}

/** One maze an agent senses rather than counts: reset at a start, act, get what it senses next. */
class SensedWorld {
 public:
  explicit SensedWorld(GridWorld w) : w_(std::move(w)), goal_(w_.goals().front()) {}
  std::vector<double> resetAt(Pos p) { w_.resetAt(p); return senses(w_, p, goal_); }
  struct Step { std::vector<double> x; double reward = 0.0; bool ended = false, cut_off = false; };
  Step act(int a) { const StepResult r = w_.act(static_cast<Action>(a)); return {senses(w_, r.state.at, goal_), r.reward, r.ended, r.state.cut_off}; }
  const GridWorld& world() const { return w_; }
  GridWorld& world() { return w_; }
  Pos goal() const { return goal_; }
 private:
  GridWorld w_;
  Pos goal_;
};

/** The action with the highest estimated value (equal values: the lowest action number). */
inline int greedyOf(const std::vector<double>& q) { int b = 0; for (int a = 1; a < static_cast<int>(q.size()); ++a) if (q[static_cast<std::size_t>(a)] > q[static_cast<std::size_t>(b)]) b = a; return b; }

struct ApproxConfig {
  int episodes = 4000;
  int max_steps = 60;
  double gamma = 0.95;
  double rate = 0.005;            // the gradient step
  double eps_start = 1.0, eps_end = 0.05;
  bool replay = true;             // DQN: learn from random batches of kept experiences (false: from each step as it comes)
  bool target = true;             // DQN: targets from a frozen copy refreshed every `sync` updates (false: from the network itself)
  int capacity = 20000, batch = 16, warmup = 500, sync = 500;
  std::uint64_t seed = 5;
};

struct ApproxReport { long steps = 0, updates = 0; double first_returns = 0.0, last_returns = 0.0; };

/**
 * Train `net` (inputs kSenses, outputs kActions, Values) by Q-learning on `mazes`, starting each episode in a random
 * maze at a random open cell. With `replay` and `target` off it is semi-gradient Q-learning on each step as it comes;
 * with both on it is a Deep Q-Network.
 */
inline ApproxReport trainQ(nexa::learning::Network& net, std::vector<SensedWorld>& mazes, const ApproxConfig& c) {
  struct Kept { std::vector<double> x; int a; double r; std::vector<double> x2; bool end; };
  ApproxReport rep;
  Random rng(c.seed);
  nexa::learning::Network frozen = net;
  std::vector<Kept> kept; kept.reserve(static_cast<std::size_t>(c.capacity));
  std::size_t next = 0;
  auto learnFrom = [&](const Kept& k) {
    const nexa::learning::Network& t = c.target ? frozen : net;
    const double y = k.r + (k.end ? 0.0 : c.gamma * [&] { const auto q2 = t.predict(k.x2); return *std::max_element(q2.begin(), q2.end()); }());
    std::vector<double> target = net.predict(k.x), weight(target.size(), 0.0);
    target[static_cast<std::size_t>(k.a)] = y; weight[static_cast<std::size_t>(k.a)] = 1.0;   // only the action taken is corrected
    net.learn(k.x, target, c.rate, 0.0, weight);
    if (c.target && ++rep.updates % c.sync == 0) frozen = net;
    if (!c.target) ++rep.updates;
  };
  double sumFirst = 0.0, sumLast = 0.0; const int tenth = std::max(1, c.episodes / 10);
  for (int e = 0; e < c.episodes; ++e) {
    const double eps = c.eps_start + (c.eps_end - c.eps_start) * static_cast<double>(e) / std::max(1, c.episodes - 1);
    SensedWorld& m = mazes[static_cast<std::size_t>(rng.below(static_cast<int>(mazes.size())))];
    std::vector<Pos> open; for (const Pos p : m.world().passableCells()) if (!m.world().terminal(p)) open.push_back(p);
    std::vector<double> x = m.resetAt(open[static_cast<std::size_t>(rng.below(static_cast<int>(open.size())))]);
    double ret = 0.0;
    for (int t = 0; t < c.max_steps; ++t) {
      const int a = rng.uniform() < eps ? rng.below(kActions) : greedyOf(net.predict(x));
      const SensedWorld::Step s = m.act(a);
      ++rep.steps; ret += s.reward;
      const bool end = s.ended && !s.cut_off;
      Kept k{x, a, s.reward, s.x, end};
      if (c.replay) {
        if (static_cast<int>(kept.size()) < c.capacity) kept.push_back(k); else { kept[next] = k; next = (next + 1) % kept.size(); }
        if (static_cast<int>(kept.size()) >= c.warmup)
          for (int b = 0; b < c.batch; ++b) learnFrom(kept[static_cast<std::size_t>(rng.below(static_cast<int>(kept.size())))]);
      } else learnFrom(k);
      x = s.x;
      if (s.ended) break;
    }
    if (e < tenth) sumFirst += ret;
    if (e >= c.episodes - tenth) sumLast += ret;
  }
  rep.first_returns = sumFirst / tenth; rep.last_returns = sumLast / tenth;
  return rep;
}

/** A maze of `rows` x `cols` with a wall around it, `walls` single walls inside, a goal and a start, all from `seed`. */
inline GridWorld randomMaze(int rows, int cols, int walls, std::uint64_t seed, int max_steps = 60) {
  Random r(seed);
  std::vector<std::string> m(static_cast<std::size_t>(rows), std::string(static_cast<std::size_t>(cols), '.'));
  for (int i = 0; i < rows; ++i) for (int j = 0; j < cols; ++j) if (i == 0 || j == 0 || i == rows - 1 || j == cols - 1) m[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] = '#';
  auto inner = [&]() { return Pos{1 + r.below(rows - 2), 1 + r.below(cols - 2)}; };
  auto cell = [&](Pos p) -> char& { return m[static_cast<std::size_t>(p.row)][static_cast<std::size_t>(p.col)]; };
  const Pos g = inner(); cell(g) = 'G';
  Pos s = inner(); while (s == g) s = inner();
  cell(s) = 'S';
  for (int k = 0; k < walls; ++k) { const Pos p = inner(); if (cell(p) == '.') cell(p) = '#'; }
  Rules rules; rules.max_steps = max_steps;
  return GridWorld::parse(m, {}, rules, seed);
}

}  // namespace nexa::learning::agent
