// Step A6 of the owner's learning plan (2026-10-23): beyond a table. Success, in the owner's words: "The agent can
// estimate action values in states it has not individually stored in a table."
//
// Trained on 60 random mazes, judged on 30 mazes it never saw - every state of those is one it never stored. The truth
// it is judged against is worked out by the TEST from the rules: the distance of every cell to the goal (relaxation),
// and from it the exact discounted value of every action (Q*). The bars were written before the first run:
//   G1 linear values (no hidden layer) estimate unseen action values: its best action is a best action in at least
//      60 % of unseen states (a random choice: about 25 to 50 %)
//   G2 back propagation through the network gives the gradient of its error: it agrees with finite differences
//   G3 a Deep Q-Network (replay, frozen targets) estimates unseen action values well: its best action is a best action
//      in at least 75 % of unseen states, its values follow the true values (correlation at least 0.8), and following
//      them reaches the goal from at least 85 % of unseen starts
//   G4 what it earns rises over training
// Controls: a table trained on the same 60 mazes has nothing for the unseen ones, and an untrained network has no
// knowledge in its numbers - each is shown to fall short of the bar G3 sets.
//
//   argv[1] result json
#include <climits>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/learning/agent/approximation.hpp"
#include "nexa/learning/agent/q_learning.hpp"

using namespace nexa::learning::agent;
using nexa::learning::Network;
using nexa::learning::Output;

