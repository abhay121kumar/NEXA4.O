// Step A2 of the owner's learning plan (2026-10-23): the planner. Success, in the owner's words: "The agent finds a
// valid route without being given the route itself."
//
//   P1 from the rules alone, a route is found, and carried out in the world it reaches the goal
//   P2 it is a shortest route: as long as the distance an independent method computes (repeated relaxation over the
//      rules, no queue), on four maps - from EVERY open cell of the first one
//   P3 the search tree holds the route: each state's parent is the one before it, its depth its place on the route
//   P4 a goal that cannot be reached is said to be unreachable, with how much was searched
//   P5 a hazard is never passed through, even when the way through it is shorter
//   P6 rules the planner is told (cells that push, actions that move another way) are planned with, and the route works
// Controls: a depth-first search with the same rules finds a route that is NOT the shortest, and a planner that ignores
// the walls finds a route that does NOT work - each check is shown to see the fault it is there for.
//
//   argv[1] result json
#include <climits>
#include <functional>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/learning/agent/search.hpp"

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
const std::vector<std::string> kOpen = {
    ".....",
    ".....",
    "S...G",
    ".....",
    ".....",
};
const std::vector<std::string> kHazardShortcut = {
    "#########",
    "#S..X..G#",
    "#.#####.#",
    "#.......#",
    "#########",
};

// the independent shortest distance to a goal: relax every edge of the rules until nothing changes (no queue, no tree)
std::vector<int> distanceToGoal(const GridWorld& w) {
  const int n = w.states();
  std::vector<int> d(static_cast<std::size_t>(n), INT_MAX);
  for (int s = 0; s < n; ++s) if (w.cell(w.at(s)) == Cell::Goal) d[static_cast<std::size_t>(s)] = 0;
  for (bool changed = true; changed;) {
    changed = false;
    for (int s = 0; s < n; ++s) {
      const Pos p = w.at(s);
      if (!w.passable(p) || w.terminal(p)) continue;
      for (Action a : kAllActions) {
        const int t = w.index(w.next(p, a));
        if (d[static_cast<std::size_t>(t)] != INT_MAX && d[static_cast<std::size_t>(t)] + 1 < d[static_cast<std::size_t>(s)]) { d[static_cast<std::size_t>(s)] = d[static_cast<std::size_t>(t)] + 1; changed = true; }
      }
    }
  }
  return d;
}

// carry a route out in the world, from `from`: did it end at the goal, in exactly that many steps?
bool works(GridWorld w, Pos from, const std::vector<int>& actions) {
  w.resetAt(from);
  StepResult r;
  for (int a : actions) r = w.act(static_cast<Action>(a));
  return !actions.empty() && r.state.reached_goal && r.state.steps == static_cast<int>(actions.size());
}

bool treeHoldsTheRoute(const SearchResult& r) {
  if (!r.found || r.states.size() != r.actions.size() + 1) return false;
  for (std::size_t i = 1; i < r.states.size(); ++i) {
    const auto s = static_cast<std::size_t>(r.states[i]);
    if (r.parent[s] != r.states[i - 1] || r.parent_action[s] != r.actions[i - 1] || r.depth[s] != static_cast<int>(i)) return false;
  }
  return r.pathTo(r.goal) == r.states;
}

