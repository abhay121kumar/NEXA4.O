// nexa::constraints — solving, as distinct from checking.
//
// evaluate.hpp answers "is this world legal?". This answers "what is the nearest legal value?". Refusing a person's
// instruction because it breaks a limit is worse service than doing the most of it that the limits allow and saying
// so. Nothing here is silent: every adjustment names the limit that bound it and the value that was asked for.
//
// This header stays at the level of one value, because nexa::constraints may not depend on transactions. Solving a
// whole change set lives in nexa/transactions/solve.hpp, which may.
#pragma once

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "nexa/constraints/evaluate.hpp"
#include "nexa/world/world.hpp"

namespace nexa::constraints {

using nexa::foundation::Id;
using nexa::foundation::kNoId;
using nexa::world::World;

struct Adjustment {
  bool adjusted = false;
  Id entity = kNoId;
  std::string path;
  double requested = 0.0, allowed = 0.0;
  Id constraint = kNoId;
  std::string reason;      // ordinary words: "the seat cannot go above 0.6"
};

// The nearest value to `proposed` that every enabled limit on (entity, path) allows.
inline Adjustment nearestAllowed(const World& w, Id entity, const std::string& path, double proposed) {
  Adjustment out;
  out.entity = entity; out.path = path; out.requested = proposed; out.allowed = proposed;
  for (const auto& [id, c] : w.constraints()) {
    if (!c.enabled || c.entity_a != entity || c.path_a != path) continue;
    double bounded = out.allowed;
    switch (c.type) {
      case nexa::world::ConstraintType::Range:
        bounded = std::min(std::max(out.allowed, c.min), c.max);
        break;
      case nexa::world::ConstraintType::Fixed:
        bounded = c.fixed;
        break;
      case nexa::world::ConstraintType::Equal: {
        auto other = w.readNumber(c.entity_b, c.path_b);
        if (other) bounded = *other;
        break;
      }
    }
    if (std::fabs(bounded - out.allowed) > c.tolerance) {
      out.allowed = bounded;
      out.adjusted = true;
      out.constraint = id;
      out.reason = c.message.empty() ? ("a limit on " + path + " allowed only " + std::to_string(bounded))
                                     : c.message;
    }
  }
  return out;
}

}  // namespace nexa::constraints
