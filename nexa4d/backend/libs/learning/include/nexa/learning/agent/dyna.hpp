// nexa::learning::agent — step A5 of the owner's learning plan (2026-10-23): planning and learning combined.
//
// The owner's words: "Combine planning and learning. Implement model-based reinforcement learning, planning with an
// imperfect model and updating the model after mistakes. Success: The agent can use its experience to improve future
// decisions, not merely memorize a route."
//
// Dyna-Q (Sutton 1990; Sutton and Barto, Reinforcement Learning, 2nd ed., section 8.2):
//   real step      - act in the world; the action's value is updated from what happened (step A3), and what happened
//                    is recorded in the model (step A4)
//   planning       - then, `planning_steps` times, a state and action the agent has tried is picked at random, the
//                    model is asked what it does, and the value is updated from that imagined step as if it were real.
//                    The model is imperfect: it knows only what was tried, and only as it was when it was tried
//   a mistake      - the world does something the model was sure it would not (a passage that was open is now shut):
//                    the model forgets what it held for that state and action and keeps what just happened. Planning
//                    then spreads the news to every value that depended on it, without walking there again
//
// The agent acts through `IEnvironment` only. Seeded; header-only standard C++20.
#pragma once

#include <utility>
#include <vector>

#include "nexa/learning/agent/q_learning.hpp"
#include "nexa/learning/agent/world_model.hpp"

namespace nexa::learning::agent {

struct DynaConfig {
  double alpha = 0.5, gamma = 0.95;
  int planning_steps = 30;     // imagined steps after every real one; 0 makes it plain Q-learning
  std::uint64_t seed = 7;
};

class DynaAgent {
 public:
  DynaAgent(int states, int actions, DynaConfig cfg) : q_(states, actions), model_(states, actions), rng_(cfg.seed), cfg_(cfg), known_(static_cast<std::size_t>(states) * static_cast<std::size_t>(actions), false) {}

  const QTable& values() const { return q_; }
  const LearnedModel& model() const { return model_; }
  int surprises() const { return surprises_; }
  long realSteps() const { return real_steps_; }
  long imaginedSteps() const { return imagined_steps_; }

  int choose(int s, double epsilon) { return chooseEpsilonGreedy(q_, s, epsilon, rng_); }

  /** One real step: in `s`, `a` gave `o`. Learn from it, correct the model if it was wrong, then plan. */
  void learn(int s, int a, const Observation& o) {
    ++real_steps_;
    if (model_.tried(s, a)) {
      const LearnedModel::Prediction p = model_.predict(s, a);
      // the model was sure (every try so far gave one outcome) and the world did something else: the world has
      // changed here, so what was held for this pair is forgotten and only the new experience is kept
      if (p.probability >= 1.0 && (p.next != o.state || p.ends != (o.ended && !o.cut_off))) { ++surprises_; model_.forget(s, a); }
    }
    model_.record(s, a, o);
    const std::size_t k = static_cast<std::size_t>(s) * static_cast<std::size_t>(q_.actions) + static_cast<std::size_t>(a);
    if (!known_[k]) { known_[k] = true; tried_.push_back({s, a}); }
    qUpdate(q_, s, a, o, cfg_.alpha, cfg_.gamma);
    plan(cfg_.planning_steps);
  }

  /** `n` imagined steps from the model, each from a state and action already tried. */
  void plan(int n) {
    for (int i = 0; i < n && !tried_.empty(); ++i) {
      const auto [s, a] = tried_[static_cast<std::size_t>(rng_.below(static_cast<int>(tried_.size())))];
      const LearnedModel::Prediction p = model_.predict(s, a);
      if (p.next < 0) continue;
      qUpdate(q_, s, a, Observation{p.next, p.reward, p.ends, false}, cfg_.alpha, cfg_.gamma);
      ++imagined_steps_;
    }
  }

  /** One episode in `env` with exploration `epsilon`; returns what it came to. */
  EpisodeStats episode(IEnvironment& env, double epsilon) {
    EpisodeStats st;
    int s = env.reset();
    for (;;) {
      const int a = choose(s, epsilon);
      const Observation o = env.step(a);
      learn(s, a, o);
      ++st.steps; st.total_reward += o.reward;
      s = o.state;
      if (o.ended) { st.ended_well = !o.cut_off && o.reward > 0.0; break; }
    }
    return st;
  }

 private:
  QTable q_;
  LearnedModel model_;
  Random rng_;
  DynaConfig cfg_;
  std::vector<bool> known_;
  std::vector<std::pair<int, int>> tried_;
  int surprises_ = 0;
  long real_steps_ = 0, imagined_steps_ = 0;
};

}  // namespace nexa::learning::agent
