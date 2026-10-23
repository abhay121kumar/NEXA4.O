// nexa::learning::agent — step A1 of the owner's learning plan (2026-10-23): an environment an agent can act in.
//
// The owner's words: "Build the environment. make model to Learn state, actions, environment transitions, goals and
// rewards. Implement a grid world in standard C++. Success: You can reset the world, execute an action and inspect the
// resulting state." (docs/roadmap/NEXA-LEARNING-AGENT-STEPS-A1-A6-2026-10-23.md)
//
// The five ideas, as this file has them:
//   state       - where the agent stands, how many steps it has taken, what it has earned, whether the episode ended
//   actions     - up, right, down, left
//   transitions - where an action leads: one cell that way; a wall or the edge keeps the agent where it is; a cell that
//                 pushes moves it one more cell; with a slip probability the move goes sideways instead
//   goal        - the cell that ends the episode as a success
//   reward      - a number after every step that says how well it served the goal: a cost per step, a reward at the
//                 goal, a penalty in a hazard. These numbers are the EXPERIMENT'S SETTINGS, not facts about anything.
//
// Two ways to look at it. A planner that is allowed the rules reads the map and `next` (step A2). An agent that is not
// sees only `IEnvironment`: a state number, the reward and whether it ended (steps A3 to A6) - the rules stay hidden.
//
// Header-only standard C++20. Every random choice comes from a seed, with a generator and a uniform draw written here,
// so a run reproduces bit for bit on any compiler. Knows nothing of homes, sentences or NEXA's product.
#pragma once

#include <array>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace nexa::learning::agent {

/** What a cell is. Push cells move the agent one more cell in their direction after it arrives. */
enum class Cell : char { Open = '.', Wall = '#', Start = 'S', Goal = 'G', Hazard = 'X', PushUp = '^', PushRight = '>', PushDown = 'v', PushLeft = '<' };

/** The four actions, in a fixed order: the column of every action-value table. */
enum class Action : int { Up = 0, Right = 1, Down = 2, Left = 3 };
inline constexpr int kActions = 4;
inline constexpr std::array<Action, kActions> kAllActions = {Action::Up, Action::Right, Action::Down, Action::Left};
inline const char* name(Action a) {
  switch (a) { case Action::Up: return "up"; case Action::Right: return "right"; case Action::Down: return "down"; case Action::Left: return "left"; }
  return "?";
}

struct Pos {
  int row = 0, col = 0;
  bool operator==(const Pos& o) const { return row == o.row && col == o.col; }
  bool operator!=(const Pos& o) const { return !(*this == o); }
  bool operator<(const Pos& o) const { return row != o.row ? row < o.row : col < o.col; }
};
inline Pos moved(Pos p, Action a) {
  switch (a) { case Action::Up: return {p.row - 1, p.col}; case Action::Right: return {p.row, p.col + 1}; case Action::Down: return {p.row + 1, p.col}; case Action::Left: return {p.row, p.col - 1}; }
  return p;
}

/** A small seeded generator (SplitMix64) and a uniform draw in [0, 1): the same numbers on every compiler. */
struct Random {
  std::uint64_t s;
  explicit Random(std::uint64_t seed = 1) : s(seed) {}
  std::uint64_t next() { std::uint64_t z = (s += 0x9E3779B97F4A7C15ULL); z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL; z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL; return z ^ (z >> 31); }
  double uniform() { return static_cast<double>(next() >> 11) * (1.0 / 9007199254740992.0); }
  int below(int n) { return n <= 0 ? 0 : static_cast<int>(next() % static_cast<std::uint64_t>(n)); }
};

/** The experiment's reward settings. */
struct Rewards {
  double step = -1.0;      // every step costs this
  double goal = 10.0;      // reaching the goal earns this (and ends the episode)
  double hazard = -10.0;   // stepping into a hazard costs this (and ends the episode)
};

/** The rules that decide the transitions, beyond the map itself. */
struct Rules {
  double slip = 0.0;                            // the chance that a move goes to one side instead (left or right of it)
  std::array<int, kActions> action_map{0, 1, 2, 3};   // action i moves in direction action_map[i]: the identity unless a world hides it
  int max_steps = 200;                          // an episode that has not ended by then is cut off
};

