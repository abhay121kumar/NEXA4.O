// Step A5 of the owner's learning plan (2026-10-23): planning and learning combined. Success, in the owner's words:
// "The agent can use its experience to improve future decisions, not merely memorize a route."
//
// Dyna-Q against the same agent with no planning steps (plain Q-learning), and against a memorised route, on a maze whose
// passage moves after the route was learned (the "blocking maze", Sutton and Barto, 2nd ed., example 8.2).
//   D1 imagined steps from its model learn the shortest route in fewer real episodes than real steps alone
//   D2 with its model still imperfect - after one real episode - it already goes the way it found to the goal
//   D3 when the passage moves, the model is corrected by the surprise: what it was sure of is replaced by what happened
//   D4 and it finds the new way: its own route reaches the goal again, as short as the changed maze allows
//   D5 from cells it never began from, its model plans routes that work
// Controls: the memorised route fails once the passage has moved and from another start; plain Q-learning after one
// episode does not yet know the way.
//
//   argv[1] result json
#include <cstdio>
#include <string>
#include <vector>

#include "../support/harness.hpp"
#include "nexa/learning/agent/dyna.hpp"
#include "nexa/learning/agent/search.hpp"

using namespace nexa::learning::agent;

namespace {
const std::vector<std::string> kBefore = {
    "###########",
    "#........G#",
    "#.........#",
    "########..#",
    "#.........#",
    "#..S......#",
    "###########",
};
GridWorld before() { Rules r; r.max_steps = 400; return GridWorld::parse(kBefore, {}, r, 3); }
// the passage moves: the gap on the right is shut, one on the left opens
void movePassage(GridWorld& w) { w.setCell({3, 8}, Cell::Wall); w.setCell({3, 9}, Cell::Wall); w.setCell({3, 1}, Cell::Open); w.setCell({3, 2}, Cell::Open); }

bool works(GridWorld w, Pos from, const std::vector<int>& actions) {
  w.resetAt(from);
  StepResult r;
  for (int a : actions) r = w.act(static_cast<Action>(a));
  return !actions.empty() && r.state.reached_goal && r.state.steps == static_cast<int>(actions.size());
}
bool greedyIsShortest(GridWorld& w, const QTable& q) {
  const int shortest = static_cast<int>(planRoute(w, w.start()).actions.size());
  const Rollout r = greedyRollout(w, q, 400);
  return r.ended_well && static_cast<int>(r.actions.size()) == shortest;
}
// real episodes until its own greedy route is the shortest; -1 when it never was within `limit`
int episodesToLearn(DynaAgent& agent, GridWorld& w, int limit, double epsilon) {
  for (int e = 0; e < limit; ++e) { agent.episode(w, epsilon); if (greedyIsShortest(w, agent.values())) return e + 1; }
  return -1;
}
}  // namespace

