// nexa::runtime — the optional boundary for outside simulation.
//
// NEXA's own motion is analytic: state at time t is a function, which is why playback is deterministic and scrubbing
// backwards costs the same as scrubbing forwards. Some things are not like that, and a physics or process simulator
// may be wanted. Such a simulator is an adapter, and it sits outside the boundary:
//
//   * it is handed a read-only view of the world, so it can never mutate world content;
//   * it returns a change set, which goes through the same transaction path as everything else, so it is validated,
//     constrained, recorded and undoable like any other change;
//   * it is optional. Nothing in the core requires one, and with no adapter present the world still moves.
//
// This header deliberately holds no simulator. It holds the shape one must take.
#pragma once

#include <string>

#include "nexa/foundation/errors.hpp"
#include "nexa/transactions/changeset.hpp"
#include "nexa/world/world.hpp"

namespace nexa::runtime {

class ISimulationAdapter {
 public:
  virtual ~ISimulationAdapter() = default;
  virtual std::string name() const = 0;
  // What the world should become between two times. Read-only in, a proposal out.
  virtual nexa::foundation::Result<nexa::transactions::WorldChangeSet> advance(const nexa::world::World& world,
                                                                              double from_t, double to_t) = 0;
};

}  // namespace nexa::runtime