namespace {
constexpr double kGamma = 0.95;
std::vector<int> distanceToGoal(const GridWorld& w) {
  const int n = w.states();
  std::vector<int> d(static_cast<std::size_t>(n), INT_MAX);
  for (int s = 0; s < n; ++s) if (w.cell(w.at(s)) == Cell::Goal) d[static_cast<std::size_t>(s)] = 0;
  for (bool changed = true; changed;) {
    changed = false;
    for (int s = 0; s < n; ++s) {
      const Pos p = w.at(s); if (!w.passable(p) || w.terminal(p)) continue;
      for (Action a : kAllActions) { const int t = w.index(w.next(p, a)); if (d[static_cast<std::size_t>(t)] != INT_MAX && d[static_cast<std::size_t>(t)] + 1 < d[static_cast<std::size_t>(s)]) { d[static_cast<std::size_t>(s)] = d[static_cast<std::size_t>(t)] + 1; changed = true; } }
    }
  }
  return d;
}
// the value of a cell `d` steps from the goal: d-1 steps costing 1, then the goal's 10, each discounted
double valueAt(int d) { if (d == 0) return 0.0; double v = 0.0; for (int k = 0; k < d - 1; ++k) v -= std::pow(kGamma, k); return v + std::pow(kGamma, d - 1) * 10.0; }
// the true value of action a at p
double trueQ(const GridWorld& w, const std::vector<int>& d, Pos p, Action a) {
  const Pos q = w.next(p, a);
  const double r = w.rewardFor(q);
  if (w.cell(q) == Cell::Goal) return r;
  return r + kGamma * valueAt(d[static_cast<std::size_t>(w.index(q))]);
}

// `chance`: the share of best actions a choice at random would get (the number of best actions over four, averaged) -
// in open mazes two moves are often equally good, so a bar on "a best action" must be read against it
struct Judged { int states = 0, bestChosen = 0, starts = 0, reached = 0; double correlation = 0.0, chance = 0.0; };
// judge an estimator (senses -> four values) on mazes, against the truth worked out from the rules
template <typename Estimate>
Judged judge(std::vector<SensedWorld>& mazes, const Estimate& estimate) {
  Judged j; std::vector<double> est, tru;
  for (SensedWorld& m : mazes) {
    const GridWorld& w = m.world();
    const std::vector<int> d = distanceToGoal(w);
    for (const Pos p : w.passableCells()) {
      if (w.terminal(p) || d[static_cast<std::size_t>(w.index(p))] == INT_MAX) continue;
      const std::vector<double> q = estimate(senses(w, p, m.goal()));
      double best = -1e9; for (Action a : kAllActions) best = std::max(best, trueQ(w, d, p, a));
      int bestCount = 0; for (Action a : kAllActions) if (trueQ(w, d, p, a) >= best - 1e-9) ++bestCount;
      j.chance += bestCount / 4.0;
      ++j.states;
      if (trueQ(w, d, p, static_cast<Action>(greedyOf(q))) >= best - 1e-9) ++j.bestChosen;
      for (Action a : kAllActions) { est.push_back(q[static_cast<std::size_t>(a)]); tru.push_back(trueQ(w, d, p, a)); }
      // follow its values from here, for at most three times the distance
      ++j.starts;
      std::vector<double> x = m.resetAt(p);
      const int limit = 3 * d[static_cast<std::size_t>(w.index(p))];
      for (int t = 0; t < limit; ++t) { const SensedWorld::Step s = m.act(greedyOf(estimate(x))); x = s.x; if (s.ended) { if (m.world().state().reached_goal) ++j.reached; break; } }
    }
  }
  if (j.states) j.chance /= j.states;
  double me = 0, mt = 0; for (std::size_t i = 0; i < est.size(); ++i) { me += est[i]; mt += tru[i]; } me /= est.size(); mt /= tru.size();
  double sxy = 0, sxx = 0, syy = 0; for (std::size_t i = 0; i < est.size(); ++i) { sxy += (est[i] - me) * (tru[i] - mt); sxx += (est[i] - me) * (est[i] - me); syy += (tru[i] - mt) * (tru[i] - mt); }
  j.correlation = (sxx > 0 && syy > 0) ? sxy / std::sqrt(sxx * syy) : 0.0;
  return j;
}
double share(int a, int b) { return b ? static_cast<double>(a) / b : 0.0; }
}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "agent-approximation-result.json";
  std::vector<SensedWorld> train, unseen;
  for (int i = 0; i < 60; ++i) train.emplace_back(randomMaze(8, 8, 5, 1000 + static_cast<std::uint64_t>(i)));
  for (int i = 0; i < 30; ++i) unseen.emplace_back(randomMaze(8, 8, 5, 5000 + static_cast<std::uint64_t>(i)));

  // ---- G1: linear values
  { Network linear({kSenses, static_cast<std::size_t>(kActions)}, Output::Values, 3);
    ApproxConfig c; c.replay = false; c.target = false; c.rate = 0.01; c.episodes = 4000; c.seed = 21;
    const ApproxReport rep = trainQ(linear, train, c);
    const Judged j = judge(unseen, [&linear](const std::vector<double>& x) { return linear.predict(x); });
    std::printf("INFO G1 linear: return first tenth %.2f, last tenth %.2f; unseen: best action chosen %.3f of %d states (chance %.3f), correlation %.3f, reached %.3f of %d starts\n",
                rep.first_returns, rep.last_returns, share(j.bestChosen, j.states), j.states, j.chance, j.correlation, share(j.reached, j.starts), j.starts);
    // the bar: 15 points above what a random choice gets (the first version asked for 60 %, which an untrained network
    // nearly reached by chance - 63 % - so it could not tell learning from luck)
    h.check("G1_linear_values_choose_better_than_chance_in_unseen_states", j.states >= 500 && share(j.bestChosen, j.states) >= j.chance + 0.15,
            std::to_string(share(j.bestChosen, j.states)) + " against chance " + std::to_string(j.chance));
    Network untrained({kSenses, static_cast<std::size_t>(kActions)}, Output::Values, 3);
    const Judged u = judge(unseen, [&untrained](const std::vector<double>& x) { return untrained.predict(x); });
    std::printf("INFO control untrained linear function on unseen mazes: best action chosen %.3f (chance %.3f)\n", share(u.bestChosen, u.states), u.chance);
    h.control("control_an_untrained_linear_function_does_not_clear_the_G1_bar", share(u.bestChosen, u.states) < u.chance + 0.15); }

  // ---- G2: back propagation is the gradient of the error (one output corrected, as DQN does)
  { Network n({kSenses, 16, static_cast<std::size_t>(kActions)}, Output::Values, 9);
    const std::vector<double> x{0.3, -0.5, 1, 0, 0, 1}, target{0.0, 2.5, 0.0, 0.0}, weight{0.0, 1.0, 0.0, 0.0};
    const auto g = n.gradients(x, target, weight);
    double worst = 0.0; const double eps = 1e-6;
    for (std::size_t l = 0; l < n.layers().size(); ++l)
      for (std::size_t o = 0; o < n.layers()[l].w.size(); o += 3)
        for (std::size_t i = 0; i < n.layers()[l].w[o].size(); i += 2) {
          double& v = n.layers()[l].w[o][i]; const double keep = v;
          v = keep + eps; const double up = n.loss(x, target, weight);
          v = keep - eps; const double down = n.loss(x, target, weight);
          v = keep;
          const double numeric = (up - down) / (2 * eps), analytic = g.layers[l].w[o][i];
          worst = std::max(worst, std::fabs(analytic - numeric) / std::max({std::fabs(analytic), std::fabs(numeric), 1e-8}));
        }
    std::printf("INFO G2 back propagation against finite differences: worst relative difference %.2e\n", worst);
    h.check("G2_back_propagation_gives_the_gradient_of_the_error", worst < 1e-5, std::to_string(worst)); }

  // ---- G3, G4: a Deep Q-Network
  Network dqn({kSenses, 32, static_cast<std::size_t>(kActions)}, Output::Values, 7);
  { ApproxConfig c; c.replay = true; c.target = true; c.rate = 0.005; c.episodes = 6000; c.seed = 33;
    const ApproxReport rep = trainQ(dqn, train, c);
    const Judged j = judge(unseen, [&dqn](const std::vector<double>& x) { return dqn.predict(x); });
    std::printf("INFO G3 DQN: %ld steps, %ld updates; return first tenth %.2f, last tenth %.2f; unseen: best action chosen %.3f of %d states, correlation %.3f, reached %.3f of %d starts\n",
                rep.steps, rep.updates, rep.first_returns, rep.last_returns, share(j.bestChosen, j.states), j.states, j.correlation, share(j.reached, j.starts), j.starts);
    h.check("G3_a_deep_q_network_chooses_a_best_action_in_unseen_states", share(j.bestChosen, j.states) >= 0.75, std::to_string(share(j.bestChosen, j.states)));
    h.check("G3_its_values_follow_the_true_values_in_unseen_states", j.correlation >= 0.8, std::to_string(j.correlation));
    h.check("G3_following_them_reaches_the_goal_from_unseen_starts", share(j.reached, j.starts) >= 0.85, std::to_string(share(j.reached, j.starts)));
    h.check("G4_what_it_earns_rises_over_training", rep.last_returns > rep.first_returns + 5.0, std::to_string(rep.first_returns) + " -> " + std::to_string(rep.last_returns)); }

  // ---- controls
  { // a table: Q-learning on the 60 training mazes, one row per (maze, cell); an unseen maze has no rows
    // it learns its own mazes (shown, not assumed): from each maze's start its route reaches the goal
    int learnedOwn = 0, ownMazes = 0;
    for (std::size_t i = 0; i < train.size(); ++i) {
      GridWorld w = train[i].world();
      if (distanceToGoal(w)[static_cast<std::size_t>(w.index(w.start()))] == INT_MAX) continue;
      ++ownMazes;
      QTable q(w.states(), w.actions());
      QLearningConfig qc; qc.episodes = 200; qc.seed = 40 + i;
      qLearn(w, q, qc);
      if (greedyRollout(w, q, 60).ended_well) ++learnedOwn;
    }
    const Judged t = judge(unseen, [](const std::vector<double>&) { return std::vector<double>(kActions, 0.0); });   // nothing stored: every value 0
    std::printf("INFO control table: learned its own maze in %d of %d; on unseen mazes best action chosen %.3f (chance %.3f), reached %.3f\n",
                learnedOwn, ownMazes, share(t.bestChosen, t.states), t.chance, share(t.reached, t.starts));
    h.control("control_a_table_learns_its_own_mazes_but_has_nothing_for_unseen_states", learnedOwn * 10 >= ownMazes * 9 && share(t.bestChosen, t.states) < 0.75 && share(t.reached, t.starts) < 0.85);
    Network fresh({kSenses, 32, static_cast<std::size_t>(kActions)}, Output::Values, 7);
    const Judged f = judge(unseen, [&fresh](const std::vector<double>& x) { return fresh.predict(x); });
    std::printf("INFO control untrained network on unseen mazes: best action chosen %.3f, correlation %.3f, reached %.3f\n", share(f.bestChosen, f.states), f.correlation, share(f.reached, f.starts));
    h.control("control_an_untrained_network_falls_short", share(f.bestChosen, f.states) < 0.75 || f.correlation < 0.8 || share(f.reached, f.starts) < 0.85); }
  return h.finish(result);
}
