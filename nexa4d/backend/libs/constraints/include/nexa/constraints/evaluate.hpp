// nexa::constraints — Specification-style evaluation of a world's constraints. Returns violations; never mutates.
#pragma once
#include <cmath>
#include <string>
#include <vector>

#include "nexa/world/world.hpp"

namespace nexa::constraints {

using foundation::Id; using world::World; using world::Constraint; using world::ConstraintType;

struct Violation { Id constraint = foundation::kNoId; std::string detail; };

inline std::vector<Violation> evaluate(const World& w) {
  std::vector<Violation> out;
  for (auto& [id, c] : w.constraints()) {
    if (!c.enabled) continue;
    auto a = w.readNumber(c.entity_a, c.path_a);
    if (!a) { out.push_back({id, c.message + " [PATH_UNREADABLE " + c.path_a + "]"}); continue; }
    switch (c.type) {
      case ConstraintType::Range:
        if (*a < c.min || *a > c.max) out.push_back({id, c.message + " [value=" + std::to_string(*a) + " outside " + std::to_string(c.min) + ".." + std::to_string(c.max) + "]"});
        break;
      case ConstraintType::Equal: {
        auto b = w.readNumber(c.entity_b, c.path_b);
        if (!b) { out.push_back({id, c.message + " [PATH_UNREADABLE " + c.path_b + "]"}); break; }
        if (std::fabs(*a - *b) > c.tolerance) out.push_back({id, c.message + " [" + std::to_string(*a) + " != " + std::to_string(*b) + "]"});
        break;
      }
      case ConstraintType::Fixed:
        if (std::fabs(*a - c.fixed) > c.tolerance) out.push_back({id, c.message + " [value=" + std::to_string(*a) + " != " + std::to_string(c.fixed) + "]"});
        break;
    }
  }
  return out;
}

}  // namespace nexa::constraints
