// nexa::learning::agent — step A2 of the owner's learning plan (2026-10-23): a planner.
//
// The owner's words: "Build a planner. make model to Learn graphs, breadth-first search (BFS), shortest paths and
// search trees. Success: The agent finds a valid route without being given the route itself."
//
//   graph        - states joined by actions: from a state, each action leads to a state (`Successors`)
//   BFS          - the states are taken in order of how many actions away they are, so the first goal reached is one
//                  of the nearest; nothing is visited twice
//   search tree  - every state reached keeps the state it was reached from and the action that did it (`parent`);
//                  the route is read back from the goal along those links
//   shortest     - `depth` holds how many actions each state is from the start
//
// The graph is a function, not a map: the same search runs on a world's true rules (this step) and on a model the
// agent learned from its own experience (step A4). Pure, deterministic, header-only standard C++20.
#pragma once

#include <deque>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "nexa/learning/agent/grid_world.hpp"

namespace nexa::learning::agent {

/** From a state, an action leads to a state. */
struct Edge { int action = 0; int to = 0; };

/** What a breadth-first search found, and the tree it grew. */
struct SearchResult {
  bool found = false;
  int start = -1, goal = -1;
  std::vector<int> actions;              // the route, in order
  std::vector<int> states;               // the states along it, the start first and the goal last
  std::vector<int> parent;               // the search tree: the state each state was reached from (-1: not reached, or the start)
  std::vector<int> parent_action;        // and the action that reached it
  std::vector<int> depth;                // actions from the start (-1: not reached)
  int expanded = 0;                      // states taken off the queue
  std::string why;                       // when nothing was found: why, in words

  /** The route read back from a state to the start along the tree, start first; empty when it was not reached. */
  std::vector<int> pathTo(int s) const {
    std::vector<int> back;
    if (s < 0 || s >= static_cast<int>(depth.size()) || depth[static_cast<std::size_t>(s)] < 0) return back;
    for (int at = s; at != -1; at = parent[static_cast<std::size_t>(at)]) back.insert(back.begin(), at);
    return back;
  }
};

/**
 * Breadth-first search over `states` states from `start`, along `successors(s)` (a list of Edge), until a state with
 * `isGoal(s)` is taken off the queue. Actions are tried in the order the successors give them, so equal-length routes
 * are chosen the same way every time.
 */
template <typename Successors, typename IsGoal>
SearchResult breadthFirst(int states, int start, const Successors& successors, const IsGoal& isGoal) {
  SearchResult r;
  r.start = start;
  r.parent.assign(static_cast<std::size_t>(states), -1);
  r.parent_action.assign(static_cast<std::size_t>(states), -1);
  r.depth.assign(static_cast<std::size_t>(states), -1);
  if (start < 0 || start >= states) { r.why = "the start is not a state of this graph"; return r; }
  std::deque<int> queue{start};
  r.depth[static_cast<std::size_t>(start)] = 0;
  while (!queue.empty()) {
    const int s = queue.front(); queue.pop_front();
    ++r.expanded;
    if (isGoal(s)) {
      r.found = true; r.goal = s;
      r.states = r.pathTo(s);
      for (std::size_t i = 1; i < r.states.size(); ++i) r.actions.push_back(r.parent_action[static_cast<std::size_t>(r.states[i])]);
      return r;
    }
    for (const Edge& e : successors(s)) {
      if (e.to < 0 || e.to >= states || r.depth[static_cast<std::size_t>(e.to)] >= 0) continue;
      r.depth[static_cast<std::size_t>(e.to)] = r.depth[static_cast<std::size_t>(s)] + 1;
      r.parent[static_cast<std::size_t>(e.to)] = s;
      r.parent_action[static_cast<std::size_t>(e.to)] = e.action;
      queue.push_back(e.to);
    }
  }
  r.why = "no goal can be reached from the start: " + std::to_string(r.expanded) + " states searched";
  return r;
}

/**
 * A grid world's true rules as a graph, for a planner that is allowed them: from an open cell, each action leads where
 * `GridWorld::next` says. An action that leaves the agent where it is is no edge. A goal or a hazard ends the episode, so
 * nothing leads on from either: a route can end in a hazard but never pass through one, and only a goal is a goal.
 * The function reads `w` where it stands: it must not outlive the world it was made from.
 */
inline std::function<std::vector<Edge>(int)> gridSuccessors(const GridWorld& w) {
  return [&w](int s) {
    std::vector<Edge> out;
    const Pos p = w.at(s);
    if (!w.passable(p) || w.terminal(p)) return out;
    for (Action a : kAllActions) {
      const Pos q = w.next(p, a);
      if (q != p) out.push_back({static_cast<int>(a), w.index(q)});
    }
    return out;
  };
}

/** The shortest route from `from` to a goal of `w`, found from the rules alone. */
inline SearchResult planRoute(const GridWorld& w, Pos from) {
  return breadthFirst(w.states(), w.index(from), gridSuccessors(w), [&w](int s) { return w.cell(w.at(s)) == Cell::Goal; });
}

}  // namespace nexa::learning::agent
