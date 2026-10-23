# Plan: the learning agent, steps A1 to A6 (owner's instruction of 2026-10-23)

## 1. The owner's words, kept as they were given (2026-10-23, 11:3x, after the run of 11:28)

> claude dont blindly make changes in the code follow this steps to fix the issue . save this and start working on it
>
> 01 Build the environment. make model to Learn state, actions, environment transitions, goals and rewards. Implement a
> grid world in standard C++. Success: You can reset the world, execute an action and inspect the resulting state.
>
> 02 Build a planner. make model to Learn graphs, breadth-first search (BFS), shortest paths and search trees.
> Success: The agent finds a valid route without being given the route itself.
>
> 03 Learn from experience. Implement tabular Q-learning, rewards, exploration and exploitation. Success: The agent
> learns a useful route by interacting with the environment.
>
> 04 make model to Learn how the world works. Hide parts of the environment's rules. Let the agent learn which actions
> cause which outcomes. Success: It builds a model of the environment from experience and uses that model to plan.
>
> 05 Combine planning and learning. Implement model-based reinforcement learning, planning with an imperfect model and
> updating the model after mistakes. Success: The agent can use its experience to improve future decisions, not merely
> memorize a route.
>
> 06 Generalize beyond a small table. Learn linear function approximation, neural networks, backpropagation and
> eventually Deep Q-Networks (DQN). Success: The agent can estimate action values in states it has not individually
> stored in a table.

## 2. What these steps are, and what they are not

- They build NEXA's ability to **learn from acting**: a state, the actions possible in it, what each action leads to,
  a goal, and a reward that says how well an action served the goal. This is the mechanism the owner has asked for
  since 2026-10-19 ("a program that learns ... instead of manually writing every decision rule").
- They are built on a **grid world**, as the owner specified, so every step can be proved exactly: the shortest route
  is known by search, so whether the agent learned it is a fact, not an opinion.
- **They do not by themselves fix the defects of the run of 11:28** (the debug overlay, the refused "take bake", the
  "could not build it yet" reply and the others). Those are fixed separately, each by the checkpoint method of
  2026-10-23 (`docs/baseline/OWNER-RUN-2026-10-23-1128-RECORD.md`). Saying otherwise would be the false claim the owner
  has warned against.
