// nexa::transactions — solving a whole change set against the world's limits.
//
// One value at a time is nexa/constraints/solve.hpp. This takes a proposed change set, brings every number it sets
// inside the limits that apply to it, and then proves the result by applying it to a copy of the world. A change
// that still breaks a limit afterwards, because the violation is somewhere the change never named, is reported with
// the violation rather than approximated.
#pragma once

#include <string>
#include <vector>

#include "nexa/constraints/solve.hpp"
#include "nexa/transactions/changeset.hpp"
#include "nexa/transactions/transaction_log.hpp"
#include "nexa/world/world.hpp"

namespace nexa::transactions {

struct SolveOutcome {
  bool feasible = false;
  WorldChangeSet changes;                                   // numbers brought inside the limits
  std::vector<nexa::constraints::Adjustment> adjustments;   // what moved, and which limit moved it
  std::string error_code, detail;                           // set when it still cannot be made legal
  std::vector<std::string> explanation;                     // ordinary words, for the person
};

inline SolveOutcome solve(const nexa::world::World& world, const WorldChangeSet& proposed) {
  SolveOutcome out;
  out.changes = proposed;
  for (auto& op : out.changes.ops) {
    if (op.kind != ChangeOp::Kind::SetNumber) continue;
    nexa::constraints::Adjustment a = nexa::constraints::nearestAllowed(world, op.target, op.path, op.number);
    if (!a.adjusted) continue;
    op.number = a.allowed;
    out.adjustments.push_back(a);
    const std::string name = world.hasEntity(a.entity) ? world.entity(a.entity).name : std::string("it");
    out.explanation.push_back("I could not take " + name + " that far: " + a.reason + ".");
  }
  nexa::world::World trial = world;
  TransactionLog log;
  auto applied = log.apply(trial, out.changes);
  if (!applied.ok()) {
    out.error_code = applied.error().code;
    out.detail = applied.error().detail;
    out.explanation.push_back("I cannot do this: " + applied.error().detail);
    return out;
  }
  out.feasible = true;
  return out;
}

}  // namespace nexa::transactions