// the control's search: depth-first, the same rules, the same order of actions
SearchResult depthFirst(const GridWorld& w, Pos from) {
  SearchResult r; r.parent.assign(static_cast<std::size_t>(w.states()), -1); r.parent_action = r.parent; r.depth = r.parent;
  const auto next = gridSuccessors(w);
  std::function<bool(int)> go = [&](int s) {
    if (w.cell(w.at(s)) == Cell::Goal) { r.found = true; r.goal = s; return true; }
    for (const Edge& e : next(s)) {
      if (r.depth[static_cast<std::size_t>(e.to)] >= 0) continue;
      r.depth[static_cast<std::size_t>(e.to)] = r.depth[static_cast<std::size_t>(s)] + 1; r.parent[static_cast<std::size_t>(e.to)] = s; r.parent_action[static_cast<std::size_t>(e.to)] = e.action;
      if (go(e.to)) return true;
    }
    return false;
  };
  const int start = w.index(from); r.depth[static_cast<std::size_t>(start)] = 0;
  if (go(start)) { r.states = r.pathTo(r.goal); for (std::size_t i = 1; i < r.states.size(); ++i) r.actions.push_back(r.parent_action[static_cast<std::size_t>(r.states[i])]); }
  return r;
}
}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "agent-planner-result.json";

  // ---- P1, P2, P3 on the first map, from its start
  const GridWorld w = GridWorld::parse(kMap);
  const SearchResult r = planRoute(w, w.start());
  const std::vector<int> dist = distanceToGoal(w);
  h.check("P1_a_route_is_found_from_the_rules_alone_and_reaches_the_goal", r.found && works(w, w.start(), r.actions), r.why);
  h.check("P2_it_is_as_short_as_the_independent_distance", r.found && static_cast<int>(r.actions.size()) == dist[static_cast<std::size_t>(w.index(w.start()))],
          std::to_string(r.actions.size()) + " vs " + std::to_string(dist[static_cast<std::size_t>(w.index(w.start()))]));
  h.check("P3_the_search_tree_holds_the_route", treeHoldsTheRoute(r));

  // ---- P2 from every open cell of the first map
  { int starts = 0, good = 0; std::string bad;
    for (const Pos p : w.passableCells()) {
      if (w.terminal(p)) continue;
      ++starts;
      const SearchResult q = planRoute(w, p);
      const int d = dist[static_cast<std::size_t>(w.index(p))];
      const bool ok = d == INT_MAX ? !q.found : (q.found && static_cast<int>(q.actions.size()) == d && works(w, p, q.actions) && treeHoldsTheRoute(q));
      if (ok) ++good; else bad += " (" + std::to_string(p.row) + "," + std::to_string(p.col) + ")";
    }
    h.check("P2_from_every_open_cell_the_route_works_and_is_shortest", starts > 5 && good == starts, std::to_string(good) + " of " + std::to_string(starts) + bad);
  }

  // ---- P2 on a maze with dead ends and an open field
  for (const auto& [name, rows] : std::vector<std::pair<std::string, std::vector<std::string>>>{{"maze", kMaze}, {"open_field", kOpen}}) {
    const GridWorld m = GridWorld::parse(rows);
    const SearchResult q = planRoute(m, m.start());
    const int d = distanceToGoal(m)[static_cast<std::size_t>(m.index(m.start()))];
    h.check("P2_" + name + "_route_works_and_is_shortest", q.found && works(m, m.start(), q.actions) && static_cast<int>(q.actions.size()) == d && treeHoldsTheRoute(q),
            std::to_string(q.actions.size()) + " vs " + std::to_string(d));
  }

  // ---- P4 an enclosed goal
  { const GridWorld shut = GridWorld::parse({"#####", "#S#G#", "#####"});
    const SearchResult q = planRoute(shut, shut.start());
    h.check("P4_an_unreachable_goal_is_said_to_be_unreachable", !q.found && q.actions.empty() && q.why.find("no goal can be reached") != std::string::npos && q.expanded == 1, q.why);
  }

  // ---- P5 a hazard on the shorter way
  { const GridWorld hz = GridWorld::parse(kHazardShortcut);
    const SearchResult q = planRoute(hz, hz.start());
    bool through = false; for (int s : q.states) if (hz.cell(hz.at(s)) == Cell::Hazard) through = true;
    // the length is compared with the independent distance, never with a number counted by hand (mistakes file, item 11)
    const int d = distanceToGoal(hz)[static_cast<std::size_t>(hz.index(hz.start()))];
    h.check("P5_a_hazard_is_never_passed_through", q.found && !through && works(hz, hz.start(), q.actions) && static_cast<int>(q.actions.size()) == d && d > 6,
            std::to_string(q.actions.size()) + " actions, distance " + std::to_string(d) + " (6 is the way through the hazard)");
  }

  // ---- P6 rules the planner is told
  { const GridWorld push = GridWorld::parse({"S>>>.G"});
    const SearchResult q = planRoute(push, push.start());
    const int d = distanceToGoal(push)[static_cast<std::size_t>(push.index(push.start()))];
    h.check("P6_cells_that_push_are_planned_with", q.found && works(push, push.start(), q.actions) && static_cast<int>(q.actions.size()) == d && d < 5,
            std::to_string(q.actions.size()) + " actions, distance " + std::to_string(d) + " (5 without the push)");
    Rules turned; turned.action_map = {3, 0, 1, 2};
    const GridWorld t = GridWorld::parse(kMaze, {}, turned);
    const SearchResult u = planRoute(t, t.start());
    h.check("P6_actions_that_move_another_way_are_planned_with", u.found && works(t, t.start(), u.actions)
            && static_cast<int>(u.actions.size()) == distanceToGoal(t)[static_cast<std::size_t>(t.index(t.start()))]);
  }

  // ---- controls
  { const GridWorld open = GridWorld::parse(kOpen);
    const SearchResult dfs = depthFirst(open, open.start());
    const int d = distanceToGoal(open)[static_cast<std::size_t>(open.index(open.start()))];
    h.control("control_a_depth_first_route_is_seen_not_to_be_the_shortest", dfs.found && works(open, open.start(), dfs.actions) && static_cast<int>(dfs.actions.size()) != d,
              std::to_string(dfs.actions.size()) + " vs " + std::to_string(d));
    const GridWorld maze = GridWorld::parse(kMaze);
    const auto throughWalls = [&maze](int s) {   // a planner that ignores the walls
      std::vector<Edge> out; const Pos p = maze.at(s);
      if (maze.terminal(p)) return out;
      for (Action a : kAllActions) { const Pos q = moved(p, a); if (maze.inside(q)) out.push_back({static_cast<int>(a), maze.index(q)}); }
      return out;
    };
    const SearchResult blind = breadthFirst(maze.states(), maze.index(maze.start()), throughWalls, [&maze](int s) { return maze.cell(maze.at(s)) == Cell::Goal; });
    h.control("control_a_route_through_walls_is_seen_not_to_work", blind.found && !works(maze, maze.start(), blind.actions), std::to_string(blind.actions.size()) + " actions");
  }
  return h.finish(result);
}
