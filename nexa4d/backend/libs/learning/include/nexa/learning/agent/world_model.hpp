// nexa::learning::agent — step A4 of the owner's learning plan (2026-10-23): learning how the world works.
//
// The owner's words: "make model to Learn how the world works. Hide parts of the environment's rules. Let the agent
// learn which actions cause which outcomes. Success: It builds a model of the environment from experience and uses that
// model to plan."
//
//   hidden rules - the agent acts through `IEnvironment` only: a state number in, a state number, a reward and an end
//                  out. It is not told that "up" may move another way, that a cell pushes, or that a move may slip
//   the model    - for every state and action it has TRIED, what followed: how often each next state came, the mean
//                  reward, how often the episode really ended there. Nothing is filled in for what it never tried
//   exploring    - to learn, the agent takes in each state an action it has not tried there yet; when every action of
//                  where it stands is known, it walks, by its own model, to the nearest state that still has one
//   planning     - the step A2 search, run on the model instead of the rules: from a state, each tried action leads to
//                  its most frequent outcome; a goal is a state where an episode really ended with a positive reward
//
// Header-only standard C++20, seeded. No map, no rule and no route of the world is read by anything in this file.
#pragma once

#include <map>
#include <set>
#include <vector>

#include "nexa/learning/agent/grid_world.hpp"
#include "nexa/learning/agent/search.hpp"

namespace nexa::learning::agent {

/** What the agent has seen each action do in each state. */
class LearnedModel {
 public:
  LearnedModel() = default;
  LearnedModel(int states, int actions) : states_(states), actions_(actions), seen_(static_cast<std::size_t>(states) * static_cast<std::size_t>(actions)) {}

  /** One experience: in `s`, action `a` gave `o`. */
  void record(int s, int a, const Observation& o) {
    Seen& x = seen_[key(s, a)];
    x.next[o.state] += 1; x.tries += 1; x.reward += o.reward;
    const bool realEnd = o.ended && !o.cut_off;
    if (realEnd) { x.ends += 1; ends_.insert(o.state); if (o.reward > 0.0) goals_.insert(o.state); }
    ++transitions_;
  }
  /** Change what is known of one pair to a new experience only - used when the world turns out to have changed (A5). */
  void forget(int s, int a) { seen_[key(s, a)] = Seen{}; }

  int states() const { return states_; }
  int actions() const { return actions_; }
  int tries(int s, int a) const { return seen_[key(s, a)].tries; }
  bool tried(int s, int a) const { return tries(s, a) > 0; }
  bool untriedIn(int s) const { for (int a = 0; a < actions_; ++a) if (!tried(s, a)) return true; return false; }
  long transitions() const { return transitions_; }

  struct Prediction { int next = -1; double reward = 0.0; bool ends = false; double probability = 0.0; };
  /** The most frequent outcome of `a` in `s` (equal counts: the lowest state number); `next` -1 when never tried. */
  Prediction predict(int s, int a) const {
    const Seen& x = seen_[key(s, a)];
    Prediction p;
    if (x.tries == 0) return p;
    int bestCount = -1;
    for (const auto& [to, n] : x.next) if (n > bestCount) { bestCount = n; p.next = to; }
    p.probability = static_cast<double>(bestCount) / x.tries;
    p.reward = x.reward / x.tries;
    p.ends = x.ends * 2 > x.tries;
    return p;
  }
  /** Every next state seen after `a` in `s`, with its share of the tries. */
  std::vector<std::pair<int, double>> outcomes(int s, int a) const {
    std::vector<std::pair<int, double>> out;
    const Seen& x = seen_[key(s, a)];
    for (const auto& [to, n] : x.next) out.push_back({to, static_cast<double>(n) / x.tries});
    return out;
  }
  /** A state where an episode really ended with a positive reward: learned to be a goal. */
  bool isGoal(int s) const { return goals_.count(s) != 0; }
  /** A state where an episode really ended, well or badly: nothing goes on from it. */
  bool isEnd(int s) const { return ends_.count(s) != 0; }
  const std::set<int>& goals() const { return goals_; }

 private:
  struct Seen { std::map<int, int> next; int tries = 0; int ends = 0; double reward = 0.0; };
  std::size_t key(int s, int a) const { return static_cast<std::size_t>(s) * static_cast<std::size_t>(actions_) + static_cast<std::size_t>(a); }
  int states_ = 0, actions_ = 0;
  std::vector<Seen> seen_;
  std::set<int> goals_, ends_;
  long transitions_ = 0;
};

/** The learned model as a graph: from a state that is not a learned end, each TRIED action leads to its most frequent
 *  outcome (staying put is no edge). An action never tried is no edge: the model does not pretend to know it. */
inline std::function<std::vector<Edge>(int)> modelSuccessors(const LearnedModel& m) {
  return [&m](int s) {
    std::vector<Edge> out;
    if (m.isEnd(s)) return out;
    for (int a = 0; a < m.actions(); ++a) {
      if (!m.tried(s, a)) continue;
      const LearnedModel::Prediction p = m.predict(s, a);
      if (p.next != s) out.push_back({a, p.next});
    }
    return out;
  };
}

/** Plan on the learned model: the fewest actions from `start` to a learned goal. */
inline SearchResult planOnModel(const LearnedModel& m, int start) {
  return breadthFirst(m.states(), start, modelSuccessors(m), [&m](int s) { return m.isGoal(s); });
}

/** What exploring came to. */
struct ExploreReport { int episodes = 0; long steps = 0; int pairs_tried = 0; bool frontier_left = true; };

/**
 * Learn the model by acting, for at most `episodes` episodes: in a state with an action not yet tried there, try one
 * (chosen at random among the untried); otherwise walk, by the model, towards the nearest state that still has an
 * untried action; when the model knows no way to one, act at random. Stops early once no reachable state has an untried
 * action left (`frontier_left` false).
 */
inline ExploreReport explore(IEnvironment& env, LearnedModel& m, int episodes, Random& rng) {
  ExploreReport rep;
  for (int e = 0; e < episodes; ++e) {
    ++rep.episodes;
    int s = env.reset();
    bool anyUntriedReachable = false;
    for (;;) {
      int a = -1;
      if (m.untriedIn(s)) {
        int untried[16]; int n = 0;
        for (int k = 0; k < m.actions() && n < 16; ++k) if (!m.tried(s, k)) untried[n++] = k;
        a = untried[rng.below(n)];
        anyUntriedReachable = true;
      } else {
        const SearchResult toFrontier = breadthFirst(m.states(), s, modelSuccessors(m), [&m](int t) { return m.untriedIn(t) && !m.isEnd(t); });
        if (toFrontier.found && !toFrontier.actions.empty()) { a = toFrontier.actions.front(); anyUntriedReachable = true; }
        else a = rng.below(m.actions());
      }
      const Observation o = env.step(a);
      m.record(s, a, o);
      ++rep.steps;
      s = o.state;
      if (o.ended) break;
    }
    // a full episode with nothing untried in reach from where it began: the frontier is exhausted
    if (!anyUntriedReachable) { rep.frontier_left = false; break; }
  }
  for (int s = 0; s < m.states(); ++s) for (int a = 0; a < m.actions(); ++a) if (m.tried(s, a)) ++rep.pairs_tried;
  return rep;
}

}  // namespace nexa::learning::agent