/** Everything that can be inspected about where the agent is. */
struct State {
  Pos at;
  int steps = 0;
  double total_reward = 0.0;
  bool ended = false;          // the episode is over: goal, hazard, or the step limit
  bool reached_goal = false;
  bool in_hazard = false;
  bool cut_off = false;        // ended by the step limit
};

/** What one action did. */
struct StepResult {
  State state;
  double reward = 0.0;
  bool ended = false;
  bool bumped = false;         // a wall or the edge kept the agent where it was
  bool slipped = false;        // the move went sideways
  bool pushed = false;         // a push cell moved the agent on
  Action taken = Action::Up;   // the action asked for
  Action moved_as = Action::Up;   // the direction actually moved in
};

/** What an agent that does not know the rules sees after an action. `cut_off`: the episode ended only because the step
 *  limit was reached - the state itself is not an end, which a learner must not take as one. */
struct Observation { int state = 0; double reward = 0.0; bool ended = false; bool cut_off = false; };

/** The view of an environment for an agent that is not told its rules: numbers in, numbers out. */
class IEnvironment {
 public:
  virtual ~IEnvironment() = default;
  virtual int states() const = 0;
  virtual int actions() const = 0;
  virtual int reset() = 0;
  virtual Observation step(int action) = 0;
};

class GridWorld final : public IEnvironment {
 public:
  GridWorld() = default;
  /** From rows of characters (see `Cell`). Exactly one 'S' and at least one 'G'; every row the same length. */
  static GridWorld parse(const std::vector<std::string>& rows, Rewards rewards = {}, Rules rules = {}, std::uint64_t seed = 1) {
    GridWorld w;
    if (rows.empty() || rows.front().empty()) throw std::invalid_argument("a grid world needs at least one row and one column");
    w.rows_ = static_cast<int>(rows.size()); w.cols_ = static_cast<int>(rows.front().size());
    int starts = 0, goals = 0;
    for (int r = 0; r < w.rows_; ++r) {
      if (static_cast<int>(rows[static_cast<std::size_t>(r)].size()) != w.cols_) throw std::invalid_argument("every row must be as long as the first");
      for (int c = 0; c < w.cols_; ++c) {
        const char ch = rows[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)];
        if (std::string(".#SGX^>v<").find(ch) == std::string::npos) throw std::invalid_argument(std::string("unknown cell '") + ch + "'");
        w.cells_.push_back(static_cast<Cell>(ch));
        if (ch == 'S') { w.start_ = {r, c}; ++starts; }
        if (ch == 'G') ++goals;
      }
    }
    if (starts != 1) throw std::invalid_argument("a grid world needs exactly one start 'S'");
    if (goals < 1) throw std::invalid_argument("a grid world needs a goal 'G'");
    w.rewards_ = rewards; w.rules_ = rules; w.rng_ = Random(seed);
    w.reset();
    return w;
  }

  // ---- the map
  int rows() const { return rows_; }
  int cols() const { return cols_; }
  bool inside(Pos p) const { return p.row >= 0 && p.row < rows_ && p.col >= 0 && p.col < cols_; }
  Cell cell(Pos p) const { return inside(p) ? cells_[static_cast<std::size_t>(index(p))] : Cell::Wall; }
  bool passable(Pos p) const { return inside(p) && cell(p) != Cell::Wall; }
  bool terminal(Pos p) const { const Cell c = cell(p); return c == Cell::Goal || c == Cell::Hazard; }
  Pos start() const { return start_; }
  std::vector<Pos> goals() const { std::vector<Pos> g; for (int i = 0; i < states(); ++i) if (cells_[static_cast<std::size_t>(i)] == Cell::Goal) g.push_back(at(i)); return g; }
  std::vector<Pos> passableCells() const { std::vector<Pos> v; for (int i = 0; i < states(); ++i) if (cells_[static_cast<std::size_t>(i)] != Cell::Wall) v.push_back(at(i)); return v; }
  int index(Pos p) const { return p.row * cols_ + p.col; }
  Pos at(int index) const { return {index / cols_, index % cols_}; }
  const Rewards& rewards() const { return rewards_; }
  const Rules& rules() const { return rules_; }
  /** Change one cell (a passage closes, a shortcut opens): the world changes under the agent (step A5). */
  void setCell(Pos p, Cell c) { if (inside(p) && c != Cell::Start) cells_[static_cast<std::size_t>(index(p))] = c; }

  // ---- the rules, for a planner that is allowed them: where an action leads, with no slipping
  Pos next(Pos from, Action a) const { return land(from, static_cast<Action>(rules_.action_map[static_cast<std::size_t>(a)])).first; }
  double rewardFor(Pos landed) const { const Cell c = cell(landed); return c == Cell::Goal ? rewards_.goal : c == Cell::Hazard ? rewards_.hazard : rewards_.step; }

  // ---- acting
  /** Back to the start: nothing taken, nothing earned. Returns the start's state number. */
  int reset() override { return resetAt(start_); }
  /** Begin an episode somewhere else (a start the agent never began from, step A5). */
  int resetAt(Pos p) {
    if (!passable(p) || terminal(p)) throw std::invalid_argument("an episode must begin on an open cell");
    state_ = State{}; state_.at = p;
    return index(p);
  }
  /** One action. After the episode ended, nothing moves and nothing is earned. */
  StepResult act(Action a) {
    StepResult r; r.taken = a;
    if (state_.ended) { r.state = state_; r.ended = true; return r; }
    Action dir = static_cast<Action>(rules_.action_map[static_cast<std::size_t>(a)]);
    if (rules_.slip > 0.0 && rng_.uniform() < rules_.slip) {
      // sideways: a quarter turn one way or the other, chosen evenly
      dir = static_cast<Action>((static_cast<int>(dir) + (rng_.uniform() < 0.5 ? 1 : 3)) % kActions);
      r.slipped = true;
    }
    r.moved_as = dir;
    const auto [to, how] = land(state_.at, dir);
    r.bumped = how.bumped; r.pushed = how.pushed;
    state_.at = to;
    state_.steps += 1;
    r.reward = rewardFor(to);
    state_.total_reward += r.reward;
    if (cell(to) == Cell::Goal) { state_.ended = true; state_.reached_goal = true; }
    else if (cell(to) == Cell::Hazard) { state_.ended = true; state_.in_hazard = true; }
    else if (state_.steps >= rules_.max_steps) { state_.ended = true; state_.cut_off = true; }
    r.ended = state_.ended;
    r.state = state_;
    return r;
  }
  const State& state() const { return state_; }

  // ---- the same world for an agent that is not told its rules
  int states() const override { return rows_ * cols_; }
  int actions() const override { return kActions; }
  Observation step(int action) override {
    const StepResult r = act(static_cast<Action>(((action % kActions) + kActions) % kActions));
    return {index(r.state.at), r.reward, r.ended, r.state.cut_off};
  }

  /** The map with the agent drawn as 'A', one line per row: to look at a state. */
  std::string render() const {
    std::string s;
    for (int r = 0; r < rows_; ++r) {
      for (int c = 0; c < cols_; ++c) s += (Pos{r, c} == state_.at) ? 'A' : static_cast<char>(cell({r, c}));
      s += '\n';
    }
    return s;
  }

 private:
  struct How { bool bumped = false, pushed = false; };
  std::pair<Pos, How> land(Pos from, Action dir) const {
    How how;
    Pos to = moved(from, dir);
    if (!passable(to)) { to = from; how.bumped = true; }
    // a push cell moves the agent on by one, once, when it can
    const Cell c = cell(to);
    if (!how.bumped && (c == Cell::PushUp || c == Cell::PushRight || c == Cell::PushDown || c == Cell::PushLeft)) {
      const Action push = c == Cell::PushUp ? Action::Up : c == Cell::PushRight ? Action::Right : c == Cell::PushDown ? Action::Down : Action::Left;
      const Pos on = moved(to, push);
      if (passable(on)) { to = on; how.pushed = true; }
    }
    return {to, how};
  }

  int rows_ = 0, cols_ = 0;
  std::vector<Cell> cells_;
  Pos start_;
  Rewards rewards_;
  Rules rules_;
  Random rng_{1};
  State state_;
};

}  // namespace nexa::learning::agent
