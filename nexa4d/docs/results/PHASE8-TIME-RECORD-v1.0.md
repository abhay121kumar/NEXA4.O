> **CORRECTED 2026-09-07: PARTIAL. Motions and states in the tests are hand-structured; generic 4D behaviour creation is not implemented. See PROGRAMME-STATUS-CORRECTION-2026-09-07.md.**

# Phase 8 record: behaviour, constraints and time — VERDICT PASS

Gate: `docs/results/PHASE8-VERIFICATION-20260907-023626.json`, ten of ten checkpoints.
Suite: 14 of 14 test binaries. Time itself: 27 checks pass, 8 detection controls all went red as required.

## What this phase changes about the product

Before it, the world had shape. After it, the world has a life: motion, named states, sequences of events, limits
that give way where they can, and inspection at any instant. Three design commitments carry the phase.

**Time is world content, not a player feature.** Keyframes, events, named states and the timeline's own duration
are authored through change sets, which means they are validated, recorded, undoable and saved like everything
else. Authoring an entire construction sequence is one transaction, and one undo removes all of it.

**A named state is an event with a name.** A building's construction stages, a body's defined views and a machine's
operating sequence are the same idea: instants worth naming. Modelling them as events of type "state" needed no
schema change and no migration, so every existing mechanism applies to them unchanged.

**Motion is a function of time, not a simulation step.** State at an instant is computed, so playback is
deterministic and order-independent, scrubbing backwards costs what scrubbing forwards costs, and inspecting time
cannot change the world. Sampling the same six instants in reverse returned identical numbers, and twenty
inspections left the content hash untouched.

## Checkpoints

| Checkpoint | Verdict | How it was decided |
|---|---|---|
| A piston assembly operates through time | PASS | crank reads 0, 180, 360 degrees at 0, 0.25, 0.5 s, repeats each second, piston lift follows through the kernel |
| Playback is deterministic, inspection has no effect | PASS | reversed sampling identical; content hash unchanged by inspection |
| A building changes across construction states | PASS | wall reads 0.4, 2.4 and 3.0 m at foundation, frame and finished, all on the same part |
| A body system inspected across defined states | PASS | outer tissue visible in one state and not the other, nothing removed |
| A modification changes future behaviour | PASS | doubling the rate doubled a future angle while the present instant was unchanged |
| Time is recorded and reversible | PASS | authoring undoes and redoes completely; bad durations, dangling events and untyped events refused |
| Constraints are solved, not only checked | PASS | a value past its limit is brought to the limit with the limit named; an indirect violation is reported, not approximated |
| Optional simulation adapters can only propose | PASS | adapter gets a read-only world, returns a change set, which is undoable; with no adapter the world still moves |
| The layers beneath still hold | PASS | world and transaction suites still pass, including save and load compatibility |
| Dependency direction still one way | PASS | 58 files, no violations |

## What was added

Six operations to the transaction layer: add a keyframe, remove a target's keyframes, add an event, set the
timeline duration, set a behaviour parameter, and enable or disable a behaviour. A named state is a helper over the
event operation, not a seventh kind. The world gained a mutable behaviour accessor and keyframe removal for one
target, because "run this engine faster" has to be able to reach an existing motion rather than replace it.

Constraint solving is new and split in two, because the dependency contract forbids the constraint library from
knowing about transactions. `nexa/constraints/solve.hpp` answers the question for one value: what is the nearest
value this limit allows? `nexa/transactions/solve.hpp` answers it for a whole change set, then proves the answer by
applying it to a copy of the world.

The simulation adapter is a boundary, not a simulator. The header holds the shape an outside simulator must take: it
is handed a read-only world and returns a change set, so it cannot mutate world content and its output is validated,
constrained, recorded and undoable like any other change. Nothing in the core requires one.

## Honest limits

- Constraint solving handles limits placed directly on the value being changed. A limit that is violated somewhere
  the change never named is detected and reported with its violation, not solved. Nothing searches for a combination
  of values that would satisfy everything, and nothing is claimed on that front.
- Kinematics are the linear dependency rules already in the world, plus the four analytic motions. A piston that
  follows a crank does so through a proportional rule, not through a modelled connecting rod. It operates through
  time correctly and is not a mechanism simulation.
- No simulation adapter exists. The interface is proven with a test double.
- "Environmental changes" are expressible as keyframes and events on whatever entity represents the environment.
  Nothing environment-specific was added, and no environment fixture was built.
- The Unreal adapter has not been re-run against named states. Phase 3's projection reads dynamic state at a time,
  which is the same mechanism, but no screenshot of a named state exists.
- The three worlds in the tests are written by the tests. No capability provider authors behaviour yet.