int main(int argc, char** argv) {
  nexa::test::Harness h;
  const std::string result = argc > 1 ? argv[1] : "agent-dyna-result.json";
  const double eps = 0.1;

  // ---- D1
  DynaConfig withPlanning; withPlanning.planning_steps = 30; withPlanning.seed = 11;
  DynaConfig noPlanning = withPlanning; noPlanning.planning_steps = 0;
  GridWorld w1 = before(), w2 = before();
  DynaAgent dyna(w1.states(), w1.actions(), withPlanning), plain(w2.states(), w2.actions(), noPlanning);
  const int dynaEpisodes = episodesToLearn(dyna, w1, 400, eps), plainEpisodes = episodesToLearn(plain, w2, 400, eps);
  std::printf("INFO D1 real episodes to learn the shortest route: with 30 imagined steps each %d, with none %d\n", dynaEpisodes, plainEpisodes);
  h.check("D1_imagined_steps_learn_the_route_in_fewer_real_episodes", dynaEpisodes > 0 && plainEpisodes > 0 && dynaEpisodes * 3 <= plainEpisodes,
          std::to_string(dynaEpisodes) + " against " + std::to_string(plainEpisodes));

  // ---- D2: after two episodes, with a model that still knows only part of the maze. (The first version asked this of
  //      ONE episode: the goal's reward is first seen at that episode's very end, with only the imagined steps of that
  //      one real step after it, so nothing can have spread back yet - the book's own result is the second episode.)
  { GridWorld a = before(), b = before();
    DynaAgent twice(a.states(), a.actions(), withPlanning), twiceNoPlan(b.states(), b.actions(), noPlanning);
    for (int e = 0; e < 2; ++e) { twice.episode(a, eps); twiceNoPlan.episode(b, eps); }
    const Rollout r1 = greedyRollout(a, twice.values(), 400), r2 = greedyRollout(b, twiceNoPlan.values(), 400);
    const int shortest = static_cast<int>(planRoute(a, a.start()).actions.size());
    int tried = 0, all = 0;
    for (int s = 0; s < a.states(); ++s) { if (!a.passable(a.at(s)) || a.terminal(a.at(s))) continue; for (int k = 0; k < kActions; ++k) { ++all; if (twice.model().tried(s, k)) ++tried; } }
    std::printf("INFO D2 after two real episodes: the model knows %d of %d pairs; with planning its route reaches the goal: %d (%zu steps, shortest %d); without: %d\n",
                tried, all, r1.ended_well ? 1 : 0, r1.actions.size(), shortest, r2.ended_well ? 1 : 0);
    h.check("D2_with_a_model_that_knows_only_part_of_the_maze_it_already_goes_the_shortest_way", tried < all && r1.ended_well && static_cast<int>(r1.actions.size()) == shortest,
            std::to_string(tried) + " of " + std::to_string(all) + " pairs known, " + std::to_string(r1.actions.size()) + " steps");
    h.control("control_without_planning_two_episodes_do_not_teach_the_shortest_way", !(r2.ended_well && static_cast<int>(r2.actions.size()) == shortest)); }

  // ---- the passage moves under the agent that learned it
  const Rollout memorised = greedyRollout(w1, dyna.values(), 400);   // the route it would replay from memory
  movePassage(w1);
  const int surprisesBefore = dyna.surprises();
  const int toAdapt = episodesToLearn(dyna, w1, 400, eps);
  std::printf("INFO D3/D4 after the passage moved: %d surprises, the new shortest route learned after %d more real episodes\n", dyna.surprises() - surprisesBefore, toAdapt);

  // ---- D3
  { const int s = w1.index({4, 8});   // below the shut gap
    const LearnedModel::Prediction p = dyna.model().predict(s, static_cast<int>(Action::Up));
    h.check("D3_the_model_is_corrected_by_the_surprise", dyna.surprises() > surprisesBefore && dyna.model().tried(s, static_cast<int>(Action::Up)) && p.next == s && p.probability == 1.0,
            "predicts state " + std::to_string(p.next) + " for up from " + std::to_string(s)); }
  // ---- D4
  h.check("D4_it_finds_the_new_way_as_short_as_the_changed_maze_allows", toAdapt > 0 && greedyIsShortest(w1, dyna.values()), std::to_string(toAdapt) + " episodes");
  h.control("control_the_memorised_route_fails_once_the_passage_has_moved", memorised.ended_well && !works(w1, w1.start(), memorised.actions));

  // ---- D5: cells it never began from, in the changed maze, by its model
  { int cells = 0, planned = 0, working = 0; std::string bad;
    for (const Pos p : w1.passableCells()) {
      if (w1.terminal(p) || p == w1.start()) continue;
      const int s = w1.index(p);
      bool visited = false; for (int k = 0; k < kActions; ++k) if (dyna.model().tried(s, k)) visited = true;
      if (!visited) continue;
      ++cells;
      const SearchResult plan = planOnModel(dyna.model(), s);
      if (!plan.found) continue;
      ++planned;
      if (works(w1, p, plan.actions)) ++working; else if (bad.size() < 120) bad += " (" + std::to_string(p.row) + "," + std::to_string(p.col) + ")";
    }
    std::printf("INFO D5 cells visited but never begun from: %d; planned from %d; the plan worked from %d\n", cells, planned, working);
    h.check("D5_from_cells_it_never_began_from_its_model_plans_routes_that_work", cells >= 20 && planned * 10 >= cells * 8 && working == planned, std::to_string(working) + " of " + std::to_string(planned) + bad);
    const Pos other{4, 1};
    h.control("control_the_memorised_route_fails_from_another_start", !works(w1, other, memorised.actions)); }
  return h.finish(result);
}