- Connecting the agent to the home (the home as the environment, a change as an action, NEXA's checks as the reward)
  is a later step, named in section 6 and not started without the owner's word.

## 3. Where it lives, and the direction of dependency

- Code: `backend/libs/learning/include/nexa/learning/agent/`, header-only standard C++20, beside the existing network
  (`network.hpp`), which step A6 reuses for its neural network and back propagation.
- The learning library depends on `foundation` only (`qa/tools/check-dependencies.ps1`). The agent knows nothing of
  homes, sentences, Unreal or the model runtime. Nothing in the product calls it yet.
- Tests: one native suite per step in `qa/tests/unit/`, run by the full chain (`devops/build/friday-chain.ps1`).
- Every random choice takes a seed, so every result reproduces exactly.

## 4. Each step: what is built, and the check that proves its success criterion

| step | built | success is proved by |
|---|---|---|
| A1 environment | `grid_world.hpp`: cells (open, wall, goal, hazard), a start, four actions, the transition rule, the reward rule (a cost per step, a reward at the goal, a penalty in a hazard), episodes that end at the goal, in a hazard or at a step limit, optional slipping with a seed | reset gives the start; each action gives the expected next state, reward and end flag; walls and edges block; the goal ends the episode; the state can be read back (cell, steps, total reward, ended); the same seed gives the same episode |
| A2 planner | `search.hpp`: the states and actions as a graph, breadth-first search, the search tree (each state's parent), the shortest route, "no route" when none exists | the route is found from the rules alone, executed in the world reaches the goal, has the length of the true shortest route (checked by an independent search), and is reported absent for an enclosed goal |
| A3 learning from experience | `q_learning.hpp`: a table of action values, epsilon-greedy choice (explore, then exploit), the Q-learning update | after training by interaction only, the greedy route reaches the goal in the shortest number of steps; controls: an agent that never updates, and a random agent, do not |
| A4 learning how the world works | `world_model.hpp`: a world whose rules are hidden (the agent sees only state, reward, end), a model learned from counts of what each action did, planning on the learned model | the learned model agrees with the hidden rules on every pair it has tried; the plan made on it reaches the goal in the real world, including where the hidden rules are not the obvious ones (actions that move another way, cells that push) |
| A5 planning with learning | `dyna.hpp`: Dyna-Q - real steps update the values and the model, imagined steps from the model update the values; a surprise (the world did not do what the model said) updates the model | the agent adapts when the world changes (a passage closes or a shorter one opens) faster than an agent that only learned values, and it plans a route from a start it never began from; a memorised route does neither |
| A6 beyond a table | `approximation.hpp`: features of a state; linear action values; a neural network (the existing `Network`, back propagation) trained as a Deep Q-Network with experience replay and a target network | trained with some states never visited, it estimates action values for those states, and its greedy choices from them reach the goal; the control (a table) has nothing for them |

## 5. Rules for this work (from the mistakes file)

- Each check is written to go red on a control before it is trusted.
- One step at a time, each proved before the next starts.
- No number is presented as more than it is: the grid world's costs and rewards are the experiment's settings,
  labelled as such.

## 6. Later, only with the owner's word

- The home as an environment: the state is what is built, an action is a change NEXA can make, the reward is what
  NEXA's own checks say (admitted, the sizes the documents require met, what the person asked for present).
- The agent would propose; NEXA's validator and admission would still decide (the charter's P5: proposal and
  evaluation are separated).

## 7. Status (2026-10-23, measured; the chain result is in the record of the owner's run of 11:28)

Each step's suite runs its controls first-class: a control is a deliberately broken agent or world that the check must
catch. Every control below went red as it should.

| step | suite | checks | controls | what was measured |
|---|---|---|---|---|
| A1 environment | `unit_agent_environment` | 21 of 21 | 2 of 2 | reset, act, inspect; walls, edges, goal, hazard, step limit, push cells, hidden action map; the same seed gives the same episode; slips at 0.2 come at that rate (within 0.03) |
| A2 planner | `unit_agent_planner` | 10 of 10 | 2 of 2 | from every open cell of the first map the route works and is as short as an independent relaxation says; a hazard is never passed through; an enclosed goal is said to be unreachable. Controls: depth-first search is not shortest; a planner that ignores walls fails |
| A3 Q-learning | `unit_agent_q_learning` | 7 of 7 | 2 of 2 | mean return -158.5 in the first 50 episodes, -7.3 in the last 50; random actions 95.5 % then 9.4 %; value at the start -6.1013 learned, -6.1013 worked out by hand; on a slippery cliff its route reaches the goal 84.7 % of the time against 58.8 % for the shortest way along the edge |
| A4 learned model | `unit_agent_world_model` | 7 of 7 | 2 of 2 | in a world whose actions all move a quarter turn off and with two push cells, it tried all 116 reachable pairs in 3 episodes and stopped; its model agrees with the hidden rules on every pair; its plan reaches the goal in 15 actions, as a planner told the rules does; in a slippery world it learned the odds (36 pairs at 0.8, worst off by 0.065). Control: a planner assuming the obvious rules fails there |
| A5 Dyna-Q | `unit_agent_dyna` | 5 of 5 | 3 of 3 | 2 real episodes to the shortest route with 30 imagined steps each, 13 without; after two episodes it knew 129 of 148 pairs and already went the shortest way; when the passage moved, 2 surprises corrected the model and 1 more episode found the new way; from 35 cells it never began from, its model planned 35 working routes. Controls: the memorised route fails after the move and from another start |
| A6 beyond a table | `unit_agent_approximation` | 6 of 6 | 3 of 3 | trained on 60 random mazes, judged on 30 never seen (924 states): a Deep Q-Network chose a best action in 96.9 % (chance 38.1 %), its values follow the true ones (correlation 0.907), following them reached the goal from 93.3 % of starts; back propagation agrees with finite differences (worst 2.1e-9). Linear values chose a best action in 80.8 % but their numbers are poor (correlation 0.253) and following them reached the goal from only 31.1 % of starts. Controls: a table that learned all 60 of its own mazes has nothing for the unseen ones (7.3 % reached); an untrained network reached 21.4 % |

**Limits, said plainly.** These are grid worlds, as the owner specified for these steps. Nothing here makes NEXA
build a better home yet; section 6 is the step that would connect them, and it needs the owner's word. The linear
learner generalises its choices but not its numbers. The thresholds of A6 were written before its first run, except
G1's, which was raised after the first run showed an untrained network nearly reaching the first bar by chance.
